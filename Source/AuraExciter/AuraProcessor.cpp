#define WASH_THEME juce::Colour (0xffffe07a), juce::Colour (0xffff961e).withAlpha (0.46f), juce::Colour (0xff402c00), juce::Colour (0xff9a4a00)
#include "../Common/WashView.h"
#include "../Dsp/AuraDsp.h"

namespace
{
    using namespace juce;
    using ui::T;

    EffectProcessor::APVTS::ParameterLayout layout()
    {
        EffectProcessor::APVTS::ParameterLayout l;
        NormalisableRange<float> tune (1000.f, 9000.f, 1.f);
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
            P ("Overheads / cymbales",   6500.f, 0, 11.f),
            P ("Mix terne",              4500.f, 1, 12.f),
            P ("Master - air léger",     6000.f, 0,  7.f),
            P ("Synthés - mordant",      3500.f, 1, 18.f)
        };
    }


    // Encart de droite : un soleil dont les rayons s'allongent avec ce qui est ajouté, et les niveaux
    class AuraDisplay : public Component, private Timer
    {
    public:
        explicit AuraDisplay (EffectProcessor& p) : proc (p) { startTimerHz (30); }
        ~AuraDisplay() override { stopTimer(); }

        void paint (Graphics& g) override
        {
            ui::drawPanel (g, getLocalBounds());
            const Point<float> c ((float) getWidth() * 0.5f, 96);
            const float add = jlimit (0.0f, 1.0f, (levelAdd + 60.0f) / 48.0f), in = jlimit (0.0f, 1.0f, (levelIn + 48.0f) / 48.0f);
            const float core = 13.0f + 8.0f * in;
            g.setColour (ui::deep);
            g.fillEllipse (Rectangle<float> (core * 2, core * 2).withCentre (c));
            Path rays;
            for (int i = 0; i < 24; ++i)
            {
                const float a = (float) i * MathConstants<float>::pi / 12.0f, l = 2.0f + 46.0f * add * (0.62f + 0.38f * std::sin ((float) i * 2.4f + phase));
                rays.startNewSubPath (ui::polar (c, 30.0f, a));
                rays.lineTo (ui::polar (c, 30.0f + l, a));
            }
            g.strokePath (rays, PathStrokeType (5.0f, PathStrokeType::curved, PathStrokeType::rounded));
            ui::levelBar (g, { 16, 192, 198, 20 }, "in", levelIn);
            ui::levelBar (g, { 16, 220, 198, 20 }, "ajout", levelAdd);
        }

    private:
        void timerCallback() override
        {
            auto follow = [] (float& v, float target) { v = target > v ? target : v + 0.35f * (target - v); };
            follow (levelIn, proc.meterInDb.load());
            follow (levelAdd, proc.meterAddDb.load());
            if (levelAdd > -60.0f) phase = std::fmod (phase + 0.12f, MathConstants<float>::twoPi);   // immobile quand rien n'est ajouté
            repaint();
        }

        EffectProcessor& proc;
        float levelIn = -100.0f, levelAdd = -100.0f, phase = 0.0f;
    };

    UiSpec makeUi (EffectProcessor& proc)
    {
        UiSpec u;
        u.knobs = { { "tune", "tune" }, { "mix", "mix" } };
        u.choices = { { "character", T ("caractère"), {
            T ("Doux : harmonique 2 seule. Le plus naturel : chaque aigu gagne son octave, sans se mélanger aux autres."),
            T ("Présence : harmonique 2 et une touche d'harmonique 3. Plus de mordant pour une voix en retrait ou un mix terne."),
            T ("Classique : l'ancien traitement, conservé pour comparer. Plus métallique, remonte aussi un peu la bande d'origine.") } } };
        u.toggleTitle = T ("écoute");
        u.toggleText = T ("seulement l'ajout");
        u.tips = {
            { "tune", T ("Tune : fréquence à partir de laquelle les aigus sont isolés puis excités (1 à 9 kHz). Ce qui est ajouté commence une octave plus haut. "
                         "Plus bas = plus de haut-médium enrichi, plus haut = seulement l'air et la brillance.") },
            { "mix", T ("Mix : seul dosage de l'effet. La quantité d'harmoniques suit le niveau de la bande aiguë, sans écraser la dynamique. "
                        "Peu suffit : compare souvent avec Mix à 0 %.") },
            { "listen", T ("Écoute : n'entend que ce que le plugin ajoute, pour régler Tune. "
                           "À désactiver ensuite, sinon le signal d'origine est coupé.") } };
        u.display = [&proc] { return std::make_unique<AuraDisplay> (proc); };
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

    AudioProcessorEditor* createEditor() override
    {
        return new WashEditor (*this, { 660, 470, "aura exciter", { { 140, 270, 60 }, { 312, 262, 36 } }, { 406, 118, 230, 258 } });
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

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AuraProcessor(); }
