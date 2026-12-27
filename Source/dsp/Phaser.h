#pragma once

#include "Common.h"

#include <array>
#include <cmath>

namespace stomix::dsp
{
    /**
        PEDAL 08 - PHASER

        Six first-order all-pass stages per channel, swept by a sine LFO. The
        right channel's LFO is a quarter cycle ahead for stereo movement.
        Feedback is bipolar and bounded below 1, so the all-pass loop stays
        stable. The output mixes dry and wet at half amplitude each, which keeps
        the notches without dropping the level.
    */
    class Phaser
    {
    public:
        struct Params
        {
            float rateHz   = 0.5f;  // 0.05..10 Hz
            float depthOct = 1.5f;  // 0..3 octaves of sweep
            float feedback = 0.0f;  // -0.85..0.85
            float mix      = 0.5f;  // 0..1
        };

        void prepare (double sampleRate)
        {
            sr = sampleRate;
            reset();
        }

        void reset() noexcept
        {
            for (auto& s : states)
                s = State();
            phase = 0.0;
        }

        void process (juce::AudioBuffer<float>& buffer, const Params& p) noexcept
        {
            const int n  = buffer.getNumSamples();
            const int chs = juce::jmin (2, buffer.getNumChannels());
            if (n <= 0 || chs <= 0)
                return;

            const double twoPi = juce::MathConstants<double>::twoPi;
            const double inc = twoPi * (double) juce::jlimit (0.05f, 10.0f, p.rateHz) / sr;
            const float fb = juce::jlimit (-0.85f, 0.85f, p.feedback);
            const float m  = juce::jlimit (0.0f, 1.0f, p.mix);
            const float depth = juce::jlimit (0.0f, 3.0f, p.depthOct);

            float* d[2] { buffer.getWritePointer (0), chs > 1 ? buffer.getWritePointer (1) : nullptr };

            for (int i = 0; i < n; ++i)
            {
                for (int ch = 0; ch < chs; ++ch)
                {
                    auto& st = states[(size_t) ch];
                    const float in = sanitise (d[ch][i]);

                    const float lfo = (float) std::sin (phase + ch * juce::MathConstants<double>::halfPi);
                    const float fc = 300.0f * std::pow (2.0f, depth * (0.5f + 0.5f * lfo));
                    const float t = std::tan (juce::MathConstants<float>::pi * juce::jmin (fc, 0.45f * (float) sr) / (float) sr);
                    const float a = (t - 1.0f) / (t + 1.0f);

                    float y = in + fb * st.lastWet;
                    for (auto& stage : st.stages)
                    {
                        const float o = a * y + stage.x1 - a * stage.y1;
                        stage.x1 = y;
                        stage.y1 = o;
                        y = o;
                    }

                    st.lastWet = juce::jlimit (-4.0f, 4.0f, sanitise (y));
                    d[ch][i] = (1.0f - m) * in + m * 0.5f * (in + st.lastWet);
                }

                phase += inc;
                if (phase >= twoPi)
                    phase -= twoPi;
            }
        }

    private:
        struct AllPassStage
        {
            float x1 = 0.0f;
            float y1 = 0.0f;
        };

        struct State
        {
            std::array<AllPassStage, 6> stages;
            float lastWet = 0.0f;
        };

        double sr = 44100.0;
        double phase = 0.0;
        std::array<State, 2> states;
    };
}
