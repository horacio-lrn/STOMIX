#pragma once

#include "Common.h"

#include <array>
#include <cmath>

namespace stomix::dsp
{
    /**
        PEDAL 06 - FUZZ

        Heavy gain with a DC bias before a two-stage algebraic clipper. The bias
        makes the two half-waves clip differently (the characteristic fuzz growl);
        a DC blocker removes the offset it leaves behind, and a tone lowpass
        tames the fizz.
    */
    class Fuzz
    {
    public:
        struct Params
        {
            float driveDb = 35.0f;   // 20..50 dB pre-gain
            float bias    = 0.0f;    // -0.3..0.3
            float toneHz  = 2500.0f;
            float volume  = 1.0f;    // linear output
        };

        void prepare (double sampleRate)
        {
            for (auto& s : states)
            {
                s.tone.prepare (sampleRate);
                s.dc = DcBlocker();
            }
            reset();
        }

        void reset() noexcept
        {
            for (auto& s : states)
            {
                s.tone.reset();
                s.dc.reset();
            }
        }

        void process (juce::AudioBuffer<float>& buffer, const Params& p) noexcept
        {
            const int n  = buffer.getNumSamples();
            const int chs = juce::jmin (2, buffer.getNumChannels());
            if (n <= 0 || chs <= 0)
                return;

            const float gain = std::pow (10.0f, p.driveDb / 20.0f);
            const float bias = juce::jlimit (-0.3f, 0.3f, p.bias);
            const float vol  = 0.8f * juce::jlimit (0.0f, 2.0f, p.volume);

            for (int ch = 0; ch < chs; ++ch)
            {
                auto& s = states[(size_t) ch];
                s.tone.setCutoff (p.toneHz);

                float* d = buffer.getWritePointer (ch);
                for (int i = 0; i < n; ++i)
                {
                    const float x = sanitise (d[i]);
                    const float in = x * gain + bias;

                    // Stage 1: algebraic soft clip, bounded to (-1, 1).
                    const float a = in / (1.0f + std::abs (in));
                    // Stage 2: steeper knee, still bounded to (-1, 1).
                    const float b = 1.6f * a / (1.0f + 0.6f * std::abs (a));

                    float y = s.dc.process (b);
                    y = s.tone.process (y);

                    d[i] = juce::jlimit (-1.0f, 1.0f, y * vol);
                }
            }
        }

    private:
        struct State
        {
            OnePoleLowpass tone;
            DcBlocker dc;
        };

        std::array<State, 2> states;
    };
}
