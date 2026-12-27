#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

#include "../Parameters.h"
#include "PedalComponents.h"
#include "PedalTheme.h"
#include "StompLookAndFeel.h"
#include "Textures.h"

namespace stomix::ui
{
    /** Formats a 0..1 value as "NN%". Shared by the knobs, the LCD and the footer. */
    inline juce::String percentText (double normalised)
    {
        return juce::String (juce::roundToInt (normalised * 100.0)) + "%";
    }

    /** A knob that repaints on hover, so the halo follows the mouse. */
    class HoverKnob final : public juce::Slider
    {
    public:
        void mouseEnter (const juce::MouseEvent& e) override { repaint(); juce::Slider::mouseEnter (e); }
        void mouseExit  (const juce::MouseEvent& e) override { repaint(); juce::Slider::mouseExit (e); }
    };

    /**
        One physical stompbox: a painted enclosure with its own colour and texture,
        a name plate, an LCD readout, knobs with percentage values, an LED and a footswitch.
        Each pedal uses its own knob layout, so the four units do not look alike.
    */
    class PedalPanel final : public juce::Component
    {
    public:
        struct KnobSpec
        {
            const char* paramId;
            const char* label;
            juce::Point<float> position;   // centre, as a fraction of the pedal's width and height
        };

        /** Optional detail line for the LCD, for example "375 ms". Empty string means none. */
        using DetailFn = std::function<juce::String (int knobIndex, double normalisedValue)>;

        PedalPanel (juce::AudioProcessorValueTreeState& state,
                    PedalTheme pedalTheme,
                    const char* enabledParamId,
                    const std::vector<KnobSpec>& knobSpecs,
                    DetailFn detail = nullptr)
            : theme (std::move (pedalTheme)),
              detailFor (std::move (detail)),
              surface (makeSurface (theme))
        {
            // Five or six knobs need smaller dials to fit the same enclosure.
            compact = knobSpecs.size() >= 5;

            moveLeft.setButtonText ("<");
            moveRight.setButtonText (">");
            moveLeft.onClick  = [this] { if (onMove) onMove (-1); };
            moveRight.onClick = [this] { if (onMove) onMove (1); };
            addAndMakeVisible (moveLeft);
            addAndMakeVisible (moveRight);

            // The footswitch only toggles bypass. It does not select the pedal.
            addAndMakeVisible (footSwitch);
            footAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
                state, enabledParamId, footSwitch);

            led.setLitColour (theme.ledOn);
            led.setStateSource ([this] { return footSwitch.getToggleState(); });
            addAndMakeVisible (led);

            lcd.setTextColour (theme.lcdText);
            lcd.title = [this]
            {
                return activeKnob >= 0 && activeKnob < (int) knobNames.size()
                           ? knobNames[activeKnob] : juce::String();
            };
            lcd.value = [this]
            {
                return activeKnob >= 0 && activeKnob < (int) knobs.size()
                           ? percentText (knobs[(size_t) activeKnob]->getValue()) : juce::String();
            };
            lcd.detail = [this]
            {
                if (! detailFor || activeKnob < 0 || activeKnob >= (int) knobs.size())
                    return juce::String();
                return detailFor (activeKnob, knobs[(size_t) activeKnob]->getValue());
            };
            addAndMakeVisible (lcd);

            for (const auto& spec : knobSpecs)
            {
                const int index = (int) knobs.size();
                knobNames.add (juce::String (spec.label));
                positions.push_back (spec.position);

                auto knob = std::make_unique<HoverKnob>();
                knob->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                knob->setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                           juce::MathConstants<float>::pi * 2.75f, true);
                knob->setColour (juce::Slider::rotarySliderFillColourId, theme.accent);
                knob->setColour (knobCapColourId, theme.capColour);
                knob->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 14);
                knob->textFromValueFunction = [] (double value) { return percentText (value); };
                knob->valueFromTextFunction = [] (const juce::String& text)
                {
                    return juce::jlimit (0.0, 1.0, text.retainCharacters ("0123456789.-").getDoubleValue() / 100.0);
                };
                knob->onDragStart = [this, index]
                {
                    activeKnob = index;
                    if (onSelected) onSelected();
                };
                addAndMakeVisible (*knob);

                attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                    state, spec.paramId, *knob));

                knobs.push_back (std::move (knob));
            }
        }

        /** Called when the pedal is clicked or one of its controls is touched. */
        std::function<void()> onSelected;

        /** Called with -1 (move left in the chain) or +1 (move right). */
        std::function<void (int direction)> onMove;

        void setSelected (bool shouldBeSelected)
        {
            if (selected != shouldBeSelected)
            {
                selected = shouldBeSelected;
                repaint();
            }
        }

        bool isSelected() const noexcept { return selected; }

        /** Redraws the parts that change while playing: LCD, LED and body state. */
        void refresh()
        {
            repaint();
            led.repaint();
            lcd.repaint();
        }

        void paint (juce::Graphics& g) override
        {
            const auto bounds = getLocalBounds().toFloat();
            const auto body = bounds.reduced (4.0f);
            const float minSide = juce::jmin (body.getWidth(), body.getHeight());
            const float corner = minSide * 0.07f;
            const bool on = footSwitch.getToggleState();

            // Shadow beneath the unit.
            juce::DropShadow (juce::Colours::black.withAlpha (0.6f), juce::roundToInt (minSide * 0.05f),
                              juce::Point<int> (0, juce::roundToInt (minSide * 0.03f)))
                .drawForRectangle (g, getLocalBounds().reduced (4));

            // Enclosure colour.
            juce::ColourGradient shell (theme.shellTop, body.getX(), body.getY(),
                                        theme.shellBottom, body.getX(), body.getBottom(), false);
            g.setGradientFill (shell);
            g.fillRoundedRectangle (body, corner);

            // Surface texture over the colour.
            g.setTiledImageFill (surface, 0, 0, 0.55f);
            g.fillRoundedRectangle (body, corner);

            // Top light and lower shade give the enclosure its edge.
            g.setColour (juce::Colours::white.withAlpha (0.16f));
            g.drawHorizontalLine ((int) body.getY() + 3, body.getX() + corner, body.getRight() - corner);
            g.setColour (juce::Colours::black.withAlpha (0.25f));
            g.fillRoundedRectangle (body.withY (body.getBottom() - minSide * 0.05f).withHeight (minSide * 0.05f),
                                    corner * 0.5f);

            // Metal border.
            const auto frame = bounds.reduced (3.0f);
            juce::ColourGradient rim (colours::chrome.brighter (0.4f), frame.getX(), frame.getY(),
                                      colours::chrome.darker (0.5f), frame.getRight(), frame.getBottom(), false);
            g.setGradientFill (rim);
            g.drawRoundedRectangle (frame, corner, minSide * 0.012f);

            // Corner screws with a slotted head.
            const float screw = minSide * 0.034f;
            const float inset = corner * 0.62f;
            const juce::Point<float> corners[] {
                { frame.getX() + inset,     frame.getY() + inset },
                { frame.getRight() - inset, frame.getY() + inset },
                { frame.getX() + inset,     frame.getBottom() - inset },
                { frame.getRight() - inset, frame.getBottom() - inset } };
            for (auto p : corners)
            {
                g.setColour (juce::Colours::black.withAlpha (0.4f));
                g.fillEllipse (juce::Rectangle<float> (screw, screw).withCentre (p).translated (0.8f, 1.0f));
                juce::ColourGradient head (colours::chrome.brighter (0.5f), p.x - screw * 0.5f, p.y - screw * 0.5f,
                                           colours::chrome.darker (0.4f), p.x + screw * 0.5f, p.y + screw * 0.5f, true);
                g.setGradientFill (head);
                g.fillEllipse (juce::Rectangle<float> (screw, screw).withCentre (p));
                g.setColour (colours::ink.withAlpha (0.8f));
                g.drawLine (p.x - screw * 0.3f, p.y, p.x + screw * 0.3f, p.y, screw * 0.12f);
            }

            // Name plate.
            g.setColour (colours::ink.withAlpha (0.28f));
            g.fillRoundedRectangle (headerArea.toFloat(), headerArea.getHeight() * 0.25f);
            g.setColour (theme.legend);
            g.setFont (fittedFont (theme.name, (float) headerArea.getWidth() * 0.92f,
                                   (float) headerArea.getHeight() * 0.58f));
            g.drawText (theme.name, headerArea, juce::Justification::centred, true);

            // Knob legends sit above each knob, shrunk if a long word would not fit its column.
            g.setColour (theme.legend.withAlpha (0.92f));
            for (size_t i = 0; i < knobLabelAreas.size(); ++i)
            {
                const auto& area = knobLabelAreas[i];
                g.setFont (fittedFont (knobNames[(int) i], (float) area.getWidth(), getHeight() * 0.042f));
                g.drawText (knobNames[(int) i], area, juce::Justification::centred, false);
            }

            // Footswitch legend beside the LED.
            g.setColour (theme.legend.withAlpha (on ? 0.95f : 0.6f));
            g.setFont (juce::Font (juce::FontOptions (getHeight() * 0.036f).withStyle ("Bold")));
            g.drawText (on ? "ON" : "BYPASS", ledLegendArea, juce::Justification::centredLeft, false);

            // Bypassed units are dimmed, so the on/off state reads at a glance.
            if (! on)
            {
                g.setColour (juce::Colours::black.withAlpha (0.38f));
                g.fillRoundedRectangle (body, corner);
            }

            if (selected)
            {
                g.setColour (juce::Colours::white.withAlpha (0.9f));
                g.drawRoundedRectangle (bounds.reduced (1.5f), corner + 1.5f, 2.5f);
            }
        }

        void resized() override
        {
            const float w = (float) getWidth();
            const float h = (float) getHeight();

            headerArea = juce::Rectangle<int> (juce::roundToInt (w * 0.13f), juce::roundToInt (h * 0.035f),
                                               juce::roundToInt (w * 0.74f), juce::roundToInt (h * 0.075f));

            const int arrow = juce::roundToInt (h * 0.075f);
            moveLeft.setBounds (juce::roundToInt (w * 0.035f), headerArea.getY(), arrow, arrow);
            moveRight.setBounds (juce::roundToInt (w * 0.965f) - arrow, headerArea.getY(), arrow, arrow);

            lcd.setBounds (juce::roundToInt (w * 0.11f), juce::roundToInt (h * 0.13f),
                           juce::roundToInt (w * 0.78f), juce::roundToInt (h * 0.085f));

            // Knobs sit at their own positions, so each pedal has its own layout.
            const float d = compact ? juce::jmin (w * 0.26f, h * 0.12f) : juce::jmin (w * 0.30f, h * 0.14f);
            const float textW = compact ? w * 0.30f : w * 0.38f;
            const float textH = h * 0.05f;
            const float labelH = h * 0.05f;

            knobLabelAreas.clear();
            for (size_t i = 0; i < knobs.size(); ++i)
            {
                const float cx = positions[i].x * w;
                const float cy = positions[i].y * h;

                knobs[i]->setBounds (juce::Rectangle<int> (juce::roundToInt (cx - textW * 0.5f),
                                                           juce::roundToInt (cy - d * 0.5f),
                                                           juce::roundToInt (textW),
                                                           juce::roundToInt (d + textH)));
                knobs[i]->setTextBoxStyle (juce::Slider::TextBoxBelow, false,
                                           juce::roundToInt (textW), juce::roundToInt (textH));

                knobLabelAreas.push_back (juce::Rectangle<int> (juce::roundToInt (cx - textW * 0.5f),
                                                                juce::roundToInt (cy - d * 0.5f - labelH),
                                                                juce::roundToInt (textW),
                                                                juce::roundToInt (labelH)));
            }

            // Footswitch and LED at the bottom of the unit.
            const float footD = juce::jmin (w * 0.36f, h * 0.15f);
            const auto footCentre = juce::Point<float> (w * 0.5f, h * 0.885f);
            footSwitch.setBounds (juce::Rectangle<int> (juce::roundToInt (footD), juce::roundToInt (footD))
                                      .withCentre (juce::Point<int> (juce::roundToInt (footCentre.x),
                                                                     juce::roundToInt (footCentre.y))));

            const float ledD = h * 0.05f;
            const float ledY = h * 0.775f;
            led.setBounds (juce::Rectangle<int> (juce::roundToInt (ledD), juce::roundToInt (ledD))
                               .withCentre (juce::Point<int> (juce::roundToInt (w * 0.5f), juce::roundToInt (ledY))));
            ledLegendArea = juce::Rectangle<int> (juce::roundToInt (w * 0.5f + ledD * 0.9f),
                                                  juce::roundToInt (ledY - ledD * 0.5f),
                                                  juce::roundToInt (w * 0.4f),
                                                  juce::roundToInt (ledD));
        }

        void mouseDown (const juce::MouseEvent&) override
        {
            if (onSelected)
                onSelected();
        }

    private:
        /** A bold font at the requested height, shrunk so that the text fits maxWidth. */
        static juce::Font fittedFont (const juce::String& text, float maxWidth, float height)
        {
            const juce::Font probe (juce::FontOptions (height).withStyle ("Bold"));

            juce::GlyphArrangement glyphs;
            glyphs.addLineOfText (probe, text, 0.0f, 0.0f);
            const float natural = glyphs.getBoundingBox (0, glyphs.getNumGlyphs(), true).getWidth();

            if (natural <= maxWidth || natural <= 0.0f)
                return probe;

            return juce::Font (juce::FontOptions (height * maxWidth / natural).withStyle ("Bold"));
        }

        static juce::Image makeSurface (const PedalTheme& t)
        {
            switch (t.texture)
            {
                case TextureStyle::Worn:      return textures::speckle (256, t.seed, 1.4f);
                case TextureStyle::Technical: return textures::technical (256, t.seed);
                case TextureStyle::Circuit:   return textures::circuit (256, t.seed);
                case TextureStyle::Brushed:   return textures::brushed (256, t.seed);
            }

            return textures::speckle (256, t.seed);
        }

        PedalTheme theme;
        DetailFn detailFor;
        juce::Image surface;

        bool compact = false;
        bool selected = false;
        int activeKnob = 0;

        juce::Rectangle<int> headerArea;
        juce::Rectangle<int> ledLegendArea;
        std::vector<juce::Rectangle<int>> knobLabelAreas;

        juce::StringArray knobNames;
        std::vector<juce::Point<float>> positions;

        juce::TextButton moveLeft;
        juce::TextButton moveRight;
        FootSwitch footSwitch;
        PedalLed led;
        PedalLcd lcd;

        std::vector<std::unique_ptr<HoverKnob>> knobs;

        // Attachments are declared after the components they reference so they are destroyed first.
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> footAttachment;
        std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PedalPanel)
    };
}
