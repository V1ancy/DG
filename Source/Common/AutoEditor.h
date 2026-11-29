#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>

// Éditeur générique : une ligne par paramètre (slider, menu ou case) +
// option « Info-bulles » mémorisée dans l'état du plugin (désactivée par défaut).
class AutoEditor : public juce::AudioProcessorEditor
{
public:
    using APVTS = juce::AudioProcessorValueTreeState;

    AutoEditor (juce::AudioProcessor& p, APVTS& state, juce::String title, juce::String sub,
                std::map<juce::String, juce::String> tips)
        : AudioProcessorEditor (&p), apvts (state), titleText (title), subText (sub)
    {
        for (auto* ap : p.getParameters())
        {
            auto* rp = dynamic_cast<juce::RangedAudioParameter*> (ap);
            if (rp == nullptr) continue;

            auto row = std::make_unique<Row>();
            auto unit = rp->getLabel();
            row->label.setText (rp->getName (64) + (unit.isNotEmpty() ? " (" + unit + ")" : ""),
                                juce::dontSendNotification);
            row->label.setJustificationType (juce::Justification::centredLeft);

            const auto tip = tips.count (rp->paramID) ? tips[rp->paramID] : juce::String();
            row->label.setTooltip (tip);

            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (rp))
            {
                row->combo.addItemList (choice->choices, 1);
                row->combo.setTooltip (tip);
                row->comboAtt = std::make_unique<APVTS::ComboBoxAttachment> (apvts, rp->paramID, row->combo);
                row->control = &row->combo;
            }
            else if (dynamic_cast<juce::AudioParameterBool*> (rp))
            {
                row->toggle.setTooltip (tip);
                row->buttonAtt = std::make_unique<APVTS::ButtonAttachment> (apvts, rp->paramID, row->toggle);
                row->control = &row->toggle;
            }
            else
            {
                row->slider.setSliderStyle (juce::Slider::LinearHorizontal);
                row->slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 22);
                row->slider.setTooltip (tip);
                row->sliderAtt = std::make_unique<APVTS::SliderAttachment> (apvts, rp->paramID, row->slider);
                row->control = &row->slider;
            }

            addAndMakeVisible (row->label);
            addAndMakeVisible (*row->control);
            rows.push_back (std::move (row));
        }

        helpButton.setTooltip (juce::String::fromUTF8 ("Active ou désactive ces info-bulles explicatives au survol des paramètres."));
        addAndMakeVisible (helpButton);

        const bool on = (bool) apvts.state.getProperty ("tooltips", false);
        helpButton.setToggleState (on, juce::dontSendNotification);
        helpButton.onClick = [this]
        {
            apvts.state.setProperty ("tooltips", helpButton.getToggleState(), nullptr);
            setTooltips (helpButton.getToggleState());
        };
        setTooltips (on);

        setSize (500, 120 + (int) rows.size() * 40);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        g.drawText (titleText, 16, 14, 260, 30, juce::Justification::centredLeft);
        g.setColour (juce::Colours::grey);
        g.setFont (juce::FontOptions (11.0f));
        g.drawText (subText, 16, getHeight() - 24, getWidth() - 32, 16, juce::Justification::centredLeft);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (16);
        auto header = r.removeFromTop (36);
        helpButton.setBounds (header.removeFromRight (130));
        r.removeFromTop (10);
        r.removeFromBottom (20);
        for (auto& row : rows)
        {
            auto a = r.removeFromTop (34);
            row->label.setBounds (a.removeFromLeft (140));
            row->control->setBounds (a.reduced (0, 4));
            r.removeFromTop (6);
        }
    }

private:
    struct Row
    {
        juce::Label label;
        juce::Slider slider;
        juce::ComboBox combo;
        juce::ToggleButton toggle;
        juce::Component* control = nullptr;
        std::unique_ptr<APVTS::SliderAttachment>   sliderAtt;
        std::unique_ptr<APVTS::ComboBoxAttachment> comboAtt;
        std::unique_ptr<APVTS::ButtonAttachment>   buttonAtt;
    };

    void setTooltips (bool on)
    {
        if (on && tooltipWindow == nullptr)
            tooltipWindow = std::make_unique<juce::TooltipWindow> (this, 350);
        else if (! on)
            tooltipWindow.reset();
    }

    APVTS& apvts;
    juce::String titleText, subText;
    juce::ToggleButton helpButton { "Info-bulles" };
    std::vector<std::unique_ptr<Row>> rows;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AutoEditor)
};
