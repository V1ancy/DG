#include "PluginEditor.h"

namespace
{
    const juce::String kTooltipsProp { "tooltips" };

    const char* tipIn =
        "Input Trim : gain appliqué avant le traitement (-10 à +10 dB). "
        "Plus le signal entre fort, plus la saturation est sollicitée.";
    const char* tipProc =
        "Process : quantité de traitement (0 à 100 %). "
        "À 0 % le signal passe sans coloration ; plus on monte, plus la saturation et la couleur sont marquées.";
    const char* tipOut =
        "Output Trim : gain de sortie (-6 à +6 dB), appliqué après le traitement.";
    const char* tipBright =
        "Brightness : réglage des filtres internes (passe-haut / passe-bas) autour de la saturation. "
        "Opal = plus sombre et rond, Gold = équilibré, Sapphire = plus brillant et ouvert.";
    const char* tipType =
        "Type : caractère de la saturation. "
        "Luminescent et Iridescent : saturation douce (polynôme / série de sinus). "
        "Radiant : coloration harmonique intermédiaire. "
        "Luster et Dark Essence : saturation exponentielle plus marquée et dense.";
    const char* tipAuto =
        "Auto Gain : compense la variation de niveau due au réglage Process, "
        "pour comparer le son traité et non traité à volume équivalent.";
    const char* tipHelp =
        "Active ou désactive ces info-bulles explicatives au survol des paramètres.";

    void setupLabel (juce::Label& l, const juce::String& text)
    {
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centredLeft);
    }
}

PhoenixAudioProcessorEditor::PhoenixAudioProcessorEditor (PhoenixAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setupLabel (inLabel,     "Input Trim (dB)");
    setupLabel (procLabel,   "Process (%)");
    setupLabel (outLabel,    "Output Trim (dB)");
    setupLabel (brightLabel, "Brightness");
    setupLabel (typeLabel,   "Type");
    setupLabel (autoLabel,   "Auto Gain");

    for (auto* s : { &inSlider, &procSlider, &outSlider })
    {
        s->setSliderStyle (juce::Slider::LinearHorizontal);
        s->setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 22);
    }

    auto fill = [&] (juce::ComboBox& box, const char* id)
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
            box.addItemList (choice->choices, 1);
    };
    fill (brightBox, "brightness");
    fill (typeBox, "type");

    inAtt     = std::make_unique<APVTS::SliderAttachment>   (proc.apvts, "inTrim",     inSlider);
    procAtt   = std::make_unique<APVTS::SliderAttachment>   (proc.apvts, "process",    procSlider);
    outAtt    = std::make_unique<APVTS::SliderAttachment>   (proc.apvts, "outTrim",    outSlider);
    brightAtt = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, "brightness", brightBox);
    typeAtt   = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, "type",       typeBox);
    autoAtt   = std::make_unique<APVTS::ButtonAttachment>   (proc.apvts, "autoGain",   autoButton);

    // Textes d'aide (affichés seulement si l'option est activée)
    inLabel.setTooltip (tipIn);         inSlider.setTooltip (tipIn);
    procLabel.setTooltip (tipProc);     procSlider.setTooltip (tipProc);
    outLabel.setTooltip (tipOut);       outSlider.setTooltip (tipOut);
    brightLabel.setTooltip (tipBright); brightBox.setTooltip (tipBright);
    typeLabel.setTooltip (tipType);     typeBox.setTooltip (tipType);
    autoLabel.setTooltip (tipAuto);     autoButton.setTooltip (tipAuto);
    helpButton.setTooltip (tipHelp);

    for (auto* c : std::initializer_list<juce::Component*> {
            &inLabel, &procLabel, &outLabel, &brightLabel, &typeLabel, &autoLabel,
            &inSlider, &procSlider, &outSlider, &brightBox, &typeBox, &autoButton, &helpButton })
        addAndMakeVisible (c);

    // Option info-bulles : mémorisée dans l'état du plugin (désactivée par défaut)
    const bool on = (bool) proc.apvts.state.getProperty (kTooltipsProp, false);
    helpButton.setToggleState (on, juce::dontSendNotification);
    helpButton.onClick = [this]
    {
        const bool enabled = helpButton.getToggleState();
        proc.apvts.state.setProperty (kTooltipsProp, enabled, nullptr);
        setTooltipsEnabled (enabled);
    };
    setTooltipsEnabled (on);

    setSize (500, 330);
}

PhoenixAudioProcessorEditor::~PhoenixAudioProcessorEditor() = default;

void PhoenixAudioProcessorEditor::setTooltipsEnabled (bool on)
{
    if (on && tooltipWindow == nullptr)
        tooltipWindow = std::make_unique<juce::TooltipWindow> (this, 350);
    else if (! on)
        tooltipWindow.reset();
}

void PhoenixAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("Phoenix", 16, 14, 200, 30, juce::Justification::centredLeft);

    g.setColour (juce::Colours::grey);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("Port VST3 de JClones Phoenix (JSFX, licence MIT)",
                16, getHeight() - 24, getWidth() - 32, 16, juce::Justification::centredLeft);
}

void PhoenixAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (16);
    auto header = r.removeFromTop (36);
    helpButton.setBounds (header.removeFromRight (130));
    r.removeFromTop (10);
    r.removeFromBottom (20);

    auto row = [&r] (juce::Label& l, juce::Component& c)
    {
        auto a = r.removeFromTop (34);
        l.setBounds (a.removeFromLeft (140));
        c.setBounds (a.reduced (0, 4));
        r.removeFromTop (6);
    };

    row (inLabel,     inSlider);
    row (procLabel,   procSlider);
    row (outLabel,    outSlider);
    row (brightLabel, brightBox);
    row (typeLabel,   typeBox);
    row (autoLabel,   autoButton);
}
