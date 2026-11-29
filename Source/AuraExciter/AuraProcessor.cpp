#include "../Common/EffectProcessor.h"
#include "../Dsp/AuraDsp.h"

namespace
{
    using namespace juce;
    String T (const char* s) { return String::fromUTF8 (s); }

    EffectProcessor::APVTS::ParameterLayout layout()
    {
        EffectProcessor::APVTS::ParameterLayout l;
        NormalisableRange<float> tune (1000.f, 12000.f, 1.f);
        tune.setSkewForCentre (4000.f);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "tune", 1 }, "Tune", tune, 4500.f,
                                                      AudioParameterFloatAttributes().withLabel ("Hz")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "harmonics", 1 }, "Harmonics",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 50.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "color", 1 }, "Color",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 30.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 25.f, AudioParameterFloatAttributes().withLabel ("%")));
        return l;
    }

    EffectProcessor::Tips makeTips()
    {
        return {
            { "tune", T ("Tune : fréquence à partir de laquelle les aigus sont isolés puis excités (1 à 12 kHz). "
                      "Plus bas = plus de médiums-aigus enrichis, plus haut = seulement l'air et la brillance.") },
            { "harmonics", T ("Harmonics : quantité d'harmoniques générées. Le traitement est plus fort sur les passages "
                           "faibles de la bande aiguë, ce qui redonne de la présence et du détail.") },
            { "color", T ("Color : équilibre des harmoniques. À 0 % elles sont symétriques (plus clinique) ; "
                       "en montant, des harmoniques paires apparaissent (plus chaud, plus rond).") },
            { "mix", T ("Mix : niveau des harmoniques ajoutées au signal d'origine. À 0 % le signal passe sans changement.") }
        };
    }
}

class AuraProcessor : public EffectProcessor
{
public:
    AuraProcessor() : EffectProcessor ("Aura Exciter", T ("Excitation d'aigus par harmoniques dynamiques (inspirée de l'aural exciter)"),
                                       layout(), makeTips()) {}

private:
    void prepareDsp (double rate) override { dsp.prepare (rate); }
    void updateDsp() override
    {
        AuraDsp::Params p;
        p.tune = param ("tune");
        p.harmonics = param ("harmonics") / 100.0;
        p.color = param ("color") / 100.0;
        p.mix = param ("mix") / 100.0;
        dsp.update (p);
    }
    double processSample (int c, double x) override { return dsp.process (c, x); }

    AuraDsp dsp;
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AuraProcessor(); }
