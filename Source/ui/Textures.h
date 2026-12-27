#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace stomix::ui::textures
{
    /**
        Procedural surface textures. Each is generated once into a small tile and then
        drawn with Graphics::setTiledImageFill, so painting stays cheap at any window size.
        Generation is deterministic (fixed seeds), so the look is the same on every machine.
    */

    /** Fine speckle, like a painted or powder-coated enclosure. */
    inline juce::Image speckle (int size, juce::uint64 seed, float strength = 1.0f)
    {
        juce::Image img (juce::Image::ARGB, size, size, true);
        juce::Graphics g (img);
        juce::Random rng ((juce::int64) seed);

        const int count = (int) ((float) (size * size) * 0.35f * strength);
        for (int i = 0; i < count; ++i)
        {
            const bool light = rng.nextBool();
            g.setColour ((light ? juce::Colours::white : juce::Colours::black)
                             .withAlpha (rng.nextFloat() * 0.10f * strength));
            g.fillRect (rng.nextInt (size), rng.nextInt (size), 1 + rng.nextInt (2), 1);
        }

        return img;
    }

    /** Horizontal brushed-metal streaks. */
    inline juce::Image brushed (int size, juce::uint64 seed)
    {
        juce::Image img (juce::Image::ARGB, size, size, true);
        juce::Graphics g (img);
        juce::Random rng ((juce::int64) seed);

        for (int y = 0; y < size; ++y)
        {
            const bool light = rng.nextFloat() > 0.45f;
            g.setColour ((light ? juce::Colours::white : juce::Colours::black)
                             .withAlpha (rng.nextFloat() * 0.09f));
            g.drawHorizontalLine (y, 0.0f, (float) size);
        }

        return img;
    }

    /** Fine engineering grid with small pads, for the technical (delay) enclosure. */
    inline juce::Image technical (int size, juce::uint64 seed)
    {
        juce::Image img (juce::Image::ARGB, size, size, true);
        juce::Graphics g (img);
        juce::Random rng ((juce::int64) seed);

        g.setColour (juce::Colours::white.withAlpha (0.05f));
        for (int i = 0; i <= size; i += 16)
        {
            g.drawVerticalLine (i, 0.0f, (float) size);
            g.drawHorizontalLine (i, 0.0f, (float) size);
        }

        for (int i = 0; i < 18; ++i)
        {
            const int x = rng.nextInt (size - 6);
            const int y = rng.nextInt (size - 6);
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.drawEllipse ((float) x, (float) y, 5.0f, 5.0f, 1.0f);
        }

        return img;
    }

    /** Printed-circuit traces, for the chorus enclosure. */
    inline juce::Image circuit (int size, juce::uint64 seed)
    {
        juce::Image img (juce::Image::ARGB, size, size, true);
        juce::Graphics g (img);
        juce::Random rng ((juce::int64) seed);

        for (int trace = 0; trace < 22; ++trace)
        {
            float x = (float) rng.nextInt (size);
            float y = (float) rng.nextInt (size);
            juce::Path path;
            path.startNewSubPath (x, y);

            for (int seg = 0; seg < 4; ++seg)
            {
                if (rng.nextBool()) x += (float) (rng.nextBool() ? 1 : -1) * (8 + rng.nextInt (24));
                else                y += (float) (rng.nextBool() ? 1 : -1) * (8 + rng.nextInt (24));
                path.lineTo (x, y);
            }

            g.setColour (juce::Colours::white.withAlpha (0.10f));
            g.strokePath (path, juce::PathStrokeType (1.0f));
            g.fillEllipse (x - 2.0f, y - 2.0f, 4.0f, 4.0f);
        }

        return img;
    }

    /** Coarse grain for the pedalboard surface. */
    inline juce::Image grain (int size, juce::uint64 seed)
    {
        return speckle (size, seed, 1.8f);
    }
}
