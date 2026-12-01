#include "../Common/EffectProcessor.h"
#include "../Dsp/LowDsp.h"
#include "../Dsp/BassAnalyzer.h"

namespace
{
    using namespace juce;
    using ui::T;

    // Harmoniques : valeur interne de « octave » (part d'harmoniques paires)
    constexpr double kModeOctave[3] = { 0.0, 0.5, 1.0 };

    const std::vector<Colour> kModeColours {
        Colour (0xff7f9fe0),    // Serré  : bleu
        Colour (0xff8fc28a),    // Mixte  : vert
        Colour (0xffd97a3a) };  // Octave : orange

    const Colour kListenColour  (0xffd8ad3c);
    const Colour kAnalyseColour (0xffe0607a);
    const Colour kSubColour     (0xff5a6fb8);

    EffectProcessor::APVTS::ParameterLayout layout()
    {
        EffectProcessor::APVTS::ParameterLayout l;
        NormalisableRange<float> tune (30.f, 200.f, 0.1f);
        tune.setSkewForCentre (80.f);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "tune", 1 }, "Tune", tune, 80.f,
                                                      AudioParameterFloatAttributes().withLabel ("Hz")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "drive", 1 }, "Drive",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 40.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 2 }, "Harmoniques",
               StringArray { T ("Serré"), "Mixte", "Octave" }, 1));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 30.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "sub", 1 }, "Sub",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 0.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "listen", 1 }, T ("Écoute harmoniques"), false));
        return l;
    }

    std::vector<EffectProcessor::Preset> presets()
    {
        // tune Hz, drive %, harmoniques (0 serré, 1 mixte, 2 octave), mix %, sub %
        auto P = [] (const char* n, float tune, float drive, int mode, float mix, float sub) {
            return EffectProcessor::Preset { T (n), { { "tune", tune }, { "drive", drive },
                                                      { "mode", (float) mode }, { "mix", mix }, { "sub", sub }, { "listen", 0.f } } };
        };
        return {
            P ("Neutre",                 80.f, 40.f, 1,  0.f,  0.f),
            P ("Kick",                   70.f, 45.f, 2, 30.f,  0.f),
            P ("Basse électrique",      100.f, 35.f, 1, 25.f,  0.f),
            P ("808 / sub",              60.f, 50.f, 2, 35.f,  0.f),
            P ("Synthé basse",           90.f, 40.f, 1, 30.f,  0.f),
            P ("Petites enceintes",      80.f, 55.f, 2, 40.f,  0.f),
            P ("Densité (serré)",       100.f, 60.f, 0, 30.f,  0.f),
            P ("Sub discret",           110.f, 40.f, 1, 15.f, 25.f),
            P ("Basse + fond de sub",   110.f, 35.f, 1, 25.f, 40.f)
        };
    }

    std::unique_ptr<Component> makeAnalyzer (EffectProcessor&);

    UiSpec makeUi (EffectProcessor& proc)
    {
        UiSpec u;
        u.tips = {
            { "tune", T ("Tune : fréquence en dessous de laquelle les graves sont isolés pour être renforcés (30 à 200 Hz). "
                         "L'analyseur peut te proposer une valeur à partir du morceau.") },
            { "drive", T ("Drive : intensité de la saturation appliquée aux graves isolés. "
                          "Plus haut = harmoniques plus nombreuses, son plus dense et plus audible sur petits haut-parleurs.") },
            { "mode", T ("Harmoniques : type d'harmoniques générées. Ouvre le Guide pour le détail.") },
            { "mix", T ("Mix : niveau de ce qui est ajouté au signal d'origine. À 0 % le signal passe sans changement.") },
            { "sub", T ("Sub : sous-octave tirée de la basse elle-même (principe de BassKit d'Airwindows), sans oscillateur. "
                        "Elle suit la forme et le volume de la basse et s'arrête avec elle. Indépendant de Mix. "
                        "Règle Tune au-dessus de la note grave (l'analyseur aide) ; à 100 %, le sub reste ~8 dB sous la note.") },
            { "listen", T ("Écoute harmoniques : n'entend que ce que le plugin ajoute. "
                           "À désactiver ensuite, sinon le signal d'origine est coupé.") } };

        u.colours    = { { "mode", kModeColours } };
        u.optionTips = { { "mode", {
            T ("Serré : harmoniques impaires (saturation). Graves plus denses et agressifs."),
            T ("Mixte : mélange des deux. Le réglage polyvalent."),
            T ("Octave : harmoniques paires, dont l'octave au-dessus. Du poids sans charger le sub.") } } };

        u.guide.title = T ("Guide - Low Bloom");
        u.guide.sections = {
            { "HARMONIQUES", T ("CE QUI EST AJOUTÉ (mesuré)"), T ("POUR QUOI (suggestion)"), {
                { T ("Serré"),  kModeColours[0], T ("Impaires (x3, x5) : dense, plus agressif"),       T ("Basse rock, densité") },
                { "Mixte",      kModeColours[1], T ("Paires + impaires : polyvalent"),                 T ("Basse, synthé basse") },
                { "Octave",     kModeColours[2], T ("Paires (x2, x4) : l'octave au-dessus"),           T ("Kick, 808, petites enceintes") } } },
            { "SUB", T ("CE QUI EST AJOUTÉ (mesuré)"), T ("POUR QUOI (suggestion)"), {
                { "Sub",        kSubColour,      T ("Octave en dessous, tirée de la basse : suit son volume, s'arrête en < 100 ms"), T ("Fond de sub discret, basse ou kick sans assise") } } },
            { "ANALYSEUR", "USAGE", "", {
                { "Analyser",   kAnalyseColour,  T ("Lance la lecture du morceau (ou d'un passage typique), "
                                                    "attends quelques secondes, puis applique le Tune conseillé."), "" },
                { T ("Écoute"), kListenColour,   T ("Vérifie ce qui est ajouté, puis coupe-la et dose avec Mix."), "" } } } };
        u.guide.footer = T ("La note dominante est la plus présente dans les graves sur la durée analysée. "
                            "Tune conseillé = 1,5 x cette note, pour l'inclure entièrement. Notes en notation anglo-saxonne (A1 = 55 Hz).");

        u.extra = [&proc] { return makeAnalyzer (proc); };
        u.extraHeight = 170;
        return u;
    }
}

