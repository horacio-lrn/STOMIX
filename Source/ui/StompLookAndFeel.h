#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace stomix::ui
{
    /** Palette shared by the board, the pedals and the LCD readouts. */
    namespace colours
    {
        inline const juce::Colour boardTop     { 0xffc9462f };
        inline const juce::Colour boardBottom  { 0xff5e1a12 };
        inline const juce::Colour ink          { 0xff140f0d };
        inline const juce::Colour chrome       { 0xffdcd6c9 };
        inline const juce::Colour lcdGlass     { 0xff08120e };
        inline const juce::Colour lcdText      { 0xff8cffc0 };
        inline const juce::Colour silkscreen   { 0xfff4eee2 };
        inline const juce::Colour ledOff       { 0xff2a1412 };
    }

    /** Custom colour slot: the knob cap tint, set per pedal. */
    inline constexpr int knobCapColourId = 0x5f500001;

    /**
        Look and feel for the whole plugin: knobs with graduated scales, shadows, a
        hover halo and a position indicator; a metal fader; hardware-style buttons
        and a dark combo box.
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

            setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1a1312));
            setColour (juce::ComboBox::textColourId,       colours::silkscreen);
            setColour (juce::ComboBox::outlineColourId,    colours::chrome.withAlpha (0.35f));
            setColour (juce::ComboBox::arrowColourId,      colours::chrome);

            setColour (juce::Label::textColourId, colours::silkscreen);
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float startAngle, float endAngle,
                               juce::Slider& slider) override
        {
            const auto area   = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
            const auto centre = area.getCentre();
            const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
            const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
            const auto cap    = slider.findColour (knobCapColourId);
            const float angle = startAngle + sliderPos * (endAngle - startAngle);
            const bool hot    = slider.isMouseOverOrDragging();

            // Hover / drag halo.
            if (hot)
            {
                g.setColour (accent.withAlpha (0.22f));
                g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
            }

            // Graduated scale: 11 marks, every fifth one longer.
            const float scaleR = radius * 0.95f;
            for (int i = 0; i <= 10; ++i)
            {
                const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
                const bool major = (i % 5) == 0;
                const float len = radius * (major ? 0.14f : 0.08f);
                const auto outer = centre.getPointOnCircumference (scaleR, a);
                const auto inner = centre.getPointOnCircumference (scaleR - len, a);
                g.setColour (colours::silkscreen.withAlpha (major ? 0.95f : 0.55f));
                g.drawLine (juce::Line<float> (outer, inner), radius * (major ? 0.035f : 0.025f));
            }

            // Track and value arc.
            const float arcR = radius * 0.80f;
            const float arcW = radius * 0.075f;
            juce::Path track;
            track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
            g.setColour (colours::ink.withAlpha (0.7f));
            g.strokePath (track, juce::PathStrokeType (arcW, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));

            juce::Path valueArc;
            valueArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);
            g.setColour (accent);
            g.strokePath (valueArc, juce::PathStrokeType (arcW, juce::PathStrokeType::curved,
                                                          juce::PathStrokeType::rounded));

            // Drop shadow under the cap.
            const float capR = radius * 0.64f;
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillEllipse (centre.x - capR + radius * 0.05f, centre.y - capR + radius * 0.09f,
                           capR * 2.0f, capR * 2.0f);

            // Cap: radial gradient from a lit top-left edge to a shaded bottom-right.
            juce::ColourGradient body (cap.brighter (0.35f), centre.x - capR * 0.4f, centre.y - capR * 0.5f,
                                       cap.darker (0.65f), centre.x + capR * 0.7f, centre.y + capR * 0.9f, true);
            g.setGradientFill (body);
            g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

            // Knurled grip ring.
            g.setColour (juce::Colours::black.withAlpha (0.18f));
            for (int k = 0; k < 48; ++k)
            {
                const float a = (float) k * juce::MathConstants<float>::twoPi / 48.0f;
                g.drawLine (juce::Line<float> (centre.getPointOnCircumference (capR * 0.90f, a),
                                               centre.getPointOnCircumference (capR * 0.98f, a)),
                            radius * 0.012f);
            }

            // Rim highlight and outline.
            g.setColour (juce::Colours::white.withAlpha (0.28f));
            g.drawEllipse (centre.x - capR * 0.96f, centre.y - capR * 0.96f, capR * 1.92f, capR * 1.92f,
                           radius * 0.02f);
            g.setColour (colours::ink.withAlpha (0.85f));
            g.drawEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, radius * 0.035f);

            // Position indicator: a pointer line and a bright dot at the current value.
            g.setColour (colours::ink);
            g.drawLine (juce::Line<float> (centre, centre.getPointOnCircumference (capR * 0.72f, angle)),
                        radius * 0.07f);

            const auto dot = centre.getPointOnCircumference (capR * 0.72f, angle);
            g.setColour (juce::Colours::white);
            g.fillEllipse (dot.x - radius * 0.05f, dot.y - radius * 0.05f, radius * 0.10f, radius * 0.10f);
        }

        void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float minSliderPos, float maxSliderPos,
                               juce::Slider::SliderStyle style, juce::Slider& slider) override
        {
            if (style != juce::Slider::LinearHorizontal)
            {
                LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos,
                                                  minSliderPos, maxSliderPos, style, slider);
                return;
            }

            const auto area  = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
            const float trackH = height * 0.22f;
            const auto track = juce::Rectangle<float> (area.getX() + 4.0f, area.getCentreY() - trackH * 0.5f,
                                                       area.getWidth() - 8.0f, trackH);

            g.setColour (colours::ink);
            g.fillRoundedRectangle (track, trackH * 0.5f);

            const float thumbX = sliderPos;
            g.setColour (slider.findColour (juce::Slider::trackColourId).withAlpha (0.85f));
            g.fillRoundedRectangle (track.withRight (thumbX), trackH * 0.5f);

            const float r = height * 0.36f;
            juce::ColourGradient chrome (colours::chrome.brighter (0.4f), thumbX - r * 0.4f, area.getCentreY() - r,
                                         colours::chrome.darker (0.5f), thumbX + r * 0.5f, area.getCentreY() + r, true);
            g.setGradientFill (chrome);
            g.fillEllipse (thumbX - r, area.getCentreY() - r, r * 2.0f, r * 2.0f);
            g.setColour (colours::ink.withAlpha (0.8f));
            g.drawEllipse (thumbX - r, area.getCentreY() - r, r * 2.0f, r * 2.0f, 1.5f);
        }

        void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                                   bool isMouseOverButton, bool isButtonDown) override
        {
            auto area = button.getLocalBounds().toFloat().reduced (1.0f);
            const float corner = juce::jmin (area.getHeight() * 0.3f, 8.0f);

            auto base = backgroundColour;
            if (isButtonDown)        base = base.darker (0.3f);
            else if (isMouseOverButton) base = base.brighter (0.15f);

            juce::ColourGradient face (base.brighter (0.2f), area.getX(), area.getY(),
                                       base.darker (0.4f), area.getX(), area.getBottom(), false);
            g.setGradientFill (face);
            g.fillRoundedRectangle (area, corner);

            // Bevel: light top edge, dark bottom edge.
            g.setColour (juce::Colours::white.withAlpha (isButtonDown ? 0.05f : 0.18f));
            g.drawHorizontalLine ((int) area.getY() + 1, area.getX() + corner, area.getRight() - corner);
            g.setColour (colours::ink.withAlpha (0.8f));
            g.drawRoundedRectangle (area, corner, 1.2f);
        }

        void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                           int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox& box) override
        {
            auto area = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (1.0f);
            const float corner = 6.0f;

            g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
            g.fillRoundedRectangle (area, corner);
            g.setColour (box.findColour (juce::ComboBox::outlineColourId));
            g.drawRoundedRectangle (area, corner, 1.2f);

            // Arrow.
            const auto arrowArea = juce::Rectangle<float> ((float) buttonX, (float) buttonY,
                                                           (float) buttonW, (float) buttonH).reduced (buttonW * 0.3f, buttonH * 0.35f);
            juce::Path arrow;
            arrow.addTriangle (arrowArea.getX(), arrowArea.getY(),
                               arrowArea.getRight(), arrowArea.getY(),
                               arrowArea.getCentreX(), arrowArea.getBottom());
            g.setColour (box.findColour (juce::ComboBox::arrowColourId).withAlpha (isButtonDown ? 0.6f : 1.0f));
            g.fillPath (arrow);
        }
    };
}
