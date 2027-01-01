#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Dsp.h"
#include "PitchCorrector.h"
#include "Presets.h"
#include <unordered_map>
#include <string>

class HooliVoxProcessor : public juce::AudioProcessor
{
public:
    HooliVoxProcessor();
    ~HooliVoxProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "HooliVox"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override { return (int) getFactoryPresets().size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const juce::StringArray& delayTimeNames();

    // ---- user presets & A/B ----
    static juce::File getUserPresetFolder();
    juce::StringArray getUserPresetNames() const;
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);
    bool deleteUserPreset (const juce::String& name);
    void resetToDefaults (bool keepKeyScale = true);
    void toggleAB();
    bool isOnB() const { return abIsB; }
    juce::String currentPresetName = "Clean Vocal (Start Here)";

    juce::AudioProcessorValueTreeState apvts;

    // ---- meters / displays (read by editor) ----
    std::atomic<float> detectedMidi { -1.0f }, targetMidi { -1.0f };
    std::atomic<float> inPeak { 0 }, outPeak { 0 };
    std::atomic<float> grGate { 0 }, grDeess { 0 }, grC1 { 0 }, grC2 { 0 }, grTamer { 0 }, grLim { 0 };

private:
    float p (const char* id) const { return params.at (id)->load(); }
    bool on (const char* id) const { return params.at (id)->load() > 0.5f; }
    void updateFilters (bool force);
    void setLatencyFromModules();

    std::unordered_map<std::string, std::atomic<float>*> params; // short std::string keys avoid heap allocation on the audio thread
    int currentPreset = 0;
    double sr = 44100.0;
    int blockSize = 512;

    // modules
    PitchCorrector pitch;
    bool lastTuneOn = false;

    // gate / expander
    float gateEnv = 0, gateGain = 1; int gateHoldCount = 0;

    // filters
    hv::Biquad hpf[4], lpf;
    hv::Biquad eq[6];
    std::array<float, 20> lastFilt {};

    // de-esser
    juce::dsp::LinkwitzRileyFilter<float> deessSplit;
    float deessEnv = 0, lastDeessFreq = -1;

    hv::Compressor comp1, comp2;

    // tamer (dynamic EQ band)
    hv::Biquad tamerBp; float tamerEnv = 0, tamerGr = 0;

    // saturation (2x oversampled)
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    float satToneL = 0, satToneR = 0;

    // exciter
    hv::Biquad excHp1, excHp2;

    // doubler
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> dblA { 1 }, dblB { 1 };
    float dblPhaseA = 0, dblPhaseB = 1.3f;

    // delay
    std::vector<float> dlyL, dlyR;
    int dlyWrite = 0, dlySize = 1;
    float dlySamplesSmooth = 0, duckEnv = 0;
    hv::Biquad dlyHpF, dlyLpF;

    // reverb
    juce::Reverb reverb;
    juce::AudioBuffer<float> revBuf;
    std::vector<float> preL, preR; int preWrite = 0, preSize = 1;
    hv::Biquad revHpF, revLpF;
    float revDuckEnv = 0;

    hv::Limiter limiter;
    juce::SmoothedValue<float> inGainSm, outGainSm;

    // A/B
    bool abIsB = false;
    juce::ValueTree otherSlot;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HooliVoxProcessor)
};
