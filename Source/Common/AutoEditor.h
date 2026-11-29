#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include "UiKit.h"

// Description de l'interface fournie par chaque plugin
struct UiSpec
{
    std::map<juce::String, juce::String> tips;                       // id -> info-bulle du paramètre
    std::map<juce::String, std::vector<juce::Colour>> colours;       // id (choix) -> couleur par option
    std::map<juce::String, juce::StringArray> optionTips;            // id (choix) -> info-bulle par option
    ui::GuideSpec guide;
    std::function<std::unique_ptr<juce::Component>()> extra;         // panneau optionnel sous les réglages
    int extraHeight = 0;
};

// Éditeur générique : une ligne par paramètre (slider, sélecteur coloré ou case),
// menu de presets, bouton Guide et option « Info-bulles » mémorisée (désactivée par défaut).
class AutoEditor : public juce::AudioProcessorEditor
{
public:
    using APVTS = juce::AudioProcessorValueTreeState;

    AutoEditor (juce::AudioProcessor& p, APVTS& state, juce::String title, juce::String sub, const UiSpec& spec)
        : AudioProcessorEditor (&p), proc (p), apvts (state), titleText (title), subText (sub), guide (spec.guide)
    {
        int radioId = 2001;
        for (auto* ap : p.getParameters())
        {
            auto* rp = dynamic_cast<juce::RangedAudioParameter*> (ap);
            if (rp == nullptr) continue;

            auto row = std::make_unique<Row>();
            auto unit = rp->getLabel();
            row->label.setText (rp->getName (64) + (unit.isNotEmpty() ? " (" + unit + ")" : ""),
                                juce::dontSendNotification);
            row->label.setJustificationType (juce::Justification::centredLeft);

            const auto tipIt = spec.tips.find (rp->paramID);
            const auto tip = tipIt != spec.tips.end() ? tipIt->second : juce::String();
            row->label.setTooltip (tip);

            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (rp))
            {
                const auto cIt = spec.colours.find (rp->paramID);
                const auto tIt = spec.optionTips.find (rp->paramID);
                juce::StringArray optTips;
                for (int i = 0; i < choice->choices.size(); ++i)
                    optTips.add (tIt != spec.optionTips.end() && i < tIt->second.size() ? tIt->second[i] : tip);
                row->selector = std::make_unique<ui::ChoiceSelector> (
                    *rp, choice->choices, cIt != spec.colours.end() ? cIt->second : std::vector<juce::Colour>{},
                    optTips, radioId++);
                row->control = row->selector.get();
                row->height = 40;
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

        // Panneau supplémentaire (ex. analyseur)
        if (spec.extra)
        {
            extra = spec.extra();
            extraHeight = spec.extraHeight;
            if (extra != nullptr) addAndMakeVisible (*extra);
        }

        // Presets
        presetBox.setTextWhenNothingSelected ("Presets");
        for (int i = 0; i < p.getNumPrograms(); ++i)
            presetBox.addItem (p.getProgramName (i), i + 1);
        presetBox.setTooltip (ui::T ("Points de départ : à affiner à l'oreille selon la source."));
        presetBox.onChange = [this]
        {
            const int id = presetBox.getSelectedId();
            if (id > 0)
            {
                proc.setCurrentProgram (id - 1);
                presetBox.setSelectedId (0, juce::dontSendNotification);
            }
        };
        addAndMakeVisible (presetBox);

        // Guide
        if (! spec.guide.empty())
        {
            guideButton.setTooltip (ui::T ("Affiche l'aide-mémoire des réglages et leur code couleur."));
            guideButton.onClick = [this] { guide.setVisible (! guide.isVisible()); guide.toFront (false); };
            addAndMakeVisible (guideButton);
            addChildComponent (guide);
        }

        // Info-bulles
        helpButton.setTooltip (ui::T ("Active ou désactive ces info-bulles explicatives au survol des paramètres."));
        addAndMakeVisible (helpButton);
        const bool on = (bool) apvts.state.getProperty ("tooltips", false);
        helpButton.setToggleState (on, juce::dontSendNotification);
        helpButton.onClick = [this]
        {
            apvts.state.setProperty ("tooltips", helpButton.getToggleState(), nullptr);
            setTooltips (helpButton.getToggleState());
        };
        setTooltips (on);

        int h = 16 + 36 + 14 + 20 + 16 + 20;
        for (auto& row : rows) h += row->height + 8;
        if (extra != nullptr) h += extraHeight + 10;
        if (! spec.guide.empty()) h = std::max (h, spec.guide.preferredHeight());
        setSize (680, h);
    }

    ~AutoEditor() override = default;

    void paint (juce::Graphics& g) override
    {
        g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        g.drawText (titleText, 16, 14, 220, 30, juce::Justification::centredLeft);
        g.setColour (juce::Colours::grey);
        g.setFont (juce::FontOptions (11.0f));
        g.drawText (subText, 16, getHeight() - 24, getWidth() - 32, 16, juce::Justification::centredLeft);
    }

    void resized() override
    {
        guide.setBounds (getLocalBounds());

        auto r = getLocalBounds().reduced (16);
        auto header = r.removeFromTop (36);
        helpButton.setBounds (header.removeFromRight (120));
        header.removeFromRight (10);
        if (guideButton.isVisible())
        {
            guideButton.setBounds (header.removeFromRight (80).reduced (0, 4));
            header.removeFromRight (10);
        }
        presetBox.setBounds (header.removeFromRight (190).reduced (0, 4));
        r.removeFromTop (14);
        r.removeFromBottom (20);

        for (auto& row : rows)
        {
            auto a = r.removeFromTop (row->height);
            row->label.setBounds (a.removeFromLeft (140));
            row->control->setBounds (a.reduced (0, 4));
            r.removeFromTop (8);
        }

        if (extra != nullptr)
        {
            r.removeFromTop (2);
            extra->setBounds (r.removeFromTop (extraHeight));
        }
    }

private:
    struct Row
    {
        juce::Label label;
        juce::Slider slider;
        juce::ToggleButton toggle;
        std::unique_ptr<ui::ChoiceSelector> selector;
        juce::Component* control = nullptr;
        int height = 34;
        std::unique_ptr<APVTS::SliderAttachment> sliderAtt;
        std::unique_ptr<APVTS::ButtonAttachment> buttonAtt;
    };

    void setTooltips (bool on)
    {
        if (on && tooltipWindow == nullptr)
            tooltipWindow = std::make_unique<juce::TooltipWindow> (this, 350);
        else if (! on)
            tooltipWindow.reset();
    }

    juce::AudioProcessor& proc;
    APVTS& apvts;
    juce::String titleText, subText;
    juce::ToggleButton helpButton { "Info-bulles" };
    juce::TextButton guideButton { "Guide" };
    juce::ComboBox presetBox;
    std::vector<std::unique_ptr<Row>> rows;
    std::unique_ptr<juce::Component> extra;
    int extraHeight = 0;
    ui::GuidePanel guide;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AutoEditor)
};
