// Interface de Phoenix II, d'après celle de JClones_Phoenix.jsfx (Copyright (c) JClones, licence MIT) :
// même disposition, même modèle de potard, rendu lisse en pleine résolution.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Common/EffectProcessor.h"
#include "../Common/Look.h"

namespace px2
{
using juce::Colour;
const Colour text (0xff282828), selected (0xff293f59), teal (0xff24797d), box (0xff111111);
constexpr int baseW = 830, baseH = 328, top = 34;     // grille d'origine : caractères de 10 x 20
constexpr float knobRadius = 43.0f;
inline int col (int c) { return (c + 3) * 10; }
inline int row (int r) { return top + (r + 1) * 20; }
inline juce::Point<float> knobCentre (int i) { return { 85.0f + 140.0f * (float) i, (float) top + 110.0f }; }

inline juce::Font mono (float h = 18.0f)
{
   #if JUCE_LINUX
    const char* name = "Liberation Mono";
   #else
    const char* name = "Courier New";
   #endif
    return juce::Font (juce::FontOptions (name, h, juce::Font::bold));
}

// Un caractère par case de 10 pixels, comme sur l'original
inline void drawGrid (juce::Graphics& g, const juce::String& s, int x, int y, Colour c)
{
    g.setColour (c);
    g.setFont (mono());
    for (int i = 0; i < s.length(); ++i)
        g.drawText (s.substring (i, i + 1), x + i * 10 - 3, y, 16, 20, juce::Justification::centred, false);
}

// ---- modèle du potard : deux profils cubiques et un éclairage direct
struct KnobModel
{
    struct Profile { double value, slope; };
    static Profile eval (const double* base, double axis, double scale)
    {
        const double u = std::min (1.0, std::abs (axis)) * 7.0;
        const int seg = std::min (6, (int) u);
        const double t = u - seg, *k = base + seg * 4;
        return { (((k[0] * t + k[1]) * t + k[2]) * t + k[3]) * scale,
                 ((3 * k[0] * t + 2 * k[1]) * t + k[2]) * 7.0 * scale * (axis > 0 ? 1.0 : axis < 0 ? -1.0 : 0.0) };
    }

    static void normal (double x, double y, double& nx, double& ny, double& nz)
    {
        static const double side[28] = {
            0.039054,-0.11498,0,0.7, 0.110496,-0.216994,-0.112798,0.624074, 0.038301,-0.034447,-0.215299,0.404778,
            0.047176,-0.019036,-0.169289,0.193333, 0.004788,0.018118,-0.065831,0.052185, 0.003286,0.002688,-0.015233,0.009259, 0,0,0,0 };
        static const double topP[28] = {
            0.006552,-0.017479,0,0.562149, 0.003574,-0.013791,-0.015302,0.551222, 0.000953,-0.012273,-0.032162,0.525704,
            0.008438,-0.025294,-0.053848,0.482222, -0.005303,-0.00539,-0.079122,0.411519, -0.002771,-0.020158,-0.105811,0.321704,
            0.00641,-0.044932,-0.154441,0.192963 };
        constexpr double join = 0.12, edge = 0.1;
        const auto a = eval (side, x, 1.0), b = eval (topP, y, 0.98);
        const double diff = a.value - b.value, q = std::max (0.0, join - std::abs (diff));
        const double relief = std::min (a.value, b.value) - q * q / (4 * join);
        const double w = juce::jlimit (0.0, 1.0, 0.5 - diff / (2 * join));
        double dx = relief > 0 ? w * a.slope : 0.0, dy = relief > 0 ? (1 - w) * b.slope : 0.0;
        const double r = std::sqrt (x * x + y * y);
        if (r > 1 - edge)
        {
            const double t = juce::jlimit (0.0, 1.0, (1 - r) / edge), blend = t * t * (3 - 2 * t), radial = r - (1 - edge);
            const double slope = -radial / std::sqrt (std::max (1.0e-16, edge * edge - radial * radial))
                                 - std::max (0.0, relief) * 6 * t * (1 - t) / edge;
            dx = dx * blend + slope * x / r; dy = dy * blend + slope * y / r;
        }
        const double len = std::sqrt (dx * dx + dy * dy + 1);
        nx = -dx / len; ny = -dy / len; nz = 1 / len;
    }

