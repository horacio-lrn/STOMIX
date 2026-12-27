#include "Presets.h"
#include "Mapping.h"
#include "Parameters.h"

namespace stomix
{
    // Values are written in musical units (ms, Hz, dB) and converted to percentages
    // with the inverse mapping, so the presets sound exactly as they did in Alpha.
    const std::vector<FactoryPreset>& getFactoryPresets()
    {
        using namespace ParamIDs;
        namespace m = map;

        static const std::vector<FactoryPreset> presets
        {
            {
                "Clean Slap",
                {
                    { delayEnabled,  1.0f },
                    { delayTime,     m::delayTimePercentFromMs (180.0f) },
                    { delayFeedback, m::delayFeedbackPercentFromValue (0.25f) },
                    { delayMix,      0.22f },

                    { reverbEnabled, 1.0f },
                    { reverbSize,    0.35f },
                    { reverbDecay,   0.35f },
                    { reverbDamping, 0.6f },
                    { reverbMix,     0.18f },
                }
            },
            {
                "Warm Crunch",
                {
                    { overdriveEnabled, 1.0f },
                    { overdriveDrive,   m::overdriveDriveInverse (0.55f) },
                    { overdriveTone,    0.4f },
                    { overdriveLevel,   m::levelPercentFromDb (-3.0f) },

                    { chorusEnabled, 1.0f },
                    { chorusRate,    m::chorusRatePercentFromHz (0.6f) },
                    { chorusDepth,   0.35f },
                    { chorusMix,     0.3f },

                    { reverbEnabled, 1.0f },
                    { reverbSize,    0.5f },
                    { reverbDecay,   0.4f },
                    { reverbMix,     0.15f },
                }
            },
            {
                "Ambient Space",
                {
                    { chorusEnabled, 1.0f },
                    { chorusRate,    m::chorusRatePercentFromHz (0.25f) },
                    { chorusDepth,   0.7f },
                    { chorusMix,     0.5f },

                    { delayEnabled,  1.0f },
                    { delayTime,     m::delayTimePercentFromMs (420.0f) },
                    { delayFeedback, m::delayFeedbackPercentFromValue (0.6f) },
                    { delayMix,      0.4f },

                    { reverbEnabled, 1.0f },
                    { reverbSize,    0.8f },
                    { reverbDecay,   0.85f },
                    { reverbDamping, 0.35f },
                    { reverbMix,     0.45f },
                }
            },
            {
                "Dirty Stack",
                {
                    { overdriveEnabled, 1.0f },
                    { overdriveDrive,   0.35f },
                    { overdriveLevel,   0.7f },

                    { "ds_enabled", 1.0f },
                    { "ds_drive",   0.6f },
                    { "ds_tone",    0.45f },
                    { "ds_level",   0.5f },

                    { "cp_enabled",   1.0f },
                    { "cp_threshold", 0.5f },
                    { "cp_ratio",     0.5f },
                    { "cp_attack",    0.2f },
                    { "cp_release",   0.4f },
                    { "cp_makeup",    0.35f },
                }
            },
            {
                "Phase Sweep",
                {
                    { "ph_enabled",  1.0f },
                    { "ph_rate",     0.4f },
                    { "ph_depth",    0.7f },
                    { "ph_feedback", 0.6f },
                    { "ph_mix",      0.5f },

                    { delayEnabled,  1.0f },
                    { delayFeedback, 0.3f },
                    { delayMix,      0.2f },
                }
            },
            {
                "Lo-Fi Tape",
                {
                    { "ts_enabled",    1.0f },
                    { "ts_drive",      0.5f },
                    { "ts_bias",       0.6f },
                    { "ts_saturation", 0.6f },
                    { "ts_wow",        0.35f },
                    { "ts_flutter",    0.25f },
                    { "ts_mix",        0.9f },

                    { "bc_enabled", 1.0f },
                    { "bc_bits",    0.5f },
                    { "bc_rate",    0.4f },
                    { "bc_mix",     0.4f },
                    { "bc_level",   0.7f },
                }
            },
        };

        return presets;
    }
}
