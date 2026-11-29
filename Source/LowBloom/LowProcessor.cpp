#include "../Common/EffectProcessor.h"
#include "../Dsp/LowDsp.h"

namespace
{
    using namespace juce;
    String T (const char* s) { return String::fromUTF8 (s); }

    EffectProcessor::APVTS::ParameterLayout layout()
    {
        EffectProcessor::APVTS::ParameterLayout l;
        NormalisableRange<float> tune (30.f, 200.f, 0.1f);
        tune.setSkewForCentre (80.f);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "tune", 1 }, "Tune", tune, 80.f,
                                                      AudioParameterFloatAttributes().withLabel ("Hz")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "drive", 1 }, "Drive",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 40.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "octave", 1 }, "Octave",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 50.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 30.f, AudioParameterFloatAttributes().withLabel ("%")));
        return l;
    }

    EffectProcessor::Tips makeTips()
    {
        return {
            { "tune", T ("Tune : fréquence en dessous de laquelle les graves sont isolés pour être renforcés (30 à 200 Hz). "
                      "À régler sur la fondamentale de la basse ou du kick.") },
            { "drive", T ("Drive : intensité de la saturation appliquée aux graves isolés. "
                       "Plus haut = harmoniques plus nombreuses, son plus dense et plus audible sur petits haut-parleurs.") },
            { "octave", T ("Octave : équilibre entre saturation (0 %) et octave au-dessus générée par redressement (100 %). "
                        "L'octave ajoute du poids sans empiler d'énergie dans le sub.") },
            { "mix", T ("Mix : niveau des graves ajoutés au signal d'origine. À 0 % le signal passe sans changement.") }
        };
    }
}

class LowProcessor : public EffectProcessor
{
public:
    LowProcessor() : EffectProcessor ("Low Bloom", T ("Renfort de graves par harmoniques (inspiré du big bottom)"),
                                      layout(), makeTips()) {}

private:
    void prepareDsp (double rate) override { dsp.prepare (rate); }
    void updateDsp() override
    {
        LowDsp::Params p;
        p.tune = param ("tune");
        p.drive = param ("drive") / 100.0;
        p.octave = param ("octave") / 100.0;
        p.mix = param ("mix") / 100.0;
        dsp.update (p);
    }
    double processSample (int c, double x) override { return dsp.process (c, x); }

    LowDsp dsp;
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LowProcessor(); }
