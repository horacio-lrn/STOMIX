#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace stomix::ui
{
    /** Surface treatment applied over the enclosure colour. */
    enum class TextureStyle
    {
        Worn,       // painted metal with speckle and wear
        Technical,  // engineering grid, for the delay
        Circuit,    // printed traces, for the chorus
        Brushed     // brushed metal, for the reverb
    };

    /** Everything that gives one pedal its own identity. */
    struct PedalTheme
    {
        juce::String name;
        juce::Colour shellTop;
        juce::Colour shellBottom;
        juce::Colour accent;      // knob value arc and LCD highlight
        juce::Colour ledOn;
        juce::Colour capColour;   // knob cap tint
        juce::Colour legend;      // silkscreen lettering
        juce::Colour lcdText;
        TextureStyle texture;
        juce::uint64 seed;
    };

    namespace themes
    {
        // Warm, worn painted metal in mustard and olive.
        inline PedalTheme overdrive()
        {
            PedalTheme t;
            t.name       = "OVERDRIVE";
            t.shellTop   = juce::Colour (0xffd9a441);
            t.shellBottom= juce::Colour (0xff7a4d17);
            t.accent     = juce::Colour (0xffffb23a);
            t.ledOn      = juce::Colour (0xffffb020);
            t.capColour  = juce::Colour (0xfff2e6c8);
            t.legend     = juce::Colour (0xff2b1a08);
            t.lcdText    = juce::Colour (0xffffd27a);
            t.texture    = TextureStyle::Worn;
            t.seed       = 11;
            return t;
        }

        // Dark bronze and charcoal, technical and tape-era.
        inline PedalTheme delay()
        {
            PedalTheme t;
            t.name       = "DELAY";
            t.shellTop   = juce::Colour (0xff6b5336);
            t.shellBottom= juce::Colour (0xff231b14);
            t.accent     = juce::Colour (0xffd6a25c);
            t.ledOn      = juce::Colour (0xffff5a3c);
            t.capColour  = juce::Colour (0xff3a2d22);
            t.legend     = juce::Colour (0xffe9d2a8);
            t.lcdText    = juce::Colour (0xffffb36b);
            t.texture    = TextureStyle::Technical;
            t.seed       = 23;
            return t;
        }

        // Teal enclosure with cool cyan indicators.
        inline PedalTheme chorus()
        {
            PedalTheme t;
            t.name       = "CHORUS";
            t.shellTop   = juce::Colour (0xff3c9aa0);
            t.shellBottom= juce::Colour (0xff12454b);
            t.accent     = juce::Colour (0xff57e3ff);
            t.ledOn      = juce::Colour (0xff4fe6ff);
            t.capColour  = juce::Colour (0xffd3ecef);
            t.legend     = juce::Colour (0xffe2fbff);
            t.lcdText    = juce::Colour (0xff7ef3ff);
            t.texture    = TextureStyle::Circuit;
            t.seed       = 37;
            return t;
        }

        // Slate blue and silver, premium and spacious.
        inline PedalTheme reverb()
        {
            PedalTheme t;
            t.name       = "REVERB";
            t.shellTop   = juce::Colour (0xff7b8ea6);
            t.shellBottom= juce::Colour (0xff2c3a4d);
            t.accent     = juce::Colour (0xffb9d4f2);
            t.ledOn      = juce::Colour (0xffe2f1ff);
            t.capColour  = juce::Colour (0xffe8edf3);
            t.legend     = juce::Colour (0xffeef4fb);
            t.lcdText    = juce::Colour (0xffcfe6ff);
            t.texture    = TextureStyle::Brushed;
            t.seed       = 53;
            return t;
        }
    }
}
