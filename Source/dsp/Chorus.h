#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace stomix::dsp
{
    /**
        PEDAL 02 - CHORUS

        Two modulated delay lines (one per channel). Each delay is driven by a sine
        LFO; the right channel's LFO is a quarter cycle ahead of the left, which gives
        the stereo movement. Delay is read with linear interpolation.
    */
    class Chorus
    {
    public:
        struct Params
        {
            float rateHz = 0.8f;   // LFO speed, 0.05..5 Hz
            float depth  = 0.5f;   // 0..1 modulation depth
            float mix    = 0.35f;  // 0..1 dry/wet
        };

        void prepare (double sampleRate)
        {
            sampleRate_ = sampleRate;
            bufferSize_ = (int) std::ceil (maxDelayMs * 0.001 * sampleRate) + 8;

            for (auto& ch : channels)
                ch.buffer.assign ((size_t) bufferSize_, 0.0f);

            channels[0].phase = 0.0f;
            channels[1].phase = 0.25f;

            writeIndex_ = 0;

            rate.reset (sampleRate, 0.05);
            depth.reset (sampleRate, 0.05);
            mix.reset (sampleRate, 0.05);

            rate.setCurrentAndTargetValue (0.8f);
            depth.setCurrentAndTargetValue (0.5f);
            mix.setCurrentAndTargetValue (0.35f);
        }

        void reset() noexcept
        {
            for (auto& ch : channels)
                std::fill (ch.buffer.begin(), ch.buffer.end(), 0.0f);

            writeIndex_ = 0;
        }

        void process (juce::AudioBuffer<float>& buffer, const Params& params) noexcept
        {
            const int numSamples  = buffer.getNumSamples();
            const int numChannels = juce::jmin (2, buffer.getNumChannels());

            if (numSamples <= 0 || numChannels <= 0 || bufferSize_ <= 0)
                return;

            rate.setTargetValue (juce::jlimit (0.05f, 5.0f, params.rateHz));
            depth.setTargetValue (juce::jlimit (0.0f, 1.0f, params.depth));
            mix.setTargetValue (juce::jlimit (0.0f, 1.0f, params.mix));

            float* data[2] { nullptr, nullptr };
            for (int ch = 0; ch < numChannels; ++ch)
                data[ch] = buffer.getWritePointer (ch);

            const auto sr = (float) sampleRate_;
            const float baseDelay = baseDelayMs * 0.001f * sr;
            const float swing     = swingMs * 0.001f * sr;
            const auto size       = (float) bufferSize_;

            for (int n = 0; n < numSamples; ++n)
            {
                const float r = rate.getNextValue();
                const float d = depth.getNextValue();
                const float m = mix.getNextValue();
                const float phaseInc = r / sr;

                for (int ch = 0; ch < numChannels; ++ch)
                {
                    auto& st = channels[(size_t) ch];

                    float x = data[ch][n];
                    if (! std::isfinite (x))
                        x = 0.0f;

                    st.buffer[(size_t) writeIndex_] = x;

                    const float lfo   = std::sin (juce::MathConstants<float>::twoPi * st.phase);
                    const float delay = juce::jlimit (1.0f, size - 2.0f, baseDelay + d * swing * lfo);

                    float readPos = (float) writeIndex_ - delay;
                    if (readPos < 0.0f)     readPos += size;
                    if (readPos >= size)    readPos -= size;

                    const int i0 = (int) readPos;
                    const int i1 = (i0 + 1) % bufferSize_;
                    const float frac = readPos - (float) i0;

                    const float a = st.buffer[(size_t) i0];
                    const float b = st.buffer[(size_t) i1];
                    const float wet = a + frac * (b - a);

                    data[ch][n] = x * (1.0f - m) + wet * m;

                    st.phase += phaseInc;
                    if (st.phase >= 1.0f)
                        st.phase -= 1.0f;
                }

                writeIndex_ = (writeIndex_ + 1) % bufferSize_;
            }
        }

    private:
        struct ChannelState
        {
            std::vector<float> buffer;
            float phase = 0.0f;
        };

        static constexpr double maxDelayMs = 40.0;
        static constexpr float  baseDelayMs = 7.0f;
        static constexpr float  swingMs     = 3.0f;

        double sampleRate_ = 44100.0;
        int bufferSize_    = 0;
        int writeIndex_    = 0;

        std::array<ChannelState, 2> channels;

        juce::SmoothedValue<float> rate;
        juce::SmoothedValue<float> depth;
        juce::SmoothedValue<float> mix;
    };
}
