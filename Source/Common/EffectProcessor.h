#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <map>
#include <functional>

// Base commune d'Aura Exciter et Low Bloom : stéréo/mono, suréchantillonnage x2 (limite
// l'aliasing des non-linéarités), presets, comparateur A/B, Bypass et Écoute sans clic,
// mesures pour l'affichage, état sauvegardé (taille de la fenêtre comprise).
//
// Chaque plugin ne calcule que « ce qui est ajouté » ; le signal sec reste intact et la base fait
// le mélange : sortie = sec x (1 - écoute) + ajout, le tout fondu par le Bypass.

// Description de l'interface fournie par chaque plugin (voir DgView.h)
struct UiSpec
{
    struct Knob { juce::String id, title; };
    std::vector<Knob> knobs;                                     // le premier est le réglage principal
    juce::String knobsTitle, displayTitle, bottomTitle;          // displayTitle : légende de l'encart optionnel (display)
    struct Choice { juce::String id, title; juce::StringArray text; };   // text : description de chaque option
    std::vector<Choice> choices;
    juce::String toggleId = "listen", toggleTitle = "SORTIE", toggleText;
    std::map<juce::String, juce::String> tips;                   // id -> info-bulle
    std::function<std::unique_ptr<juce::Component>()> display;   // encart optionnel compact (hauteur displayHeight)
    int displayHeight = 0;
    bool meterShowsOut = false;                                  // 2e indicateur : sortie (sinon : ce qui est ajouté)
};

// Base commune de toutes les interfaces style Smooth : paramètres, presets, A/B, Bypass, Tips, état
class DgProcessor : public juce::AudioProcessor
{
public:
    using APVTS = juce::AudioProcessorValueTreeState;
    struct Preset { juce::String name; std::map<juce::String, float> values; };

    DgProcessor (const juce::String& n, APVTS::ParameterLayout layout, std::vector<Preset> presetList)
        : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "PARAMS", withCommon (std::move (layout))),
          pluginName (n), presetBank (std::move (presetList)) {}

    APVTS apvts;
    UiSpec uiSpec;
    float uiScale = 1.0f;

    // Mesures pour l'affichage (dB, crête lissée)
    std::atomic<float> meterInDb { -100.0f }, meterAddDb { -100.0f }, meterOutDb { -100.0f };

    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto out = l.getMainOutputChannelSet();
        return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
               && out == l.getMainInputChannelSet();
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return pluginName; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    int getNumPrograms() override { return std::max (1, (int) presetBank.size()); }
    int getCurrentProgram() override { return currentProgram; }
    const juce::String getProgramName (int i) override
    {
        return juce::isPositiveAndBelow (i, (int) presetBank.size()) ? presetBank[(size_t) i].name : juce::String();
    }
    void changeProgramName (int, const juce::String&) override {}
    void setCurrentProgram (int i) override
    {
        if (! juce::isPositiveAndBelow (i, (int) presetBank.size())) return;
        currentProgram = i;
        for (auto& [id, value] : presetBank[(size_t) i].values)
            setParam (id, value);
    }
    juce::StringArray presetNames() const
    {
        juce::StringArray s;
        for (auto& p : presetBank) s.add (p.name);
        return s;
    }

    void getStateInformation (juce::MemoryBlock& dest) override
    {
        auto state = apvts.copyState();
        state.setProperty ("editorScale", uiScale, nullptr);
        if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (apvts.state.getType()))
            {
                auto state = juce::ValueTree::fromXml (*xml);
                uiScale = juce::jlimit (0.6f, 1.6f, (float) (double) state.getProperty ("editorScale", 1.0));
                apvts.replaceState (state);
                // replaceState ne rappelle pas un paramètre dont la valeur mémorisée n'a pas changé :
                // on repousse chaque valeur pour que l'état restauré soit exact (ex. booléen réglé à 0,36)
                for (auto* prm : getParameters())
                    if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
                        if (auto* v = apvts.getRawParameterValue (r->getParameterID()))
                            r->setValueNotifyingHost (r->convertTo0to1 (v->load()));
            }
    }

    // Règle un paramètre en valeur réelle (Hz, %, index…) et prévient l'hôte
    void setParam (const juce::String& id, float value)
    {
        if (auto* p = apvts.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (value));
            p->endChangeGesture();
        }
    }
    float param (const char* id) const
    {
        auto* v = apvts.getRawParameterValue (id);
        return v != nullptr ? v->load() : 0.0f;
    }

    // Comparateur A/B : deux mémoires de réglages (Tips n'est pas mémorisé)
    void selectAB (int slot)
    {
        if (slot == currentAB) return;
        abState[currentAB] = apvts.copyState();
        if (abState[slot].isValid())
        {
            const bool tips = param ("tips") > 0.5f;
            apvts.replaceState (abState[slot].createCopy());
            setParam ("tips", tips ? 1.0f : 0.0f);
        }
        currentAB = slot;
    }
    void copyToOtherSlot() { abState[1 - currentAB] = apvts.copyState(); }
    int currentAB = 0;

protected:
    bool bypassOn() const { return param ("bypass") > 0.5f; }

