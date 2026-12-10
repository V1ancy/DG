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

    std::unique_ptr<Component> makeDisplay (PhoenixAudioProcessor&);

    UiSpec makeUi (PhoenixAudioProcessor& proc)
    {
        UiSpec u;
        u.knobsTitle = T ("RÉGLAGES");
        u.displayTitle = T ("RÉPONSE ET NIVEAUX");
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
        u.display = [&proc] { return makeDisplay (proc); };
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

// ============================================================================
// Afficheur : réponse en fréquence du réglage en cours (mesurée sur une copie du moteur),
// niveaux d'entrée et de sortie
namespace
{
    class PhoenixDisplay : public Component, private Timer
    {
    public:
        explicit PhoenixDisplay (PhoenixAudioProcessor& p) : proc (p) { startTimerHz (30); }
        ~PhoenixDisplay() override { stopTimer(); }

        void paint (Graphics& g) override
        {
            const auto d = Rectangle<float> (0, 24, (float) getWidth(), (float) getHeight() - 24);
            ui::drawDisplay (g, d, 4.0f);
            ui::meterBar (g, { d.getX() + 14, d.getY() + 28, 30, d.getHeight() - 60 }, meterIn, "IN");
            ui::meterBar (g, { d.getRight() - 44, d.getY() + 28, 30, d.getHeight() - 60 }, meterOut, "OUT");

            const auto pa = Rectangle<float> (d.getX() + 84, d.getY() + 34, d.getWidth() - 168, d.getHeight() - 110);
            const double fLo = 20.0, fHi = 20000.0, range = 9.0;
            auto xOf = [&] (double hz) { return pa.getX() + (float) (std::log (hz / fLo) / std::log (fHi / fLo)) * pa.getWidth(); };
            auto yOf = [&] (double db) { return pa.getCentreY() - (float) (jlimit (-range, range, db) / range) * pa.getHeight() * 0.5f; };

            g.setColour (ui::dispSub);
            g.setFont (ui::font (9.0f, 3, 0.12f));
            g.drawText (T ("RÉPONSE À \xe2\x88\x92" "18 DBFS (MESURÉE)"), pa.getX(), d.getY() + 12, 400, 12, Justification::centredLeft);
            for (double hz : { 50.0, 100.0, 500.0, 1000.0, 5000.0, 10000.0 })
            {
                const float x = xOf (hz);
                g.setColour (ui::dispLine);
                g.drawVerticalLine ((int) x, pa.getY(), pa.getBottom());
                g.setColour (ui::dispSub);
                g.setFont (ui::font (9.0f, 2));
                g.drawText (hz >= 1000.0 ? String ((int) (hz / 1000.0)) + "k" : String ((int) hz), (int) x - 20, (int) pa.getBottom() + 4, 40, 12, Justification::centred);
            }
            for (double db : { -6.0, 0.0, 6.0 })
            {
                g.setColour (std::abs (db) < 0.1 ? ui::dispSub.withAlpha (0.6f) : ui::dispLine);
                g.drawHorizontalLine ((int) yOf (db), pa.getX(), pa.getRight());
                g.setColour (ui::dispSub);
                g.setFont (ui::font (9.0f, 2));
                g.drawText (ui::num ((float) db, 0, true), (int) pa.getX() - 34, (int) yOf (db) - 6, 28, 12, Justification::centredRight);
            }

            if (! resp.empty())
            {
                Path curve;
                for (size_t i = 0; i < resp.size(); ++i)
                {
                    const double hz = fLo * std::pow (fHi / fLo, (double) i / (resp.size() - 1));
                    const float x = xOf (hz), y = yOf (resp[i]);
                    if (i == 0) curve.startNewSubPath (x, y); else curve.lineTo (x, y);
                }
                Path area (curve);
                area.lineTo (pa.getRight(), yOf (0.0));
                area.lineTo (pa.getX(), yOf (0.0));
                area.closeSubPath();
                g.setColour (ui::amber.withAlpha (0.14f));
                g.fillPath (area);
                g.setColour (ui::amber);
                g.strokePath (curve, PathStrokeType (1.8f));
            }

            // lectures
            const int bright = jlimit (0, 2, roundToInt (proc.param ("brightness")));
            const int type = jlimit (0, 4, roundToInt (proc.param ("type")));
            static const char* bn[3] = { "Opal", "Gold", "Sapphire" };
            static const char* tn[5] = { "Luminescent", "Iridescent", "Radiant", "Luster", "Dark Essence" };
            const String dash = T ("\xe2\x80\x94");
            const float diff = meterOut - meterIn;
            struct R { String label; String value; Colour col; };
            const R rd[3] = { { "TYPE", String (tn[type]) + " / " + bn[bright], ui::amber },
                              { T ("ÉCART SORTIE / ENTRÉE"), meterIn > -80.0f ? ui::num (diff, 1, true) + " dB" : dash, ui::dispInk },
                              { "PROCESS", ui::num (proc.param ("process"), 0) + " %", ui::dispInk } };
            const float gx = pa.getX(), cw = pa.getWidth() / 3.0f, ry = d.getBottom() - 54;
            for (int i = 0; i < 3; ++i)
            {
                g.setColour (ui::dispSub);
                g.setFont (ui::font (9.0f, 3, 0.12f));
                g.drawText (rd[i].label, (int) (gx + cw * i), (int) ry, (int) cw, 12, Justification::centredLeft);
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
            follow (meterOut, proc.meterOutDb.load());

            const std::array<float, 6> now { proc.param ("inTrim"), proc.param ("process"), proc.param ("outTrim"),
                                             proc.param ("brightness"), proc.param ("type"), proc.param ("autoGain") };
            if (now != last || resp.empty()) { last = now; measure(); }
            repaint();
        }

        // Mesure la réponse sur une copie du moteur : sinus à -18 dBFS, gain sortie/entrée par fréquence
        void measure()
        {
            const double fs = std::max (44100.0, proc.getRate());
            const double inG = std::pow (10.0, last[0] / 20.0), outG = std::pow (10.0, last[2] / 20.0);
            const double A = std::pow (10.0, -18.0 / 20.0);
            const int pts = 48;
            resp.assign ((size_t) pts, 0.0);
            for (int i = 0; i < pts; ++i)
            {
                const double hz = 20.0 * std::pow (1000.0, (double) i / (pts - 1));
                PhoenixChannel c;
                c.setSampleRate (fs);
                c.setMode (roundToInt (last[3]), roundToInt (last[4]));
                c.setProcessing (last[1] / 100.0);
                c.useAutoGain = last[5] > 0.5f;
                const int period = std::max (1, (int) std::round (fs / hz));
                const int settle = (int) (0.05 * fs), len = std::max (period * 4, (int) (0.02 * fs)) / period * period;
                double re = 0, im = 0;
                for (int n = 0; n < settle + len; ++n)
                {
                    const double w = 2.0 * MathConstants<double>::pi * hz * n / fs;
                    const double y = c.process (A * std::sin (w) * inG) * outG;
                    if (n >= settle) { re += y * std::cos (w); im += y * std::sin (w); }
                }
                const double a = 2.0 * std::sqrt (re * re + im * im) / len;
                resp[(size_t) i] = 20.0 * std::log10 (a / A + 1e-12);
            }
        }

        PhoenixAudioProcessor& proc;
        float meterIn = -100.0f, meterOut = -100.0f;
        std::array<float, 6> last {};
        std::vector<double> resp;
    };

    std::unique_ptr<Component> makeDisplay (PhoenixAudioProcessor& p) { return std::make_unique<PhoenixDisplay> (p); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PhoenixAudioProcessor(); }
