#pragma once

#include <juce_core/juce_core.h>

#include <array>
#include <atomic>

namespace stomix
{
    /**
        Peak levels written by the audio thread and read by the UI. Slots 0-1 are the input
        (L, R) and slots 2-3 the output (L, R). Lock-free: the audio thread never waits.
    */
    class Meters
    {
    public:
        static constexpr int numSlots = 4;

        /** Audio thread: keeps the largest peak seen since the UI last took it. */
        void offer (int slot, float peak) noexcept
        {
            auto& value = peaks[(size_t) slot];
            float current = value.load (std::memory_order_relaxed);

            while (peak > current && ! value.compare_exchange_weak (current, peak, std::memory_order_relaxed))
            {
            }
        }

        /** UI thread: returns the peak since the last call and resets it. */
        float take (int slot) noexcept
        {
            return peaks[(size_t) slot].exchange (0.0f, std::memory_order_relaxed);
        }

    private:
        std::array<std::atomic<float>, numSlots> peaks {};
    };
}
