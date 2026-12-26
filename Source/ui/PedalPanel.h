#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdio>
#include <functional>
#include <memory>
#include <vector>

#include "../Parameters.h"

/**
    One pedal "face": title, ◀ ▶ chain-move buttons, ON/OFF footswitch and its knobs.
    Clicking anywhere on the face selects the pedal.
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
                const char* displayName,
                juce::Colour accent,
                const char* enabledParamId,
                const std::vector<KnobSpec>& knobSpecs)
        : accentColour (accent),
          title (displayName)
    {
        moveLeft.setButtonText ("<");
        moveRight.setButtonText (">");
        moveLeft.onClick  = [this] { if (onMove) onMove (-1); };
        moveRight.onClick = [this] { if (onMove) onMove (1); };
        addAndMakeVisible (moveLeft);
        addAndMakeVisible (moveRight);

        enableButton.setClickingTogglesState (true);
        enableButton.setButtonText ("ON");
        enableButton.setColour (juce::TextButton::buttonOnColourId, accent);
        enableButton.onStateChange = [this] { repaint(); };
        addAndMakeVisible (enableButton);
        enableAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            state, enabledParamId, enableButton);

        for (const auto& spec : knobSpecs)
        {
            std::fprintf (stderr, "TRACE knob %s\n", spec.paramId); std::fflush (stderr);
            auto label = std::make_unique<juce::Label> (juce::String(), spec.label);
            label->setJustificationType (juce::Justification::centred);
            label->setColour (juce::Label::textColourId, juce::Colours::lightgrey);
            addAndMakeVisible (*label);

            auto knob = std::make_unique<juce::Slider> ();
            knob->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            knob->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
            knob->setColour (juce::Slider::rotarySliderFillColourId, accent);
            knob->setColour (juce::Slider::thumbColourId, juce::Colours::white);
            addAndMakeVisible (*knob);

            attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                state, spec.paramId, *knob));

            labels.push_back (std::move (label));
            knobs.push_back (std::move (knob));
        }
    }

    /** Called when the face is clicked. */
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
        auto bounds = getLocalBounds().toFloat().reduced (2.0f);
        const bool on = enableButton.getToggleState();

        g.setColour (juce::Colour (0xff1c1c24));
        g.fillRoundedRectangle (bounds, 12.0f);

        // Accent strip: bright when the pedal is on, dim when bypassed.
        g.setColour (accentColour.withMultipliedAlpha (on ? 1.0f : 0.3f));
        g.fillRoundedRectangle (bounds.reduced (14.0f, 0.0f).withTrimmedTop (2.0f).removeFromTop (4.0f), 2.0f);

        if (selected)
        {
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.drawRoundedRectangle (bounds, 12.0f, 2.0f);
        }

        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (juce::FontOptions (15.0f).withStyle ("Bold")));
        g.drawText (title, headerArea, juce::Justification::centred, true);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (10);

        headerArea = area.removeFromTop (26);
        moveLeft.setBounds (headerArea.removeFromLeft (30));
        moveRight.setBounds (headerArea.removeFromRight (30));

        area.removeFromTop (8);
        enableButton.setBounds (area.removeFromTop (30).reduced (30, 0));
        area.removeFromTop (8);

        const int numKnobs = (int) knobs.size();
        const int rows     = juce::jmax (1, (numKnobs + 1) / 2);
        const int cellW    = area.getWidth() / 2;
        const int cellH    = area.getHeight() / rows;

        for (int i = 0; i < numKnobs; ++i)
        {
            const int row = i / 2;
            const int col = i % 2;

            juce::Rectangle<int> cell (area.getX() + col * cellW,
                                       area.getY() + row * cellH,
                                       cellW, cellH);

            labels[(size_t) i]->setBounds (cell.removeFromTop (18));
            knobs[(size_t) i]->setBounds (cell.reduced (2));
        }
    }

    void mouseDown (const juce::MouseEvent&) override
    {
        if (onSelected)
            onSelected();
    }

private:
    juce::Colour accentColour;
    juce::String title;
    bool selected = false;
    juce::Rectangle<int> headerArea;

    juce::TextButton moveLeft;
    juce::TextButton moveRight;
    juce::TextButton enableButton;

    std::vector<std::unique_ptr<juce::Label>> labels;
    std::vector<std::unique_ptr<juce::Slider>> knobs;

    // Attachments are declared after the components they reference so they are destroyed first.
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> enableAttachment;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PedalPanel)
};
