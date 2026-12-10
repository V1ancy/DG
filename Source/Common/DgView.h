// Interface commune d'Aura Exciter et Low Bloom, dans le style de Smooth (Dietcoke audio) :
// façade gris chaud, potards anthracite, afficheur sombre encastré, police Inter.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "EffectProcessor.h"
#include "Look.h"

namespace ui
{
inline juce::String num (float v, int decimals, bool plus = false)
{
    if (std::abs (v) < 0.5f * std::pow (10.0f, (float) -decimals)) v = 0.0f;
    auto s = (decimals > 0 ? juce::String (std::abs (v), decimals) : juce::String (juce::roundToInt (std::abs (v)))).replaceCharacter ('.', ',');
    if (v < 0) return T ("\xe2\x88\x92") + s;
    return (plus && v > 0 ? "+" : "") + s;
}

inline void caption (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& text)
{
    g.setColour (sub);
    g.setFont (font (10.0f, 3, 0.14f));
    g.drawText (text, r, juce::Justification::centredLeft);
    const int tw = (int) std::ceil (juce::GlyphArrangement::getStringWidth (font (10.0f, 3, 0.14f), text));
    g.setColour (lineSoft);
    g.drawHorizontalLine (r.getCentreY(), (float) (r.getX() + tw + 10), (float) r.getRight());
}

// Barre de niveau verticale sur l'afficheur (comme les VU de Smooth)
inline void meterBar (juce::Graphics& g, juce::Rectangle<float> r, float db, const juce::String& label, float floorDb = -60.0f)
{
    g.setColour (dispSub);
    g.setFont (font (9.0f, 3, 0.12f));
    g.drawText (label, r.withY (r.getY() - 16).withHeight (12).expanded (14, 0), juce::Justification::centred);
    g.setColour (dispLine);
    g.fillRect (r);
    const float t = juce::jlimit (0.0f, 1.0f, (db - floorDb) / -floorDb);
    auto fill = r.withTop (r.getBottom() - t * r.getHeight()).reduced (1.0f, 0);
    g.setGradientFill (juce::ColourGradient (amber, 0, r.getBottom(), dispInk, 0, r.getY(), false));
    g.fillRect (fill);
    g.setColour (dispSub);
    g.setFont (font (10.0f, 2));
    g.drawText (db < -99 ? T ("\xe2\x88\x92\xe2\x88\x9e") : num (db, 1), r.withY (r.getBottom() + 4).withHeight (14).expanded (14, 0),
                juce::Justification::centred);
}
} // namespace ui

class DgView : public juce::Component, private juce::Timer
{
public:
    static constexpr int baseW = 1120, baseH = 552;

