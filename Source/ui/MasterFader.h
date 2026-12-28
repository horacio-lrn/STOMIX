#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

#include "../Mapping.h"

namespace stomix::ui
{
    /**
        Horizontal master fader in the style of a mixer channel: a dark groove, a blue cap
        with grip ridges, a dB scale below the track, and a readout that follows the cap.

        It is still the master_level parameter (0..100%). The scale is where each dB value
        sits on that curve, so 0 dB is the default and the top of the track is +6 dB.
        Double-clicking returns the fader to 0 dB.
    */
    class MasterFader final : public juce::Slider
    {
    public:
        MasterFader()
        {
            setSliderStyle (juce::Slider::LinearHorizontal);
            setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            setRange (0.0, 1.0, 0.0);
            setDoubleClickReturnValue (true, unityValue());
        }

        /** The parameter value (0..1) that gives 0 dB. */
        static double unityValue() noexcept
        {
            return std::sqrt (0.5);
        }

        /** The parameter value (0..1) for a level in dB. */
        static float valueFromDb (float db) noexcept
        {
            return std::sqrt (std::pow (10.0f, db / 20.0f) * 0.5f);
        }

        /** Text for the readout: "+0.0 dB", "-6.0 dB" or "-INF dB". */
        static juce::String readout (double value)
        {
            const float gain = stomix::map::levelGain ((float) value);

            if (gain <= 0.0001f)
                return "-INF dB";

            const float db = 20.0f * std::log10 (gain);

            if (std::abs (db) < 0.05f)
                return "+0.0 dB";

            return (db > 0.0f ? "+" : "") + juce::String (db, 1) + " dB";
        }

        void paint (juce::Graphics& g) override
        {
            const auto bounds = getLocalBounds().toFloat();
            const float w = bounds.getWidth();
            const float h = bounds.getHeight();

            const float x0 = getPositionOfValue (0.0);
            const float x1 = getPositionOfValue (1.0);
            const float trackY = bounds.getY() + h * 0.50f;
            const float capX = getPositionOfValue (getValue());

            // Scale below the track.
            g.setFont (juce::Font (juce::FontOptions (h * 0.19f).withStyle ("Bold")));
            g.setColour (juce::Colour (0xffb9bdc4));

            for (const float db : { 6.0f, 3.0f, 0.0f, -3.0f, -6.0f, -12.0f, -24.0f })
            {
                const float x = getPositionOfValue (valueFromDb (db));
                g.drawLine (x, trackY + h * 0.14f, x, trackY + h * 0.20f, 1.0f);

                const juce::String text = db > 0.0f ? "+" + juce::String ((int) db)
                                        : db == 0.0f ? juce::String ("0")
                                                     : juce::String ((int) db);
                g.drawText (text, juce::Rectangle<float> (x - 22.0f, trackY + h * 0.22f, 44.0f, h * 0.26f),
                            juce::Justification::centred, false);
            }

            // Groove.
            const auto groove = juce::Rectangle<float> (x0, trackY - h * 0.05f, x1 - x0, h * 0.10f);
            g.setColour (juce::Colour (0xff070809));
            g.fillRoundedRectangle (groove, h * 0.05f);
            g.setColour (juce::Colour (0xff30333a));
            g.drawRoundedRectangle (groove, h * 0.05f, 1.0f);

            // Level below the cap, in blue like the cap.
            g.setColour (juce::Colour (0xff2a7de0).withAlpha (0.8f));
            g.fillRoundedRectangle (juce::Rectangle<float> (x0, trackY - h * 0.015f, capX - x0, h * 0.03f), h * 0.015f);

            // Cap: blue, with grip ridges.
            const float capW = h * 0.22f;
            const float capH = h * 0.44f;
            const auto cap = juce::Rectangle<float> (capW, capH).withCentre ({ capX, trackY });

            juce::ColourGradient capFill (juce::Colour (0xff5aa6ff), cap.getX(), cap.getY(),
                                          juce::Colour (0xff1b4f9c), cap.getX(), cap.getBottom(), false);
            g.setGradientFill (capFill);
            g.fillRoundedRectangle (cap, 3.0f);
            g.setColour (juce::Colour (0xff0a2352));
            g.drawRoundedRectangle (cap, 3.0f, 1.0f);

            g.setColour (juce::Colour (0xff0a2352).withAlpha (0.75f));
            for (int i = 1; i <= 3; ++i)
            {
                const float x = cap.getX() + capW * (float) i / 4.0f;
                g.drawLine (x, cap.getY() + capH * 0.2f, x, cap.getBottom() - capH * 0.2f, 1.0f);
            }

            // Readout above the cap, kept inside the component.
            const float bubbleW = juce::jlimit (60.0f, 96.0f, w * 0.24f);
            const float bubbleH = h * 0.28f;
            const float bubbleX = juce::jlimit (bounds.getX(), bounds.getRight() - bubbleW, capX - bubbleW * 0.5f);
            const auto bubble = juce::Rectangle<float> (bubbleX, bounds.getY(), bubbleW, bubbleH);

            g.setColour (juce::Colour (0xff070809));
            g.fillRoundedRectangle (bubble, 4.0f);
            g.setColour (juce::Colour (0xff3a3d42));
            g.drawRoundedRectangle (bubble, 4.0f, 1.0f);

            g.setColour (juce::Colour (0xff7ec8ff));
            g.setFont (juce::Font (juce::FontOptions (bubbleH * 0.62f).withStyle ("Bold")));
            g.drawText (readout (getValue()), bubble, juce::Justification::centred, false);
        }
    };
}
