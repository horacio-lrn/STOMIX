#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

#include "StompLookAndFeel.h"

namespace stomix::ui
{
    /**
        Footswitch: a chrome bezel around a domed cap. The cap sinks when the effect is
        active and rises when bypassed. Clicking it toggles the pedal's enable parameter.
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

        void paintButton (juce::Graphics& g, bool isMouseOver, bool isDown) override
        {
            const auto area = getLocalBounds().toFloat().reduced (2.0f);
            const bool on = getToggleState();
            const float d = juce::jmin (area.getWidth(), area.getHeight());
            const auto outer = juce::Rectangle<float> (d, d).withCentre (area.getCentre());

            // Shadow under the switch.
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillEllipse (outer.translated (0.0f, d * 0.05f).expanded (-d * 0.02f));

            // Chrome bezel.
            juce::ColourGradient bezel (colours::chrome.brighter (0.4f), outer.getX(), outer.getY(),
                                        colours::chrome.darker (0.6f), outer.getRight(), outer.getBottom(), true);
            g.setGradientFill (bezel);
            g.fillEllipse (outer);
            g.setColour (colours::ink);
            g.drawEllipse (outer, d * 0.03f);

            // Cap: sinks when on, rises when bypassed. Pressing darkens it further.
            const float sink = on ? 0.06f : 0.0f;
            auto cap = outer.reduced (d * 0.14f).translated (0.0f, d * sink * 0.5f);
            const auto capBase = on ? juce::Colour (0xff8f2a20) : juce::Colour (0xff3d2e2b);
            juce::ColourGradient capFill (capBase.brighter (isDown ? 0.0f : 0.25f), cap.getX(), cap.getY(),
                                          capBase.darker (0.6f), cap.getRight(), cap.getBottom(), true);
            g.setGradientFill (capFill);
            g.fillEllipse (cap);

            g.setColour (colours::ink.withAlpha (0.8f));
            g.drawEllipse (cap, d * 0.02f);

            if (isMouseOver)
            {
                g.setColour (juce::Colours::white.withAlpha (0.08f));
                g.fillEllipse (cap);
            }
        }
    };

    /**
        Pilot LED. Its state comes from a callback, so it always shows the live
        enable/bypass state. Lit LEDs get a soft glow.
    */
    class PedalLed final : public juce::Component
    {
    public:
        void setLitColour (juce::Colour c) { litColour = c; }

        void setStateSource (std::function<bool()> source)
        {
            isOn = std::move (source);
        }

        void paint (juce::Graphics& g) override
        {
            const auto area = getLocalBounds().toFloat();
            const float d = juce::jmin (area.getWidth(), area.getHeight()) * 0.55f;
            const auto bulb = juce::Rectangle<float> (d, d).withCentre (area.getCentre());
            const bool on = isOn && isOn();

            // Housing.
            g.setColour (colours::ink);
            g.fillEllipse (bulb.expanded (d * 0.18f));

            if (on)
            {
                for (int i = 3; i >= 1; --i)
                {
                    g.setColour (litColour.withAlpha (0.12f / (float) i));
                    g.fillEllipse (bulb.expanded (d * 0.25f * (float) i));
                }
            }

            juce::ColourGradient lens (on ? litColour.brighter (0.7f) : colours::ledOff.brighter (0.2f),
                                       bulb.getX(), bulb.getY(),
                                       on ? litColour.darker (0.2f) : colours::ledOff.darker (0.5f),
                                       bulb.getRight(), bulb.getBottom(), true);
            g.setGradientFill (lens);
            g.fillEllipse (bulb);

            g.setColour (juce::Colours::white.withAlpha (on ? 0.7f : 0.15f));
            g.fillEllipse (bulb.getX() + d * 0.2f, bulb.getY() + d * 0.15f, d * 0.28f, d * 0.2f);
        }

    private:
        juce::Colour litColour { 0xffff4a36 };
        std::function<bool()> isOn;
    };

    /**
        Digital readout: a dark glass window with a title (the touched control), a large
        value and an optional detail line (for example the delay time in milliseconds).
    */
    class PedalLcd final : public juce::Component
    {
    public:
        std::function<juce::String()> title;
        std::function<juce::String()> value;
        std::function<juce::String()> detail;

        void setTextColour (juce::Colour c) { text = c; }

        void paint (juce::Graphics& g) override
        {
            const auto area = getLocalBounds().toFloat();
            const float corner = juce::jmin (area.getHeight() * 0.18f, 6.0f);

            // Bezel and glass.
            g.setColour (colours::ink);
            g.fillRoundedRectangle (area, corner + 2.0f);

            auto glass = area.reduced (2.0f);
            g.setColour (colours::lcdGlass);
            g.fillRoundedRectangle (glass, corner);

            // Scanlines.
            g.setColour (juce::Colours::black.withAlpha (0.18f));
            for (float yy = glass.getY() + 2.0f; yy < glass.getBottom(); yy += 3.0f)
                g.drawHorizontalLine ((int) yy, glass.getX(), glass.getRight());

            auto inner = glass.reduced (glass.getWidth() * 0.05f, glass.getHeight() * 0.10f);
            const auto top = inner.removeFromTop (inner.getHeight() * 0.45f);

            const auto titleText = title ? title() : juce::String();
            const auto valueText = value ? value() : juce::String();
            const auto detailText = detail ? detail() : juce::String();

            g.setColour (text.withAlpha (0.75f));
            g.setFont (juce::Font (juce::FontOptions (top.getHeight() * 0.85f).withStyle ("Bold")));
            g.drawText (titleText, top, juce::Justification::centredLeft, true);

            g.setColour (text);
            g.setFont (juce::Font (juce::FontOptions (inner.getHeight() * 0.85f).withStyle ("Bold")));
            g.drawText (valueText, inner.removeFromRight (inner.getWidth() * 0.6f).withTrimmedBottom (2.0f),
                        juce::Justification::centredRight, true);

            if (detailText.isNotEmpty())
            {
                g.setColour (text.withAlpha (0.6f));
                g.setFont (juce::Font (juce::FontOptions (inner.getHeight() * 0.55f)));
                g.drawText (detailText, inner, juce::Justification::centredLeft, true);
            }
        }

    private:
        juce::Colour text { 0xff8cffc0 };
    };
}