class LowProcessor : public EffectProcessor
{
public:
    LowProcessor() : EffectProcessor ("Low Bloom", T ("Renfort de graves par harmoniques (inspiré du big bottom)"),
                                      layout(), presets())
    {
        uiSpec = makeUi (*this);
        fifoData.resize ((size_t) fifo.getTotalSize());
    }

    // --- Analyseur (thread de l'interface uniquement, sauf le drapeau et la FIFO) ---
    std::atomic<bool> analysing { false };
    BassAnalyzer analyzer;
    double analyzerRate = 0.0;

    // Récupère les échantillons accumulés par le thread audio et les analyse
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

    // Jette les échantillons en attente (côté lecture uniquement : sans risque pour le thread audio)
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
        p.tune   = param ("tune");
        p.drive  = param ("drive") / 100.0;
        p.octave = kModeOctave[jlimit (0, 2, roundToInt (param ("mode")))];
        p.mix    = param ("mix") / 100.0;
        p.sub    = param ("sub") / 100.0;
        p.listen = param ("listen") > 0.5f;
        dsp.update (p);
    }
    double processSample (int c, double x) override { return dsp.process (c, x); }
    void processStereo (double& l, double& r) override { dsp.processStereo (l, r); }

    LowDsp dsp;
    AbstractFifo fifo { 1 << 17 };
    std::vector<float> fifoData;
};

// ============================================================================
// Panneau d'analyse : spectre des graves, note dominante, part de sub, Tune conseillé
namespace
{
    class LowAnalyzerPanel : public Component, private Timer
    {
    public:
        explicit LowAnalyzerPanel (LowProcessor& p) : proc (p)
        {
            analyseButton.setClickingTogglesState (true);
            analyseButton.setColour (TextButton::buttonOnColourId, kAnalyseColour);
            analyseButton.setColour (TextButton::textColourOnId, Colours::white);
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
            startTimerHz (12);
        }

        ~LowAnalyzerPanel() override { stopTimer(); }

        void resized() override
        {
            auto r = getLocalBounds();
            auto buttons = r.removeFromTop (28);
            analyseButton.setBounds (buttons.removeFromLeft (110));
            buttons.removeFromLeft (8);
            resetButton.setBounds (buttons.removeFromLeft (120));
            buttons.removeFromLeft (8);
            applyButton.setBounds (buttons.removeFromLeft (140));
            r.removeFromTop (8);
            textArea = r.removeFromRight (230);
            r.removeFromRight (10);
            plotArea = r;
        }

