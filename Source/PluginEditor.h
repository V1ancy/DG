#pragma once
#include "PluginProcessor.h"

// Interface générique (une ligne par paramètre) avec info-bulles optionnelles.
class PhoenixAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit PhoenixAudioProcessorEditor (PhoenixAudioProcessor&);
    ~PhoenixAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    void setTooltipsEnabled (bool on);

    PhoenixAudioProcessor& proc;

    juce::ToggleButton helpButton { "Info-bulles" };

    juce::Label inLabel, procLabel, outLabel, brightLabel, typeLabel, autoLabel;
    juce::Slider inSlider, procSlider, outSlider;
    juce::ComboBox brightBox, typeBox;
    juce::ToggleButton autoButton;

    std::unique_ptr<APVTS::SliderAttachment>   inAtt, procAtt, outAtt;
    std::unique_ptr<APVTS::ComboBoxAttachment> brightAtt, typeAtt;
    std::unique_ptr<APVTS::ButtonAttachment>   autoAtt;

    std::unique_ptr<juce::TooltipWindow> tooltipWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PhoenixAudioProcessorEditor)
};
