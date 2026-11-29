#include "PluginEditor.h"

namespace
{
    // Les sources sont en UTF-8 : sans conversion explicite, JUCE affiche mal les accents
    juce::String T (const char* s) { return juce::String::fromUTF8 (s); }

    const juce::String kTooltipsProp { "tooltips" };

    const juce::String tipIn = T (
        "Input Trim : gain appliqué avant le traitement (-10 à +10 dB). "
        "Plus le signal entre fort, plus la saturation est sollicitée.");
    const juce::String tipProc = T (
        "Process : quantité de traitement (0 à 100 %). "
        "À 0 % le signal passe sans coloration ; plus on monte, plus la couleur et la saturation sont marquées.");
    const juce::String tipOut = T (
        "Output Trim : gain de sortie (-6 à +6 dB), appliqué après le traitement. "
        "Sert aussi à égaliser le volume entre les modes, qui ne sortent pas tous au même niveau.");
    const juce::String tipBright = T (
        "Brightness : balance sombre / clair, dans tous les types. "
        "Opal = sombre, Gold = équilibré, Sapphire = clair (environ 3 à 5 dB d'aigus en plus qu'Opal).");
    const juce::String tipType = T (
        "Type : caractère du traitement. Ouvre le Guide pour le détail de chaque mode.");
    const juce::String tipAuto = T (
        "Auto Gain : compense la montée de volume due au réglage Process. "
        "Il ne gomme pas les écarts de volume entre les types.");
    const juce::String tipHelp = T (
        "Active ou désactive ces info-bulles explicatives au survol des paramètres.");

    const juce::StringArray brightTips {
        T ("Opal : sombre. Aigus en retrait, graves mis en avant. C'est aussi le réglage qui sature le plus."),
        T ("Gold : équilibré. Graves et aigus relevés à peu près autant."),
        T ("Sapphire : clair. Le plus d'aigus et d'air, le moins de saturation.") };

    const juce::StringArray typeTips {
        T ("Luminescent : clair et ouvert. Relève graves et aigus, saturation douce qui monte vite si on pousse."),
        T ("Iridescent : clair, le plus coloré. Proche de Luminescent, mais c'est le mode qui sature le plus."),
        T ("Radiant : propre et centré. Graves légèrement relevés, aigus neutres, très peu de distorsion."),
        T ("Luster : le plus discret. Presque aucun changement de volume ni de graves, aigus un peu adoucis."),
        T ("Dark Essence : sombre et chaud. Graves relevés, aigus en retrait (surtout en Opal).") };

    void setupLabel (juce::Label& l, const juce::String& text)
    {
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centredLeft);
    }

    // Contenu du guide : caractère mesuré + suggestion d'usage
    struct GuideRow { const char* name; const char* character; const char* useFor; };

    const GuideRow kTypeRows[5] = {
        { "Luminescent",  "Clair, ouvert - graves +5 dB, aigus +4 dB",          "Voix, guitares, pistes à éclaircir" },
        { "Iridescent",   "Clair, le plus saturé quand on pousse",              "Basse, batterie, saturation franche" },
        { "Radiant",      "Propre, centré - graves +3 dB, aigus neutres",       "Pistes à garder naturelles, batterie" },
        { "Luster",       "Le plus discret - aigus légèrement adoucis",         "Bus, colle légère, acoustique" },
        { "Dark Essence", "Sombre, chaud - graves +4 dB, aigus en retrait",     "Master, mix trop brillant" } };

    const GuideRow kBrightRows[3] = {
        { "Opal",     "Sombre - aigus en retrait, sature le plus",  "" },
        { "Gold",     "Équilibré",                                  "" },
        { "Sapphire", "Clair - 3 à 5 dB d'aigus en plus qu'Opal",   "" } };
}

// ============================================================================
GuidePanel::GuidePanel()
{
    closeButton.onClick = [this] { setVisible (false); };
    addAndMakeVisible (closeButton);
}

void GuidePanel::resized()
{
    closeButton.setBounds (getWidth() - 96, 12, 80, 26);
}

void GuidePanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff181818));

    auto r = getLocalBounds().reduced (16, 12);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText (T ("Guide des modes"), r.removeFromTop (28), juce::Justification::centredLeft);
    r.removeFromTop (6);

    const int nameW = 110, charW = 270;

    auto drawRow = [&] (juce::Rectangle<int> row, juce::Colour c, const GuideRow& d)
    {
        auto chip = row.removeFromLeft (nameW).reduced (0, 3);
        g.setColour (c);
        g.fillRoundedRectangle (chip.toFloat(), 4.0f);
        g.setColour (PhoenixColours::textOn (c));
        g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        g.drawText (T (d.name), chip, juce::Justification::centred);

        row.removeFromLeft (10);
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (12.5f));
        g.drawText (T (d.character), row.removeFromLeft (charW), juce::Justification::centredLeft);
        g.setColour (juce::Colours::lightgrey);
        g.drawText (T (d.useFor), row, juce::Justification::centredLeft);
    };

    auto heading = [&] (const char* left, const char* mid, const char* right)
    {
        auto h = r.removeFromTop (18);
        g.setColour (juce::Colours::grey);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.drawText (T (left), h.removeFromLeft (nameW), juce::Justification::centredLeft);
        h.removeFromLeft (10);
        g.drawText (T (mid), h.removeFromLeft (charW), juce::Justification::centredLeft);
        g.drawText (T (right), h, juce::Justification::centredLeft);
    };

    heading ("TYPE", "CARACTÈRE (mesuré)", "POUR QUOI (suggestion)");
    for (int i = 0; i < 5; ++i)
        drawRow (r.removeFromTop (28), PhoenixColours::type[i], kTypeRows[i]);

    r.removeFromTop (10);
    heading ("BRIGHTNESS", "EFFET", "");
    for (int i = 0; i < 3; ++i)
        drawRow (r.removeFromTop (26), PhoenixColours::brightness[i], kBrightRows[i]);

    r.removeFromTop (8);
    g.setColour (juce::Colours::grey);
    g.setFont (juce::FontOptions (11.0f));
    g.drawFittedText (T ("Mesures : Process 60 %, Gold, Auto Gain. Les types ne sortent pas au même volume : "
                         "compare-les en ajustant Output Trim. Clic n'importe où pour fermer."),
                      r, juce::Justification::topLeft, 2);
}

// ============================================================================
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

    auto makeSelector = [this] (const char* id, const juce::Colour* colours,
                                const juce::StringArray& tips, int radioId)
    {
        auto* choice = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id));
        jassert (choice != nullptr);
        return std::make_unique<ChoiceSelector> (*choice, choice->choices, colours, tips, radioId);
    };
    brightSel = makeSelector ("brightness", PhoenixColours::brightness, brightTips, 1001);
    typeSel   = makeSelector ("type",       PhoenixColours::type,       typeTips,   1002);

    inAtt   = std::make_unique<APVTS::SliderAttachment> (proc.apvts, "inTrim",   inSlider);
    procAtt = std::make_unique<APVTS::SliderAttachment> (proc.apvts, "process",  procSlider);
    outAtt  = std::make_unique<APVTS::SliderAttachment> (proc.apvts, "outTrim",  outSlider);
    autoAtt = std::make_unique<APVTS::ButtonAttachment> (proc.apvts, "autoGain", autoButton);

    // Textes d'aide (affichés seulement si l'option est activée)
    inLabel.setTooltip (tipIn);         inSlider.setTooltip (tipIn);
    procLabel.setTooltip (tipProc);     procSlider.setTooltip (tipProc);
    outLabel.setTooltip (tipOut);       outSlider.setTooltip (tipOut);
    brightLabel.setTooltip (tipBright);
    typeLabel.setTooltip (tipType);
    autoLabel.setTooltip (tipAuto);     autoButton.setTooltip (tipAuto);
    helpButton.setTooltip (tipHelp);
    guideButton.setTooltip (T ("Affiche l'aide-mémoire des modes et leur code couleur."));

    for (auto* c : std::initializer_list<juce::Component*> {
            &inLabel, &procLabel, &outLabel, &brightLabel, &typeLabel, &autoLabel,
            &inSlider, &procSlider, &outSlider, brightSel.get(), typeSel.get(), &autoButton,
            &helpButton, &guideButton, &presetBox })
        addAndMakeVisible (c);

    // Guide : par-dessus tout, masqué par défaut
    addChildComponent (guide);
    guideButton.onClick = [this] { guide.setVisible (! guide.isVisible()); guide.toFront (false); };

    // Presets (points de départ) : ils pilotent les paramètres, puis le menu revient sur « Presets »
    presetBox.setTextWhenNothingSelected ("Presets");
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setTooltip (T ("Points de départ : chaque preset règle Process, Brightness, Type et Auto Gain. "
                             "À affiner à l'oreille selon la source."));
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0)
        {
            proc.setCurrentProgram (id - 1);
            presetBox.setSelectedId (0, juce::dontSendNotification);
        }
    };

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

    setSize (680, 400);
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
    guide.setBounds (getLocalBounds());

    auto r = getLocalBounds().reduced (16);
    auto header = r.removeFromTop (36);
    helpButton.setBounds (header.removeFromRight (120));
    header.removeFromRight (10);
    guideButton.setBounds (header.removeFromRight (80).reduced (0, 4));
    header.removeFromRight (10);
    presetBox.setBounds (header.removeFromRight (190).reduced (0, 4));
    r.removeFromTop (14);
    r.removeFromBottom (20);

    auto row = [&r] (juce::Label& l, juce::Component& c, int h)
    {
        auto a = r.removeFromTop (h);
        l.setBounds (a.removeFromLeft (140));
        c.setBounds (a.reduced (0, 4));
        r.removeFromTop (8);
    };

    row (inLabel,     inSlider,   34);
    row (procLabel,   procSlider, 34);
    row (outLabel,    outSlider,  34);
    row (brightLabel, *brightSel, 40);
    row (typeLabel,   *typeSel,   40);
    row (autoLabel,   autoButton, 34);
}
