#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace stomix::dsp
{
    /**
        PEDAL 03 - DELAY

        Independent stereo delay lines with interpolated reads (so changing TIME
        glides instead of clicking). The feedback path is soft-clipped and capped
        at 0.9 so repeats can never run away.
    */
    class Delay
    {
    public:
        struct Params
        {
            float timeMs   = 375.0f;  // 1..2000 ms
            float feedback = 0.35f;   // 0..0.9
            float mix      = 0.3f;    // 0..1 dry/wet
        };

        static constexpr float maxTimeMs  = 2000.0f;
        static constexpr float maxFeedback = 0.9f;

        void prepare (double sampleRate)
        {
            sampleRate_ = sampleRate;
            bufferSize_ = (int) std::ceil (maxTimeMs * 0.001 * sampleRate) + 8;

            for (auto& ch : channels)
                ch.buffer.assign ((size_t) bufferSize_, 0.0f);

            writeIndex_ = 0;

            timeSamples.reset (sampleRate, 0.1);
            feedbackAmount.reset (sampleRate, 0.05);
            mixAmount.reset (sampleRate, 0.05);

            timeSamples.setCurrentAndTargetValue (375.0f * 0.001f * (float) sampleRate);
            feedbackAmount.setCurrentAndTargetValue (0.35f);
            mixAmount.setCurrentAndTargetValue (0.3f);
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

            const auto sr = (float) sampleRate_;
            const auto size = (float) bufferSize_;

            timeSamples.setTargetValue (juce::jlimit (1.0f, maxTimeMs, params.timeMs) * 0.001f * sr);
            feedbackAmount.setTargetValue (juce::jlimit (0.0f, maxFeedback, params.feedback));
            mixAmount.setTargetValue (juce::jlimit (0.0f, 1.0f, params.mix));

            float* data[2] { nullptr, nullptr };
            for (int ch = 0; ch < numChannels; ++ch)
                data[ch] = buffer.getWritePointer (ch);

            for (int n = 0; n < numSamples; ++n)
            {
                const float delaySamples = juce::jlimit (1.0f, size - 2.0f, timeSamples.getNextValue());
                const float fb = feedbackAmount.getNextValue();
                const float m  = mixAmount.getNextValue();

                for (int ch = 0; ch < numChannels; ++ch)
                {
                    auto& st = channels[(size_t) ch];

                    float x = data[ch][n];
                    if (! std::isfinite (x))
                        x = 0.0f;

                    // Read the delayed sample (always older than the write slot).
                    float readPos = (float) writeIndex_ - delaySamples;
                    if (readPos < 0.0f)  readPos += size;
                    if (readPos >= size) readPos -= size;

                    const int i0 = (int) readPos;
                    const int i1 = (i0 + 1) % bufferSize_;
                    const float frac = readPos - (float) i0;
                    const float a = st.buffer[(size_t) i0];
                    const float b = st.buffer[(size_t) i1];
                    const float delayed = a + frac * (b - a);

                    // Feedback path: soft-clipped and bounded.
                    st.buffer[(size_t) writeIndex_] =
                        juce::jlimit (-4.0f, 4.0f, x + fb * std::tanh (delayed));

                    data[ch][n] = x * (1.0f - m) + delayed * m;
                }

                writeIndex_ = (writeIndex_ + 1) % bufferSize_;
            }
        }

    private:
        struct ChannelState
        {
            std::vector<float> buffer;
        };

        double sampleRate_ = 44100.0;
        int bufferSize_    = 0;
        int writeIndex_    = 0;

        std::array<ChannelState, 2> channels;

        juce::SmoothedValue<float> timeSamples;
        juce::SmoothedValue<float> feedbackAmount;
        juce::SmoothedValue<float> mixAmount;
    };
}
