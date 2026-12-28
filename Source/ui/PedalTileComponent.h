#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

#include "PedalComponents.h"
#include "PedalTheme.h"
#include "StompLookAndFeel.h"

namespace stomix::ui
{
    /**
        One pedal in the PEDALBOARD grid. A compact enclosure with its name, chain
        position, LED and footswitch.

        Two independent click zones:
          - the body selects the effect (the editor opens on it);
          - the footswitch toggles the effect's bypass and does nothing else.
        The footswitch is a child component, so its clicks never reach the body.
    */
    class PedalTileComponent final : public juce::Component
    {
    public:
        PedalTileComponent (juce::AudioProcessorValueTreeState& state,
                            PedalTheme pedalTheme,
                            const char* enabledParamId,
                            const char* displayName)
            : theme (std::move (pedalTheme)),
              title (displayName)
        {
            addAndMakeVisible (footSwitch);
            footAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
                state, enabledParamId, footSwitch);

            led.setLitColour (theme.ledOn);
            led.setStateSource ([this] { return footSwitch.getToggleState(); });
            led.setInterceptsMouseClicks (false, false);
            addAndMakeVisible (led);
        }

        /** Called when the body (not the footswitch) is clicked. */
        std::function<void()> onSelected;

        void setSelected (bool shouldBeSelected)
        {
            if (selected != shouldBeSelected)
            {
                selected = shouldBeSelected;
                repaint();
            }
        }

        /** 1-based position in the signal chain. */
        void setChainPosition (int position)
        {
            if (chainPosition != position)
            {
                chainPosition = position;
                repaint();
            }
        }

        /** Repaints only when the bypass state has changed. Called from the editor's timer. */
        void refresh()
        {
            const bool on = footSwitch.getToggleState();
            if (on != lastOn)
            {
                lastOn = on;
                repaint();
            }
        }

        /** Called by the grid when a dragged tile is released. The point is in grid coordinates. */
        std::function<void (juce::Point<int>)> onDropped;

        /** Called while the tile is dragged, with the tile's centre in grid coordinates. */
        std::function<void (juce::Point<int>)> onDragging;

        // A short click selects the pedal. A drag of a few pixels or more moves the tile instead.
        void mouseDown (const juce::MouseEvent& event) override
        {
            pressOffset = event.getPosition();
            dragging = false;
        }

        void mouseDrag (const juce::MouseEvent& event) override
        {
            if (! dragging && event.getDistanceFromDragStart() < 6)
                return;

            dragging = true;
            const auto pointer = event.getEventRelativeTo (getParentComponent()).getPosition();
            setTopLeftPosition (pointer - pressOffset);
            toFront (false);
            if (onDragging)
                onDragging (getBounds().getCentre());
        }

        void mouseUp (const juce::MouseEvent& event) override
        {
            if (dragging)
            {
                dragging = false;
                if (onDropped)
                    onDropped (getBounds().getCentre());
            }
            else if (onSelected)
            {
                onSelected();
            }
        }

        void resized() override
        {
            const auto area = getLocalBounds().toFloat();
            const float w = area.getWidth();
            const float h = area.getHeight();

            const float ledD = h * 0.09f;
            led.setBounds (juce::Rectangle<int> (juce::roundToInt (ledD), juce::roundToInt (ledD))
                               .withCentre (juce::Point<int> (juce::roundToInt (w * 0.5f), juce::roundToInt (h * 0.52f))));

            const float footD = juce::jmin (w * 0.42f, h * 0.34f);
            footSwitch.setBounds (juce::Rectangle<int> (juce::roundToInt (footD), juce::roundToInt (footD))
                                      .withCentre (juce::Point<int> (juce::roundToInt (w * 0.5f), juce::roundToInt (h * 0.78f))));
        }

        void paint (juce::Graphics& g) override
        {
            const auto area = getLocalBounds().toFloat().reduced (4.0f);
            const float corner = juce::jmin (area.getWidth(), area.getHeight()) * 0.08f;
            const bool on = footSwitch.getToggleState();

            // Selection: a thin accent border with a soft halo. Nothing blinks.
            if (selected)
            {
                g.setColour (theme.accent.withAlpha (0.22f));
                g.fillRoundedRectangle (area.expanded (5.0f), corner + 5.0f);
                g.setColour (theme.accent);
                g.drawRoundedRectangle (area.expanded (2.5f), corner + 2.5f, 2.0f);
            }

            juce::DropShadow (juce::Colours::black.withAlpha (0.5f), 8,
                              juce::Point<int> (0, 3))
                .drawForRectangle (g, area.toNearestInt());

            juce::ColourGradient shell (theme.shellTop, area.getX(), area.getY(),
                                        theme.shellBottom, area.getX(), area.getBottom(), false);
            g.setGradientFill (shell);
            g.fillRoundedRectangle (area, corner);

            g.setColour (colours::ink);
            g.drawRoundedRectangle (area, corner, 1.5f);

            // Name plate.
            const float h = area.getHeight();
            const auto nameArea = juce::Rectangle<float> (area.getX() + area.getWidth() * 0.08f, area.getY() + h * 0.07f,
                                                          area.getWidth() * 0.84f, h * 0.18f);
            g.setColour (theme.legend);
            g.setFont (fittedFont (title, nameArea.getWidth(), nameArea.getHeight() * 0.9f));
            g.drawText (title, nameArea, juce::Justification::centred, false);

            // Chain position.
            if (chainPosition > 0)
            {
                const auto chainArea = juce::Rectangle<float> (area.getX(), area.getY() + h * 0.27f, area.getWidth(), h * 0.09f);
                g.setColour (theme.legend.withAlpha (0.7f));
                g.setFont (juce::Font (juce::FontOptions (h * 0.075f).withStyle ("Bold")));
                g.drawText ("CHAIN " + juce::String (chainPosition), chainArea, juce::Justification::centred, false);
            }

            // ON / BYPASS label beside the LED.
            const float ledD = h * 0.09f;
            const auto stateArea = juce::Rectangle<float> (area.getCentreX() + ledD * 0.9f, area.getY() + h * 0.52f - ledD * 0.5f,
                                                           area.getWidth() * 0.4f, ledD);
            g.setColour (theme.legend.withAlpha (0.85f));
            g.setFont (juce::Font (juce::FontOptions (ledD * 0.9f).withStyle ("Bold")));
            g.drawText (on ? "ON" : "BYPASS", stateArea, juce::Justification::centredLeft, false);

            // Bypassed pedals sit in shadow.
            if (! on)
            {
                g.setColour (juce::Colours::black.withAlpha (0.4f));
                g.fillRoundedRectangle (area, corner);
            }
        }

    private:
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

        PedalTheme theme;
        juce::String title;
        bool selected = false;
        bool lastOn = false;
        int chainPosition = 0;
        bool dragging = false;
        juce::Point<int> pressOffset;

        FootSwitch footSwitch;
        PedalLed led;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> footAttachment;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PedalTileComponent)
    };
}
