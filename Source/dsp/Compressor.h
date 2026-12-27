#pragma once

#include "Common.h"

#include <cmath>

namespace stomix::dsp
{
    /**
        PEDAL 07 - COMPRESSOR

        Stereo-linked feed-forward compressor. A peak detector drives an
        attack/release envelope in the linear domain; the gain computer works in
        dB with a 6 dB soft knee. Both channels receive the same gain so the
        stereo image is preserved.
    */
    class Compressor
    {
    public:
        struct Params
        {
            float thresholdDb = -18.0f; // -48..0 dB
            float ratio       = 4.0f;   // 1:1 .. 20:1
            float attackMs    = 10.0f;  // 0.5..100 ms
            float releaseMs   = 150.0f; // 10..1000 ms
            float makeupDb    = 0.0f;   // 0..24 dB
        };

        void prepare (double sampleRate)
        {
            sr = sampleRate;
            reset();
        }

        void reset() noexcept
        {
            envelope = 0.0f;
        }

        void process (juce::AudioBuffer<float>& buffer, const Params& p) noexcept
        {
            const int n  = buffer.getNumSamples();
            const int chs = juce::jmin (2, buffer.getNumChannels());
            if (n <= 0 || chs <= 0)
                return;

            const float attackCoeff  = std::exp (-1.0f / (juce::jmax (0.1f, p.attackMs) * 0.001f * (float) sr));
            const float releaseCoeff = std::exp (-1.0f / (juce::jmax (1.0f, p.releaseMs) * 0.001f * (float) sr));
            const float ratio = juce::jmax (1.0f, p.ratio);

            float* left  = buffer.getWritePointer (0);
            float* right = chs > 1 ? buffer.getWritePointer (1) : nullptr;

            for (int i = 0; i < n; ++i)
            {
                const float l = sanitise (left[i]);
                const float r = right != nullptr ? sanitise (right[i]) : l;
                const float peak = juce::jmax (std::abs (l), std::abs (r));

                const float coeff = peak > envelope ? attackCoeff : releaseCoeff;
                envelope = coeff * envelope + (1.0f - coeff) * peak;

                const float envDb = 20.0f * std::log10 (juce::jmax (envelope, 1.0e-5f));
                const float gainDb = staticGainDb (envDb, p.thresholdDb, ratio) + p.makeupDb;
                const float g = std::pow (10.0f, gainDb / 20.0f);

                left[i] = softLimit (l * g);
                if (right != nullptr)
                    right[i] = softLimit (r * g);
            }
        }

    private:
        /**
            Identity below full scale. Above it the signal bends smoothly towards +/-2,
            so heavy makeup gain rounds off instead of hard-clipping.
        */
        static float softLimit (float x) noexcept
        {
            const float a = std::abs (x);
            if (a <= 1.0f)
                return x;

            const float y = 1.0f + std::tanh (a - 1.0f);
            return x < 0.0f ? -y : y;
        }

        /** Static curve in dB with a 6 dB soft knee. Returns a value <= 0. */
        static float staticGainDb (float x, float threshold, float ratio) noexcept
        {
            constexpr float knee = 6.0f;
            const float slope = 1.0f / ratio - 1.0f; // negative when ratio > 1
            const float over = x - threshold;

            if (2.0f * over < -knee)
                return 0.0f;

            if (2.0f * std::abs (over) <= knee)
            {
                const float t = over + knee * 0.5f;
                return slope * t * t / (2.0f * knee);
            }

            return slope * over;
        }

        double sr = 44100.0;
        float envelope = 0.0f;
    };
}
