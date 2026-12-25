// Interface d'Aura Exciter et de Low Bloom, style « bain de couleur » (Dietcoke audio) : une couleur par plugin,
// potards anthracite, arc blanc, panneaux translucides. Phoenix et Phoenix II gardent la leur (DgView.h, Phoenix2View.h).
// Chaque plugin définit WASH_THEME avant d'inclure ce fichier.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "EffectProcessor.h"
#include "Wash.h"

struct WashLayout
{
    int w = 660, h = 470;
    juce::String name;                                 // tel qu'écrit sur la façade
    struct Knob { int x, y, r; };
    std::vector<Knob> knobs;                           // dans l'ordre de UiSpec::knobs
    juce::Rectangle<int> display;                      // encart de droite (dessiné par UiSpec::display)
};

class WashView : public juce::Component, private juce::Timer
{
public:
    WashView (DgProcessor& p, WashLayout l) : layout (std::move (l)), proc (p), spec (p.uiSpec)
    {
        setLookAndFeel (&lnf);
        setOpaque (true);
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
            abBtn[s].setButtonText (s == 0 ? "a" : "b");
            abBtn[s].setTooltip (ui::T ("Comparateur A/B : deux mémoires de réglages. Le réglage en cours est mémorisé quand tu bascules."));
            abBtn[s].onClick = [this, s] { proc.selectAB (s); };
            addAndMakeVisible (abBtn[s]);
        }
        copyBtn.setButtonText (ui::T ("a → b"));
        copyBtn.setTooltip (ui::T ("Copie le réglage en cours dans l'autre mémoire."));
        copyBtn.onClick = [this] { proc.copyToOtherSlot(); };
        addAndMakeVisible (copyBtn);

        bypassBtn.setClickingTogglesState (true);
        bypassBtn.setColour (juce::TextButton::buttonOnColourId, ui::deep);
        bypassBtn.setTooltip (ui::T ("Bypass : signal d'origine, latence compensée et sans clic."));
        addAndMakeVisible (bypassBtn);
        bypassAtt = std::make_unique<ButtonAtt> (proc.apvts, "bypass", bypassBtn);

        tipsBtn.setTooltip (ui::T ("Affiche les info-bulles."));
        addAndMakeVisible (tipsBtn);
        tipsAtt = std::make_unique<ButtonAtt> (proc.apvts, "tips", tipsBtn);

        // caractère, et écoute de ce qui est ajouté
        if (auto* choice = hasChoice() ? dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (spec.choices.front().id)) : nullptr)
            for (int i = 0; i < choice->choices.size(); ++i)
            {
                auto b = std::make_unique<juce::TextButton> (choice->choices[i].toLowerCase());
                b->setTooltip (spec.choices.front().text[i]);
                b->onClick = [this, i] { proc.setParam (spec.choices.front().id, (float) i); };
                addAndMakeVisible (*b);
                choiceBtns.push_back (std::move (b));
            }
        toggleBtn.setButtonText (spec.toggleText);
        toggleBtn.setTooltip (tip (spec.toggleId));
        addAndMakeVisible (toggleBtn);
        toggleAtt = std::make_unique<ButtonAtt> (proc.apvts, spec.toggleId, toggleBtn);

        display = spec.display();
        addAndMakeVisible (*display);

        setSize (layout.w, layout.h);
        timerCallback();
        startTimerHz (30);
    }

    ~WashView() override
    {
        stopTimer();
        tooltipWindow.reset();
        setLookAndFeel (nullptr);
    }

    void resized() override
    {
        ui::placeTopBar (layout.w, { &abBtn[0], &abBtn[1], &copyBtn }, &presetBox, { &bypassBtn, &tipsBtn });
        for (size_t i = 0; i < knobs.size(); ++i) ui::placeKnob (knobs[i]->slider, layout.knobs[i].x, layout.knobs[i].y, layout.knobs[i].r);
        display->setBounds (layout.display);
        ui::Buttons bs;
        for (auto& b : choiceBtns) bs.push_back (b.get());
        if (! bs.empty()) choiceTrack = ui::placeSegment (bs, 26, 422);
        toggleTrack = ui::placeSegment ({ &toggleBtn }, layout.display.getX(), 422);
    }

    void paint (juce::Graphics& g) override
    {
        ui::drawBackground (g, getLocalBounds().toFloat());
        ui::wordmark (g, layout.name);
        for (auto& k : knobs) ui::knobCaption (g, k->slider, k->title, valueText (k->id));
        if (hasChoice()) ui::segment (g, choiceTrack, spec.choices.front().title);
        ui::segment (g, toggleTrack, spec.toggleTitle, false);
    }

    const WashLayout layout;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
        std::unique_ptr<SliderAtt> att;
        juce::String id, title;
    };

    bool hasChoice() const { return ! spec.choices.empty(); }

    void timerCallback() override
    {
        const int sel = hasChoice() ? juce::roundToInt (proc.param (spec.choices.front().id.toRawUTF8())) : 0;
        for (size_t i = 0; i < choiceBtns.size(); ++i) choiceBtns[i]->setToggleState ((int) i == sel, juce::dontSendNotification);
        for (int s = 0; s < 2; ++s) abBtn[s].setToggleState (proc.currentAB == s, juce::dontSendNotification);

        const bool tips = proc.param ("tips") > 0.5f;
        if (tips && tooltipWindow == nullptr) tooltipWindow = std::make_unique<juce::TooltipWindow> (this, 600);
        else if (! tips && tooltipWindow != nullptr) tooltipWindow.reset();
    }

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

    DgProcessor& proc;
    const UiSpec& spec;
    WashLookAndFeel lnf;
    std::vector<std::unique_ptr<Knob>> knobs;
    juce::ComboBox presetBox;
    juce::TextButton abBtn[2], copyBtn, bypassBtn { "bypass" };
    std::vector<std::unique_ptr<juce::TextButton>> choiceBtns;
    juce::ToggleButton tipsBtn { "tips" }, toggleBtn;
    std::unique_ptr<ButtonAtt> tipsAtt, bypassAtt, toggleAtt;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;
    std::unique_ptr<juce::Component> display;
    juce::Rectangle<int> choiceTrack, toggleTrack;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WashView)
};

// Fenêtre redimensionnable : garde les proportions et met la vue à l'échelle
class WashEditor : public juce::AudioProcessorEditor
{
public:
    WashEditor (DgProcessor& p, WashLayout l) : AudioProcessorEditor (&p), proc (p), view (p, std::move (l))
    {
        const float scale = juce::jlimit (0.6f, 1.6f, proc.uiScale), w = (float) view.layout.w, h = (float) view.layout.h;
        addAndMakeVisible (view);
        setResizable (true, true);
        setResizeLimits ((int) (w * 0.6f), (int) (h * 0.6f), (int) (w * 1.6f), (int) (h * 1.6f));
        if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) w / h);
        setSize ((int) std::round (w * scale), (int) std::round (h * scale));
        ready = true;
    }

    void resized() override
    {
        const float s = (float) getWidth() / (float) view.layout.w;
        view.setTransform (juce::AffineTransform::scale (s));
        if (ready) proc.uiScale = s;
    }

    bool ready = false;
    DgProcessor& proc;
    WashView view;
};

inline juce::AudioProcessorEditor* DgProcessor::createEditor() { return nullptr; }   // chaque plugin fournit sa façade
