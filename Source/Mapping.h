#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>

/**
    Conversion between the user-facing 0-100% scale and the internal DSP units.

    Every adjustable parameter is stored as a normalised value in [0, 1] and shown as a
    percentage. The functions here turn that percentage into the value the DSP needs.
    The forward functions (percent -> DSP) run on every block; the inverse functions
    (DSP -> percent) are used to write presets and to migrate states saved by Alpha 0.1.

    Curves:
      - Time and rate are logarithmic (pitch and time are heard logarithmically).
      - Level and master are a power curve, so 0% is silence and 100% is +6 dB.
      - Drive has a gentle curve so the musical range sits in the middle of the knob.
      - Feedback is capped at 90% so repeats can never run away.
*/
namespace stomix::map
{
    inline float clamp01 (float v) noexcept
    {
        return juce::jlimit (0.0f, 1.0f, v);
    }

    //==============================================================================
    // OVERDRIVE
    /** DRIVE: returns the 0..1 drive the DSP expects (it maps this to 0..40 dB). */
    inline float overdriveDrive (float percent) noexcept
    {
        return std::pow (clamp01 (percent), 1.5f);
    }

    inline float overdriveDriveInverse (float drive) noexcept
    {
        return std::pow (clamp01 (drive), 1.0f / 1.5f);
    }

    /** LEVEL: gain = 2 * p^2, so 0% is mute, ~71% is 0 dB and 100% is +6 dB. Returns dB. */
    inline float levelDb (float percent) noexcept
    {
        const float p = clamp01 (percent);
        if (p <= 0.0f)
            return -100.0f;

        return 20.0f * std::log10 (2.0f * p * p);
    }

    inline float levelGain (float percent) noexcept
    {
        return juce::Decibels::decibelsToGain (levelDb (percent));
    }

    inline float levelPercentFromGain (float gain) noexcept
    {
        return std::sqrt (clamp01 (gain / 2.0f));
    }

    inline float levelPercentFromDb (float db) noexcept
    {
        return levelPercentFromGain (juce::Decibels::decibelsToGain (db));
    }

    //==============================================================================
    // CHORUS
    /** RATE: 0.05 Hz at 0% to 5 Hz at 100%, logarithmic. */
    inline float chorusRateHz (float percent) noexcept
    {
        return 0.05f * std::pow (100.0f, clamp01 (percent));
    }

    inline float chorusRatePercentFromHz (float hz) noexcept
    {
        return clamp01 (std::log (juce::jmax (hz, 0.05f) / 0.05f) / std::log (100.0f));
    }

    /** DEPTH and MIX are linear: the DSP takes them directly as 0..1. */
    inline float chorusDepth (float percent) noexcept
    {
        return clamp01 (percent);
    }

    //==============================================================================
    // DELAY
    /** TIME: 1 ms at 0% to 2000 ms at 100%, logarithmic. */
    inline float delayTimeMs (float percent) noexcept
    {
        return std::pow (2000.0f, clamp01 (percent));
    }

    inline float delayTimePercentFromMs (float ms) noexcept
    {
        return clamp01 (std::log (juce::jmax (ms, 1.0f)) / std::log (2000.0f));
    }

    /** FEEDBACK: 0..90%, the cap keeps the repeats from running away. */
    inline float delayFeedback (float percent) noexcept
    {
        return 0.9f * clamp01 (percent);
    }

    inline float delayFeedbackPercentFromValue (float feedback) noexcept
    {
        return clamp01 (feedback / 0.9f);
    }

    //==============================================================================
    // REVERB (Freeverb takes 0..1 directly; SIZE and DECAY are combined in the DSP)
    inline float reverbUnit (float percent) noexcept
    {
        return clamp01 (percent);
    }
}
