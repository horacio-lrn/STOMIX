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

    /** Version written into saved states. Version 1 (Alpha 0.1) stored internal units. */
    inline constexpr int stateVersion = 2;

    namespace ParamIDs
    {
        // All adjustable parameters are normalised 0..1 and shown as 0..100%.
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

    /** Percent text for a normalised value, and the reverse for typed input ("75" or "75%"). */
    inline juce::AudioParameterFloatAttributes percentAttributes()
    {
        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                return juce::String (juce::roundToInt (value * 100.0f)) + "%";
            })
            .withValueFromStringFunction ([] (const juce::String& text)
            {
                const auto digits = text.retainCharacters ("0123456789.-");
                return juce::jlimit (0.0f, 1.0f, digits.getFloatValue() / 100.0f);
            });
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        // Percentage parameter: stored 0..1, default given in percent (0..100).
        auto addPercent = [&layout] (const char* id, const char* name, float defaultPercent)
        {
            layout.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { id, stateVersion }, name,
                juce::NormalisableRange<float> (0.0f, 1.0f),
                defaultPercent / 100.0f,
                percentAttributes()));
        };

        auto addBool = [&layout] (const char* id, const char* name)
        {
            layout.add (std::make_unique<juce::AudioParameterBool> (
                juce::ParameterID { id, stateVersion }, name, false));
        };

        // OVERDRIVE
        addBool    (ParamIDs::overdriveEnabled, "Overdrive On");
        addPercent (ParamIDs::overdriveDrive,   "Overdrive Drive",  50.0f);
        addPercent (ParamIDs::overdriveTone,    "Overdrive Tone",   50.0f);
        addPercent (ParamIDs::overdriveLevel,   "Overdrive Level",  71.0f);

        // CHORUS
        addBool    (ParamIDs::chorusEnabled, "Chorus On");
        addPercent (ParamIDs::chorusRate,    "Chorus Rate",   60.0f);
        addPercent (ParamIDs::chorusDepth,   "Chorus Depth",  50.0f);
        addPercent (ParamIDs::chorusMix,     "Chorus Mix",    35.0f);

        // DELAY
        addBool    (ParamIDs::delayEnabled,  "Delay On");
        addPercent (ParamIDs::delayTime,     "Delay Time",     79.0f);
        addPercent (ParamIDs::delayFeedback, "Delay Feedback", 39.0f);
        addPercent (ParamIDs::delayMix,      "Delay Mix",      30.0f);

        // REVERB
        addBool    (ParamIDs::reverbEnabled, "Reverb On");
        addPercent (ParamIDs::reverbSize,    "Reverb Size",    50.0f);
        addPercent (ParamIDs::reverbDecay,   "Reverb Decay",   50.0f);
        addPercent (ParamIDs::reverbDamping, "Reverb Damping", 50.0f);
        addPercent (ParamIDs::reverbMix,     "Reverb Mix",     25.0f);

        // MASTER
        addPercent (ParamIDs::masterLevel, "Master Level", 71.0f);

        // CHAIN ORDER (one integer per slot, must form a permutation of 0..3)
        for (int slot = 0; slot < numPedals; ++slot)
        {
            layout.add (std::make_unique<juce::AudioParameterInt> (
                juce::ParameterID { orderParamId (slot), stateVersion },
                "Chain Slot " + juce::String (slot + 1),
                0, numPedals - 1, slot));
        }

        return layout;
    }
}
