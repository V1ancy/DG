#define WASH_THEME juce::Colour (0xffaab8f7), juce::Colour (0xff543ad6).withAlpha (0.42f), juce::Colour (0xff1c1c4d), juce::Colour (0xff2b2791)
#include "../Common/WashView.h"
#include "../Dsp/LowDsp.h"
#include "../Dsp/BassAnalyzer.h"

namespace
{
    using namespace juce;
    using ui::T;

    EffectProcessor::APVTS::ParameterLayout layout()
    {
        EffectProcessor::APVTS::ParameterLayout l;
        NormalisableRange<float> tune (30.f, 200.f, 0.1f);
        tune.setSkewForCentre (80.f);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "tune", 1 }, "Tune", tune, 80.f,
                                                      AudioParameterFloatAttributes().withLabel ("Hz")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "hardness", 1 }, T ("Dureté"),
               NormalisableRange<float> (0.f, 100.f, 0.01f), 40.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 2 }, T ("Caractère"),
               StringArray { T ("Serré"), "Mixte", "Octave" }, 1));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 30.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "sub", 1 }, "Sub",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 0.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "listen", 1 }, T ("Écoute"), false));
        return l;
    }

    std::vector<EffectProcessor::Preset> presets()
    {
        // tune Hz, dureté %, caractère (0 serré, 1 mixte, 2 octave), mix %, sub %
        auto P = [] (const char* n, float tune, float hard, int mode, float mix, float sub) {
            return EffectProcessor::Preset { T (n), { { "tune", tune }, { "hardness", hard },
                                                      { "mode", (float) mode }, { "mix", mix }, { "sub", sub }, { "listen", 0.f } } };
        };
        return {
            P ("Neutre",                 80.f, 40.f, 1,  0.f,  0.f),
            P ("Kick",                   70.f, 45.f, 2, 30.f,  0.f),
            P ("Basse électrique",      100.f, 35.f, 1, 25.f,  0.f),
            P ("808 / sub",              60.f, 30.f, 2, 35.f,  0.f),
            P ("Synthé basse",           90.f, 40.f, 1, 30.f,  0.f),
            P ("Petites enceintes",      80.f, 60.f, 2, 45.f,  0.f),
            P ("Densité (serré)",       100.f, 60.f, 0, 30.f,  0.f),
            P ("Sub discret",           110.f, 40.f, 1, 15.f, 25.f),
            P ("Basse + fond de sub",   110.f, 35.f, 1, 25.f, 40.f)
        };
    }

    std::unique_ptr<Component> makeAnalyzer (EffectProcessor&);

    UiSpec makeUi (EffectProcessor& proc)
    {
        UiSpec u;
        u.knobs = { { "tune", "tune" }, { "hardness", T ("dureté") }, { "mix", "mix" }, { "sub", "sub" } };
        u.choices = { { "mode", T ("caractère"), {
            T ("Serré : harmoniques impaires (x3, x5). Graves plus denses et plus mordants, sans toucher à la note."),
            T ("Mixte : harmoniques paires et impaires (x2 à x5). Le réglage polyvalent."),
            T ("Octave : harmoniques paires (x2, x4, x6), dont l'octave au-dessus. Du poids sur petites enceintes sans charger le sub.") } } };
        u.toggleTitle = T ("écoute");
        u.toggleText = T ("seulement l'ajout");
        u.tips = {
            { "tune", T ("Tune : les graves sous cette fréquence servent de source aux harmoniques (30 à 200 Hz). "
                         "Les harmoniques sont ajoutées au-dessus de Tune, la note elle-même n'est jamais modifiée. "
                         "L'analyseur propose une valeur (1,5 x la note dominante).") },
            { "hardness", T ("Dureté : part des harmoniques de rang élevé. Bas = rond et discret, haut = plus de mordant et plus audible sur petits haut-parleurs. "
                             "La quantité suit le volume de la basse, comme dans l'Aura Exciter.") },
            { "mix", T ("Mix : niveau des harmoniques ajoutées. À 100 %, elles sortent à peu près au niveau de la note. À 0 %, rien n'est ajouté.") },
            { "sub", T ("Sub : sous-octave tirée de la basse elle-même (principe de BassKit d'Airwindows), sans oscillateur. "
                        "Elle suit la forme et le volume de la basse et s'arrête avec elle. Mono, indépendant de Mix ; "
                        "à 100 %, environ 7 dB sous la note. Règle Tune au-dessus de la note grave.") },
            { "listen", T ("Écoute : n'entend que ce que le plugin ajoute (harmoniques et sub). À désactiver ensuite, sinon le signal d'origine est coupé.") } };
        u.display = [&proc] { return makeAnalyzer (proc); };
        return u;
    }
}

