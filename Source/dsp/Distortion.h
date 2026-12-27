#pragma once

#include "Common.h"

#include <array>
#include <cmath>

namespace stomix::dsp
{
    /**
        PEDAL 05 - DISTORTION

        Input high-pass at 120 Hz (keeps the low end from turning to mud), a
        symmetric cubic soft clipper, and a one-pole tone lowpass. The clipper's
        output is scaled so full-scale input peaks at 1.0 before LEVEL.
    */
    class Distortion
    {
    public:
        struct Params
        {
            float driveDb = 18.0f;   // 0..36 dB pre-gain
            float toneHz  = 4000.0f; // lowpass cutoff
            float levelDb = 0.0f;    // output trim
        };

        void prepare (double sampleRate)
        {
            for (auto& s : states)
            {
                s.hpLow.prepare (sampleRate);
                s.tone.prepare (sampleRate);
            }
            reset();
        }

        void reset() noexcept
        {
            for (auto& s : states)
            {
                s.hpLow.reset();
                s.tone.reset();
            }
        }

        void process (juce::AudioBuffer<float>& buffer, const Params& p) noexcept
        {
            const int n  = buffer.getNumSamples();
            const int chs = juce::jmin (2, buffer.getNumChannels());
            if (n <= 0 || chs <= 0)
                return;

            const float drive = std::pow (10.0f, p.driveDb / 20.0f);
            const float level = std::pow (10.0f, p.levelDb / 20.0f);

            for (int ch = 0; ch < chs; ++ch)
            {
                auto& s = states[(size_t) ch];
                s.hpLow.setCutoff (120.0f);
                s.tone.setCutoff (p.toneHz);

                float* d = buffer.getWritePointer (ch);
                for (int i = 0; i < n; ++i)
                {
                    const float x  = sanitise (d[i]);
                    const float hp = x - s.hpLow.process (x);

                    const float v = juce::jlimit (-1.0f, 1.0f, hp * drive);
                    const float clipped = 1.5f * (v - v * v * v / 3.0f); // peaks at 1.0
                    const float y = s.tone.process (clipped);

                    d[i] = juce::jlimit (-2.0f, 2.0f, y * level);
                }
            }
        }

    private:
        struct State
        {
            OnePoleLowpass hpLow; // subtracted from the input to form the high-pass
            OnePoleLowpass tone;
        };

        std::array<State, 2> states;
    };
}
