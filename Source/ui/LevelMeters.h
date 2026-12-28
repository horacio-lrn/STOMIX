#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

#include "../Metering.h"
#include "StompLookAndFeel.h"

namespace stomix::ui
{
    /**
        Input and output meters for the header. Each row has a left and right bar in dB
        (-60 to +6). The UI polls the peaks from its timer and lets the display fall back slowly.
    */
    class LevelMeters final : public juce::Component
    {
    public:
        /** Called from the UI timer: takes the new peaks and decays the shown levels. */
        void update (Meters& meters)
        {
            bool changed = false;

            for (int slot = 0; slot < Meters::numSlots; ++slot)
            {
                const float incoming = meters.take (slot);
                const float shown = juce::jmax (incoming, levels[(size_t) slot] * decay);

                if (std::abs (shown - levels[(size_t) slot]) > 1.0e-4f)
                    changed = true;

                levels[(size_t) slot] = shown;
            }

            if (changed)
                repaint();
        }

        void paint (juce::Graphics& g) override
        {
            const auto area = getLocalBounds().toFloat();
            const float rowH = area.getHeight() / 2.0f;
            const char* names[2] = { "IN", "OUT" };

            for (int row = 0; row < 2; ++row)
            {
                auto r = juce::Rectangle<float> (area.getX(), area.getY() + row * rowH, area.getWidth(), rowH)
                             .reduced (0.0f, rowH * 0.12f);

                auto label = r.removeFromLeft (r.getWidth() * 0.24f);
                g.setColour (colours::silkscreen);
                g.setFont (juce::Font (juce::FontOptions (rowH * 0.42f).withStyle ("Bold")));
                g.drawText (names[row], label, juce::Justification::centredLeft, false);

                r.removeFromLeft (4.0f);

                const float barH = (r.getHeight() - 3.0f) / 2.0f;

                for (int ch = 0; ch < 2; ++ch)
                    drawBar (g, juce::Rectangle<float> (r.getX(), r.getY() + ch * (barH + 3.0f), r.getWidth(), barH),
                             levels[(size_t) (row * 2 + ch)]);
            }
        }

    private:
        static void drawBar (juce::Graphics& g, juce::Rectangle<float> bar, float level)
        {
            const float db = 20.0f * std::log10 (juce::jmax (level, 1.0e-6f));
            const float fraction = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 66.0f);

            g.setColour (juce::Colour (0xff070809));
            g.fillRoundedRectangle (bar, 2.0f);

            const auto colour = db >= 0.0f ? juce::Colour (0xffff3b30)
                              : db >= -12.0f ? juce::Colour (0xffffcc33)
                              : juce::Colour (0xff4cd964);

            g.setColour (colour);
            g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * fraction), 2.0f);
        }

        static constexpr float decay = 0.90f;
        std::array<float, Meters::numSlots> levels {};
    };
}