class LowProcessor : public EffectProcessor
{
public:
    LowProcessor() : EffectProcessor ("Low Bloom", T ("Renfort de graves par harmoniques"), layout(), presets())
    {
        uiSpec = makeUi (*this);
        fifoData.resize ((size_t) fifo.getTotalSize());
    }

    AudioProcessorEditor* createEditor() override
    {
        return new WashEditor (*this, { 800, 470, "low bloom", { { 140, 262, 60 }, { 292, 174, 26 }, { 345, 318, 34 }, { 398, 174, 26 } },
                                        { 470, 62, 306, 314 } });
    }

    // --- Analyseur (thread de l'interface uniquement, sauf le drapeau et la FIFO) ---
    std::atomic<bool> analysing { false };
    BassAnalyzer analyzer;
    double analyzerRate = 0.0;

    void pumpAnalyzer()
    {
        const double sr = getBaseRate();
        if (! approximatelyEqual (sr, analyzerRate)) { analyzer.prepare (sr); analyzerRate = sr; }

        int start1, size1, start2, size2;
        fifo.prepareToRead (fifo.getNumReady(), start1, size1, start2, size2);
        if (size1 > 0) analyzer.addSamples (fifoData.data() + start1, size1);
        if (size2 > 0) analyzer.addSamples (fifoData.data() + start2, size2);
        fifo.finishedRead (size1 + size2);
    }

    void drainFifo()
    {
        int start1, size1, start2, size2;
        fifo.prepareToRead (fifo.getNumReady(), start1, size1, start2, size2);
        fifo.finishedRead (size1 + size2);
    }

private:
    void analyseInput (const AudioBuffer<float>& buf) override
    {
        if (! analysing.load()) return;
        const int n = buf.getNumSamples(), nc = std::min (buf.getNumChannels(), 2);
        if (nc == 0) return;

        int start1, size1, start2, size2;
        fifo.prepareToWrite (n, start1, size1, start2, size2);
        auto copy = [&] (int dest, int count, int offset)
        {
            for (int i = 0; i < count; ++i)
            {
                float s = 0.f;
                for (int c = 0; c < nc; ++c) s += buf.getSample (c, offset + i);
                fifoData[(size_t) (dest + i)] = s / (float) nc;
            }
        };
        copy (start1, size1, 0);
        copy (start2, size2, size1);
        fifo.finishedWrite (size1 + size2);
    }

    void prepareDsp (double rate) override { dsp.prepare (rate); }
    void updateDsp() override
    {
        LowDsp::Params p;
        p.tune     = param ("tune");
        p.hardness = param ("hardness") / 100.0;
        p.mode     = jlimit (0, 2, roundToInt (param ("mode")));
        p.mix      = param ("mix") / 100.0;
        p.sub      = param ("sub") / 100.0;
        dsp.update (p);
    }
    void addedStereo (double l, double r, double& al, double& ar) override { al = ar = dsp.added (l, r); }

    LowDsp dsp;
    AbstractFifo fifo { 1 << 17 };
    std::vector<float> fifoData;
};

// ============================================================================
// Encart de droite : niveaux et analyse des graves : note dominante, part de sub, Tune conseillé
namespace
{
    class LowAnalyzerDisplay : public Component, private Timer
    {
    public:
        explicit LowAnalyzerDisplay (LowProcessor& p) : proc (p)
        {
            analyseButton.setClickingTogglesState (true);
            analyseButton.setColour (TextButton::buttonOnColourId, ui::deep);
            analyseButton.setToggleState (proc.analysing.load(), dontSendNotification);
            analyseButton.setTooltip (T ("Démarre ou arrête l'écoute du signal entrant. Lance la lecture du morceau pendant l'analyse."));
            analyseButton.onClick = [this]
            {
                if (analyseButton.getToggleState()) proc.drainFifo();
                proc.analysing.store (analyseButton.getToggleState());
            };
            resetButton.setTooltip (T ("Efface l'analyse pour recommencer (autre passage, autre morceau)."));
            resetButton.onClick = [this] { proc.drainFifo(); proc.analyzer.reset(); repaint(); };
            applyButton.setTooltip (T ("Règle Tune sur la valeur conseillée."));
            applyButton.onClick = [this]
            {
                const auto r = proc.analyzer.result();
                if (r.valid) proc.setParam ("tune", (float) BassAnalyzer::suggestedTune (r.freq));
            };
            for (auto* b : { &analyseButton, &resetButton, &applyButton }) addAndMakeVisible (b);
            startTimerHz (30);
        }

