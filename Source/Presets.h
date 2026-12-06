#pragma once
#include <juce_core/juce_core.h>
#include <vector>
#include <utility>

// Factory presets. Values are in real units (dB, ms, %, etc.).
// Key and Scale are intentionally NOT stored in presets, so switching
// presets never changes the key you set for your song.
struct VoxPreset
{
    juce::String name;
    std::vector<std::pair<juce::String, float>> values;
};

inline const std::vector<VoxPreset>& getFactoryPresets()
{
    static const std::vector<VoxPreset> presets = {
        { "Clean Vocal (Start Here)", {
            { "tuneOn", 0 }, { "retune", 40 }, { "tuneAmt", 100 },
            { "gate", -60 }, { "lowCut", 90 }, { "mud", -2 }, { "presence", 1.5f }, { "air", 2 },
            { "deess", 35 }, { "compThresh", -20 }, { "compRatio", 3 }, { "compAttack", 10 }, { "compRelease", 120 },
            { "sat", 10 }, { "doubler", 0 },
            { "dlyTime", 1 }, { "dlyFb", 20 }, { "dlyMix", 0 }, { "dlyPing", 0 },
            { "revSize", 0.5f }, { "revDamp", 0.5f }, { "revMix", 10 } } },

        { "Drake Style - Smooth & Moody", {
            { "tuneOn", 1 }, { "retune", 55 }, { "tuneAmt", 85 },
            { "gate", -55 }, { "lowCut", 100 }, { "mud", -3 }, { "presence", 1 }, { "air", 1.5f },
            { "deess", 50 }, { "compThresh", -22 }, { "compRatio", 4 }, { "compAttack", 12 }, { "compRelease", 140 },
            { "sat", 18 }, { "doubler", 12 },
            { "dlyTime", 0 }, { "dlyFb", 22 }, { "dlyMix", 10 }, { "dlyPing", 0 },
            { "revSize", 0.78f }, { "revDamp", 0.65f }, { "revMix", 22 } } },

        { "Travis Style - Hard Tune & Space", {
            { "tuneOn", 1 }, { "retune", 0 }, { "tuneAmt", 100 },
            { "gate", -50 }, { "lowCut", 140 }, { "mud", -4 }, { "presence", 3 }, { "air", 3 },
            { "deess", 45 }, { "compThresh", -26 }, { "compRatio", 6 }, { "compAttack", 3 }, { "compRelease", 80 },
            { "sat", 45 }, { "doubler", 45 },
            { "dlyTime", 2 }, { "dlyFb", 42 }, { "dlyMix", 22 }, { "dlyPing", 1 },
            { "revSize", 0.92f }, { "revDamp", 0.35f }, { "revMix", 35 } } },

        { "Don Toliver Style - Bright & Melodic", {
            { "tuneOn", 1 }, { "retune", 8 }, { "tuneAmt", 100 },
            { "gate", -55 }, { "lowCut", 120 }, { "mud", -3 }, { "presence", 2.5f }, { "air", 5 },
            { "deess", 55 }, { "compThresh", -24 }, { "compRatio", 5 }, { "compAttack", 5 }, { "compRelease", 100 },
            { "sat", 25 }, { "doubler", 55 },
            { "dlyTime", 1 }, { "dlyFb", 35 }, { "dlyMix", 18 }, { "dlyPing", 1 },
            { "revSize", 0.85f }, { "revDamp", 0.25f }, { "revMix", 30 } } },

        { "Future Style - Dark Hard Tune", {
            { "tuneOn", 1 }, { "retune", 0 }, { "tuneAmt", 100 },
            { "gate", -52 }, { "lowCut", 110 }, { "mud", -3 }, { "presence", 2 }, { "air", 1 },
            { "deess", 50 }, { "compThresh", -26 }, { "compRatio", 6 }, { "compAttack", 4 }, { "compRelease", 90 },
            { "sat", 35 }, { "doubler", 30 },
            { "dlyTime", 0 }, { "dlyFb", 35 }, { "dlyMix", 16 }, { "dlyPing", 0 },
            { "revSize", 0.88f }, { "revDamp", 0.7f }, { "revMix", 30 } } },

        { "Young Thug Style - Wild & Bright", {
            { "tuneOn", 1 }, { "retune", 2 }, { "tuneAmt", 100 },
            { "gate", -50 }, { "lowCut", 150 }, { "mud", -4 }, { "presence", 4 }, { "air", 4 },
            { "deess", 50 }, { "compThresh", -28 }, { "compRatio", 7 }, { "compAttack", 2 }, { "compRelease", 70 },
            { "sat", 40 }, { "doubler", 40 },
            { "dlyTime", 1 }, { "dlyFb", 30 }, { "dlyMix", 15 }, { "dlyPing", 1 },
            { "revSize", 0.7f }, { "revDamp", 0.35f }, { "revMix", 22 } } },

        { "Lil Uzi Style - Bright & Bouncy", {
            { "tuneOn", 1 }, { "retune", 0 }, { "tuneAmt", 100 },
            { "gate", -50 }, { "lowCut", 160 }, { "mud", -4 }, { "presence", 3.5f }, { "air", 6 },
            { "deess", 60 }, { "compThresh", -27 }, { "compRatio", 6 }, { "compAttack", 3 }, { "compRelease", 75 },
            { "sat", 30 }, { "doubler", 60 },
            { "dlyTime", 2 }, { "dlyFb", 30 }, { "dlyMix", 18 }, { "dlyPing", 1 },
            { "revSize", 0.8f }, { "revDamp", 0.2f }, { "revMix", 28 } } },

        { "Ad-Libs - Thin & Wide", {
            { "tuneOn", 1 }, { "retune", 5 }, { "tuneAmt", 100 },
            { "gate", -45 }, { "lowCut", 280 }, { "mud", -5 }, { "presence", 4 }, { "air", 4 },
            { "deess", 50 }, { "compThresh", -28 }, { "compRatio", 8 }, { "compAttack", 2 }, { "compRelease", 70 },
            { "sat", 40 }, { "doubler", 70 },
            { "dlyTime", 4 }, { "dlyFb", 30 }, { "dlyMix", 20 }, { "dlyPing", 1 },
            { "revSize", 0.7f }, { "revDamp", 0.4f }, { "revMix", 28 } } },

        { "Hard Auto-Tune Only", {
            { "tuneOn", 1 }, { "retune", 0 }, { "tuneAmt", 100 },
            { "gate", -80 }, { "lowCut", 20 }, { "mud", 0 }, { "presence", 0 }, { "air", 0 },
            { "deess", 0 }, { "compThresh", 0 }, { "compRatio", 1 }, { "compAttack", 10 }, { "compRelease", 100 },
            { "sat", 0 }, { "doubler", 0 },
            { "dlyTime", 1 }, { "dlyFb", 20 }, { "dlyMix", 0 }, { "dlyPing", 0 },
            { "revSize", 0.5f }, { "revDamp", 0.5f }, { "revMix", 0 } } },
    };
    return presets;
}
