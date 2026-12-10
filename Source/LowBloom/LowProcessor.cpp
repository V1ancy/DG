#include "../Common/DgView.h"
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
        u.knobsTitle = T ("RÉGLAGES");
        u.displayTitle = "ANALYSE DES GRAVES";
        u.bottomTitle = "HARMONIQUES";
        u.knobs = { { "tune", "TUNE" }, { "hardness", T ("DURETÉ") }, { "mix", "MIX" }, { "sub", "SUB" } };
        u.choiceId = "mode";
        u.choiceTitle = T ("CARACTÈRE");
        u.choiceText = {
            T ("Serré : harmoniques impaires (x3, x5). Graves plus denses et plus mordants, sans toucher à la note."),
            T ("Mixte : harmoniques paires et impaires (x2 à x5). Le réglage polyvalent."),
            T ("Octave : harmoniques paires (x2, x4, x6), dont l'octave au-dessus. Du poids sur petites enceintes sans charger le sub.") };
        u.listenText = T ("Écoute (seulement ce qui est ajouté)");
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
// Afficheur : spectre des graves, note dominante, part de sub, Tune conseillé
namespace
{
    class LowAnalyzerDisplay : public Component, private Timer
    {
    public:
        explicit LowAnalyzerDisplay (LowProcessor& p) : proc (p)
        {
            analyseButton.setClickingTogglesState (true);
            analyseButton.setColour (TextButton::buttonOnColourId, ui::soloOn);
            analyseButton.setColour (TextButton::textColourOnId, ui::ink);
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
            startTimerHz (15);
        }

        ~LowAnalyzerDisplay() override { stopTimer(); }

        void resized() override
        {
            int x = getWidth();
            auto place = [&] (Button& b, int w) { x -= w; b.setBounds (x, 0, w, 22); x -= 6; };
            place (applyButton, 126);
            place (resetButton, 72);
            place (analyseButton, 86);
        }