        ~LowAnalyzerDisplay() override { stopTimer(); }

        void resized() override
        {
            ui::placeSegment ({ &analyseButton }, 16, 206);
            ui::placeSegment ({ &resetButton }, analyseButton.getRight() + 6, 206);
            ui::placeSegment ({ &applyButton }, resetButton.getRight() + 6, 206);
        }

        // Disque : le cœur bat avec les graves, les halos grandissent avec ce que le plugin ajoute. À droite, l'analyse.
        void paint (Graphics& g) override
        {
            ui::drawPanel (g, getLocalBounds());
            const Point<float> c (91, 97);
            const float in = jlimit (0.0f, 1.0f, (levelIn + 48.0f) / 48.0f), add = jlimit (0.0f, 1.0f, (levelAdd + 48.0f) / 48.0f);
            auto disc = [&] (float d, float alpha)
            {
                g.setColour (ui::deep.withAlpha (alpha));
                g.fillEllipse (Rectangle<float> (d, d).withCentre (c));
            };
            const float core = 24.0f + 34.0f * in;
            if (add > 0.01f) { disc (core + 94.0f * add, 0.14f); disc (core + 48.0f * add, 0.30f); }
            disc (core, 1.0f);

            const auto res = proc.analyzer.result();
            const bool has = proc.analyzer.numFrames() > 0, on = proc.analysing.load();
            const String dash = T ("–");
            auto entry = [&] (const String& label, const String& value, float y, Colour col)
            {
                ui::text (g, label, { 178, y, 122, 17 }, 13.0f);
                ui::text (g, value, { 178, y + 17, 122, 27 }, 21.0f, 2, Justification::centredLeft, col);
            };
            entry (res.valid ? "note, " + ui::num ((float) res.freq, 1) + " Hz" : String ("note"), res.valid ? String (BassAnalyzer::noteName (res.freq)) : dash, 14, ui::ink);
            entry (T ("tune conseillé"), res.valid ? ui::num ((float) BassAnalyzer::suggestedTune (res.freq), 0) + " Hz" : dash, 68, ui::deep);
            entry ("sub < 60 Hz", res.valid ? ui::num ((float) (100.0 * res.subShare), 0) + " %" : dash, 122, ui::ink);

            const String status = on ? (has && ! res.valid && res.levelDb < -75.0 ? T ("pas assez de graves") : T ("analyse en cours"))
                                     : (has ? T ("analyse en pause") : T ("clique sur analyser et lance la lecture"));
            ui::text (g, status, { 20, 181, 280, 18 }, 13.0f);

            ui::levelBar (g, { 18, 246, 270, 20 }, "in", levelIn);
            ui::levelBar (g, { 18, 272, 270, 20 }, "ajout", levelAdd);
        }

    private:
        void timerCallback() override
        {
            if (proc.analysing.load()) proc.pumpAnalyzer();
            applyButton.setEnabled (proc.analyzer.result().valid);
            auto follow = [] (float& v, float target) { v = target > v ? target : v + 0.35f * (target - v); };
            follow (levelIn, proc.meterInDb.load());
            follow (levelAdd, proc.meterAddDb.load());
            repaint();
        }

        LowProcessor& proc;
        TextButton analyseButton { "analyser" }, resetButton { "effacer" }, applyButton { "appliquer" };
        float levelIn = -100.0f, levelAdd = -100.0f;
    };

    std::unique_ptr<Component> makeAnalyzer (EffectProcessor& p)
    {
        return std::make_unique<LowAnalyzerDisplay> (static_cast<LowProcessor&> (p));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LowProcessor(); }
