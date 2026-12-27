#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>

namespace stomix::dsp
{
    /**
        PEDAL 10 - TREMOLO

        Amplitude modulation from a shared LFO. SHAPE morphs the waveform from
        sine to triangle (0..50%) and from triangle to square (50..100%). The gain
        is smoothed over about 3 ms so the square wave does not click.
    */
    class Tremolo
    {
    public:
        struct Params
        {
            float rateHz = 4.0f;  // 0.5..20 Hz
            float depth  = 0.5f;  // 0..1
            float shape  = 0.0f;  // 0 sine .. 0.5 triangle .. 1 square
            float mix    = 1.0f;  // 0..1
        };

        void prepare (double sampleRate)
        {
            sr = sampleRate;
            smoothCoeff = 1.0f - std::exp (-1.0f / (0.003f * (float) sr));
            reset();
        }

        void reset() noexcept
        {
            phase = 0.0;
            gain = 1.0f;
        }

        void process (juce::AudioBuffer<float>& buffer, const Params& p) noexcept
        {
            const int n  = buffer.getNumSamples();
            const int chs = juce::jmin (2, buffer.getNumChannels());
            if (n <= 0 || chs <= 0)
                return;

            const double twoPi = juce::MathConstants<double>::twoPi;
            const double inc = twoPi * (double) juce::jlimit (0.5f, 20.0f, p.rateHz) / sr;
            const float depth = juce::jlimit (0.0f, 1.0f, p.depth);
            const float shape = juce::jlimit (0.0f, 1.0f, p.shape);
            const float m = juce::jlimit (0.0f, 1.0f, p.mix);

            float* d[2] { buffer.getWritePointer (0), chs > 1 ? buffer.getWritePointer (1) : nullptr };

            for (int i = 0; i < n; ++i)
            {
                const float s = (float) std::sin (phase);
                const float tri = (2.0f / juce::MathConstants<float>::pi) * std::asin (s);
                const float sq = std::tanh (8.0f * s) / std::tanh (8.0f);

                float w;
                if (shape < 0.5f)
                {
                    const float t = shape * 2.0f;
                    w = (1.0f - t) * s + t * tri;
                }
                else
                {
                    const float t = (shape - 0.5f) * 2.0f;
                    w = (1.0f - t) * tri + t * sq;
                }

                // Unipolar LFO in [0, 1]; the gain falls to (1 - depth) at the trough.
                const float u = 0.5f + 0.5f * w;
                const float target = 1.0f - depth * (1.0f - u);
                gain += smoothCoeff * (target - gain);

                const float wetGain = (1.0f - m) + m * gain;
                for (int ch = 0; ch < chs; ++ch)
                {
                    const float in = sanitise (d[ch][i]);
                    d[ch][i] = in * wetGain;
                }

                phase += inc;
                if (phase >= twoPi)
                    phase -= twoPi;
            }
        }

    private:
        double sr = 44100.0;
        double phase = 0.0;
        float gain = 1.0f;
        float smoothCoeff = 0.1f;
    };
}
