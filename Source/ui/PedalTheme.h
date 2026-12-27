#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "../Effects.h"

namespace stomix::ui
{
    /** Surface treatment applied over the enclosure colour. */
    enum class TextureStyle
    {
        Worn,       // painted metal with speckle and wear
        Technical,  // engineering grid
        Circuit,    // printed traces
        Brushed     // brushed metal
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

        // Matt black with red graphics, aggressive.
        inline PedalTheme distortion()
        {
            PedalTheme t;
            t.name       = "DISTORTION";
            t.shellTop   = juce::Colour (0xff3b3b3f);
            t.shellBottom= juce::Colour (0xff121214);
            t.accent     = juce::Colour (0xffff3d2e);
            t.ledOn      = juce::Colour (0xffff3030);
            t.capColour  = juce::Colour (0xff1f1f22);
            t.legend     = juce::Colour (0xffe8e8e8);
            t.lcdText    = juce::Colour (0xffff7a5c);
            t.texture    = TextureStyle::Worn;
            t.seed       = 71;
            return t;
        }

        // Violet enclosure, dirty and organic.
        inline PedalTheme fuzz()
        {
            PedalTheme t;
            t.name       = "FUZZ";
            t.shellTop   = juce::Colour (0xff6d4fa0);
            t.shellBottom= juce::Colour (0xff2a1a4a);
            t.accent     = juce::Colour (0xffc79bff);
            t.ledOn      = juce::Colour (0xffd7a8ff);
            t.capColour  = juce::Colour (0xffe3d6f2);
            t.legend     = juce::Colour (0xffefe6ff);
            t.lcdText    = juce::Colour (0xffd9b8ff);
            t.texture    = TextureStyle::Worn;
            t.seed       = 83;
            return t;
        }

        // Silver and steel with a blue meter LED.
        inline PedalTheme compressor()
        {
            PedalTheme t;
            t.name       = "COMPRESSOR";
            t.shellTop   = juce::Colour (0xffc3cad3);
            t.shellBottom= juce::Colour (0xff6a7785);
            t.accent     = juce::Colour (0xff3fb0ff);
            t.ledOn      = juce::Colour (0xff5ac8ff);
            t.capColour  = juce::Colour (0xff2b313a);
            t.legend     = juce::Colour (0xff1b232d);
            t.lcdText    = juce::Colour (0xff9ee3ff);
            t.texture    = TextureStyle::Brushed;
            t.seed       = 97;
            return t;
        }

        // Green enclosure with a lime sweep indicator.
        inline PedalTheme phaser()
        {
            PedalTheme t;
            t.name       = "PHASER";
            t.shellTop   = juce::Colour (0xff5f9e4a);
            t.shellBottom= juce::Colour (0xff24431c);
            t.accent     = juce::Colour (0xffb8ff6a);
            t.ledOn      = juce::Colour (0xff9dff5a);
            t.capColour  = juce::Colour (0xffe7f4d6);
            t.legend     = juce::Colour (0xff10200b);
            t.lcdText    = juce::Colour (0xffc8ff8a);
            t.texture    = TextureStyle::Circuit;
            t.seed       = 109;
            return t;
        }

        // Deep navy with silver lettering.
        inline PedalTheme flanger()
        {
            PedalTheme t;
            t.name       = "FLANGER";
            t.shellTop   = juce::Colour (0xff3a4f8c);
            t.shellBottom= juce::Colour (0xff141f44);
            t.accent     = juce::Colour (0xff8fb0ff);
            t.ledOn      = juce::Colour (0xff7fa6ff);
            t.capColour  = juce::Colour (0xffd8e0f7);
            t.legend     = juce::Colour (0xffe6edff);
            t.lcdText    = juce::Colour (0xffb3c8ff);
            t.texture    = TextureStyle::Technical;
            t.seed       = 121;
            return t;
        }

        // Cream and rust, vintage amplifier look.
        inline PedalTheme tremolo()
        {
            PedalTheme t;
            t.name       = "TREMOLO";
            t.shellTop   = juce::Colour (0xffe8d7b0);
            t.shellBottom= juce::Colour (0xffa0653a);
            t.accent     = juce::Colour (0xffd9662b);
            t.ledOn      = juce::Colour (0xffff7a2e);
            t.capColour  = juce::Colour (0xff7d3d20);
            t.legend     = juce::Colour (0xff3a1c0e);
            t.lcdText    = juce::Colour (0xffffb07a);
            t.texture    = TextureStyle::Worn;
            t.seed       = 131;
            return t;
        }

        // Pink enclosure with a digital grid and cyan readout.
        inline PedalTheme bitcrusher()
        {
            PedalTheme t;
            t.name       = "BITCRUSH";
            t.shellTop   = juce::Colour (0xffe98ab5);
            t.shellBottom= juce::Colour (0xff8a2f57);
            t.accent     = juce::Colour (0xff7ff0ff);
            t.ledOn      = juce::Colour (0xff7ff0ff);
            t.capColour  = juce::Colour (0xff2a1a24);
            t.legend     = juce::Colour (0xff2a0d1a);
            t.lcdText    = juce::Colour (0xff7ff0ff);
            t.texture    = TextureStyle::Technical;
            t.seed       = 139;
            return t;
        }

        // Maroon tape deck with brushed faceplate.
        inline PedalTheme tapeSaturation()
        {
            PedalTheme t;
            t.name       = "TAPE SAT";
            t.shellTop   = juce::Colour (0xff7a2b33);
            t.shellBottom= juce::Colour (0xff3a1216);
            t.accent     = juce::Colour (0xffe0a060);
            t.ledOn      = juce::Colour (0xffff6a4a);
            t.capColour  = juce::Colour (0xffd9c9b5);
            t.legend     = juce::Colour (0xffecd9c0);
            t.lcdText    = juce::Colour (0xffffc48a);
            t.texture    = TextureStyle::Brushed;
            t.seed       = 149;
            return t;
        }

        /** The theme for an effect. The switch covers every EffectType, so a new effect cannot be left unthemed silently. */
        inline PedalTheme forEffect (stomix::EffectType type)
        {
            switch (type)
            {
                case stomix::EffectType::Overdrive:       return overdrive();
                case stomix::EffectType::Chorus:          return chorus();
                case stomix::EffectType::Delay:           return delay();
                case stomix::EffectType::Reverb:          return reverb();
                case stomix::EffectType::Distortion:      return distortion();
                case stomix::EffectType::Fuzz:            return fuzz();
                case stomix::EffectType::Compressor:      return compressor();
                case stomix::EffectType::Phaser:          return phaser();
                case stomix::EffectType::Flanger:         return flanger();
                case stomix::EffectType::Tremolo:         return tremolo();
                case stomix::EffectType::Bitcrusher:      return bitcrusher();
                case stomix::EffectType::TapeSaturation:  return tapeSaturation();
            }

            return overdrive();
        }
    }
}
