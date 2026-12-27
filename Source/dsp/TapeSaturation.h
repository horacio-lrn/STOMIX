#pragma once

#include "Common.h"

#include <array>
#include <cmath>

namespace stomix::dsp
{
    /**
        PEDAL 12 - TAPE SATURATION

        Drive into a tanh saturator with a small bias (which adds even harmonics),
        a DC blocker to remove the offset that bias creates, then a short delay
        modulated by wow (0.6 Hz, slow) and flutter (9 Hz, fast). The delay is
        centred at 10 ms, so wow and flutter swing the pitch around that point.
    */
    class TapeSaturation
    {
    public:
        struct Params
        {
            float driveDb   = 6.0f;  // 0..12 dB
            float bias      = 0.0f;  // -0.08..0.08
            float saturation = 0.3f; // 0..1, sets the saturator curve
            float wowMs     = 1.0f;  // 0..3 ms
            float flutterMs = 0.1f;  // 0..0.3 ms
            float mix       = 1.0f;  // 0..1
        };

        void prepare (double sampleRate)
        {
            sr = sampleRate;
            const int maxSamples = (int) std::ceil (0.020 * sampleRate);
            for (auto& s : states)
                s.line.prepare (maxSamples);
            reset();
        }

        void reset() noexcept
        {
            for (auto& s : states)
            {
                s.line.reset();
                s.dc.reset();
            }
            wowPhase = 0.0;
            flutterPhase = 0.0;
        }

        void process (juce::AudioBuffer<float>& buffer, const Params& p) noexcept
        {
            const int n  = buffer.getNumSamples();
            const int chs = juce::jmin (2, buffer.getNumChannels());
            if (n <= 0 || chs <= 0)
                return;

            const double twoPi = juce::MathConstants<double>::twoPi;
            const double wowInc = twoPi * 0.6 / sr;
            const double flutterInc = twoPi * 9.0 / sr;

            const float gain = std::pow (10.0f, juce::jlimit (0.0f, 12.0f, p.driveDb) / 20.0f);
            const float bias = juce::jlimit (-0.08f, 0.08f, p.bias);
            const float k = 0.5f + 2.5f * juce::jlimit (0.0f, 1.0f, p.saturation);
            const float norm = std::tanh (k);
            const float wowAmt = juce::jlimit (0.0f, 3.0f, p.wowMs) * 0.001f * (float) sr;
            const float flutterAmt = juce::jlimit (0.0f, 0.3f, p.flutterMs) * 0.001f * (float) sr;
            const float baseSamples = 0.010f * (float) sr;
            const float m = juce::jlimit (0.0f, 1.0f, p.mix);

            float* d[2] { buffer.getWritePointer (0), chs > 1 ? buffer.getWritePointer (1) : nullptr };

            for (int i = 0; i < n; ++i)
            {
                const float wow = (float) std::sin (wowPhase);
                const float flutter = (float) std::sin (flutterPhase);
                const float delay = baseSamples + wowAmt * wow + flutterAmt * flutter;

                for (int ch = 0; ch < chs; ++ch)
                {
                    auto& s = states[(size_t) ch];
                    const float in = sanitise (d[ch][i]);

                    float y = std::tanh (k * (in * gain + bias)) / norm;
                    y = juce::jlimit (-1.0f, 1.0f, s.dc.process (y));

                    s.line.write (y);
                    const float wet = s.line.read (delay);
                    d[ch][i] = juce::jlimit (-2.0f, 2.0f, (1.0f - m) * in + m * wet);
                }

                wowPhase += wowInc;
                flutterPhase += flutterInc;
                if (wowPhase >= twoPi)
                    wowPhase -= twoPi;
                if (flutterPhase >= twoPi)
                    flutterPhase -= twoPi;
            }
        }

    private:
        struct State
        {
            DelayLine line;
            DcBlocker dc;
        };

        double sr = 44100.0;
        double wowPhase = 0.0;
        double flutterPhase = 0.0;
        std::array<State, 2> states;
    };
}
