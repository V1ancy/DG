#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <map>
#include "AutoEditor.h"

// Base commune : stéréo/mono, suréchantillonnage x2 (limite l'aliasing des
// saturations), presets, état sauvegardé, éditeur générique.
class EffectProcessor : public juce::AudioProcessor
{
public:
    using APVTS = juce::AudioProcessorValueTreeState;

    struct Preset { juce::String name; std::map<juce::String, float> values; };

    EffectProcessor (const juce::String& n, const juce::String& sub, APVTS::ParameterLayout layout,
                     std::vector<Preset> presetList)
        : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "PARAMS", std::move (layout)),
          pluginName (n), subtitle (sub), presetBank (std::move (presetList)) {}

    APVTS apvts;

    void prepareToPlay (double sr, int maxBlock) override
    {
        baseRate.store (sr);
        os.initProcessing ((size_t) maxBlock);
        os.reset();
        setLatencySamples (juce::roundToInt (os.getLatencyInSamples()));
        prepareDsp (sr * 2.0);
    }
    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto out = l.getMainOutputChannelSet();
        return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
               && out == l.getMainInputChannelSet();
    }

    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        analyseInput (buf);
        updateDsp();

        juce::dsp::AudioBlock<float> block (buf);
        auto up = os.processSamplesUp (block);
        const auto n = up.getNumSamples();

        for (size_t c = 0; c < std::min<size_t> (up.getNumChannels(), 2); ++c)
        {
            float* d = up.getChannelPointer (c);
            for (size_t i = 0; i < n; ++i)
                d[i] = (float) processSample ((int) c, (double) d[i]);
        }
        os.processSamplesDown (block);
    }

    juce::AudioProcessorEditor* createEditor() override
    {
        return new AutoEditor (*this, apvts, pluginName, subtitle, uiSpec);
    }
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return pluginName; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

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

    void getStateInformation (juce::MemoryBlock& dest) override
    {
        if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (apvts.state.getType()))
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
    }

    // Règle un paramètre en valeur réelle (Hz, %, index…) et prévient l'hôte
    void setParam (const juce::String& id, float value)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (value));
    }

    double getBaseRate() const { return baseRate.load(); }

protected:
    virtual void prepareDsp (double oversampledRate) = 0;
    virtual void updateDsp() = 0;
    virtual double processSample (int channel, double x) = 0;
    virtual void analyseInput (const juce::AudioBuffer<float>&) {}

    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    UiSpec uiSpec;

private:
    juce::String pluginName, subtitle;
    std::vector<Preset> presetBank;
    int currentProgram = 0;
    std::atomic<double> baseRate { 44100.0 };
    juce::dsp::Oversampling<float> os { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EffectProcessor)
};
