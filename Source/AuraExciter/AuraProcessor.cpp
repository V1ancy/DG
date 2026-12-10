#include "../Common/DgView.h"
#include "../Dsp/AuraDsp.h"

namespace
{
    using namespace juce;
    using ui::T;

    EffectProcessor::APVTS::ParameterLayout layout()
    {
        EffectProcessor::APVTS::ParameterLayout l;
        NormalisableRange<float> tune (1000.f, 12000.f, 1.f);
        tune.setSkewForCentre (4000.f);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "tune", 1 }, "Tune", tune, 4500.f,
                                                      AudioParameterFloatAttributes().withLabel ("Hz")));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "character", 3 }, T ("Caractère"),
               StringArray { "Doux", T ("Présence"), "Classique" }, 0));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 2 }, "Mix",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 15.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "listen", 1 }, T ("Écoute"), false));
        return l;
    }

    std::vector<EffectProcessor::Preset> presets()
    {
        // tune Hz, caractère (0 doux, 1 présence, 2 classique), mix %
        auto P = [] (const char* n, float tune, int car, float mix) {
            return EffectProcessor::Preset { T (n), { { "tune", tune }, { "character", (float) car },
                                                      { "mix", mix }, { "listen", 0.f } } };
        };
        return {
            P ("Neutre",                 4500.f, 0,  0.f),
            P ("Voix - air",             6000.f, 0, 16.f),
            P ("Voix - présence",        3000.f, 1, 12.f),
            P ("Guitare acoustique",     5000.f, 0, 16.f),
            P ("Overheads / cymbales",   8000.f, 0, 11.f),
            P ("Mix terne",              4500.f, 1, 12.f),
            P ("Master - air léger",    10000.f, 0,  7.f),
            P ("Synthés - mordant",      3500.f, 1, 18.f)
        };
    }

    std::unique_ptr<Component> makeDisplay (EffectProcessor&);

    UiSpec makeUi (EffectProcessor& proc)
    {
        UiSpec u;
        u.knobsTitle = T ("RÉGLAGES");
        u.displayTitle = "EXCITATION";
        u.bottomTitle = "HARMONIQUES";
        u.knobs = { { "tune", "TUNE" }, { "mix", "MIX" } };
        u.choiceId = "character";
        u.choiceTitle = T ("CARACTÈRE");
        u.choiceText = {
            T ("Doux : harmonique 2 seule, comme Sweeten d'Airwindows. Le plus naturel, sans fréquence parasite sur une note seule."),
            T ("Présence : harmonique 2 et une touche d'harmonique 3. Plus de mordant pour une voix en retrait ou un mix terne."),
            T ("Classique : l'ancien traitement, conservé pour comparer. Plus métallique, remonte aussi un peu la bande d'origine.") };
        u.listenText = T ("Écoute (seulement ce qui est ajouté)");
        u.tips = {
            { "tune", T ("Tune : fréquence à partir de laquelle les aigus sont isolés puis excités (1 à 12 kHz). "
                         "Plus bas = plus de haut-médium enrichi, plus haut = seulement l'air et la brillance.") },
            { "mix", T ("Mix : seul dosage de l'effet. La quantité d'harmoniques suit le niveau de la bande aiguë, sans écraser la dynamique. "
                        "Peu suffit : compare souvent avec Mix à 0 %.") },
            { "listen", T ("Écoute : n'entend que ce que le plugin ajoute, pour régler Tune. "
                           "À désactiver ensuite, sinon le signal d'origine est coupé.") } };
        u.display = [&proc] { return makeDisplay (proc); };
        return u;
    }
}

class AuraProcessor : public EffectProcessor
{
public:
    AuraProcessor() : EffectProcessor ("Aura Exciter", T ("Excitation d'aigus par harmonique 2"), layout(), presets())
    {
        uiSpec = makeUi (*this);
    }

private:
    void prepareDsp (double rate) override { dsp.prepare (rate); }
    void updateDsp() override
    {
        AuraDsp::Params p;
        p.tune  = param ("tune");
        p.mode  = jlimit (0, 2, roundToInt (param ("character")));
        p.color = 0.35;   // Classique : réglage « Équilibré » de l'ancienne version
        p.mix   = param ("mix") / 100.0;
        dsp.update (p);
    }
    void addedStereo (double l, double r, double& al, double& ar) override
    {
        al = dsp.added (0, l);
        ar = dsp.added (1, r);
    }

    AuraDsp dsp;
};

// ============================================================================
// Afficheur : zone traitée, harmoniques ajoutées selon le caractère, niveaux
namespace
{
    class AuraDisplay : public Component, private Timer
    {
    public:
        explicit AuraDisplay (EffectProcessor& p) : proc (p) { startTimerHz (30); }
        ~AuraDisplay() override { stopTimer(); }

