#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>

namespace stomix::dsp
{
    /**
        PEDAL 04 - REVERB

        Built on JUCE's Freeverb implementation (juce::Reverb).

        Parameter mapping (Freeverb has no separate size/decay controls, so):
          - SIZE and DECAY are combined into Freeverb's room size, which sets the
            decay time (DECAY has the larger weight).
          - DAMPING maps directly to Freeverb's high-frequency damping.
          - MIX sets the wet level; the dry level is its complement.
    */
    class Reverb
    {
    public:
        struct Params
        {
            float size    = 0.5f;  // 0..1
            float decay   = 0.5f;  // 0..1
            float damping = 0.5f;  // 0..1
            float mix     = 0.25f; // 0..1 dry/wet
        };

        void prepare (double sampleRate)
        {
            reverb.setSampleRate (sampleRate);
            reverb.reset();
        }

        void reset() noexcept
        {
            reverb.reset();
        }

        void process (juce::AudioBuffer<float>& buffer, const Params& params) noexcept
        {
            if (buffer.getNumChannels() < 2 || buffer.getNumSamples() <= 0)
                return;

            const auto clamp01 = [] (float v) { return juce::jlimit (0.0f, 1.0f, v); };

            juce::Reverb::Parameters p;
            p.roomSize = clamp01 (0.4f * clamp01 (params.size) + 0.6f * clamp01 (params.decay));
            p.damping  = clamp01 (params.damping);
            p.wetLevel = clamp01 (params.mix);
            p.dryLevel = 1.0f - p.wetLevel;
            p.width    = 1.0f;
            p.freezeMode = 0.0f;
            reverb.setParameters (p);

            reverb.processStereo (buffer.getWritePointer (0),
                                  buffer.getWritePointer (1),
                                  buffer.getNumSamples());
        }

    private:
        juce::Reverb reverb;
    };
}
