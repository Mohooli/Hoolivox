#pragma once
#include <juce_core/juce_core.h>
#include <vector>
#include <utility>

// Factory presets. Each preset starts from the plugin's default (clean) settings
// and then overrides the listed values. Values are in real units (dB, Hz, ms, %).
// Key / Scale are never changed by presets.
struct VoxPreset
{
    juce::String name;
    std::vector<std::pair<juce::String, float>> values;
};

inline const std::vector<VoxPreset>& getFactoryPresets()
{
    static const std::vector<VoxPreset> presets = {
        { "Clean Vocal (Start Here)", {} },

        { "Drake Style - Smooth & Moody", {
            { "tuneOn", 1 }, { "retune", 55 }, { "tuneAmt", 85 }, { "humanize", 40 },
            { "hpfFreq", 100 }, { "p1Gain", -3 }, { "p3Gain", 1 }, { "hsGain", 1.5f },
            { "deessThresh", -32 },
            { "c1Thresh", -20 }, { "c1Ratio", 4 }, { "c1Attack", 5 }, { "c1Release", 80 }, { "c1Makeup", 3 },
            { "c2Thresh", -22 }, { "c2Ratio", 3 }, { "c2Makeup", 2 },
            { "satType", 0 }, { "satDrive", 20 }, { "satTone", 55 },
            { "dblOn", 1 }, { "dblAmount", 12 },
            { "dlyOn", 1 }, { "dlyTime", 0 }, { "dlyFb", 22 }, { "dlyMix", 10 }, { "dlyDuck", 40 },
            { "revOn", 1 }, { "revSize", 78 }, { "revDamp", 65 }, { "revPre", 25 }, { "revMix", 22 }, { "outGain", 3.0f } } },

        { "Travis Style - Hard Tune & Space", {
            { "tuneOn", 1 }, { "retune", 0 }, { "tuneAmt", 100 },
            { "gateOn", 1 }, { "gateThresh", -50 },
            { "hpfFreq", 140 }, { "p1Gain", -4 }, { "p3Gain", 3 }, { "hsGain", 3 },
            { "deessThresh", -34 },
            { "c1Thresh", -24 }, { "c1Ratio", 6 }, { "c1Attack", 1 }, { "c1Release", 60 }, { "c1Makeup", 5 },
            { "c2Thresh", -22 }, { "c2Ratio", 3 }, { "c2Makeup", 2 },
            { "satType", 2 }, { "satDrive", 45 }, { "satTone", 60 },
            { "excOn", 1 }, { "excAmount", 20 },
            { "dblOn", 1 }, { "dblAmount", 45 }, { "dblDetune", 60 }, { "width", 130 },
            { "dlyOn", 1 }, { "dlyTime", 2 }, { "dlyFb", 42 }, { "dlyMix", 22 }, { "dlyPing", 1 }, { "dlyDuck", 50 },
            { "revOn", 1 }, { "revSize", 92 }, { "revDamp", 35 }, { "revPre", 40 }, { "revMix", 35 }, { "revDuck", 30 }, { "outGain", 3.5f } } },

        { "Don Toliver Style - Bright & Melodic", {
            { "tuneOn", 1 }, { "retune", 8 }, { "tuneAmt", 100 },
            { "hpfFreq", 120 }, { "p1Gain", -3 }, { "p3Gain", 2.5f }, { "hsGain", 5 },
            { "deessThresh", -34 },
            { "c1Thresh", -22 }, { "c1Ratio", 5 }, { "c1Attack", 3 }, { "c1Release", 70 }, { "c1Makeup", 4 },
            { "c2Thresh", -20 }, { "c2Ratio", 3 }, { "c2Makeup", 2 },
            { "satType", 1 }, { "satDrive", 25 },
            { "excOn", 1 }, { "excAmount", 30 }, { "excFreq", 6000 },
            { "dblOn", 1 }, { "dblAmount", 55 }, { "width", 140 },
            { "dlyOn", 1 }, { "dlyTime", 1 }, { "dlyFb", 35 }, { "dlyMix", 18 }, { "dlyPing", 1 },
            { "revOn", 1 }, { "revSize", 85 }, { "revDamp", 25 }, { "revPre", 30 }, { "revMix", 30 }, { "outGain", 1.0f } } },

        { "Future Style - Dark Hard Tune", {
            { "tuneOn", 1 }, { "retune", 0 }, { "tuneAmt", 100 },
            { "hpfFreq", 110 }, { "p1Gain", -3 }, { "p3Gain", 2 }, { "hsGain", 1 },
            { "c1Thresh", -24 }, { "c1Ratio", 6 }, { "c1Attack", 2 }, { "c1Makeup", 5 },
            { "c2Thresh", -20 }, { "c2Makeup", 2 },
            { "satType", 0 }, { "satDrive", 35 }, { "satTone", 45 },
            { "dblOn", 1 }, { "dblAmount", 30 },
            { "dlyOn", 1 }, { "dlyTime", 0 }, { "dlyFb", 35 }, { "dlyMix", 16 },
            { "revOn", 1 }, { "revSize", 88 }, { "revDamp", 70 }, { "revMix", 30 }, { "outGain", 3.0f } } },

        { "Young Thug Style - Wild & Bright", {
            { "tuneOn", 1 }, { "retune", 2 }, { "tuneAmt", 100 },
            { "hpfFreq", 150 }, { "p1Gain", -4 }, { "p3Gain", 4 }, { "hsGain", 4 },
            { "c1Thresh", -26 }, { "c1Ratio", 7 }, { "c1Attack", 1 }, { "c1Release", 50 }, { "c1Makeup", 6 },
            { "satType", 2 }, { "satDrive", 40 },
            { "excOn", 1 }, { "excAmount", 25 },
            { "dblOn", 1 }, { "dblAmount", 40 },
            { "dlyOn", 1 }, { "dlyTime", 1 }, { "dlyFb", 30 }, { "dlyMix", 15 }, { "dlyPing", 1 },
            { "revOn", 1 }, { "revSize", 70 }, { "revDamp", 35 }, { "revMix", 22 }, { "outGain", 3.0f } } },

        { "Lil Uzi Style - Bright & Bouncy", {
            { "tuneOn", 1 }, { "retune", 0 }, { "tuneAmt", 100 },
            { "hpfFreq", 160 }, { "p1Gain", -4 }, { "p3Gain", 3.5f }, { "hsGain", 6 },
            { "deessThresh", -36 },
            { "c1Thresh", -25 }, { "c1Ratio", 6 }, { "c1Attack", 2 }, { "c1Makeup", 5 },
            { "satType", 1 }, { "satDrive", 30 },
            { "excOn", 1 }, { "excAmount", 35 }, { "excFreq", 7000 },
            { "dblOn", 1 }, { "dblAmount", 60 }, { "width", 150 },
            { "dlyOn", 1 }, { "dlyTime", 2 }, { "dlyFb", 30 }, { "dlyMix", 18 }, { "dlyPing", 1 },
            { "revOn", 1 }, { "revSize", 80 }, { "revDamp", 20 }, { "revMix", 28 }, { "outGain", 0.5f } } },

        { "R&B Smooth Lead", {
            { "tuneOn", 1 }, { "retune", 35 }, { "tuneAmt", 90 }, { "humanize", 50 },
            { "hpfFreq", 90 }, { "p1Gain", -2 }, { "p2Gain", -1 }, { "p3Gain", 1.5f }, { "hsGain", 3 },
            { "c1Thresh", -20 }, { "c1Ratio", 4 }, { "c1Makeup", 3 },
            { "c2Thresh", -24 }, { "c2Ratio", 3 }, { "c2Makeup", 3 },
            { "satType", 0 }, { "satDrive", 15 },
            { "dblOn", 1 }, { "dblAmount", 15 },
            { "dlyOn", 1 }, { "dlyTime", 0 }, { "dlyFb", 25 }, { "dlyMix", 12 },
            { "revOn", 1 }, { "revSize", 80 }, { "revDamp", 45 }, { "revPre", 35 }, { "revMix", 25 }, { "outGain", 3.0f } } },

        { "Background Stack - Wide & Soft", {
            { "hpfFreq", 200 }, { "p1Gain", -4 }, { "p3Gain", -2 }, { "hsGain", 4 },
            { "c1Thresh", -26 }, { "c1Ratio", 6 }, { "c1Makeup", 5 },
            { "dblOn", 1 }, { "dblAmount", 80 }, { "width", 180 },
            { "revOn", 1 }, { "revSize", 75 }, { "revMix", 35 }, { "outGain", 1.5f } } },

        { "Ad-Libs - Thin & Wide", {
            { "tuneOn", 1 }, { "retune", 5 },
            { "hpfFreq", 280 }, { "hpfSlope", 3 }, { "lpfFreq", 9000 }, { "p1Gain", -5 }, { "p3Gain", 4 },
            { "c1Thresh", -28 }, { "c1Ratio", 8 }, { "c1Makeup", 6 },
            { "satType", 2 }, { "satDrive", 40 },
            { "dblOn", 1 }, { "dblAmount", 70 }, { "width", 170 },
            { "dlyOn", 1 }, { "dlyTime", 4 }, { "dlyFb", 30 }, { "dlyMix", 20 }, { "dlyPing", 1 },
            { "revOn", 1 }, { "revSize", 70 }, { "revMix", 28 }, { "outGain", 1.5f } } },

        { "Hard Auto-Tune Only", {
            { "tuneOn", 1 }, { "retune", 0 }, { "tuneAmt", 100 },
            { "filtOn", 0 }, { "eqOn", 0 }, { "deessOn", 0 }, { "c1On", 0 }, { "c2On", 0 },
            { "satOn", 0 }, { "limOn", 0 } } },
    };
    return presets;
}
