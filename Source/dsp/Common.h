#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace stomix::dsp
{
    /** Replaces NaN and infinities with silence so one bad sample can never poison a chain. */
    inline float sanitise (float x) noexcept
    {
        return std::isfinite (x) ? x : 0.0f;
    }

    /** One-pole lowpass with the cutoff given in Hz. */
    struct OnePoleLowpass
    {
        void prepare (double sampleRate) noexcept
        {
            sr = sampleRate;
            reset();
        }

        void setCutoff (float hz) noexcept
        {
            const float fc = juce::jlimit (5.0f, 0.45f * (float) sr, hz);
            a = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * fc / (float) sr);
        }

        float process (float x) noexcept
        {
            y += a * (x - y);
            return y;
        }

        void reset() noexcept { y = 0.0f; }

        double sr = 44100.0;
        float a   = 1.0f;
        float y   = 0.0f;
    };

    /** First-order DC blocker. */
    struct DcBlocker
    {
        float process (float x) noexcept
        {
            const float out = x - x1 + R * y1;
            x1 = x;
            y1 = out;
            return out;
        }

        void reset() noexcept
        {
            x1 = 0.0f;
            y1 = 0.0f;
        }

        static constexpr float R = 0.995f;
        float x1 = 0.0f;
        float y1 = 0.0f;
    };

    /** Circular buffer with fractional, linearly interpolated reads. */
    class DelayLine
    {
    public:
        void prepare (int maxSamples)
        {
            buffer.assign ((size_t) juce::jmax (8, maxSamples + 4), 0.0f);
            writePos = 0;
        }

        void reset() noexcept
        {
            std::fill (buffer.begin(), buffer.end(), 0.0f);
            writePos = 0;
        }

        void write (float x) noexcept
        {
            buffer[(size_t) writePos] = x;
            writePos = (writePos + 1) % size();
        }

        /** Returns the sample written `delay` writes ago. Valid for delay in [1, size - 2]. */
        float read (float delay) const noexcept
        {
            const int n = size();
            const float d = juce::jlimit (1.0f, (float) (n - 2), delay);

            float pos = (float) writePos - d;
            while (pos < 0.0f)
                pos += (float) n;

            const int i0 = (int) pos % n;
            const int i1 = (i0 + 1) % n;
            const float frac = pos - (float) i0;
            const float a = buffer[(size_t) i0];
            const float b = buffer[(size_t) i1];
            return a + frac * (b - a);
        }

        int size() const noexcept { return (int) buffer.size(); }

    private:
        std::vector<float> buffer;
        int writePos = 0;
    };
}
