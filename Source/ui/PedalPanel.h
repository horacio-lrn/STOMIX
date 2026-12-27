#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

#include "../Parameters.h"
#include "StompLookAndFeel.h"

namespace stomix::ui
{
    /** Formats a 0..1 value as "NN%". Shared by the knobs, the LCD and the footer. */
    inline juce::String percentText (double normalised)
    {
        return juce::String (juce::roundToInt (normalised * 100.0)) + "%";
    }

    /**
        Footswitch: an LED on top, an ON/BYPASS legend and a chrome disc.
        It is a toggle bound to the pedal's enable parameter.
    */
    class FootSwitch final : public juce::ToggleButton
    {
    public:
        FootSwitch()
        {
            setClickingTogglesState (true);
        }

        std::function<void()> onPressed;

        void mouseDown (const juce::MouseEvent& event) override
        {
            if (onPressed)
                onPressed();

            juce::ToggleButton::mouseDown (event);
        }

        void paintButton (juce::Graphics& g, bool, bool isDown) override
        {
            auto area = getLocalBounds().toFloat().reduced (2.0f);
            const bool on = getToggleState();

            // LED
            auto ledRow = area.removeFromTop (area.getHeight() * 0.24f);
            const float ledD = juce::jmin (ledRow.getHeight() * 0.7f, ledRow.getWidth() * 0.5f);
            const auto led = juce::Rectangle<float> (ledD, ledD).withCentre (ledRow.getCentre());

            if (on)
            {
                g.setColour (colours::ledOn.withAlpha (0.3f));
                g.fillEllipse (led.expanded (led.getWidth() * 0.45f));
            }

            g.setColour (on ? colours::ledOn : colours::ledOff);
            g.fillEllipse (led);
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.drawEllipse (led, led.getWidth() * 0.08f);

            // Legend
            auto legend = area.removeFromTop (area.getHeight() * 0.22f);
            g.setColour (colours::silkscreen.withAlpha (on ? 0.95f : 0.55f));
            g.setFont (juce::Font (juce::FontOptions (legend.getHeight() * 0.7f).withStyle ("Bold")));
            g.drawText (on ? "ON" : "BYPASS", legend, juce::Justification::centred, false);

            // Disc
            const float d = juce::jmin (area.getWidth(), area.getHeight()) * 0.92f;
            const auto disc = juce::Rectangle<float> (d, d).withCentre (area.getCentre());

            juce::ColourGradient cap (colours::chrome.brighter (0.3f), disc.getX(), disc.getY(),
                                      colours::ink, disc.getRight(), disc.getBottom(), true);
            g.setGradientFill (cap);
            g.fillEllipse (disc);

            g.setColour (colours::ink);
            g.drawEllipse (disc, d * 0.05f);

            if (isDown)
            {
                g.setColour (colours::ink.withAlpha (0.3f));
                g.fillEllipse (disc.reduced (d * 0.1f));
            }
        }
    };

    /**
        One pedal: a coloured enclosure with an LCD readout, the knobs with their
        percentage values, a footswitch and chain-move buttons.
        Clicking the enclosure or any knob selects the pedal.
    */
    class PedalPanel final : public juce::Component
    {
    public:
        struct KnobSpec
        {
            const char* paramId;
            const char* label;
        };

        PedalPanel (juce::AudioProcessorValueTreeState& state,
                    juce::String displayName,
                    juce::Colour enclosureColour,
                    const char* enabledParamId,
                    const std::vector<KnobSpec>& knobSpecs)
            : title (std::move (displayName)),
              enclosure (enclosureColour)
        {
            moveLeft.setButtonText ("<");
            moveRight.setButtonText (">");
            moveLeft.onClick  = [this] { if (onMove) onMove (-1); };
            moveRight.onClick = [this] { if (onMove) onMove (1); };
            addAndMakeVisible (moveLeft);
            addAndMakeVisible (moveRight);

            footSwitch.onPressed = [this] { if (onSelected) onSelected(); };
            addAndMakeVisible (footSwitch);
            footAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
                state, enabledParamId, footSwitch);

            const auto accent = enclosure.brighter (0.45f);

            for (const auto& spec : knobSpecs)
            {
                const int index = (int) knobs.size();
                knobNames.add (juce::String (spec.label));

                auto label = std::make_unique<juce::Label> (juce::String(), spec.label);
                label->setJustificationType (juce::Justification::centred);
                label->setColour (juce::Label::textColourId, colours::silkscreen);
                label->setInterceptsMouseClicks (false, false);
                addAndMakeVisible (*label);

                auto knob = std::make_unique<juce::Slider>();
                knob->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                knob->setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                           juce::MathConstants<float>::pi * 2.75f, true);
                knob->setColour (juce::Slider::rotarySliderFillColourId, accent);
                knob->setColour (juce::Slider::rotarySliderOutlineColourId, colours::ink);
                knob->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 16);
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