    static juce::uint8 toByte (double v)
    {
        v = juce::jlimit (0.0, 1.0, v);
        return (juce::uint8) std::floor (255 * (v <= 0.0031308 ? v * 12.92 : 1.055 * std::pow (v, 1 / 2.4) - 0.055) + 0.5);
    }

    // position 0..1 ; image carrée de size pixels, le potard en occupe tout le diamètre (moins 2 px)
    static juce::Image render (double position, int size)
    {
        juce::Image img (juce::Image::ARGB, size, size, true);
        juce::Image::BitmapData px (img, juce::Image::BitmapData::writeOnly);
        constexpr double R = 28.6, sweep = 4.712389, start = 2.352368, markR = 19.140743, dotR = 4.652;
        constexpr double L[3] = { -0.061805, -0.529513, 0.846048 }, F[3] = { 0.819705, -0.102463, 0.563547 };
        const double unit = R / (size * 0.5 - 1.0), delta = sweep * (position - 0.5), co = std::cos (delta), si = std::sin (delta);
        auto rot = [&] (const double* v, double* o) { o[0] = co * v[0] + si * v[1]; o[1] = -si * v[0] + co * v[1]; o[2] = v[2]; };
        auto half = [&] (const double* v, double* o)
        {
            const double len = std::sqrt (v[0] * v[0] + v[1] * v[1] + (v[2] + 1) * (v[2] + 1)), h[3] = { v[0] / len, v[1] / len, (v[2] + 1) / len };
            rot (h, o);
        };
        double l[3], h[3], f[3];
        rot (L, l); half (L, h); half (F, f);
        const double ang = start + sweep * position, mx = markR * std::cos (ang), my = markR * std::sin (ang);

        for (int j = 0; j < size; ++j)
            for (int i = 0; i < size; ++i)
            {
                double x = (i + 0.5 - size * 0.5) * unit, y = (j + 0.5 - size * 0.5) * unit;
                const double dist = std::sqrt (x * x + y * y), alpha = juce::jlimit (0.0, 1.0, (R - dist) / unit + 0.5);
                if (alpha <= 0) continue;
                if (dist > R * 0.999) { x *= R * 0.999 / dist; y *= R * 0.999 / dist; }
                const double cx = co * x + si * y, cy = -si * x + co * y;
                double nx, ny, nz;
                normal (cx / R, -cy / R, nx, ny, nz);
                ny = -ny;
                const double diffuse = (0.15 + 0.85 * std::max (0.0, nx * l[0] + ny * l[1] + nz * l[2])) * 0.87;
                const double spec = 1.44 * (0.3 * std::pow (std::max (0.0, nx * h[0] + ny * h[1] + nz * h[2]), 77.0)
                                            + 0.1 * std::pow (std::max (0.0, nx * f[0] + ny * f[1] + nz * f[2]), 38.5));
                const double white = juce::jlimit (0.0, 1.0, (dotR - std::hypot (x - mx, y - my)) / unit + 0.5);
                auto mix = [&] (double c) { return toByte (std::min (1.0, c * diffuse + spec) * (1 - white) + white); };
                px.setPixelColour (i, j, Colour (mix (0.001), mix (0.29), mix (0.245), (float) alpha));
            }
        return img;
    }
};

// Fond gris et ombres douces, calculés une fois à demi-résolution
inline juce::Image makeBackground()
{
    juce::Image img (juce::Image::RGB, baseW / 2, baseH / 2, false);
    juce::Image::BitmapData px (img, juce::Image::BitmapData::writeOnly);
    for (int j = 0; j < img.getHeight(); ++j)
        for (int i = 0; i < img.getWidth(); ++i)
        {
            double tr = 1.0;
            for (int k = 0; k < 5; ++k)
            {
                const auto c = knobCentre (k);
                const double x = (2 * i + 1 - c.x) / 43.0, y = (2 * j + 1 - c.y) / 43.0;
                const double radial = std::hypot (x, y), cast = std::max (0.0, std::hypot (x - 0.035, y - 0.14) - 1) / 0.30;
                const double contact = (radial - 1) / 0.12, down = juce::jlimit (0.15, 1.0, (y * 4.3 + 2) / 6);
                tr *= 1 - 0.13 * std::exp (-0.5 * cast * cast) * down - 0.020 * std::exp (-0.5 * contact * contact);
            }
            const auto v = (juce::uint8) juce::roundToInt (132.0 * tr);
            px.setPixelColour (i, j, Colour (v, v, v));
        }
    return img;
}

// Texte cliquable : bleu quand il est choisi ; « [x] » devant si c'est une case à cocher
class TextButton : public juce::Button
{
public:
    explicit TextButton (const juce::String& t, bool checkBox = false) : juce::Button (t), check (checkBox)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setTitle (t);
    }
    juce::String shown() const { return check ? (getToggleState() ? "[x] " : "[ ] ") + getName() : getName(); }
    void place (int x, int y) { setBounds (x, y, (getName().length() + (check ? 4 : 0)) * 10, 20); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        drawGrid (g, shown(), 0, 0, getToggleState() ? selected : over ? juce::Colours::black : px2::text);
    }
private:
    bool check;
};

