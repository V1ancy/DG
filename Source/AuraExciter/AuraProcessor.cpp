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


    UiSpec makeUi (EffectProcessor&)
    {
        UiSpec u;
        u.knobsTitle = T ("RÉGLAGES");
        u.bottomTitle = "HARMONIQUES";
        u.knobs = { { "tune", "TUNE" }, { "mix", "MIX" } };
        u.choices = { { "character", T ("CARACTÈRE"), {
            T ("Doux : harmonique 2 seule, comme Sweeten d'Airwindows. Le plus naturel, sans fréquence parasite sur une note seule."),
            T ("Présence : harmonique 2 et une touche d'harmonique 3. Plus de mordant pour une voix en retrait ou un mix terne."),
            T ("Classique : l'ancien traitement, conservé pour comparer. Plus métallique, remonte aussi un peu la bande d'origine.") } } };
        u.toggleText = T ("Écoute (seulement ce qui est ajouté)");
        u.tips = {
            { "tune", T ("Tune : fréquence à partir de laquelle les aigus sont isolés puis excités (1 à 12 kHz). "
                         "Plus bas = plus de haut-médium enrichi, plus haut = seulement l'air et la brillance.") },
            { "mix", T ("Mix : seul dosage de l'effet. La quantité d'harmoniques suit le niveau de la bande aiguë, sans écraser la dynamique. "
                        "Peu suffit : compare souvent avec Mix à 0 %.") },
            { "listen", T ("Écoute : n'entend que ce que le plugin ajoute, pour régler Tune. "
                           "À désactiver ensuite, sinon le signal d'origine est coupé.") } };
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

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AuraProcessor(); }