                labels.push_back (std::move (label));
                knobs.push_back (std::move (knob));
            }
        }

        /** Called when the pedal is clicked or one of its knobs is touched. */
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

        void paint (juce::Graphics& g) override
        {
            const auto body = getLocalBounds().toFloat().reduced (3.0f);
            const float corner = juce::jmin (body.getWidth(), body.getHeight()) * 0.06f;
            const bool on = footSwitch.getToggleState();

            // Enclosure
            juce::ColourGradient shell (enclosure.brighter (0.2f), body.getX(), body.getY(),
                                        enclosure.darker (0.6f), body.getX(), body.getBottom(), false);
            g.setGradientFill (shell);
            g.fillRoundedRectangle (body, corner);

            if (! on)
            {
                g.setColour (juce::Colours::black.withAlpha (0.45f));
                g.fillRoundedRectangle (body, corner);
            }

            g.setColour (colours::ink.withAlpha (0.8f));
            g.drawRoundedRectangle (body, corner, 2.0f);

            // Corner screws
            const float screw = juce::jmin (body.getWidth(), body.getHeight()) * 0.035f;
            g.setColour (colours::chrome.withAlpha (0.75f));
            for (auto p : { juce::Point<float> (body.getX() + corner * 0.7f, body.getY() + corner * 0.7f),
                            juce::Point<float> (body.getRight() - corner * 0.7f, body.getY() + corner * 0.7f),
                            juce::Point<float> (body.getX() + corner * 0.7f, body.getBottom() - corner * 0.7f),
                            juce::Point<float> (body.getRight() - corner * 0.7f, body.getBottom() - corner * 0.7f) })
            {
                g.fillEllipse (juce::Rectangle<float> (screw, screw).withCentre (p));
            }

            // Title
            g.setColour (colours::silkscreen);
            g.setFont (juce::Font (juce::FontOptions (headerArea.getHeight() * 0.62f).withStyle ("Bold")));
            g.drawText (title, headerArea, juce::Justification::centred, true);

            // LCD: the touched knob's name and value.
            g.setColour (colours::lcdGlass);
            g.fillRoundedRectangle (lcdArea.toFloat(), 5.0f);
            g.setColour (colours::ink);
            g.drawRoundedRectangle (lcdArea.toFloat(), 5.0f, 1.5f);

            if (! knobs.empty() && activeKnob >= 0 && activeKnob < (int) knobs.size())
            {
                auto active = lcdArea.reduced (lcdArea.getWidth() / 16, lcdArea.getHeight() / 8);
                const auto nameArea = active.removeFromTop (juce::roundToInt ((float) active.getHeight() * 0.36f));
                const auto valueArea = active;

                g.setColour (colours::lcdText.withAlpha (0.75f));
                g.setFont (juce::Font (juce::FontOptions (nameArea.getHeight() * 0.9f).withStyle ("Bold")));
                g.drawText (knobNames[activeKnob], nameArea, juce::Justification::centredLeft, true);

                g.setColour (colours::lcdText);
                g.setFont (juce::Font (juce::FontOptions (valueArea.getHeight() * 0.95f).withStyle ("Bold")));
                g.drawText (percentText (knobs[(size_t) activeKnob]->getValue()), valueArea,
                            juce::Justification::centredRight, true);
            }

            if (selected)
            {
                g.setColour (juce::Colours::white.withAlpha (0.9f));
                g.drawRoundedRectangle (body.expanded (2.0f), corner + 2.0f, 2.5f);
            }
        }

        void resized() override
        {
            const float minSide = (float) juce::jmin (getWidth(), getHeight());
            auto area = getLocalBounds().reduced (juce::roundToInt (minSide * 0.045f));

            const int headerH = juce::roundToInt ((float) area.getHeight() * 0.09f);
            headerArea = area.removeFromTop (headerH);

            const int arrowW = juce::jmax (18, headerH);
            moveLeft.setBounds (headerArea.removeFromLeft (arrowW).reduced (1));
            moveRight.setBounds (headerArea.removeFromRight (arrowW).reduced (1));

            area.removeFromTop (juce::roundToInt ((float) area.getHeight() * 0.02f));

            lcdArea = area.removeFromTop (juce::roundToInt ((float) area.getHeight() * 0.15f))
                          .reduced (juce::roundToInt ((float) area.getWidth() * 0.04f), 0);

            area.removeFromTop (juce::roundToInt ((float) area.getHeight() * 0.03f));

            // Footswitch area at the bottom.
            footArea = area.removeFromBottom (juce::roundToInt ((float) area.getHeight() * 0.34f));
            const int footD = juce::jmin (footArea.getWidth(), footArea.getHeight());
            footSwitch.setBounds (juce::Rectangle<int> (footD, footD).withCentre (footArea.getCentre()));

            // Knobs: two per row; a lone last knob is centred.
            const int n = (int) knobs.size();
            const int rows = juce::jmax (1, (n + 1) / 2);
            const int cellW = area.getWidth() / 2;
            const int cellH = area.getHeight() / rows;

            for (int i = 0; i < n; ++i)
            {
                const int row = i / 2;
                const int col = i % 2;
                const bool lone = (n % 2 == 1) && (i == n - 1);
                const int x = lone ? area.getX() + cellW / 2 : area.getX() + col * cellW;

                auto cell = juce::Rectangle<int> (x, area.getY() + row * cellH, cellW, cellH).reduced (2);

                labels[(size_t) i]->setBounds (cell.removeFromTop (juce::roundToInt ((float) cell.getHeight() * 0.18f)));
                knobs[(size_t) i]->setBounds (cell);
                knobs[(size_t) i]->setTextBoxStyle (juce::Slider::TextBoxBelow, false,
                                                    juce::jmax (40, cell.getWidth() - 4),
                                                    juce::jmax (14, juce::roundToInt ((float) cell.getHeight() * 0.2f)));
            }
        }

        void mouseDown (const juce::MouseEvent&) override
        {
            if (onSelected)
                onSelected();
        }

    private:
        juce::String title;
        juce::Colour enclosure;
        bool selected = false;
        int activeKnob = 0;

        juce::Rectangle<int> headerArea;
        juce::Rectangle<int> lcdArea;
        juce::Rectangle<int> footArea;

        juce::TextButton moveLeft;
        juce::TextButton moveRight;
        FootSwitch footSwitch;

        juce::StringArray knobNames;
        std::vector<std::unique_ptr<juce::Label>> labels;
        std::vector<std::unique_ptr<juce::Slider>> knobs;

        // Attachments are declared after the components they reference so they are destroyed first.
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> footAttachment;
        std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PedalPanel)
    };
}