// Potard ou case de valeur : même glisser vertical, Maj pour aller doucement, double-clic pour la valeur par défaut
class Control : public juce::Slider
{
public:
    Control (bool isKnob) : juce::Slider (juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox), knob (isKnob)
    {
        setMouseDragSensitivity (220);
        setVelocityModeParameters (1.0, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
    }
    std::function<double (double)> toAngle;               // position affichée (0..1) à partir de la position du réglage
    std::function<juce::String()> valueText;
    std::function<void()> onMenu;                         // case de choix : ouvre un menu

    bool hitTest (int x, int y) override
    {
        return ! knob || std::hypot (x - getWidth() * 0.5, y - getHeight() * 0.5) <= getWidth() * 0.5;
    }
    void mouseDown (const juce::MouseEvent& e) override { if (onMenu) onMenu(); else juce::Slider::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (! onMenu) juce::Slider::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override   { if (! onMenu) juce::Slider::mouseUp (e); }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (! onMenu) juce::Slider::mouseDoubleClick (e); }

    void paint (juce::Graphics& g) override
    {
        if (! knob)
        {
            g.fillAll (box);
            const auto s = valueText ? valueText() : juce::String();
            drawGrid (g, s, (getWidth() - s.length() * 10) / 2, (getHeight() - 20) / 2, juce::Colours::white);
            return;
        }
        double pos = valueToProportionOfLength (getValue());
        if (toAngle) pos = toAngle (pos);
        const float scale = juce::jmax (1.0f, (float) g.getInternalContext().getPhysicalPixelScaleFactor());
        const int size = juce::roundToInt ((float) getWidth() * scale);
        if (size != cache.getWidth() || std::abs (pos - cachePos) > 1.0e-6) { cache = KnobModel::render (pos, size); cachePos = pos; }
        g.drawImage (cache, getLocalBounds().toFloat());
    }

private:
    bool knob;
    juce::Image cache;
    double cachePos = -1.0;
};

class View : public juce::Component, private juce::Timer
{
public:
    explicit View (DgProcessor& p) : proc (p), background (makeBackground())
    {
        setLookAndFeel (&lnf);
        static const char* ids[6] = { "inTrim", "process", "outTrim", "brightness", "type" };
        auto tip = [this] (const juce::String& id) { auto it = proc.uiSpec.tips.find (id); return it != proc.uiSpec.tips.end() ? it->second : juce::String(); };

        for (int i = 0; i < 10; ++i)          // 0-4 potards, 5-9 leurs valeurs
        {
            const int k = i % 5;
            const juce::String id (ids[k]);
            auto c = std::make_unique<Control> (i < 5);
            auto* prm = proc.apvts.getParameter (id);
            c->setTitle (prm->getName (40));
            c->setTooltip (tip (id));
            c->valueText = [prm, k]
            {
                const float v = prm->convertFrom0to1 (prm->getValue());
                if (k == 0 || k == 2) return juce::String (std::abs (v) < 0.005f ? 0.0f : v, 2) + " dB";
                if (k == 1) return juce::String (v, 2);
                return prm->getCurrentValueAsText();
            };
            if (k == 3 || k == 4)
            {
                // les crans pointent vers les noms, comme sur l'original
                c->toAngle = [k] (double pos)
                {
                    static const double b[3] = { 0.34745639, 0.49905547, 0.64223043 };
                    static const double t[5] = { 0.62916294, 0.72394196, 0.81575004, 0.91102486, 1.0 };
                    return k == 3 ? b[juce::jlimit (0, 2, juce::roundToInt (pos * 2))] : t[juce::jlimit (0, 4, juce::roundToInt (pos * 4))];
                };
                if (i >= 5) c->onMenu = [this, id, raw = c.get()] { showChoices (id, *raw); };
            }
            if (i < 5) c->setBounds (juce::Rectangle<float> (88.0f, 88.0f).withCentre (knobCentre (i)).toNearestInt());
            else c->setBounds (col (14 * k), row (9), 120, 20);
            addAndMakeVisible (*c);
            atts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, *c));
            c->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
            controls.push_back (std::move (c));
        }

