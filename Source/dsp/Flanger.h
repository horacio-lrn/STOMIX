#pragma once

#include "Common.h"

#include <array>
#include <cmath>

namespace stomix::dsp
{
    /**
        PEDAL 09 - FLANGER

        A short modulated delay (4.5 ms centre, swept up to +/-1.5 ms by DEPTH)
        with feedback written back into the line. Feedback is bipolar and capped
        at 0.9. The right channel's LFO is a quarter cycle ahead, so the comb
        notches move across the stereo field.
    */
    class Flanger
    {
    public:
        struct Params
        {
            float rateHz   = 0.3f;  // 0.05..5 Hz
            float depth    = 0.6f;  // 0..1
            float feedback = 0.5f;  // -0.9..0.9
            float mix      = 0.5f;  // 0..1
        };

        void prepare (double sampleRate)
        {
            sr = sampleRate;
            const int maxSamples = (int) std::ceil (0.010 * sampleRate);
            for (auto& s : states)
                s.line.prepare (maxSamples);
            reset();
        }

        void reset() noexcept
        {
            for (auto& s : states)
                s.line.reset();
            phase = 0.0;
        }

        void process (juce::AudioBuffer<float>& buffer, const Params& p) noexcept
        {
            const int n  = buffer.getNumSamples();
            const int chs = juce::jmin (2, buffer.getNumChannels());
            if (n <= 0 || chs <= 0)
                return;

            const double twoPi = juce::MathConstants<double>::twoPi;
            const double inc = twoPi * (double) juce::jlimit (0.05f, 5.0f, p.rateHz) / sr;
            const float fb    = juce::jlimit (-0.9f, 0.9f, p.feedback);
            const float m     = juce::jlimit (0.0f, 1.0f, p.mix);
            const float depth = juce::jlimit (0.0f, 1.0f, p.depth);
            const float baseSamples  = 0.0045f * (float) sr;
            const float sweepSamples = depth * 0.0015f * (float) sr;

            float* d[2] { buffer.getWritePointer (0), chs > 1 ? buffer.getWritePointer (1) : nullptr };

            for (int i = 0; i < n; ++i)
            {
                for (int ch = 0; ch < chs; ++ch)
                {
                    auto& st = states[(size_t) ch];
                    const float in = sanitise (d[ch][i]);

                    const float lfo = (float) std::sin (phase + ch * juce::MathConstants<double>::halfPi);
                    const float delayed = st.line.read (baseSamples + sweepSamples * lfo);

                    st.line.write (in + fb * delayed);
                    d[ch][i] = (1.0f - m) * in + m * 0.5f * (in + delayed);
                }

                phase += inc;
                if (phase >= twoPi)
                    phase -= twoPi;
            }
        }

    private:
        struct State
        {
            DelayLine line;
        };

        double sr = 44100.0;
        double phase = 0.0;
        std::array<State, 2> states;
    };
}
