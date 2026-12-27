#pragma once

#include <vector>

namespace stomix
{
    /** Number of effect slots in the chain. Each effect exists exactly once. */
    inline constexpr int numPedals = 12;

    /**
        Layout of the PEDALBOARD tab, row by row (3 rows x 4 columns), as indices into
        effectTable(). This is only the display position. The signal order is the chain order.
    */
    inline constexpr int boardOrder[numPedals] = { 0, 4, 5, 6, 1, 7, 8, 9, 2, 3, 10, 11 };

    /**
        Effect identities. The value is also the index into effectTable(), and the
        first four keep their Alpha 0.1 positions so their saved states still load.
    */
    enum class EffectType : int
    {
        Overdrive = 0,
        Chorus,
        Delay,
        Reverb,
        Distortion,
        Fuzz,
        Compressor,
        Phaser,
        Flanger,
        Tremolo,
        Bitcrusher,
        TapeSaturation
    };

    /**
        One adjustable control. All values are normalised 0..1 and shown as 0..100%.
        (x, y) is the knob centre as a fraction of the pedal's width and height.
        Parameter IDs are permanent: they are written into saved states and presets.
    */
    struct ParamDesc
    {
        const char* id;
        const char* label;
        float defaultPercent;
        float x;
        float y;
    };

    struct EffectDesc
    {
        const char* name;          // shown on the name plate
        const char* enabledId;     // footswitch parameter
        std::vector<ParamDesc> params;
    };

    /**
        The complete effect table. Order must match EffectType.
        The DSP reads parameters by position, so keep each list in the order the processor expects.
    */
    inline const std::vector<EffectDesc>& effectTable()
    {
        // Knob grid used by the 4-knob pedals: two columns, two rows.
        static const std::vector<EffectDesc> table
        {
            // 0 OVERDRIVE
            { "OVERDRIVE", "ov_enabled", {
                { "ov_drive", "DRIVE", 50.0f, 0.30f, 0.355f },
                { "ov_tone",  "TONE",  50.0f, 0.70f, 0.355f },
                { "ov_level", "LEVEL", 71.0f, 0.50f, 0.590f } } },

            // 1 CHORUS
            { "CHORUS", "ch_enabled", {
                { "ch_rate",  "RATE",  60.0f, 0.30f, 0.355f },
                { "ch_depth", "DEPTH", 50.0f, 0.70f, 0.355f },
                { "ch_mix",   "MIX",   35.0f, 0.30f, 0.590f } } },

            // 2 DELAY
            { "DELAY", "dl_enabled", {
                { "dl_time",     "TIME",     79.0f, 0.50f, 0.355f },
                { "dl_feedback", "FEEDBACK", 39.0f, 0.30f, 0.590f },
                { "dl_mix",      "MIX",      30.0f, 0.70f, 0.590f } } },

            // 3 REVERB
            { "REVERB", "rv_enabled", {
                { "rv_size",    "SIZE",    50.0f, 0.30f, 0.355f },
                { "rv_decay",   "DECAY",   50.0f, 0.70f, 0.355f },
                { "rv_damping", "DAMPING", 50.0f, 0.30f, 0.590f },
                { "rv_mix",     "MIX",     25.0f, 0.70f, 0.590f } } },

            // 4 DISTORTION
            { "DISTORTION", "ds_enabled", {
                { "ds_drive", "DRIVE", 55.0f, 0.30f, 0.355f },
                { "ds_tone",  "TONE",  50.0f, 0.70f, 0.355f },
                { "ds_level", "LEVEL", 60.0f, 0.50f, 0.590f } } },

            // 5 FUZZ
            { "FUZZ", "fz_enabled", {
                { "fz_fuzz",   "FUZZ",   70.0f, 0.30f, 0.355f },
                { "fz_tone",   "TONE",   50.0f, 0.70f, 0.355f },
                { "fz_volume", "VOLUME", 55.0f, 0.30f, 0.590f },
                { "fz_bias",   "BIAS",   50.0f, 0.70f, 0.590f } } },

            // 6 COMPRESSOR (five knobs: three on top, two below)
            { "COMPRESSOR", "cp_enabled", {
                { "cp_threshold", "THRESH", 60.0f, 0.17f, 0.370f },
                { "cp_ratio",     "RATIO",  40.0f, 0.50f, 0.370f },
                { "cp_attack",    "ATTACK", 25.0f, 0.83f, 0.370f },
                { "cp_release",   "RELEASE",40.0f, 0.33f, 0.620f },
                { "cp_makeup",    "MAKEUP", 30.0f, 0.67f, 0.620f } } },

            // 7 PHASER
            { "PHASER", "ph_enabled", {
                { "ph_rate",     "RATE",     50.0f, 0.30f, 0.355f },
                { "ph_depth",    "DEPTH",    50.0f, 0.70f, 0.355f },
                { "ph_feedback", "FEEDBACK", 60.0f, 0.30f, 0.590f },
                { "ph_mix",      "MIX",      50.0f, 0.70f, 0.590f } } },

            // 8 FLANGER
            { "FLANGER", "fl_enabled", {
                { "fl_rate",     "RATE",     25.0f, 0.30f, 0.355f },
                { "fl_depth",    "DEPTH",    50.0f, 0.70f, 0.355f },
                { "fl_feedback", "FEEDBACK", 75.0f, 0.30f, 0.590f },
                { "fl_mix",      "MIX",      50.0f, 0.70f, 0.590f } } },

            // 9 TREMOLO
            { "TREMOLO", "tr_enabled", {
                { "tr_rate",  "RATE",  45.0f, 0.30f, 0.355f },
                { "tr_depth", "DEPTH", 60.0f, 0.70f, 0.355f },
                { "tr_shape", "SHAPE", 20.0f, 0.30f, 0.590f },
                { "tr_mix",   "MIX",  100.0f, 0.70f, 0.590f } } },

            // 10 BITCRUSHER
            { "BITCRUSH", "bc_enabled", {
                { "bc_bits", "BITS",  60.0f, 0.30f, 0.355f },
                { "bc_rate", "RATE",  45.0f, 0.70f, 0.355f },
                { "bc_mix",  "MIX",  100.0f, 0.30f, 0.590f },
                { "bc_level","LEVEL", 70.0f, 0.70f, 0.590f } } },

            // 11 TAPE SATURATION (six knobs: three on top, three below)
            { "TAPE SAT", "ts_enabled", {
                { "ts_drive",      "DRIVE", 40.0f, 0.17f, 0.370f },
                { "ts_bias",       "BIAS",  50.0f, 0.50f, 0.370f },
                { "ts_saturation", "SAT",   50.0f, 0.83f, 0.370f },
                { "ts_wow",        "WOW",   25.0f, 0.17f, 0.620f },
                { "ts_flutter",    "FLUTTER",15.0f,0.50f, 0.620f },
                { "ts_mix",        "MIX",  100.0f, 0.83f, 0.620f } } }
        };

        return table;
    }
}
