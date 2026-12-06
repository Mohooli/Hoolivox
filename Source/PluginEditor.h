#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class VoxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VoxLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
};

struct Knob : public juce::Component
{
    Knob (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& title);
    void resized() override;
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class HooliVoxEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HooliVoxEditor (HooliVoxProcessor&);
    ~HooliVoxEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    Knob& knob (const juce::String& id, const juce::String& title);

    struct Section { juce::String title; std::vector<juce::Component*> items; juce::Rectangle<int> bounds; };

    HooliVoxProcessor& proc;
    VoxLookAndFeel lnf;

    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Section> sections;

    juce::ComboBox presetBox, keyBox, scaleBox, delayTimeBox;
    juce::ToggleButton tuneButton { "AUTO-TUNE" }, pingButton { "PING-PONG" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAtt, scaleAtt, delayTimeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> tuneAtt, pingAtt;

    juce::Rectangle<int> noteArea, meterArea;
    float shownDetected = -1, shownTarget = -1, shownGr = 0, shownDe = 0, shownOut = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HooliVoxEditor)
};
