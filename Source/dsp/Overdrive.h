#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <cmath>

namespace stomix::dsp
{
    /**
        PEDAL 01 - OVERDRIVE

        Asymmetric soft clipper (tanh with a small bias, which adds even harmonics),
        a one-pole tone filter whose brightness is blended back in with TONE,
        a DC blocker to remove the offset the asymmetry creates, and a soft output
        limiter so the pedal never pushes the signal past full scale.
    */
    class Overdrive
    {
    public:
        struct Params
        {
            float drive   = 0.5f;  // 0..1  -> 0..40 dB pre-gain
            float tone    = 0.5f;  // 0..1  -> dark (1.2 kHz) .. bright (12 kHz)
            float levelDb = 0.0f;  // output level in dB
        };

        void prepare (double sampleRate)
        {
            sampleRate_ = sampleRate;

            driveGain.reset (sampleRate, 0.03);
            levelGain.reset (sampleRate, 0.03);
            toneMix.reset (sampleRate, 0.03);

            driveGain.setCurrentAndTargetValue (1.0f);
            levelGain.setCurrentAndTargetValue (1.0f);
            toneMix.setCurrentAndTargetValue (0.5f);

            reset();
        }

        void reset() noexcept
        {
            channels.fill ({});
        }

        void process (juce::AudioBuffer<float>& buffer, const Params& params) noexcept
        {
            const int numSamples  = buffer.getNumSamples();
            const int numChannels = juce::jmin (2, buffer.getNumChannels());

            if (numSamples <= 0 || numChannels <= 0)
                return;

            driveGain.setTargetValue (juce::Decibels::decibelsToGain (
                juce::jlimit (0.0f, 1.0f, params.drive) * maxDriveDb));
            levelGain.setTargetValue (juce::Decibels::decibelsToGain (params.levelDb));
            toneMix.setTargetValue (juce::jlimit (0.0f, 1.0f, params.tone));

            float* data[2] { nullptr, nullptr };
            for (int ch = 0; ch < numChannels; ++ch)
                data[ch] = buffer.getWritePointer (ch);

            const auto sr        = (float) sampleRate_;
            const float tanhBias = std::tanh (bias);

            for (int n = 0; n < numSamples; ++n)
            {
                const float drive = driveGain.getNextValue();
                const float level = levelGain.getNextValue();
                const float tone  = toneMix.getNextValue();

                const float cutoff = 1200.0f * std::pow (10.0f, tone);
                const float alpha  = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * cutoff / sr);

                for (int ch = 0; ch < numChannels; ++ch)
                {
                    auto& st = channels[(size_t) ch];

                    float x = data[ch][n];
                    if (! std::isfinite (x))
                        x = 0.0f;

                    const float shaped = std::tanh (x * drive + bias) - tanhBias;

                    st.lowpass += alpha * (shaped - st.lowpass);
                    const float bright = st.lowpass + (shaped - st.lowpass) * tone;

                    const float blocked = bright - st.dcInput + dcCoeff * st.dcOutput;
                    st.dcInput  = bright;
                    st.dcOutput = blocked;

                    data[ch][n] = softLimit (blocked * level);
                }
            }
        }

    private:
        struct ChannelState
        {
            float lowpass  = 0.0f;
            float dcInput  = 0.0f;
            float dcOutput = 0.0f;
        };

        /** Keeps output at or below 1.0 without audible hard clipping. */
        static float softLimit (float x) noexcept
        {
            constexpr float knee = 0.9f;
            const float a = std::abs (x);

            if (a <= knee)
                return x;

            const float y = knee + 0.1f * std::tanh ((a - knee) / 0.1f);
            return std::copysign (y, x);
        }

        static constexpr float maxDriveDb = 40.0f;
        static constexpr float bias       = 0.12f;
        static constexpr float dcCoeff    = 0.995f;

        double sampleRate_ = 44100.0;
        std::array<ChannelState, 2> channels {};

        juce::SmoothedValue<float> driveGain;
        juce::SmoothedValue<float> levelGain;
        juce::SmoothedValue<float> toneMix;
    };
}
