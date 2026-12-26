#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <memory>

namespace stomix
{
    /** Number of pedals in the chain. Each pedal exists exactly once. */
    inline constexpr int numPedals = 4;

    /** Pedal identities. Values are also stored in the chain-order parameters. */
    enum class PedalType : int
    {
        Overdrive = 0,
        Chorus    = 1,
        Delay     = 2,
        Reverb    = 3
    };

    /** Chain order: entry [slot] is the PedalType index processed in that slot. */
    using ChainOrder = std::array<int, numPedals>;

    namespace ParamIDs
    {
        inline constexpr const char* overdriveEnabled = "ov_enabled";
        inline constexpr const char* overdriveDrive   = "ov_drive";
        inline constexpr const char* overdriveTone    = "ov_tone";
        inline constexpr const char* overdriveLevel   = "ov_level";

        inline constexpr const char* chorusEnabled    = "ch_enabled";
        inline constexpr const char* chorusRate       = "ch_rate";
        inline constexpr const char* chorusDepth      = "ch_depth";
        inline constexpr const char* chorusMix        = "ch_mix";

        inline constexpr const char* delayEnabled     = "dl_enabled";
        inline constexpr const char* delayTime        = "dl_time";
        inline constexpr const char* delayFeedback    = "dl_feedback";
        inline constexpr const char* delayMix         = "dl_mix";

        inline constexpr const char* reverbEnabled    = "rv_enabled";
        inline constexpr const char* reverbSize       = "rv_size";
        inline constexpr const char* reverbDecay      = "rv_decay";
        inline constexpr const char* reverbDamping    = "rv_damping";
        inline constexpr const char* reverbMix        = "rv_mix";

        inline constexpr const char* masterLevel      = "master_level";
    }

    /** Identifier of the chain-order parameter for a given slot (0..numPedals-1). */
    inline juce::String orderParamId (int slot)
    {
        return "order_" + juce::String (slot);
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        auto addFloat = [&layout] (const char* id, const char* name,
                                   float min, float max, float defaultValue, float skew = 1.0f)
        {
            layout.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { id, 1 }, name,
                juce::NormalisableRange<float> (min, max, 0.0f, skew),
                defaultValue));
        };

        auto addBool = [&layout] (const char* id, const char* name)
        {
            layout.add (std::make_unique<juce::AudioParameterBool> (
                juce::ParameterID { id, 1 }, name, false));
        };

        // OVERDRIVE
        addBool  (ParamIDs::overdriveEnabled, "Overdrive On");
        addFloat (ParamIDs::overdriveDrive,   "Overdrive Drive",  0.0f, 1.0f, 0.5f);
        addFloat (ParamIDs::overdriveTone,    "Overdrive Tone",   0.0f, 1.0f, 0.5f);
        addFloat (ParamIDs::overdriveLevel,   "Overdrive Level", -24.0f, 12.0f, 0.0f);

        // CHORUS
        addBool  (ParamIDs::chorusEnabled, "Chorus On");
        addFloat (ParamIDs::chorusRate,    "Chorus Rate",  0.05f, 5.0f, 0.8f, 0.5f);
        addFloat (ParamIDs::chorusDepth,   "Chorus Depth", 0.0f, 1.0f, 0.5f);
        addFloat (ParamIDs::chorusMix,     "Chorus Mix",   0.0f, 1.0f, 0.35f);

        // DELAY
        addBool  (ParamIDs::delayEnabled,  "Delay On");
        addFloat (ParamIDs::delayTime,     "Delay Time",     1.0f, 2000.0f, 375.0f, 0.4f);
        addFloat (ParamIDs::delayFeedback, "Delay Feedback", 0.0f, 0.9f, 0.35f);
        addFloat (ParamIDs::delayMix,      "Delay Mix",      0.0f, 1.0f, 0.3f);

        // REVERB
        addBool  (ParamIDs::reverbEnabled, "Reverb On");
        addFloat (ParamIDs::reverbSize,    "Reverb Size",    0.0f, 1.0f, 0.5f);
        addFloat (ParamIDs::reverbDecay,   "Reverb Decay",   0.0f, 1.0f, 0.5f);
        addFloat (ParamIDs::reverbDamping, "Reverb Damping", 0.0f, 1.0f, 0.5f);
        addFloat (ParamIDs::reverbMix,     "Reverb Mix",     0.0f, 1.0f, 0.25f);

        // MASTER
        addFloat (ParamIDs::masterLevel, "Master Level", -60.0f, 6.0f, 0.0f);

        // CHAIN ORDER (one integer per slot, must form a permutation of 0..3)
        for (int slot = 0; slot < numPedals; ++slot)
        {
            layout.add (std::make_unique<juce::AudioParameterInt> (
                juce::ParameterID { orderParamId (slot), 1 },
                "Chain Slot " + juce::String (slot + 1),
                0, numPedals - 1, slot));
        }

        return layout;
    }
}
