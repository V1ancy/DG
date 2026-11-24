#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout PhoenixAudioProcessor::createLayout()
{
    using namespace juce;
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

PhoenixAudioProcessor::PhoenixAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    pIn     = apvts.getRawParameterValue ("inTrim");
    pProc   = apvts.getRawParameterValue ("process");
    pOut    = apvts.getRawParameterValue ("outTrim");
    pBright = apvts.getRawParameterValue ("brightness");
    pType   = apvts.getRawParameterValue ("type");
    pAuto   = apvts.getRawParameterValue ("autoGain");
}

bool PhoenixAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
           && out == l.getMainInputChannelSet();
}

void PhoenixAudioProcessor::prepareToPlay (double sr, int)
{
    for (auto& c : ch) { c.setSampleRate (sr); c.reset(); }
}

void PhoenixAudioProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const double inG  = std::pow (10.0, (double) *pIn  / 20.0);
    const double outG = std::pow (10.0, (double) *pOut / 20.0);
    const int bright  = (int) std::lround (*pBright);
    const int type    = (int) std::lround (*pType);
    const double proc = (double) *pProc / 100.0;
    const bool autoG  = *pAuto > 0.5f;

    const int nCh = std::min (buf.getNumChannels(), 2);
    const int n   = buf.getNumSamples();

    for (int c = 0; c < nCh; ++c)
    {
        auto& p = ch[(size_t) c];
        p.setMode (bright, type);
        p.setProcessing (proc);
        p.useAutoGain = autoG;

        float* d = buf.getWritePointer (c);
        for (int i = 0; i < n; ++i)
            d[i] = (float) (p.process ((double) d[i] * inG) * outG);
    }
}

juce::AudioProcessorEditor* PhoenixAudioProcessor::createEditor()
{
    return new PhoenixAudioProcessorEditor (*this);
}

void PhoenixAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void PhoenixAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PhoenixAudioProcessor();
}