        void paint (Graphics& g) override
        {
            const auto d = Rectangle<float> (0, 24, (float) getWidth(), (float) getHeight() - 24);
            ui::drawDisplay (g, d, 4.0f);

            const auto res = proc.analyzer.result();
            const float tune = proc.param ("tune");
            const bool has = proc.analyzer.numFrames() > 0;

            // --- spectre 20-250 Hz (échelle log)
            const auto pa = Rectangle<float> (d.getX() + 22, d.getY() + 30, 440, d.getHeight() - 62);
            const double fLo = 20.0, fHi = 250.0;
            auto xOf = [&] (double hz) { return pa.getX() + (float) (std::log (hz / fLo) / std::log (fHi / fLo)) * pa.getWidth(); };

            g.setColour (ui::dispSub);
            g.setFont (ui::font (9.0f, 3, 0.12f));
            g.drawText ("SPECTRE", pa.getX(), d.getY() + 12, 200, 12, Justification::centredLeft);
            for (double hz : { 30.0, 50.0, 100.0, 200.0 })
            {
                const float x = xOf (hz);
                g.setColour (ui::dispLine);
                g.drawVerticalLine ((int) x, pa.getY(), pa.getBottom());
                g.setColour (ui::dispSub);
                g.setFont (ui::font (9.0f, 2));
                g.drawText (String ((int) hz), (int) x - 20, (int) pa.getBottom() + 4, 40, 12, Justification::centred);
            }
            g.setColour (ui::dispLine);
            g.drawHorizontalLine ((int) pa.getBottom(), pa.getX(), pa.getRight());

            // zone source (sous Tune) et zone des harmoniques (Tune à 5 x Tune)
            const float xt = xOf (jlimit (fLo, fHi, (double) tune));
            g.setColour (ui::amber.withAlpha (0.07f));
            g.fillRect (Rectangle<float> (xt, pa.getY(), pa.getRight() - xt, pa.getHeight()));

            if (has)
            {
                const int pts = 180;
                std::vector<double> db ((size_t) pts);
                double maxDb = -200.0;
                for (int i = 0; i < pts; ++i)
                {
                    const double hz = fLo * std::pow (fHi / fLo, (double) i / (pts - 1));
                    db[(size_t) i] = 10.0 * std::log10 (proc.analyzer.powerAt (hz) + 1e-30);
                    maxDb = std::max (maxDb, db[(size_t) i]);
                }
                Path curve, area;
                for (int i = 0; i < pts; ++i)
                {
                    const double hz = fLo * std::pow (fHi / fLo, (double) i / (pts - 1));
                    const float norm = (float) jlimit (0.0, 1.0, (db[(size_t) i] - (maxDb - 48.0)) / 48.0);
                    const float x = xOf (hz), y = pa.getBottom() - norm * (pa.getHeight() - 6.0f);
                    if (i == 0) { curve.startNewSubPath (x, y); area.startNewSubPath (x, pa.getBottom()); }
                    else curve.lineTo (x, y);
                    area.lineTo (x, y);
                }
                area.lineTo (pa.getRight(), pa.getBottom());
                area.closeSubPath();
                g.setGradientFill (ColourGradient (ui::amber.withAlpha (0.28f), 0, pa.getY(), ui::amber.withAlpha (0.02f), 0, pa.getBottom(), false));
                g.fillPath (area);
                g.setColour (ui::dispInk);
                g.strokePath (curve, PathStrokeType (1.5f));
            }
            else
            {
                g.setColour (ui::dispSub);
                g.setFont (ui::font (12.0f, 2));
                g.drawText (T ("Clique sur Analyser et lance la lecture"), pa, Justification::centred);
            }

            // Tune et note détectée
            g.setColour (ui::amber);
            g.fillRect (xt - 0.75f, pa.getY(), 1.5f, pa.getHeight());
            g.setFont (ui::font (9.0f, 3, 0.1f));
            g.drawText ("TUNE", (int) xt + 4, (int) pa.getY() + 2, 40, 12, Justification::left);
            if (res.valid)
            {
                const float xn = xOf (jlimit (fLo, fHi, res.freq));
                g.setColour (ui::cool);
                g.fillRect (xn - 0.75f, pa.getY() + 16, 1.5f, pa.getHeight() - 16);
            }

            // --- lectures (comme sur Smooth)
            const float cx = d.getX() + 500, cw = 200;
            float y = d.getY() + 12;
            const bool on = proc.analysing.load();
            String status = on ? T ("ÉCOUTE EN COURS") : (has ? T ("ANALYSE EN PAUSE") : T ("EN ATTENTE"));
            if (on && has && ! res.valid && res.levelDb < -75.0) status = T ("PAS ASSEZ DE GRAVES");
            g.setColour (on ? ui::amber : ui::dispSub);
            g.setFont (ui::font (9.0f, 3, 0.12f));
            g.drawText (status, (int) cx, (int) y, (int) cw, 12, Justification::centredLeft);
            y += 24;

            auto readout = [&] (const String& label, const String& value, Colour c, float size)
            {
                g.setColour (ui::dispSub);
                g.setFont (ui::font (9.0f, 3, 0.12f));
                g.drawText (label, (int) cx, (int) y, (int) cw, 12, Justification::centredLeft);
                g.setColour (c);
                g.setFont (ui::font (size, 2));
                g.drawText (value, (int) cx, (int) y + 13, (int) cw, (int) size + 6, Justification::centredLeft);
                y += size + 32;
            };
            const String dash = T ("\xe2\x80\x94");
            readout ("NOTE DOMINANTE", res.valid ? String (BassAnalyzer::noteName (res.freq)) + "  " + ui::num ((float) res.freq, 1) + " Hz" : dash, ui::dispInk, 18.0f);
            readout (T ("TUNE CONSEILLÉ"), res.valid ? ui::num ((float) BassAnalyzer::suggestedTune (res.freq), 0) + " Hz" : dash, ui::amber, 16.0f);
            readout ("PART DE SUB (< 60 Hz)", res.valid ? ui::num ((float) (100.0 * res.subShare), 0) + " %" : dash, ui::dispInk, 16.0f);
            readout (T ("DURÉE ANALYSÉE"), has ? ui::num ((float) ((double) res.frames / (4.0 * proc.analyzer.binHz())), 1) + " s" : dash, ui::dispInk, 14.0f);

            ui::meterBar (g, { d.getRight() - 44, d.getY() + 28, 30, d.getHeight() - 60 }, proc.meterAddDb.load(), "AJOUT");
            applyButton.setEnabled (res.valid);
        }

    private:
        void timerCallback() override
        {
            if (proc.analysing.load()) proc.pumpAnalyzer();
            repaint();
        }

        LowProcessor& proc;
        TextButton analyseButton { "Analyser" }, resetButton { "Effacer" }, applyButton { T ("Appliquer à Tune") };
    };

    std::unique_ptr<Component> makeAnalyzer (EffectProcessor& p)
    {
        return std::make_unique<LowAnalyzerDisplay> (static_cast<LowProcessor&> (p));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LowProcessor(); }
