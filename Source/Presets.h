#pragma once

#include <juce_core/juce_core.h>

#include <utility>
#include <vector>

namespace stomix
{
    /** A named set of parameter values. Parameters not listed return to their defaults. */
    struct FactoryPreset
    {
        const char* name;
        std::vector<std::pair<const char*, float>> values;
    };

    const std::vector<FactoryPreset>& getFactoryPresets();
}