        addChoice ("brightness", 0, "Opal", 40, 1);     addChoice ("brightness", 1, "Gold", 45, 0);
        addChoice ("brightness", 2, "Sapphire", 50, 1);
        addChoice ("type", 0, "Luminescent", 66, 2);    addChoice ("type", 1, "Iridescent", 67, 3);
        addChoice ("type", 2, "Radiant", 68, 4);        addChoice ("type", 3, "Luster", 67, 5);
        addChoice ("type", 4, "Dark Essence", 66, 6);
        addChoice ("channels", 0, ui::T ("stéréo"), 28, 11); addChoice ("channels", 1, "m/s", 36, 11);
        addChoice ("channels", 2, "mid", 41, 11);       addChoice ("channels", 3, "side", 46, 11);
        addChoice ("acmMode", 0, "off", 28, 12);        addChoice ("acmMode", 1, "discret", 33, 12);
        addChoice ("acmMode", 2, "vivant", 42, 12);     addChoice ("acmMode", 3, "ample", 50, 12);

        presets.setTooltip (ui::T ("Presets d'usine : points de départ, à affiner à l'oreille."));
        presets.valueText = [] { return juce::String ("Presets"); };
        presets.onMenu = [this]
        {
            juce::PopupMenu m; m.setLookAndFeel (&lnf);
            auto names = proc.presetNames();
            for (int i = 0; i < names.size(); ++i) m.addItem (i + 1, names[i]);
            open (m, presets, [this] (int r) { proc.setCurrentProgram (r - 1); });
        };
        presets.setBounds (290, 12, 160, 20);
        addAndMakeVisible (presets);

        for (int s = 0; s < 2; ++s)
        {
            ab[s].onClick = [this, s] { proc.selectAB (s); };
            ab[s].setTooltip (ui::T ("Comparateur A/B : deux mémoires de réglages."));
            ab[s].place (480 + s * 30, 12);
            addAndMakeVisible (ab[s]);
        }
        copy.onClick = [this] { proc.copyToOtherSlot(); };
        copy.setTooltip (ui::T ("Copie le réglage en cours dans l'autre mémoire."));
        copy.place (540, 12);
        addAndMakeVisible (copy);

        addSwitch (tips, "tips", ui::T ("Affiche les info-bulles."), 590, 12);
        addSwitch (bypass, "bypass", ui::T ("Bypass : signal d'origine, sans clic."), 700, 12);
        addSwitch (autoGain, "autoGain", tip ("autoGain"), 30, row (11));

        setSize (baseW, baseH);
        timerCallback();
        startTimerHz (30);
    }
    ~View() override { stopTimer(); tooltipWindow.reset(); setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (background, getLocalBounds().toFloat());
        drawGrid (g, "P H O E N I X   I I", 30, 12, Colour (0xff383838));
        const char* names[5] = { "INPUT TRIM", "PROCESS", "OUTPUT TRIM", "BRIGHTNESS", "TYPE" };
        for (int i = 0; i < 5; ++i)
        {
            const int n = juce::String (names[i]).length();
            drawGrid (g, names[i], col (14 * i + 6) - n * 5, row (8), text.withMultipliedAlpha (fade));
        }
        const auto t = text.withMultipliedAlpha (fade);
        drawGrid (g, "-10 DB 10", col (1), row (7), t);
        drawGrid (g, "0     100", col (15), row (7), t);
        drawGrid (g, "-6  DB  6", col (29), row (7), t);
        drawGrid (g, "CANAUX", col (20), row (11), t);
        drawGrid (g, "ACM", col (23), row (12), t);
        g.setColour (text.withAlpha (0.35f * fade));
        for (int i = 0; i < 3; ++i)
            for (double a : { -0.75, -0.375, 0.0, 0.375, 0.75 })
            {
                const auto p = ui::polar (knobCentre (i), 52.0f, (float) (a * juce::MathConstants<double>::pi));
                g.fillEllipse (p.x - 1.2f, p.y - 1.2f, 2.4f, 2.4f);
            }
        drawGrid (g, "Dietcoke audio", 660, row (12), teal);
    }

