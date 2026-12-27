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

    //==============================================================================
    // Shared helpers for the new effects
    /** Logarithmic LFO rate between minHz (0%) and maxHz (100%). */
    inline float lfoRateHz (float percent, float minHz, float maxHz) noexcept
    {
        return minHz * std::pow (maxHz / minHz, clamp01 (percent));
    }

    /** Bipolar amount: 0% is -limit, 50% is 0, 100% is +limit. */
    inline float bipolar (float percent, float limit) noexcept
    {
        return limit * (2.0f * clamp01 (percent) - 1.0f);
    }

    //==============================================================================
    // DISTORTION
    inline float distortionDriveDb (float percent) noexcept
    {
        return 36.0f * clamp01 (percent);
    }

    /** TONE: lowpass cutoff 1.2 kHz at 0% to 12 kHz at 100%, logarithmic. */
    inline float distortionToneHz (float percent) noexcept
    {
        return 1200.0f * std::pow (10.0f, clamp01 (percent));
    }

    //==============================================================================
    // FUZZ
    inline float fuzzDriveDb (float percent) noexcept
    {
        return 20.0f + 30.0f * clamp01 (percent);
    }

    inline float fuzzToneHz (float percent) noexcept
    {
        return 800.0f * std::pow (10.0f, clamp01 (percent));
    }

    /** BIAS: -0.3 to +0.3 offset before clipping; the asymmetry gives the fuzz its character. */
    inline float fuzzBias (float percent) noexcept
    {
        return bipolar (percent, 0.3f);
    }

    //==============================================================================
    // COMPRESSOR
    inline float compThresholdDb (float percent) noexcept
    {
        return -48.0f + 48.0f * clamp01 (percent);
    }

    /** RATIO: 1:1 at 0% to 20:1 at 100%, weighted so the musical range sits in the middle. */
    inline float compRatio (float percent) noexcept
    {
        return 1.0f + 19.0f * std::pow (clamp01 (percent), 1.5f);
    }

    /** ATTACK: 0.5 ms to 100 ms, logarithmic. */
    inline float compAttackMs (float percent) noexcept
    {
        return 0.5f * std::pow (200.0f, clamp01 (percent));
    }

    /** RELEASE: 10 ms to 1000 ms, logarithmic. */
    inline float compReleaseMs (float percent) noexcept
    {
        return 10.0f * std::pow (100.0f, clamp01 (percent));
    }

    inline float compMakeupDb (float percent) noexcept
    {
        return 24.0f * clamp01 (percent);
    }

    //==============================================================================
    // PHASER / FLANGER / TREMOLO
    /** Phaser sweep range in octaves: 0 to 3. */
    inline float phaserDepthOctaves (float percent) noexcept
    {
        return 3.0f * clamp01 (percent);
    }

    /** Flanger delay modulation in milliseconds: 0 to 2.5 ms. */
    inline float flangerDepthMs (float percent) noexcept
    {
        return 2.5f * clamp01 (percent);
    }

    //==============================================================================
    // BITCRUSHER
    /** BITS: 1 bit at 0% to 16 bits at 100% (100% is clean). */
    inline int crushBits (float percent) noexcept
    {
        return juce::roundToInt (1.0f + 15.0f * clamp01 (percent));
    }

    /** RATE: downsampling factor 32 at 0% to 1 at 100% (100% is the full sample rate). */
    inline float crushFactor (float percent) noexcept
    {
        return std::pow (2.0f, 5.0f * (1.0f - clamp01 (percent)));
    }

    //==============================================================================
    // TAPE SATURATION
    inline float tapeDriveDb (float percent) noexcept
    {
        return 12.0f * clamp01 (percent);
    }

    /** BIAS: a small asymmetry, -0.08 to +0.08. */
    inline float tapeBias (float percent) noexcept
    {
        return bipolar (percent, 0.08f);
    }

    /** WOW: up to 3 ms of slow delay modulation. */
    inline float tapeWowMs (float percent) noexcept
    {
        return 3.0f * clamp01 (percent);
    }

    /** FLUTTER: up to 0.3 ms of fast delay modulation. */
    inline float tapeFlutterMs (float percent) noexcept
    {
        return 0.3f * clamp01 (percent);
    }
}
