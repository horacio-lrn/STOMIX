#pragma once

#include "Common.h"

#include <array>
#include <cmath>

namespace stomix::dsp
{
    /**
        PEDAL 11 - BITCRUSHER

        Sample-rate reduction (sample and hold, with a two-pole lowpass ahead of
        the hold to limit aliasing as far as the effect allows) followed by
        bit-depth reduction. Rate and bit depth are both continuous with 100%
        meaning clean.
    */
    class Bitcrusher
    {
    public:
        struct Params
        {
            int bits      = 16;    // 1..16
            float factor  = 1.0f;  // sample-rate divisor, 1..32 (fractional allowed)
            float mix     = 1.0f;  // 0..1
            float gain    = 1.0f;  // linear output level
        };

        void prepare (double sampleRate)
        {
            sr = sampleRate;
            for (auto& s : states)
            {
                s.lp1.prepare (sampleRate);
                s.lp2.prepare (sampleRate);
            }
            reset();
        }

        void reset() noexcept
        {
            for (auto& s : states)
            {
                s.lp1.reset();
                s.lp2.reset();
                s.held = 0.0f;
                s.counter = 1.0f; // take a fresh sample on the first frame
            }
        }

        void process (juce::AudioBuffer<float>& buffer, const Params& p) noexcept
        {
            const int n  = buffer.getNumSamples();
            const int chs = juce::jmin (2, buffer.getNumChannels());
            if (n <= 0 || chs <= 0)
                return;

            const float factor = juce::jlimit (1.0f, 32.0f, p.factor);
            const int bits = juce::jlimit (1, 16, p.bits);
            const float q = (float) (1 << (bits - 1));
            const float m = juce::jlimit (0.0f, 1.0f, p.mix);
            const float outGain = juce::jlimit (0.0f, 2.0f, p.gain);
            const float aaCutoff = 0.45f * (float) sr / factor;

            for (int ch = 0; ch < chs; ++ch)
            {
                auto& s = states[(size_t) ch];
                s.lp1.setCutoff (aaCutoff);
                s.lp2.setCutoff (aaCutoff);

                float* d = buffer.getWritePointer (ch);
                for (int i = 0; i < n; ++i)
                {
                    const float in = sanitise (d[i]);
                    const float filtered = s.lp2.process (s.lp1.process (in));

                    s.counter += 1.0f;
                    if (s.counter >= factor)
                    {
                        s.counter -= factor;
                        s.held = filtered;
                    }

                    const float crushed = std::round (juce::jlimit (-1.0f, 1.0f, s.held) * q) / q;
                    const float wet = (1.0f - m) * in + m * crushed;
                    d[i] = juce::jlimit (-2.0f, 2.0f, wet * outGain);
                }
            }
        }

    private:
        struct State
        {
            OnePoleLowpass lp1;
            OnePoleLowpass lp2;
            float held = 0.0f;
            float counter = 1.0f;
        };

        double sr = 44100.0;
        std::array<State, 2> states;
    };
}
