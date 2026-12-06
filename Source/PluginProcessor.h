#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "PitchCorrector.h"
#include "Presets.h"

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
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return (int) getFactoryPresets().size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const juce::StringArray& delayTimeNames();

    juce::AudioProcessorValueTreeState apvts;

    // meters / displays read by the editor
    std::atomic<float> detectedMidi { -1.0f }, targetMidi { -1.0f };
    std::atomic<float> compGRdB { 0.0f }, deessGRdB { 0.0f }, outPeak { 0.0f };

private:
    using IIR = juce::dsp::IIR::Filter<float>;
    using Coefs = juce::dsp::IIR::Coefficients<float>;
    using StereoIIR = juce::dsp::ProcessorDuplicator<IIR, Coefs>;

    void updateFilters();
    float p (const char* id) const { return params.at (id)->load(); }

    std::map<juce::String, std::atomic<float>*> params;
    int currentPreset = 0;
    double sr = 44100.0;

    PitchCorrector pitch;
    juce::dsp::NoiseGate<float> gate;
    StereoIIR lowCut1, lowCut2, mudEq, presenceEq, airEq, revSendHp;
    float lastLowCut = -1, lastMud = -100, lastPres = -100, lastAir = -100;

    // de-esser
    juce::dsp::LinkwitzRileyFilter<float> deessSplit;
    float deessEnv = 0.0f, deessGain = 1.0f;

    // compressor
    float compGrSmooth = 0.0f;

    // doubler
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> dblA { 1 }, dblB { 1 };
    float dblPhaseA = 0.0f, dblPhaseB = 1.3f;

    // tempo delay
    std::vector<float> dlyL, dlyR;
    int dlyWrite = 0, dlySize = 1;
    float dlySamplesSmooth = 0.0f;
    float fbLpL = 0, fbLpR = 0, fbHpL = 0, fbHpR = 0;

    // reverb
    juce::Reverb reverb;
    juce::AudioBuffer<float> scratch;

    juce::SmoothedValue<float> inGainSm, outGainSm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HooliVoxProcessor)
};
