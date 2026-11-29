#pragma once
#include "PluginProcessor.h"

// Code couleur partagé par les boutons et le guide
namespace PhoenixColours
{
    // Brightness : du plus sombre au plus clair
    inline const juce::Colour brightness[3] = {
        juce::Colour (0xffa0673f),   // Opal     : sombre
        juce::Colour (0xffd8ad3c),   // Gold     : équilibré
        juce::Colour (0xff86c1ec) }; // Sapphire : clair

    // Type : une couleur par caractère
    inline const juce::Colour type[5] = {
        juce::Colour (0xfff0df7a),   // Luminescent  : clair, ouvert
        juce::Colour (0xfff09a4a),   // Iridescent   : clair, le plus saturé
        juce::Colour (0xff8fc28a),   // Radiant      : propre, centré
        juce::Colour (0xffa99bc4),   // Luster       : discret
        juce::Colour (0xffa8434f) }; // Dark Essence : sombre, chaud

    inline juce::Colour textOn (juce::Colour c)
    {
        return c.getPerceivedBrightness() > 0.55f ? juce::Colours::black : juce::Colours::white;
    }
}

// Sélecteur à boutons (un clic = un mode), lié à un paramètre « choix ».
// Chaque bouton a sa couleur : atténuée quand il est inactif, pleine quand il est choisi.
class ChoiceSelector : public juce::Component
{
public:
    ChoiceSelector (juce::RangedAudioParameter& p, const juce::StringArray& names,
                    const juce::Colour* colours, const juce::StringArray& tips, int radioId)
        : attachment (p, [this] (float v) { setSelected (juce::roundToInt (v)); })
    {
        for (int i = 0; i < names.size(); ++i)
        {
            const auto c = colours[i];
            auto b = std::make_unique<juce::TextButton> (names[i]);
            b->setClickingTogglesState (true);
            b->setRadioGroupId (radioId);
            b->setTooltip (tips[i]);
            b->setColour (juce::TextButton::buttonColourId,   c.withAlpha (0.22f));
            b->setColour (juce::TextButton::textColourOffId,  c.brighter (0.3f));
            b->setColour (juce::TextButton::buttonOnColourId, c);
            b->setColour (juce::TextButton::textColourOnId,   PhoenixColours::textOn (c));
            int edges = 0;
            if (i > 0)                edges |= juce::Button::ConnectedOnLeft;
            if (i < names.size() - 1) edges |= juce::Button::ConnectedOnRight;
            b->setConnectedEdges (edges);
            b->onClick = [this, i]
            {
                if (buttons[(size_t) i]->getToggleState())
                    attachment.setValueAsCompleteGesture ((float) i);
            };
            addAndMakeVisible (*b);
            buttons.push_back (std::move (b));
        }
        attachment.sendInitialUpdate();
    }

    void resized() override
    {
        auto r = getLocalBounds();
        const int n = (int) buttons.size();
        for (int i = 0; i < n; ++i)
            buttons[(size_t) i]->setBounds (r.getX() + r.getWidth() * i / n, r.getY(),
                                            r.getWidth() * (i + 1) / n - r.getWidth() * i / n, r.getHeight());
    }

private:
    void setSelected (int idx)
    {
        for (int i = 0; i < (int) buttons.size(); ++i)
            buttons[(size_t) i]->setToggleState (i == idx, juce::dontSendNotification);
    }

    std::vector<std::unique_ptr<juce::TextButton>> buttons;
    juce::ParameterAttachment attachment;   // déclaré en dernier : détruit en premier
};

// Aide-mémoire affiché par-dessus l'interface (bouton « Guide »)
class GuidePanel : public juce::Component
{
public:
    GuidePanel();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override { setVisible (false); }

private:
    juce::TextButton closeButton { "Fermer" };
};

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
    juce::TextButton guideButton { "Guide" };
    juce::ComboBox presetBox;

    juce::Label inLabel, procLabel, outLabel, brightLabel, typeLabel, autoLabel;
    juce::Slider inSlider, procSlider, outSlider;
    std::unique_ptr<ChoiceSelector> brightSel, typeSel;
    juce::ToggleButton autoButton;

    std::unique_ptr<APVTS::SliderAttachment> inAtt, procAtt, outAtt;
    std::unique_ptr<APVTS::ButtonAttachment> autoAtt;

    GuidePanel guide;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PhoenixAudioProcessorEditor)
};
