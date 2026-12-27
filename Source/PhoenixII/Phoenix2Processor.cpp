// Phoenix II : moteur fidèle au JSFX JClones_Phoenix 1.1.3 (Phoenix2Dsp.h), ACM, interface d'origine lissée.
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "../Common/DgView.h"
#include "Phoenix2Dsp.h"
#include "Phoenix2View.h"

class PhoenixIIProcessor : public DgProcessor
{
public:
    PhoenixIIProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override { return new px2::Editor (*this); }

    // Avant la 1.10, l'ACM était un pourcentage : tout ce qui dépassait 0 devient « discret » (l'ancien 100 %)
    void setStateInformation (const void* data, int size) override
    {
        DgProcessor::setStateInformation (data, size);
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->getChildByAttribute ("id", "acmMode") == nullptr)
                if (auto* old = xml->getChildByAttribute ("id", "acm"))
                    setParam ("acmMode", old->getDoubleAttribute ("value") > 0.5 ? 1.0f : 0.0f);
    }

private:
    Phoenix2MidSide engine;
    int channels = 0;
    double wetGain = 1.0, rampCoef = 0.001;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PhoenixIIProcessor)
};

namespace
{
    using namespace juce;
    using ui::T;
    using APVTS = AudioProcessorValueTreeState;

    APVTS::ParameterLayout createLayout()
    {
        APVTS::ParameterLayout l;
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "inTrim", 1 }, "Input Trim",
               NormalisableRange<float> (-10.f, 10.f, 0.01f), 0.f, AudioParameterFloatAttributes().withLabel ("dB")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "process", 1 }, "Process",
               NormalisableRange<float> (0.f, 100.f, 0.01f), 0.f, AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "outTrim", 1 }, "Output Trim",
               NormalisableRange<float> (-6.f, 6.f, 0.01f), 0.f, AudioParameterFloatAttributes().withLabel ("dB")));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "brightness", 1 }, "Brightness",
               StringArray { "Opal", "Gold", "Sapphire" }, 1));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "type", 1 }, "Type",
               StringArray { "Luminescent", "Iridescent", "Radiant", "Luster", "Dark Essence" }, 1));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "autoGain", 1 }, "Auto Gain", false));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "acmMode", 2 }, "ACM",
               StringArray { "Off", "Discret", "Vivant", "Ample" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "channels", 3 }, "Canaux",
               StringArray { T ("Stéréo"), "M/S", "Mid", "Side" }, 0));
        return l;
    }

    std::vector<DgProcessor::Preset> presets()
    {
        // Points de départ (pas des réglages officiels) : process %, brightness, type, auto gain
        auto P = [] (const char* n, float proc, int bright, int type, bool autoG) {
            return DgProcessor::Preset { T (n), { { "inTrim", 0.f }, { "process", proc }, { "outTrim", 0.f },
                                                  { "brightness", (float) bright }, { "type", (float) type },
                                                  { "autoGain", autoG ? 1.f : 0.f }, { "acmMode", 0.f }, { "channels", 0.f } } };
        };
        return {
            P ("Défaut (neutre)",        0.f, 1, 1, false),
            P ("Piste - chaleur douce", 45.f, 1, 0, true),
            P ("Voix - présence",       40.f, 2, 0, true),
            P ("Basse - épaisseur",     65.f, 0, 1, true),
            P ("Batterie - corps",      60.f, 1, 2, true),
            P ("Synthés - brillance",   55.f, 2, 1, true),
            P ("Bus - colle",           30.f, 1, 3, true),
            P ("Master - Dark Essence", 30.f, 1, 4, true),
            P ("Saturation marquée",   100.f, 0, 1, true)
        };
    }


    UiSpec makeUi (PhoenixIIProcessor&)
    {
        UiSpec u;
        u.choices = {
            { "brightness", "BRIGHTNESS", {
                T ("Opal : sombre. Aigus un peu en retrait, corps en avant."),
                T ("Gold : équilibré."),
                T ("Sapphire : clair. Le plus d'aigus et d'air.") } },
            { "type", "TYPE", {
                T ("Luminescent : ouvert, coloration discrète."),
                T ("Iridescent : ouvert, un peu plus de corps et d'aigus ; polyvalent."),
                T ("Radiant : propre à niveau modéré, aigus légèrement adoucis."),
                T ("Luster : aigus adoucis, sature nettement quand le signal est fort."),
                T ("Dark Essence : chaud, aigus adoucis, sature nettement quand le signal est fort.") } },
            { "acmMode", "ACM", {
                T ("ACM off : gauche et droite identiques, le modèle d'origine."),
                T ("Discret : deux canaux de machine bien réglée. Pour un master."),
                T ("Vivant : une machine qui a vécu, écarts deux fois plus grands. Pour un bus ou un mix."),
                T ("Ample : écarts nets entre gauche et droite. Pour une piste ou un effet.") } },
            { "channels", "CANAUX", {
                T ("Stéréo : gauche et droite traitées séparément, comme l'original."),
                T ("M/S : le centre et les côtés passent chacun dans leur propre étage. Un centre fort ne fait plus saturer les côtés."),
                T ("Mid : seul le centre est traité (kick, basse, voix). Les côtés passent sans saturation."),
                T ("Side : seuls les côtés sont traités. Le centre passe sans saturation.") } } };
        u.tips = {
            { "inTrim", T ("Input Trim : gain avant le traitement (-10 à +10 dB). Plus le signal entre fort, plus la saturation est sollicitée.") },
            { "process", T ("Process : quantité de traitement (0 à 100 %). À 0 %, le signal passe sans coloration ; plus on monte, plus la couleur et la saturation sont marquées.") },
            { "outTrim", T ("Output Trim : gain de sortie (-6 à +6 dB). Sert aussi à égaliser le volume entre les types, qui ne sortent pas tous au même niveau.") },
            { "autoGain", T ("Auto Gain : compense la montée de volume due à Process. Il ne gomme pas les écarts de volume entre les types.") } };
        return u;
    }
}