private:
    void addChoice (const juce::String& id, int index, const juce::String& name, int c, int r)
    {
        auto b = std::make_unique<TextButton> (name);
        for (auto& ch : proc.uiSpec.choices) if (ch.id == id) b->setTooltip (ch.text[index]);
        b->onClick = [this, id, index] { proc.setParam (id, (float) index); };
        b->place (col (c), row (r));
        addAndMakeVisible (*b);
        choices.push_back ({ id, index, std::move (b) });
    }
    void addSwitch (TextButton& b, const juce::String& id, const juce::String& tipText, int x, int y)
    {
        b.setClickingTogglesState (true);
        b.setTooltip (tipText);
        b.place (x, y);
        addAndMakeVisible (b);
        switches.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, b));
    }
    void open (juce::PopupMenu& m, juce::Component& target, std::function<void (int)> fn)
    {
        juce::Component::SafePointer<View> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target).withMinimumWidth (120),
                         [safe, fn] (int r) { if (safe != nullptr && r > 0) fn (r); });
    }
    void showChoices (const juce::String& id, juce::Component& target)
    {
        auto* prm = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id));
        juce::PopupMenu m; m.setLookAndFeel (&lnf);
        for (int i = 0; i < prm->choices.size(); ++i) m.addItem (i + 1, prm->choices[i], true, i == prm->getIndex());
        open (m, target, [this, id] (int r) { proc.setParam (id, (float) (r - 1)); });
    }

    void timerCallback() override
    {
        for (auto& c : choices)
            c.button->setToggleState (juce::roundToInt (proc.param (c.id.toRawUTF8())) == c.index, juce::dontSendNotification);
        for (int s = 0; s < 2; ++s) ab[s].setToggleState (proc.currentAB == s, juce::dontSendNotification);

        const float target = proc.param ("bypass") > 0.5f ? 0.5f : 1.0f;
        if (! juce::approximatelyEqual (target, fade))
        {
            fade = target;
            for (auto& c : controls) c->setAlpha (fade);
            for (auto& c : choices) c.button->setAlpha (fade);
            autoGain.setAlpha (fade);
            repaint();
        }
        const bool showTips = proc.param ("tips") > 0.5f;
        if (showTips && tooltipWindow == nullptr) tooltipWindow = std::make_unique<juce::TooltipWindow> (this, 600);
        else if (! showTips) tooltipWindow.reset();
    }

    struct Choice { juce::String id; int index; std::unique_ptr<TextButton> button; };

    DgProcessor& proc;
    HardwareLookAndFeel lnf;
    juce::Image background;
    float fade = 1.0f;
    std::vector<std::unique_ptr<Control>> controls;
    std::vector<Choice> choices;
    Control presets { false };
    TextButton ab[2] { TextButton { "A" }, TextButton { "B" } }, copy { "A>B" };
    TextButton tips { "Tips", true }, bypass { "Bypass", true }, autoGain { "Auto Gain", true };
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> atts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> switches;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;
};

// Fenêtre redimensionnable, proportions gardées
class Editor : public juce::AudioProcessorEditor
{
public:
    explicit Editor (DgProcessor& p) : AudioProcessorEditor (&p), proc (p), view (p)
    {
        const float scale = juce::jlimit (0.6f, 1.6f, proc.uiScale);
        addAndMakeVisible (view);
        setResizable (true, true);
        setResizeLimits (juce::roundToInt (baseW * 0.6f), juce::roundToInt (baseH * 0.6f), juce::roundToInt (baseW * 1.6f), juce::roundToInt (baseH * 1.6f));
        if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / baseH);
        setSize (juce::roundToInt (baseW * scale), juce::roundToInt (baseH * scale));
        ready = true;
    }
    void paint (juce::Graphics& g) override { g.fillAll (Colour (0xff848484)); }
    void resized() override
    {
        const float s = (float) getWidth() / (float) baseW;
        view.setTransform (juce::AffineTransform::scale (s));
        if (ready) proc.uiScale = s;
    }
private:
    bool ready = false;
    DgProcessor& proc;
    View view;
};
} // namespace px2
