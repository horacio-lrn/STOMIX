#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace stomix::ui
{
    /** Palette shared by the board, the pedals and the LCD readouts. */
    namespace colours
    {
        inline const juce::Colour boardTop     { 0xffd2543a };
        inline const juce::Colour boardBottom  { 0xff6a1d13 };
        inline const juce::Colour ink          { 0xff161010 };
        inline const juce::Colour chrome       { 0xffd9d3c6 };
        inline const juce::Colour lcdGlass     { 0xff0b1510 };
        inline const juce::Colour lcdText      { 0xff8cffc0 };
        inline const juce::Colour ledOn        { 0xffff4a36 };
        inline const juce::Colour ledOff       { 0xff3b1a14 };
        inline const juce::Colour silkscreen   { 0xfff4eee2 };
    }

    /**
        Look and feel for the knobs, footswitches and buttons. Knobs are drawn as
        dark caps with a chrome ring, tick marks and a coloured value arc.
    */
    class StompLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        StompLookAndFeel()
        {
            setColour (juce::Slider::textBoxTextColourId,       colours::lcdText);
            setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
            setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
            setColour (juce::Slider::trackColourId,             colours::chrome);
            setColour (juce::Slider::thumbColourId,             colours::silkscreen);

            setColour (juce::TextButton::buttonColourId,   juce::Colour (0xff2a2120));
            setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4a3a36));
            setColour (juce::TextButton::textColourOffId,  colours::silkscreen);
            setColour (juce::TextButton::textColourOnId,   colours::silkscreen);

            setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1f1816));
            setColour (juce::ComboBox::textColourId,       colours::silkscreen);
            setColour (juce::ComboBox::outlineColourId,    colours::chrome.withAlpha (0.4f));
            setColour (juce::ComboBox::arrowColourId,      colours::chrome);

            setColour (juce::Label::textColourId, colours::silkscreen);
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float startAngle, float endAngle,
                               juce::Slider& slider) override
        {
            const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
            const auto centre = bounds.getCentre();
            const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f * 0.92f;
            const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
            const float angle = startAngle + sliderPos * (endAngle - startAngle);

            // Scale track (dark) and value arc (accent).
            const float arcThickness = radius * 0.11f;
            juce::Path track;
            track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
            g.setColour (colours::ink.withAlpha (0.55f));
            g.strokePath (track, juce::PathStrokeType (arcThickness, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));

            juce::Path value;
            value.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
            g.setColour (accent);
            g.strokePath (value, juce::PathStrokeType (arcThickness, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));

            // Tick marks every 10%.
            g.setColour (colours::silkscreen.withAlpha (0.6f));
            for (int i = 0; i <= 10; ++i)
            {
                const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
                const juce::Line<float> tick (centre.getPointOnCircumference (radius * 1.12f, a),
                                              centre.getPointOnCircumference (radius * 1.22f, a));
                g.drawLine (tick, radius * 0.03f);
            }

            // Knob cap: radial gradient with a chrome top edge.
            const float capRadius = radius * 0.72f;
            juce::ColourGradient cap (colours::chrome.brighter (0.25f),
                                      centre.x - capRadius * 0.35f, centre.y - capRadius * 0.45f,
                                      colours::ink,
                                      centre.x + capRadius * 0.6f, centre.y + capRadius * 0.9f,
                                      true);
            g.setGradientFill (cap);
            g.fillEllipse (centre.x - capRadius, centre.y - capRadius, capRadius * 2.0f, capRadius * 2.0f);

            g.setColour (colours::ink);
            g.drawEllipse (centre.x - capRadius, centre.y - capRadius, capRadius * 2.0f, capRadius * 2.0f,
                           radius * 0.05f);

            // Pointer.
            const float pointerW = radius * 0.12f;
            juce::Path pointer;
            pointer.addRoundedRectangle (-pointerW * 0.5f, -capRadius * 0.92f, pointerW, capRadius * 0.55f,
                                         pointerW * 0.4f);
            pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
            g.setColour (colours::silkscreen);
            g.fillPath (pointer);
        }
    };
}