PhoenixIIProcessor::PhoenixIIProcessor() : DgProcessor ("Phoenix II", createLayout(), presets())
{
    uiSpec = makeUi (*this);
}

void PhoenixIIProcessor::prepareToPlay (double sr, int)
{
    engine.prepare (sr);
    rampCoef = 1.0 - std::exp (-1.0 / (0.010 * sr));
    wetGain = bypassOn() ? 0.0 : 1.0;
    channels = (int) std::lround (param ("channels"));
}

void PhoenixIIProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buf.clear (c, 0, buf.getNumSamples());

    const double inG  = std::pow (10.0, (double) param ("inTrim")  / 20.0);
    const double outG = std::pow (10.0, (double) param ("outTrim") / 20.0);
    const int bright  = (int) std::lround (param ("brightness"));
    const int type    = (int) std::lround (param ("type"));
    const double proc = (double) param ("process") / 100.0;
    const bool autoG  = param ("autoGain") > 0.5f;
    const bool off = bypassOn();
    const int wanted = (int) std::lround (param ("channels"));

    const int nCh = std::min (buf.getNumChannels(), 2);
    const int n   = buf.getNumSamples();
    // en mono, pas d'écart entre canaux
    engine.set (bright, type, proc, autoG, nCh == 2 ? acmDepth ((int) std::lround (param ("acmMode"))) : 0.0);

    // Bypass sans clic : fondu entre le signal d'origine et le signal traité (pas de latence).
    // Changer de canaux passe par le même fondu : retour au signal d'origine, changement, puis retour au signal traité
    for (int i = 0; i < n; ++i)
    {
        if (channels != wanted && (wetGain < 0.001 || nCh < 2)) channels = wanted;
        wetGain += ((off || channels != wanted ? 0.0 : 1.0) - wetGain) * rampCoef;
        double x[2] { 0.0, 0.0 }, y[2];
        for (int c = 0; c < nCh; ++c) { x[c] = buf.getSample (c, i); y[c] = x[c] * inG; }
        if (nCh == 2) engine.process (channels, y[0], y[1]);
        else if (nCh == 1) y[0] = engine.main.process (0, y[0]);
        for (int c = 0; c < nCh; ++c) buf.setSample (c, i, (float) (x[c] + wetGain * (y[c] * outG - x[c])));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PhoenixIIProcessor(); }
