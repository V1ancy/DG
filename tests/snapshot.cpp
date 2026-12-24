// Capture de l'interface en PNG après passage d'un signal de test (pas de fenêtre nécessaire)
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/Common/EffectProcessor.h"   // sans façade : chaque plugin apporte la sienne
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

static void findButtons (juce::Component& c, const juce::String& text, std::vector<juce::Button*>& out)
{
    for (auto* ch : c.getChildren())
    {
        if (auto* b = dynamic_cast<juce::Button*> (ch)) if (b->getButtonText().equalsIgnoreCase (text)) out.push_back (b);
        findButtons (*ch, text, out);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    auto& ep = static_cast<DgProcessor&> (*p);
    p->setPlayConfigDetails (2, 2, 48000, 512);
    p->prepareToPlay (48000, 512);
    if (argc > 2) p->setCurrentProgram (std::atoi (argv[2]));
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi; juce::Random rnd (3);
    double t = 0;
    auto fill = [&]
    {
        for (int i = 0; i < 512; ++i, t += 1.0 / 48000)
        {
            const double tp = 2 * juce::MathConstants<double>::pi * t;
            const double bass = 0.35 * std::sin (tp * 55.0) + 0.12 * std::sin (tp * 110.0);
            const double hi = 0.08 * std::sin (tp * 3000.0) + 0.05 * std::sin (tp * 7000.0) + 0.02 * (rnd.nextFloat() - 0.5);
            buf.setSample (0, i, (float) (bass + hi)); buf.setSample (1, i, (float) (bass + 0.9 * hi));
        }
    };
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
    auto& v = *ed->getChildComponent (0);
    std::vector<juce::Button*> an; findButtons (v, "Analyser", an);
    for (auto* b : an) b->setToggleState (true, juce::sendNotification);
    for (int k = 0; k < 500; ++k)
    {
        fill(); p->processBlock (buf, midi);
        if (k % 8 == 0) juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
    }
    juce::Image img (juce::Image::ARGB, v.getWidth() * 2, v.getHeight() * 2, true);
    { juce::Graphics g (img); g.addTransform (juce::AffineTransform::scale (2.0f)); v.paintEntireComponent (g, true); }
    juce::File out (argc > 1 ? argv[1] : "/tmp/ui.png"); out.deleteFile();
    juce::FileOutputStream os (out); juce::PNGImageFormat().writeImageToStream (img, os);
    std::printf ("%s latency %d in %.1f add %.1f\n", p->getName().toRawUTF8(), p->getLatencySamples(), ep.meterInDb.load(), ep.meterAddDb.load() > -99.0f ? ep.meterAddDb.load() : ep.meterOutDb.load());
    ed.reset(); p.reset();
    return 0;
}
