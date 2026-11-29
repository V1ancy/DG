#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <map>
#include "AutoEditor.h"

// Base commune : stéréo/mono, suréchantillonnage x2 (limite l'aliasing des
// saturations), état sauvegardé, éditeur générique avec info-bulles.
class EffectProcessor : public juce::AudioProcessor
{
public:
    using APVTS = juce::AudioProcessorValueTreeState;
    using Tips  = std::map<juce::String, juce::String>;

    EffectProcessor (const juce::String& n, const juce::String& sub, APVTS::ParameterLayout layout, Tips t)
        : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "PARAMS", std::move (layout)),
          pluginName (n), subtitle (sub), tips (std::move (t)) {}

    APVTS apvts;

    void prepareToPlay (double sr, int maxBlock) override
    {
        os.initProcessing ((size_t) maxBlock);
        os.reset();
        setLatencySamples (juce::roundToInt (os.getLatencyInSamples()));
        prepareDsp (sr * 2.0);
    }
    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto out = l.getMainOutputChannelSet();
        return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
               && out == l.getMainInputChannelSet();
    }

    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        updateDsp();

        juce::dsp::AudioBlock<float> block (buf);
        auto up = os.processSamplesUp (block);
        const auto n = up.getNumSamples();

        for (size_t c = 0; c < std::min<size_t> (up.getNumChannels(), 2); ++c)
        {
            float* d = up.getChannelPointer (c);
            for (size_t i = 0; i < n; ++i)
                d[i] = (float) processSample ((int) c, (double) d[i]);
        }
        os.processSamplesDown (block);
    }

    juce::AudioProcessorEditor* createEditor() override
    {
        return new AutoEditor (*this, apvts, pluginName, subtitle, tips);
    }
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return pluginName; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& dest) override
    {
        if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (apvts.state.getType()))
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
    }

protected:
    virtual void prepareDsp (double oversampledRate) = 0;
    virtual void updateDsp() = 0;
    virtual double processSample (int channel, double x) = 0;

    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

private:
    juce::String pluginName, subtitle;
    Tips tips;
    juce::dsp::Oversampling<float> os { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EffectProcessor)
};
