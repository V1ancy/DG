#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

// Briques d'interface partagées par Aura Exciter et Low Bloom
namespace ui
{
    // Les sources sont en UTF-8 : sans conversion explicite, JUCE affiche mal les accents
    inline juce::String T (const char* s) { return juce::String::fromUTF8 (s); }

    inline juce::Colour textOn (juce::Colour c)
    {
        return c.getPerceivedBrightness() > 0.55f ? juce::Colours::black : juce::Colours::white;
    }

    // Sélecteur à boutons colorés lié à un paramètre « choix » (un clic = une option)
    class ChoiceSelector : public juce::Component
    {
    public:
        ChoiceSelector (juce::RangedAudioParameter& p, const juce::StringArray& names,
                        const std::vector<juce::Colour>& colours, const juce::StringArray& tips, int radioId)
            : attachment (p, [this] (float v) { setSelected (juce::roundToInt (v)); })
        {
            for (int i = 0; i < names.size(); ++i)
            {
                const auto c = i < (int) colours.size() ? colours[(size_t) i] : juce::Colour (0xffd9622b);
                auto b = std::make_unique<juce::TextButton> (names[i]);
                b->setClickingTogglesState (true);
                b->setRadioGroupId (radioId);
                b->setTooltip (tips[i]);
                b->setColour (juce::TextButton::buttonColourId,   c.withAlpha (0.22f));
                b->setColour (juce::TextButton::textColourOffId,  c.brighter (0.3f));
                b->setColour (juce::TextButton::buttonOnColourId, c);
                b->setColour (juce::TextButton::textColourOnId,   textOn (c));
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

    // Contenu du guide : sections de lignes « pastille | description | usage »
    struct GuideRow     { juce::String name; juce::Colour colour; juce::String what; juce::String useFor; };
    struct GuideSection { juce::String col1, col2, col3; std::vector<GuideRow> rows; };
    struct GuideSpec
    {
        juce::String title, footer;
        std::vector<GuideSection> sections;

        bool empty() const { return sections.empty(); }
        int preferredHeight() const
        {
            int h = 12 + 28 + 6 + 50;
            for (auto& s : sections) h += 18 + (int) s.rows.size() * 28 + 10;
            return h;
        }
    };

    class GuidePanel : public juce::Component
    {
    public:
        explicit GuidePanel (GuideSpec s) : spec (std::move (s))
        {
            closeButton.onClick = [this] { setVisible (false); };
            addAndMakeVisible (closeButton);
        }

        void resized() override { closeButton.setBounds (getWidth() - 96, 12, 80, 26); }
        void mouseUp (const juce::MouseEvent&) override { setVisible (false); }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (juce::Colour (0xff181818));
            auto r = getLocalBounds().reduced (16, 12);

            g.setColour (juce::Colours::white);
            g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
            g.drawText (spec.title, r.removeFromTop (28), juce::Justification::centredLeft);
            r.removeFromTop (6);

            const int nameW = 120;
            const int whatW = (r.getWidth() - nameW - 10) * 58 / 100;

            for (auto& s : spec.sections)
            {
                auto h = r.removeFromTop (18);
                g.setColour (juce::Colours::grey);
                g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
                g.drawText (s.col1, h.removeFromLeft (nameW), juce::Justification::centredLeft);
                h.removeFromLeft (10);
                g.drawText (s.col2, h.removeFromLeft (whatW), juce::Justification::centredLeft);
                g.drawText (s.col3, h, juce::Justification::centredLeft);

                for (auto& row : s.rows)
                {
                    auto line = r.removeFromTop (28);
                    auto chip = line.removeFromLeft (nameW).reduced (0, 3);
                    g.setColour (row.colour);
                    g.fillRoundedRectangle (chip.toFloat(), 4.0f);
                    g.setColour (textOn (row.colour));
                    g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
                    g.drawText (row.name, chip, juce::Justification::centred);

                    line.removeFromLeft (10);
                    g.setFont (juce::FontOptions (12.5f));
                    g.setColour (juce::Colours::white);
                    g.drawFittedText (row.what, line.removeFromLeft (whatW), juce::Justification::centredLeft, 2, 0.9f);
                    g.setColour (juce::Colours::lightgrey);
                    g.drawFittedText (row.useFor, line, juce::Justification::centredLeft, 2, 0.9f);
                }
                r.removeFromTop (10);
            }

            g.setColour (juce::Colours::grey);
            g.setFont (juce::FontOptions (11.0f));
            g.drawFittedText (spec.footer, r, juce::Justification::topLeft, 3, 1.0f);   // passe à la ligne au lieu de compresser
        }

    private:
        GuideSpec spec;
        juce::TextButton closeButton { "Fermer" };
    };
}
