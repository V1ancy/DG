#include "../Common/EffectProcessor.h"
#include "../Dsp/AuraDsp.h"

namespace
{
    using namespace juce;
    using ui::T;

    // Caractère : valeur interne de « color » (dissymétrie de la saturation)
    constexpr double kCharacterColor[3] = { 0.0, 0.35, 0.75 };

    const std::vector<Colour> kCharacterColours {
        Colour (0xff86c1ec),    // Clinique  : bleu
        Colour (0xffd8ad3c),    // Équilibré : or
        Colour (0xfff09a4a) };  // Chaud     : orange

    const Colour kListenColour (0xff8fc28a);

    EffectProcessor::APVTS::ParameterLayout layout()
    {
        EffectProcessor::APVTS::ParameterLayout l;
        NormalisableRange<float> tune (1000.f, 12000.f, 1.f);
        tune.setSkewForCentre (4000.f);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "tune", 1 }, "Tune", tune, 4500.f,
                                                      AudioParameterFloatAttributes().withLabel ("Hz")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "harmonics", 1 }, "Harmonics",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 50.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "character", 2 }, T ("Caractère"),
               StringArray { "Clinique", T ("Équilibré"), "Chaud" }, 1));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 25.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "listen", 1 }, T ("Écoute harmoniques"), false));
        return l;
    }

    std::vector<EffectProcessor::Preset> presets()
    {
        // tune Hz, harmonics %, caractère (0 clinique, 1 équilibré, 2 chaud), mix %
        auto P = [] (const char* n, float tune, float harm, int car, float mix) {
            return EffectProcessor::Preset { T (n), { { "tune", tune }, { "harmonics", harm },
                                                      { "character", (float) car }, { "mix", mix }, { "listen", 0.f } } };
        };
        return {
            P ("Neutre",                 4500.f, 50.f, 1,  0.f),
            P ("Voix - air",             6000.f, 45.f, 1, 20.f),
            P ("Voix - présence",        3000.f, 40.f, 1, 15.f),
            P ("Guitare acoustique",     5000.f, 50.f, 0, 20.f),
            P ("Overheads / cymbales",   8000.f, 40.f, 0, 15.f),
            P ("Mix terne",              4500.f, 40.f, 1, 15.f),
            P ("Master - air léger",    10000.f, 30.f, 0, 10.f),
            P ("Chaleur",                3500.f, 55.f, 2, 20.f)
        };
    }

    UiSpec makeUi()
    {
        UiSpec u;
        u.tips = {
            { "tune", T ("Tune : fréquence à partir de laquelle les aigus sont isolés puis excités (1 à 12 kHz). "
                         "Plus bas = plus de haut-médium enrichi, plus haut = seulement l'air et la brillance.") },
            { "harmonics", T ("Harmonics : quantité d'harmoniques générées. Le traitement est plus fort sur les passages "
                              "faibles de la bande aiguë, ce qui redonne de la présence et du détail.") },
            { "character", T ("Caractère : type d'harmoniques ajoutées. Ouvre le Guide pour le détail.") },
            { "mix", T ("Mix : niveau de ce qui est ajouté au signal d'origine. À 0 % le signal passe sans changement.") },
            { "listen", T ("Écoute harmoniques : n'entend que ce que le plugin ajoute, pour régler Tune et Harmonics. "
                           "À désactiver ensuite, sinon le signal d'origine est coupé.") } };

        u.colours    = { { "character", kCharacterColours } };
        u.optionTips = { { "character", {
            T ("Clinique : uniquement des harmoniques impaires. Brillance nette, plus « digitale »."),
            T ("Équilibré : harmoniques paires et impaires à niveau proche. Le réglage polyvalent."),
            T ("Chaud : surtout des harmoniques paires. Brillance plus douce et ronde.") } } };

        u.guide.title = T ("Guide - Aura Exciter");
        u.guide.sections = {
            { T ("CARACTÈRE"), T ("HARMONIQUES AJOUTÉES (mesuré)"), T ("POUR QUOI (suggestion)"), {
                { "Clinique",       kCharacterColours[0], T ("Impaires seulement : net, précis"),                 T ("Cymbales, acoustique, master") },
                { T ("Équilibré"),  kCharacterColours[1], T ("Paires + impaires : polyvalent"),                   T ("Voix, mix terne") },
                { "Chaud",          kCharacterColours[2], T ("Surtout paires : doux, rond"),                      T ("Voix sibilantes, synthés") } } },
            { T ("TUNE"), T ("ZONE TRAITÉE"), T ("EFFET"), {
                { T ("1 - 3 kHz"),  Colour (0xffc98b5a), T ("Haut-médium"),                                       T ("Présence, attaque, intelligibilité") },
                { T ("3 - 7 kHz"),  Colour (0xffd8ad3c), T ("Aigus"),                                             T ("Brillance, définition") },
                { T ("7 - 12 kHz"), Colour (0xff86c1ec), T ("Extrême aigu"),                                      T ("Air, ouverture") } } },
            { T ("OUTIL"), T ("USAGE"), "", {
                { T ("Écoute"),     kListenColour,       T ("Active-le, règle Tune et Harmonics en n'entendant que l'ajout, puis coupe-le et dose avec Mix."), "" } } } };
        u.guide.footer = T ("Peu suffit : un exciter s'entend surtout quand on le coupe. Compare souvent avec Mix à 0 %.");
        return u;
    }
}

class AuraProcessor : public EffectProcessor
{
public:
    AuraProcessor() : EffectProcessor ("Aura Exciter", T ("Excitation d'aigus par harmoniques dynamiques (inspirée de l'aural exciter)"),
                                       layout(), presets())
    {
        uiSpec = makeUi();
    }

private:
    void prepareDsp (double rate) override { dsp.prepare (rate); }
    void updateDsp() override
    {
        AuraDsp::Params p;
        p.tune      = param ("tune");
        p.harmonics = param ("harmonics") / 100.0;
        p.color     = kCharacterColor[jlimit (0, 2, roundToInt (param ("character")))];
        p.mix       = param ("mix") / 100.0;
        p.listen    = param ("listen") > 0.5f;
        dsp.update (p);
    }
    double processSample (int c, double x) override { return dsp.process (c, x); }

    AuraDsp dsp;
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AuraProcessor(); }
