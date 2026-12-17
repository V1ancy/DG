#include "PluginProcessor.h"
#include "Common/DgView.h"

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
        return l;
    }

    std::vector<DgProcessor::Preset> presets()
    {
        // Points de départ (pas des réglages officiels) : process %, brightness, type, auto gain
        auto P = [] (const char* n, float proc, int bright, int type, bool autoG) {
            return DgProcessor::Preset { T (n), { { "inTrim", 0.f }, { "process", proc }, { "outTrim", 0.f },
                                                  { "brightness", (float) bright }, { "type", (float) type },
                                                  { "autoGain", autoG ? 1.f : 0.f } } };
        };
        return {
            P ("Défaut (neutre)",        0.f, 1, 1, false),
            P ("Piste - chaleur douce", 35.f, 1, 0, true),
            P ("Voix - présence",       30.f, 2, 0, true),
            P ("Basse - épaisseur",     45.f, 0, 1, true),
            P ("Batterie - corps",      40.f, 1, 2, true),
            P ("Synthés - brillance",   40.f, 2, 1, true),
            P ("Bus - colle",           30.f, 1, 3, true),
            P ("Master - Dark Essence", 25.f, 1, 4, true),
            P ("Saturation marquée",    80.f, 0, 1, true)
        };
    }


    UiSpec makeUi (PhoenixAudioProcessor&)
    {
        UiSpec u;
        u.knobsTitle = T ("RÉGLAGES");
        u.bottomTitle = "COULEUR";
        u.knobs = { { "process", "PROCESS" }, { "inTrim", "INPUT" }, { "outTrim", "OUTPUT" } };
        u.choices = {
            { "brightness", "BRIGHTNESS", {
                T ("Opal : sombre. Aigus en retrait, graves en avant ; sature le plus."),
                T ("Gold : équilibré. Graves et aigus relevés à peu près autant."),
                T ("Sapphire : clair. Le plus d'aigus et d'air, le moins de saturation.") } },
            { "type", "TYPE", {
                T ("Luminescent : clair et ouvert. Graves +5 dB, aigus +4 dB ; voix, guitares."),
                T ("Iridescent : clair, le plus saturé quand on pousse ; basse, batterie."),
                T ("Radiant : propre et centré, très peu de distorsion ; pistes à garder naturelles."),
                T ("Luster : le plus discret, aigus un peu adoucis ; bus, colle légère."),
                T ("Dark Essence : sombre et chaud, graves relevés ; master, mix trop brillant.") } } };
        u.toggleId = "autoGain";
        u.toggleTitle = "GAIN";
        u.toggleText = "Auto Gain";
        u.tips = {
            { "inTrim", T ("Input Trim : gain avant le traitement (-10 à +10 dB). Plus le signal entre fort, plus la saturation est sollicitée.") },
            { "process", T ("Process : quantité de traitement (0 à 100 %). À 0 %, le signal passe sans coloration ; plus on monte, plus la couleur et la saturation sont marquées.") },
            { "outTrim", T ("Output Trim : gain de sortie (-6 à +6 dB). Sert aussi à égaliser le volume entre les types, qui ne sortent pas tous au même niveau.") },
            { "autoGain", T ("Auto Gain : compense la montée de volume due à Process. Il ne gomme pas les écarts de volume entre les types.") } };
        u.meterShowsOut = true;
        return u;
    }
}

PhoenixAudioProcessor::PhoenixAudioProcessor() : DgProcessor ("Phoenix", createLayout(), presets())
{
    uiSpec = makeUi (*this);
}

void PhoenixAudioProcessor::prepareToPlay (double sr, int)
{
    rate.store (sr);
    for (auto& c : ch) { c.setSampleRate (sr); c.reset(); }
    rampCoef = 1.0 - std::exp (-1.0 / (0.010 * sr));
    meterRel = std::exp (-1.0 / (0.300 * sr));
    wetGain = bypassOn() ? 0.0 : 1.0;
    pkIn = pkOut = 0.0;
}

void PhoenixAudioProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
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
    const double target = bypassOn() ? 0.0 : 1.0;

    const int nCh = std::min (buf.getNumChannels(), 2);
    const int n   = buf.getNumSamples();
    for (auto& p : ch)
    {
        p.setMode (bright, type);
        p.setProcessing (proc);
        p.useAutoGain = autoG;
    }

    // Bypass sans clic : fondu entre le signal d'origine et le signal traité (pas de latence)
    for (int i = 0; i < n; ++i)
    {
        wetGain += (target - wetGain) * rampCoef;
        for (int c = 0; c < nCh; ++c)
        {
            float* d = buf.getWritePointer (c);
            const double x = d[i];
            const double y = ch[(size_t) c].process (x * inG) * outG;
            const double out = x + wetGain * (y - x);
            pkIn  = std::max (std::abs (x), pkIn);
            pkOut = std::max (std::abs (out), pkOut);
            d[i] = (float) out;
        }
        pkIn *= meterRel;
        pkOut *= meterRel;
    }

    auto toDb = [] (double v) { return (float) juce::jmax (-100.0, 20.0 * std::log10 (v + 1.0e-9)); };
    meterInDb.store (toDb (pkIn));
    meterOutDb.store (toDb (pkOut));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PhoenixAudioProcessor(); }
