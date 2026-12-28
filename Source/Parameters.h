#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <memory>

#include "Effects.h"

namespace stomix
{
    /** Chain order: entry [slot] is the EffectType index processed in that slot. */
    using ChainOrder = std::array<int, numPedals>;

    /** Version written into saved states. Version 1 (Alpha 0.1) stored internal units. */
    inline constexpr int stateVersion = 2;

    /** Names of the parameters the tests and the migration code refer to directly. */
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
        inline constexpr const char* globalBypass     = "global_bypass";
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

    /** Every parameter ID in the plugin: used to fill in missing values when loading older states. */
    inline std::vector<juce::String> allParameterIds()
    {
        std::vector<juce::String> ids;
        ids.push_back (ParamIDs::masterLevel);
        ids.push_back (ParamIDs::globalBypass);

        for (const auto& effect : effectTable())
        {
            ids.push_back (effect.enabledId);
            for (const auto& p : effect.params)
                ids.push_back (p.id);
        }

        for (int slot = 0; slot < numPedals; ++slot)
            ids.push_back (orderParamId (slot));

        return ids;
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        // Percentage parameter: stored 0..1, default given in percent (0..100).
        auto addPercent = [&layout] (const char* id, const juce::String& name, float defaultPercent)
        {
            layout.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { id, stateVersion }, name,
                juce::NormalisableRange<float> (0.0f, 1.0f),
                defaultPercent / 100.0f,
                percentAttributes()));
        };

        auto addBool = [&layout] (const char* id, const juce::String& name)
        {
            layout.add (std::make_unique<juce::AudioParameterBool> (
                juce::ParameterID { id, stateVersion }, name, false));
        };

        addPercent (ParamIDs::masterLevel, "Master Level", 70.7107f); // 0 dB
        addBool (ParamIDs::globalBypass, "Global Bypass");

        for (const auto& effect : effectTable())
        {
            addBool (effect.enabledId, juce::String (effect.name) + " On");

            for (const auto& p : effect.params)
                addPercent (p.id, juce::String (effect.name) + " " + p.label, p.defaultPercent);
        }

        // CHAIN ORDER: one integer per slot, must form a permutation of 0..numPedals-1.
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
