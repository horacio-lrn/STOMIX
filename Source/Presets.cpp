#include "Presets.h"
#include "Parameters.h"

namespace stomix
{
    const std::vector<FactoryPreset>& getFactoryPresets()
    {
        using namespace ParamIDs;

        static const std::vector<FactoryPreset> presets
        {
            {
                "Clean Slap",
                {
                    { delayEnabled,  1.0f },
                    { delayTime,     180.0f },
                    { delayFeedback, 0.25f },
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
                    { overdriveDrive,   0.55f },
                    { overdriveTone,    0.4f },
                    { overdriveLevel,  -3.0f },

                    { chorusEnabled, 1.0f },
                    { chorusRate,    0.6f },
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
                    { chorusRate,    0.25f },
                    { chorusDepth,   0.7f },
                    { chorusMix,     0.5f },

                    { delayEnabled,  1.0f },
                    { delayTime,     420.0f },
                    { delayFeedback, 0.6f },
                    { delayMix,      0.4f },

                    { reverbEnabled, 1.0f },
                    { reverbSize,    0.8f },
                    { reverbDecay,   0.85f },
                    { reverbDamping, 0.35f },
                    { reverbMix,     0.45f },
                }
            },
        };

        return presets;
    }
}