        void paint (Graphics& g) override
        {
            const auto d = Rectangle<float> (0, 24, (float) getWidth(), (float) getHeight() - 24);
            ui::drawDisplay (g, d, 4.0f);

            ui::meterBar (g, { d.getX() + 14, d.getY() + 28, 30, d.getHeight() - 60 }, meterIn, "IN");
            ui::meterBar (g, { d.getRight() - 44, d.getY() + 28, 30, d.getHeight() - 60 }, meterAdd, "AJOUT");

            const float tune = proc.param ("tune");
            const int mode = jlimit (0, 2, roundToInt (proc.param ("character")));
            const float mix = proc.param ("mix");

            // axe 500 Hz - 24 kHz (log)
            const auto pa = Rectangle<float> (d.getX() + 80, d.getY() + 34, d.getWidth() - 160, d.getHeight() - 110);
            const double fLo = 500.0, fHi = 24000.0;
            auto xOf = [&] (double hz) { return pa.getX() + (float) (std::log (hz / fLo) / std::log (fHi / fLo)) * pa.getWidth(); };

            g.setColour (ui::dispSub);
            g.setFont (ui::font (9.0f, 3, 0.12f));
            g.drawText (T ("ZONE TRAITÉE ET HARMONIQUES AJOUTÉES"), pa.getX(), d.getY() + 12, 400, 12, Justification::centredLeft);
            for (double hz : { 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 })
            {
                const float x = xOf (hz);
                g.setColour (ui::dispLine);
                g.drawVerticalLine ((int) x, pa.getY(), pa.getBottom());
                g.setColour (ui::dispSub);
                g.setFont (ui::font (9.0f, 2));
                g.drawText (hz >= 1000.0 ? String ((int) (hz / 1000.0)) + "k" : String ((int) hz), (int) x - 20, (int) pa.getBottom() + 4, 40, 12, Justification::centred);
            }
            g.setColour (ui::dispLine);
            g.drawHorizontalLine ((int) pa.getBottom(), pa.getX(), pa.getRight());

            const float xt = xOf (tune);
            g.setColour (ui::amber.withAlpha (0.08f));
            g.fillRect (Rectangle<float> (xt, pa.getY(), pa.getRight() - xt, pa.getHeight()));

            // exemple : une note à 1,25 x Tune et ce qui est ajouté au-dessus
            const double f0 = tune * 1.25;
            auto bar = [&] (double hz, float rel, Colour c, const String& label)
            {
                if (hz > 22000.0) return;
                const float x = xOf (hz), h = rel * (pa.getHeight() - 18.0f);
                g.setColour (c);
                g.fillRoundedRectangle (Rectangle<float> (x - 3.0f, pa.getBottom() - h, 6.0f, h), 2.0f);
                g.setFont (ui::font (9.0f, 3, 0.08f));
                g.drawText (label, (int) x - 20, (int) (pa.getBottom() - h - 14), 40, 12, Justification::centred);
            };
            bar (f0, 0.85f, ui::dispSub, "NOTE");
            const float m = jlimit (0.15f, 1.0f, mix / 40.0f);
            if (mode == 0)      bar (2.0 * f0, 0.55f * m, ui::amber, "x2");
            else if (mode == 1) { bar (2.0 * f0, 0.55f * m, ui::amber, "x2"); bar (3.0 * f0, 0.25f * m, ui::amber.darker (0.2f), "x3"); }
            else                { bar (2.0 * f0, 0.30f * m, ui::cool, "x2"); bar (3.0 * f0, 0.30f * m, ui::cool, "x3"); }

            g.setColour (ui::amber);
            g.fillRect (xt - 0.75f, pa.getY(), 1.5f, pa.getHeight());
            g.setFont (ui::font (9.0f, 3, 0.1f));
            g.drawText ("TUNE", (int) xt + 4, (int) pa.getY() + 2, 40, 12, Justification::left);

            // lectures
            struct R { const char* label; String value; Colour col; };
            const String dash = T ("\xe2\x80\x94");
            const float ratio = meterAdd - meterIn;
            const R rd[3] = { { "TUNE", tune >= 1000.0f ? ui::num (tune / 1000.0f, 2) + " kHz" : ui::num (tune, 0) + " Hz", ui::amber },
                              { "AJOUT / ENTRÉE", meterIn > -80.0f && meterAdd > -90.0f ? ui::num (ratio, 1) + " dB" : dash, ui::dispInk },
                              { "MIX", ui::num (mix, 0) + " %", ui::dispInk } };
            const float gx = pa.getX(), cw = pa.getWidth() / 3.0f, ry = d.getBottom() - 54;
            for (int i = 0; i < 3; ++i)
            {
                g.setColour (ui::dispSub);
                g.setFont (ui::font (9.0f, 3, 0.12f));
                g.drawText (T (rd[i].label), (int) (gx + cw * i), (int) ry, (int) cw, 12, Justification::centredLeft);
                g.setColour (rd[i].col);
                g.setFont (ui::font (16.0f, 2));
                g.drawText (rd[i].value, (int) (gx + cw * i), (int) ry + 13, (int) cw, 22, Justification::centredLeft);
            }
        }

    private:
        void timerCallback() override
        {
            auto follow = [] (float& v, float target) { v = target > v ? target : v + 0.35f * (target - v); };
            follow (meterIn, proc.meterInDb.load());
            follow (meterAdd, proc.meterAddDb.load());
            repaint();
        }

        EffectProcessor& proc;
        float meterIn = -100.0f, meterAdd = -100.0f;
    };

    std::unique_ptr<Component> makeDisplay (EffectProcessor& p) { return std::make_unique<AuraDisplay> (p); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AuraProcessor(); }