    explicit DgView (EffectProcessor& p) : proc (p), spec (p.uiSpec)
    {
        setLookAndFeel (&lnf);
        auto tip = [this] (const juce::String& id) { auto it = spec.tips.find (id); return it != spec.tips.end() ? it->second : juce::String(); };

        for (auto& k : spec.knobs)
        {
            auto kn = std::make_unique<Knob>();
            kn->id = k.id; kn->title = k.title;
            kn->slider.setRotaryParameters (juce::MathConstants<float>::pi * -0.75f, juce::MathConstants<float>::pi * 0.75f, true);
            kn->slider.setTooltip (tip (k.id));
            kn->slider.setMouseDragSensitivity (220);
            addAndMakeVisible (kn->slider);
            kn->att = std::make_unique<SliderAtt> (proc.apvts, k.id, kn->slider);
            if (auto* prm = proc.apvts.getParameter (k.id))
                kn->slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
            kn->slider.onValueChange = [this] { repaint(); };
            knobs.push_back (std::move (kn));
        }

        // en-tête
        presetBox.addItemList (proc.presetNames(), 1);
        presetBox.setTextWhenNothingSelected ("Presets");
        presetBox.setTooltip (ui::T ("Presets d'usine : points de départ, à affiner à l'oreille. Tips et Bypass sont conservés."));
        presetBox.onChange = [this]
        {
            const int id = presetBox.getSelectedId();
            if (id > 0) proc.setCurrentProgram (id - 1);
            presetBox.setSelectedId (0, juce::dontSendNotification);
        };
        addAndMakeVisible (presetBox);

        for (int s = 0; s < 2; ++s)
        {
            abBtn[s].setButtonText (s == 0 ? "A" : "B");
            abBtn[s].setTooltip (ui::T ("Comparateur A/B : deux mémoires de réglages. Le réglage en cours est mémorisé quand tu bascules."));
            abBtn[s].onClick = [this, s] { proc.selectAB (s); };
            addAndMakeVisible (abBtn[s]);
        }
        copyBtn.setButtonText (ui::T ("A \xe2\x86\x92 B"));
        copyBtn.setTooltip (ui::T ("Copie le réglage en cours dans l'autre mémoire."));
        copyBtn.onClick = [this] { proc.copyToOtherSlot(); };
        addAndMakeVisible (copyBtn);

        bypassBtn.setClickingTogglesState (true);
        bypassBtn.setColour (juce::TextButton::buttonOnColourId, ui::bypassOn);
        bypassBtn.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        bypassBtn.setTooltip (ui::T ("Bypass : signal d'origine, latence compensée et sans clic."));
        addAndMakeVisible (bypassBtn);
        bypassAtt = std::make_unique<ButtonAtt> (proc.apvts, "bypass", bypassBtn);

        tipsBtn.setButtonText ("Tips");
        tipsBtn.setTooltip (ui::T ("Affiche les info-bulles."));
        addAndMakeVisible (tipsBtn);
        tipsAtt = std::make_unique<ButtonAtt> (proc.apvts, "tips", tipsBtn);

        // sélecteur de caractère
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (spec.choiceId)))
            for (int i = 0; i < choice->choices.size(); ++i)
            {
                auto b = std::make_unique<juce::TextButton> (choice->choices[i]);
                b->setTooltip (i < spec.choiceText.size() ? spec.choiceText[i] : juce::String());
                b->onClick = [this, i] { proc.setParam (spec.choiceId, (float) i); };
                addAndMakeVisible (*b);
                choiceBtn.push_back (std::move (b));
            }

        listenBtn.setButtonText (spec.listenText);
        listenBtn.setTooltip (tip ("listen"));
        addAndMakeVisible (listenBtn);
        listenAtt = std::make_unique<ButtonAtt> (proc.apvts, "listen", listenBtn);

        if (spec.display) { display = spec.display(); if (display) addAndMakeVisible (*display); }

        setSize (baseW, baseH);
        startTimerHz (30);
    }

    ~DgView() override
    {
        stopTimer();
        tooltipWindow.reset();
        setLookAndFeel (nullptr);
    }

    void resized() override
    {
        const int hy = 14, hh = 28;
        int x = baseW - 20;
        auto place = [&] (juce::Component& c, int w, int gap) { x -= w; c.setBounds (x, hy, w, hh); x -= gap; };
        place (tipsBtn, 54, 12);
        place (bypassBtn, 78, 22);
        place (copyBtn, 58, 8);
        place (abBtn[1], 32, 6);
        place (abBtn[0], 32, 10);
        place (presetBox, 170, 0);

        knobsPanel   = { 20, 70, 262, 326 };
        displayPanel = { 296, 70, 804, 326 };
        bottomPanel  = { 20, 410, 1080, 122 };
        if (display) display->setBounds (312, 74, 772, 306);   // rangée du titre (boutons) + afficheur

        if (knobs.size() <= 2)
        {
            if (knobs.size() > 0) knobs[0]->slider.setBounds (76, 112, 150, 150);
            if (knobs.size() > 1) knobs[1]->slider.setBounds (151 - 31, 304, 62, 62);
        }
        else
        {
            for (size_t i = 0; i < knobs.size() && i < 4; ++i)
            {
                const int cx = i % 2 == 0 ? 92 : 210, top = i < 2 ? 116 : 254;
                knobs[i]->slider.setBounds (cx - 42, top, 84, 84);
            }
        }

        choiceCol = { 36, 446, 4 * 96, 80 };
        for (size_t i = 0; i < choiceBtn.size(); ++i)
            choiceBtn[i]->setBounds (choiceCol.getX() + (int) i * 112, 466, 106, 28);
        choiceCol.setWidth ((int) choiceBtn.size() * 112 - 6);
        outCol = { 744, 446, 340, 80 };
        listenBtn.setBounds (outCol.getX(), 466, outCol.getWidth(), 26);
    }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        g.setGradientFill (ColourGradient (Colour (0xffdedcd7), 0, 0, Colour (0xffd1cfca), 0, (float) baseH, false));
        g.fillAll();

        // en-tête : nom en capitales espacées, puis la marque
        const auto name = proc.getName().toUpperCase();
        g.setColour (ui::ink);
        g.setFont (ui::font (15.0f, 3, 0.3f));
        g.drawText (name, 20, 14, 300, 28, Justification::centredLeft);
        const int tw = (int) std::ceil (GlyphArrangement::getStringWidth (ui::font (15.0f, 3, 0.3f), name));
        g.setColour (ui::sub);
        g.setFont (ui::font (11.0f, 2));
        g.drawText ("Dietcoke audio", 20 + tw + 8, 15, 120, 28, Justification::centredLeft);
        g.setColour (ui::lineSoft);
        g.drawHorizontalLine (56, 20.0f, (float) baseW - 20.0f);
        g.setColour (Colours::white.withAlpha (0.6f));
        g.drawHorizontalLine (57, 20.0f, (float) baseW - 20.0f);

        drawPanel (g, knobsPanel, spec.knobsTitle);
        if (knobs.size() <= 2)
        {
            if (knobs.size() > 0)
            {
                auto b = knobs[0]->slider.getBounds();
                g.setColour (ui::sub);
                g.setFont (ui::font (10.0f, 3, 0.14f));
                g.drawText (knobs[0]->title, b.getCentreX() - 60, b.getY() - 14, 120, 12, Justification::centred);
                g.setColour (ui::ink);
                g.setFont (ui::font (16.0f, 2));
                g.drawText (valueText (knobs[0]->id), b.getCentreX() - 70, b.getBottom() - 2, 140, 22, Justification::centred);
            }
            if (knobs.size() > 1) drawKnobCaption (g, *knobs[1], 14, 12);
        }
        else
            for (auto& k : knobs) drawKnobCaption (g, *k, 16, 13);

        drawPanel (g, displayPanel, spec.displayTitle);

        drawPanel (g, bottomPanel, spec.bottomTitle);
        ui::caption (g, choiceCol.withHeight (14), spec.choiceTitle);
        const int sel = juce::jlimit (0, juce::jmax (0, spec.choiceText.size() - 1), roundToInt (proc.param (spec.choiceId.toRawUTF8())));
        if (sel < spec.choiceText.size())
        {
            g.setColour (ui::sub);
            g.setFont (ui::font (11.5f, 2));
            g.drawFittedText (spec.choiceText[sel], choiceCol.getX(), 498, 680, 30, Justification::centredLeft, 2, 1.0f);
        }
        ui::caption (g, outCol.withHeight (14), "SORTIE");
    }

    void timerCallback() override
    {
        const int sel = roundToInt (proc.param (spec.choiceId.toRawUTF8()));
        for (size_t i = 0; i < choiceBtn.size(); ++i)
            choiceBtn[i]->setToggleState ((int) i == sel, juce::dontSendNotification);
        abBtn[0].setToggleState (proc.currentAB == 0, juce::dontSendNotification);
        abBtn[1].setToggleState (proc.currentAB == 1, juce::dontSendNotification);

        const bool tips = proc.param ("tips") > 0.5f;
        if (tips && tooltipWindow == nullptr) tooltipWindow = std::make_unique<juce::TooltipWindow> (this, 600);
        else if (! tips && tooltipWindow != nullptr) tooltipWindow.reset();

        if (sel != lastSel) { lastSel = sel; repaint (bottomPanel); }
    }

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    static int roundToInt (float v) { return juce::roundToInt (v); }

    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
        std::unique_ptr<SliderAtt> att;
        juce::String id, title;
    };

    juce::String valueText (const juce::String& id) const
    {
        if (auto* prm = dynamic_cast<juce::RangedAudioParameter*> (proc.apvts.getParameter (id)))
        {
            const float v = prm->convertFrom0to1 (prm->getValue());
            const auto unit = prm->getLabel();
            if (unit == "Hz") return v >= 1000.0f ? ui::num (v / 1000.0f, 2) + " kHz" : ui::num (v, v < 100.0f ? 1 : 0) + " Hz";
            return ui::num (v, 0) + (unit.isNotEmpty() ? " " + unit : juce::String());
        }
        return {};
    }

    void drawKnobCaption (juce::Graphics& g, const Knob& k, int titleGap, int valueSize)
    {
        auto b = k.slider.getBounds();
        g.setColour (ui::sub);
        g.setFont (ui::font (10.0f, 3, 0.14f));
        g.drawText (k.title, b.getCentreX() - 60, b.getY() - titleGap, 120, 12, juce::Justification::centred);
        g.setColour (ui::ink);
        g.setFont (ui::font ((float) valueSize, 2));
        g.drawText (valueText (k.id), b.getCentreX() - 60, b.getBottom() + 2, 120, 18, juce::Justification::centred);
    }

    void drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title)
    {
        auto rf = r.toFloat();
        g.setColour (ui::faceHi.withAlpha (0.55f));
        g.fillRoundedRectangle (rf, 5.0f);
        g.setColour (ui::line.withAlpha (0.75f));
        g.drawRoundedRectangle (rf.reduced (0.5f), 5.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.6f));
        g.drawLine (rf.getX() + 5.0f, rf.getY() + 1.5f, rf.getRight() - 5.0f, rf.getY() + 1.5f, 1.0f);
        g.setColour (ui::ink);
        g.setFont (ui::font (12.0f, 3, 0.22f));
        g.drawText (title, r.getX() + 16, r.getY() + 10, 300, 16, juce::Justification::centredLeft);
    }

    EffectProcessor& proc;
    const UiSpec& spec;
    HardwareLookAndFeel lnf;

    std::vector<std::unique_ptr<Knob>> knobs;
    juce::ComboBox presetBox;
    juce::TextButton abBtn[2], copyBtn, bypassBtn { "Bypass" };
    std::vector<std::unique_ptr<juce::TextButton>> choiceBtn;
    juce::ToggleButton tipsBtn, listenBtn;
    std::unique_ptr<ButtonAtt> tipsAtt, bypassAtt, listenAtt;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;
    std::unique_ptr<juce::Component> display;

    juce::Rectangle<int> knobsPanel, displayPanel, bottomPanel, choiceCol, outCol;
    int lastSel = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DgView)
};

// Fenêtre redimensionnable : garde les proportions et met la vue à l'échelle
class DgEditor : public juce::AudioProcessorEditor
{
public:
    explicit DgEditor (EffectProcessor& p) : AudioProcessorEditor (&p), proc (p), view (p)
    {
        const float scale = juce::jlimit (0.6f, 1.6f, proc.uiScale);
        addAndMakeVisible (view);
        setResizable (true, true);
        setResizeLimits ((int) (DgView::baseW * 0.6f), (int) (DgView::baseH * 0.6f),
                         (int) (DgView::baseW * 1.6f), (int) (DgView::baseH * 1.6f));
        if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) DgView::baseW / DgView::baseH);
        setSize ((int) std::round (DgView::baseW * scale), (int) std::round (DgView::baseH * scale));
        ready = true;
    }

    void resized() override
    {
        const float s = (float) getWidth() / (float) DgView::baseW;
        view.setTransform (juce::AffineTransform::scale (s));
        if (ready) proc.uiScale = s;
    }

    bool ready = false;
    EffectProcessor& proc;
    DgView view;
};

inline juce::AudioProcessorEditor* EffectProcessor::createEditor() { return new DgEditor (*this); }
