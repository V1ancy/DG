#pragma once
#include "Common/EffectProcessor.h"
#include <array>
#include "Phoenix.h"

class PhoenixAudioProcessor : public DgProcessor
{
public:
    PhoenixAudioProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    double getRate() const { return rate.load(); }

private:
    std::array<PhoenixChannel, 2> ch;
    std::atomic<double> rate { 48000.0 };
    double wetGain = 1.0, rampCoef = 0.001, meterRel = 0.999, pkIn = 0.0, pkOut = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PhoenixAudioProcessor)
};
