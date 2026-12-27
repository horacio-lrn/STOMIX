#pragma once

#include <juce_core/juce_core.h>

#include "../Effects.h"
#include "../Mapping.h"

namespace stomix::ui
{
    namespace detail
    {
        inline juce::String levelText (float level)
        {
            return level <= 0.001f ? juce::String ("MUTE") : juce::String (stomix::map::levelDb (level), 1) + " dB";
        }

        inline juce::String msText (float ms)
        {
            return ms < 1000.0f ? juce::String (juce::roundToInt (ms)) + " ms"
                                : juce::String (ms / 1000.0f, 2) + " s";
        }

        inline juce::String hzText (float hz)
        {
            return juce::String (hz, hz < 10.0f ? 2 : 1) + " Hz";
        }

        inline juce::String kHzText (float hz)
        {
            return juce::String (hz / 1000.0f, 1) + " kHz";
        }
    }

    /**
        The unit line shown under a knob's percentage, for example "180 ms" or "-6.0 dB".
        Returns an empty string for knobs whose percentage already says everything.
    */
    inline juce::String pedalDetailText (int effect, int knob, double value)
    {
        namespace m = stomix::map;
        using namespace detail;
        using stomix::EffectType;

        const float v = (float) value;

        switch (static_cast<EffectType> (effect))
        {
            case EffectType::Overdrive:
                if (knob == 2) return levelText (v);
                break;

            case EffectType::Chorus:
                if (knob == 0) return hzText (m::chorusRateHz (v));
                break;

            case EffectType::Delay:
                if (knob == 0) return msText (m::delayTimeMs (v));
                break;

            case EffectType::Reverb:
                break;

            case EffectType::Distortion:
                if (knob == 0) return juce::String (m::distortionDriveDb (v), 1) + " dB";
                if (knob == 1) return kHzText (m::distortionToneHz (v));
                if (knob == 2) return levelText (v);
                break;

            case EffectType::Fuzz:
                if (knob == 0) return juce::String (m::fuzzDriveDb (v), 1) + " dB";
                if (knob == 1) return kHzText (m::fuzzToneHz (v));
                if (knob == 2) return levelText (v);
                if (knob == 3) return juce::String (m::fuzzBias (v), 2);
                break;

            case EffectType::Compressor:
                if (knob == 0) return juce::String (m::compThresholdDb (v), 1) + " dB";
                if (knob == 1) return juce::String (m::compRatio (v), 1) + ":1";
                if (knob == 2) return msText (m::compAttackMs (v));
                if (knob == 3) return msText (m::compReleaseMs (v));
                if (knob == 4) return juce::String (m::compMakeupDb (v), 1) + " dB";
                break;

            case EffectType::Phaser:
                if (knob == 0) return hzText (m::lfoRateHz (v, 0.05f, 10.0f));
                if (knob == 1) return juce::String (m::phaserDepthOctaves (v), 2) + " oct";
                break;

            case EffectType::Flanger:
                if (knob == 0) return hzText (m::lfoRateHz (v, 0.05f, 5.0f));
                break;

            case EffectType::Tremolo:
                if (knob == 0) return hzText (m::lfoRateHz (v, 0.5f, 20.0f));
                break;

            case EffectType::Bitcrusher:
                if (knob == 0) return juce::String (m::crushBits (v)) + " bit";
                if (knob == 1) return juce::String (m::crushFactor (v), 1) + " x";
                break;

            case EffectType::TapeSaturation:
                if (knob == 0) return juce::String (m::tapeDriveDb (v), 1) + " dB";
                if (knob == 3) return juce::String (m::tapeWowMs (v), 2) + " ms";
                if (knob == 4) return juce::String (m::tapeFlutterMs (v), 2) + " ms";
                break;
        }

        return {};
    }
}