private:
    static APVTS::ParameterLayout withCommon (APVTS::ParameterLayout l)
    {
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "tips", 1 }, "Tips", true));
        return l;
    }

    juce::String pluginName;
    std::vector<Preset> presetBank;
    int currentProgram = 0;
    juce::ValueTree abState[2];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DgProcessor)
};

// Effets « additifs » (Aura Exciter, Low Bloom) : suréchantillonnage x2 et mélange sec + ajout
class EffectProcessor : public DgProcessor
{
public:
    EffectProcessor (const juce::String& n, const juce::String& sub, APVTS::ParameterLayout layout,
                     std::vector<Preset> presetList)
        : DgProcessor (n, std::move (layout), std::move (presetList)), subtitle (sub) {}

    const juce::String& getSubtitle() const { return subtitle; }
    double getBaseRate() const { return baseRate.load(); }

    void prepareToPlay (double sr, int maxBlock) override
    {
        baseRate.store (sr);
        os.initProcessing ((size_t) maxBlock);
        dry.setSize (2, maxBlock);
        os.reset();
        setLatencySamples (juce::roundToInt (os.getLatencyInSamples()));
        dryDelay = juce::roundToInt (os.getLatencyInSamples());
        for (auto& d : dryLine) d.assign ((size_t) juce::jmax (1, dryDelay), 0.0f);
        dryPos = 0;
        const double osRate = sr * 2.0;
        rampCoef = 1.0 - std::exp (-1.0 / (0.010 * osRate));           // fondus de ~10 ms
        meterRel = std::exp (-1.0 / (0.300 * osRate));
        wetGain = bypassOn() ? 0.0 : 1.0;
        listenGain = listenOn() ? 1.0 : 0.0;
        dryGain = 1.0 - listenGain * wetGain;
        pkIn = pkAdd = 0.0;
        prepareDsp (osRate);
    }

    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
            buf.clear (c, 0, buf.getNumSamples());
        analyseInput (buf);
        updateDsp();

        const double wetTarget = bypassOn() ? 0.0 : 1.0, listenTarget = listenOn() ? 1.0 : 0.0;

        juce::dsp::AudioBlock<float> block (buf);
        auto up = os.processSamplesUp (block);

        // le signal direct ne passe par aucun filtre : il est seulement retardé, à l'échantillon près
        dry.makeCopyOf (buf, true);
        const auto n = up.getNumSamples();
        const bool stereo = up.getNumChannels() >= 2;
        float* l = up.getChannelPointer (0);
        float* r = stereo ? up.getChannelPointer (1) : l;

        for (size_t i = 0; i < n; ++i)
        {
            const double xl = l[i], xr = r[i];
            double al = 0.0, ar = 0.0;
            addedStereo (xl, xr, al, ar);

            wetGain    += (wetTarget - wetGain) * rampCoef;
            listenGain += (listenTarget - listenGain) * rampCoef;
            l[i] = (float) (wetGain * al);
            if (stereo) r[i] = (float) (wetGain * ar);

            pkIn  = std::max (std::max (std::abs (xl), std::abs (xr)), pkIn * meterRel);
            pkAdd = std::max (std::max (std::abs (al), std::abs (ar)) * wetGain, pkAdd * meterRel);
        }
        os.processSamplesDown (block);

        const double dryStart = dryGain, dryEnd = 1.0 - listenGain * wetGain;
        const int ns = buf.getNumSamples(), nc = juce::jmin (2, buf.getNumChannels());
        const int at = dryPos;
        for (int c = 0; c < nc; ++c)
        {
            float* o = buf.getWritePointer (c);
            const float* d = dry.getReadPointer (c);
            auto& line = dryLine[c];
            int p = at;
            for (int i = 0; i < ns; ++i)
            {
                float x = d[i];
                if (dryDelay > 0) { std::swap (x, line[(size_t) p]); if (++p >= dryDelay) p = 0; }
                o[i] += (float) (x * (dryStart + (dryEnd - dryStart) * (i + 1) / ns));
            }
            dryPos = p;
        }
        dryGain = dryEnd;

        auto toDb = [] (double v) { return (float) juce::jmax (-100.0, 20.0 * std::log10 (v + 1.0e-9)); };
        meterInDb.store (toDb (pkIn));
        meterAddDb.store (toDb (pkAdd));
    }

protected:
    virtual void prepareDsp (double oversampledRate) = 0;
    virtual void updateDsp() = 0;
    // Ce qui est ajouté à chaque canal, échantillon par échantillon (au double de la fréquence)
    virtual void addedStereo (double l, double r, double& al, double& ar) = 0;
    virtual void analyseInput (const juce::AudioBuffer<float>&) {}

private:
    bool listenOn() const { return param ("listen") > 0.5f; }

    juce::String subtitle;
    std::atomic<double> baseRate { 44100.0 };
    double rampCoef = 0.001, meterRel = 0.999, wetGain = 1.0, listenGain = 0.0, pkIn = 0.0, pkAdd = 0.0;
    std::vector<float> dryLine[2];
    juce::AudioBuffer<float> dry;
    int dryDelay = 0, dryPos = 0;
    double dryGain = 1.0;
    juce::dsp::Oversampling<float> os { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EffectProcessor)
};
