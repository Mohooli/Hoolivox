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
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
};

using APVTS = juce::AudioProcessorValueTreeState;

struct Knob : public juce::Component
{
    Knob (APVTS& s, const juce::String& id, const juce::String& title);
    void resized() override;
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<APVTS::SliderAttachment> attachment;
};

struct ChoiceControl : public juce::Component
{
    ChoiceControl (APVTS& s, const juce::String& id, const juce::String& title);
    void resized() override;
    juce::ComboBox box;
    juce::Label label;
    std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
};

struct ToggleControl : public juce::Component
{
    ToggleControl (APVTS& s, const juce::String& id, const juce::String& title);
    void resized() override;
    juce::ToggleButton button;
    juce::Label label;
    std::unique_ptr<APVTS::ButtonAttachment> attachment;
};

class EqCurve : public juce::Component, private juce::Timer
{
public:
    EqCurve (HooliVoxProcessor& p, bool interactive);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    void timerCallback() override { repaint(); }
    float xForFreq (float f) const;
    float freqForX (float x) const;
    float yForDb (float db) const;
    float dbForY (float y) const;
    HooliVoxProcessor& proc;
    bool interactive;
    int dragBand = -1;
    static constexpr float maxDb = 18.0f;
};

struct Page : public juce::Component
{
    juce::String title, description, powerId;
    int columns = 4;
    std::vector<std::unique_ptr<juce::Component>> controls; // nullptr = empty cell
    std::unique_ptr<EqCurve> curve;
    void paint (juce::Graphics&) override;
    void resized() override;
};

class MainPanel : public juce::Component, private juce::Timer
{
public:
    explicit MainPanel (HooliVoxProcessor&);
    ~MainPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void buildPages();
    void selectPage (int index);
    void refreshPresetList();
    void savePresetDialog();
    void deletePresetDialog();
    void stepPreset (int delta);

    HooliVoxProcessor& proc;
    VoxLookAndFeel lnf;
    juce::TooltipWindow tooltipWindow { this, 700 };

    std::vector<std::unique_ptr<Page>> pages;
    std::vector<std::unique_ptr<juce::TextButton>> pageButtons;
    std::vector<std::unique_ptr<juce::ToggleButton>> powerButtons;
    std::vector<std::unique_ptr<APVTS::ButtonAttachment>> powerAttachments;
    int currentPage = 0;

    std::vector<std::unique_ptr<Knob>> quickKnobs;

    juce::ComboBox presetBox, keyBox, scaleBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" }, deleteButton { "DELETE" }, abButton { "COMPARE: A" };
    std::unique_ptr<APVTS::ComboBoxAttachment> keyAtt, scaleAtt;
    juce::StringArray userPresets;

    juce::Rectangle<int> noteArea, meterArea, quickArea, sidebarArea;
    float shownDetected = -1, shownTarget = -1, shownIn = 0, shownOut = 0;
    float shownGr[6] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};

class HooliVoxEditor : public juce::AudioProcessorEditor
{
public:
    explicit HooliVoxEditor (HooliVoxProcessor&);
    void resized() override;
    static constexpr int baseW = 1280, baseH = 800;
private:
    MainPanel panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HooliVoxEditor)
};