        void paint (Graphics& g) override
        {
            const auto res = proc.analyzer.result();
            const float tune = proc.apvts.getRawParameterValue ("tune")->load();

            // --- Spectre 20-250 Hz (échelle log) ---
            auto pa = plotArea.toFloat();
            g.setColour (Colour (0xff1e2226));
            g.fillRoundedRectangle (pa, 4.0f);

            const double fLo = 20.0, fHi = 250.0;
            auto xOf = [&] (double hz) { return pa.getX() + (float) (std::log (hz / fLo) / std::log (fHi / fLo)) * pa.getWidth(); };

            g.setFont (FontOptions (10.0f));
            for (double hz : { 30.0, 50.0, 100.0, 200.0 })
            {
                const float x = xOf (hz);
                g.setColour (Colours::white.withAlpha (0.08f));
                g.drawVerticalLine ((int) x, pa.getY(), pa.getBottom());
                g.setColour (Colours::grey);
                g.drawText (String ((int) hz), (int) x + 2, (int) pa.getBottom() - 13, 30, 12, Justification::left);
            }

            if (proc.analyzer.numFrames() > 0)
            {
                const int pts = 160;
                std::vector<double> db ((size_t) pts);
                double maxDb = -200.0;
                for (int i = 0; i < pts; ++i)
                {
                    const double hz = fLo * std::pow (fHi / fLo, (double) i / (pts - 1));
                    db[(size_t) i] = 10.0 * std::log10 (proc.analyzer.powerAt (hz) + 1e-30);
                    maxDb = std::max (maxDb, db[(size_t) i]);
                }
                Path curve;
                for (int i = 0; i < pts; ++i)
                {
                    const double hz = fLo * std::pow (fHi / fLo, (double) i / (pts - 1));
                    const float norm = (float) jlimit (0.0, 1.0, (db[(size_t) i] - (maxDb - 48.0)) / 48.0);
                    const float x = xOf (hz), y = pa.getBottom() - 14.0f - norm * (pa.getHeight() - 22.0f);
                    if (i == 0) curve.startNewSubPath (x, y); else curve.lineTo (x, y);
                }
                g.setColour (Colour (0xff8fc28a));
                g.strokePath (curve, PathStrokeType (1.6f));
            }
            else
            {
                g.setColour (Colours::grey);
                g.setFont (FontOptions (12.0f));
                g.drawText (T ("Clique sur Analyser et lance la lecture"), plotArea, Justification::centred);
            }

            // Tune actuel (blanc) et note dominante (rose)
            g.setColour (Colours::white.withAlpha (0.8f));
            g.drawVerticalLine ((int) xOf (tune), pa.getY() + 2, pa.getBottom() - 14);
            g.setFont (FontOptions (10.0f));
            g.drawText ("Tune", (int) xOf (tune) + 3, (int) pa.getY() + 2, 40, 12, Justification::left);
            if (res.valid)
            {
                g.setColour (kAnalyseColour);
                g.fillRect (xOf (res.freq) - 1.0f, pa.getY() + 2, 2.0f, pa.getHeight() - 16);
            }

            // --- Résultats ---
            auto t = textArea;
            auto line = [&] (const String& label, const String& value, Colour c)
            {
                auto l = t.removeFromTop (22);
                g.setColour (Colours::grey);
                g.setFont (FontOptions (12.0f));
                g.drawText (label, l.removeFromLeft (110), Justification::centredLeft);
                g.setColour (c);
                g.setFont (FontOptions (13.0f, Font::bold));
                g.drawText (value, l, Justification::centredLeft);
            };

            const bool on = proc.analysing.load();
            String status = on ? T ("Écoute en cours...") : (proc.analyzer.numFrames() > 0 ? T ("Analyse en pause") : T ("En attente"));
            if (on && proc.analyzer.numFrames() > 0 && ! res.valid && res.levelDb < -75.0)
                status = T ("Pas assez de graves");
            g.setColour (on ? kAnalyseColour : Colours::grey);
            g.setFont (FontOptions (12.0f, Font::bold));
            g.drawText (status, t.removeFromTop (22), Justification::centredLeft);

            if (res.valid)
            {
                line (T ("Note dominante"), String (BassAnalyzer::noteName (res.freq)) + "  " + String (res.freq, 1) + " Hz", kAnalyseColour);
                line (T ("Tune conseillé"), String (roundToInt (BassAnalyzer::suggestedTune (res.freq))) + " Hz", Colours::white);
                line (T ("Sub (< 60 Hz)"),  String (roundToInt (100.0 * res.subShare)) + T (" % des graves"), Colours::white);
                // une trame tous les n/4 échantillons, soit 1 / (4 x résolution) secondes
                line (T ("Durée analysée"), String ((double) res.frames / (4.0 * proc.analyzer.binHz()), 1) + " s",
                      Colours::lightgrey);
            }
            applyButton.setEnabled (res.valid);
        }

    private:
        void timerCallback() override
        {
            if (proc.analysing.load()) proc.pumpAnalyzer();
            repaint();
        }

        LowProcessor& proc;
        TextButton analyseButton { "Analyser" }, resetButton { T ("Réinitialiser") }, applyButton { T ("Appliquer à Tune") };
        Rectangle<int> plotArea, textArea;
    };

    std::unique_ptr<Component> makeAnalyzer (EffectProcessor& p)
    {
        return std::make_unique<LowAnalyzerPanel> (static_cast<LowProcessor&> (p));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LowProcessor(); }
