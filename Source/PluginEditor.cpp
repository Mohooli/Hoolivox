#include "PluginEditor.h"

using namespace juce;

namespace Col
{
    const Colour bg1     { 0xff0e0e14 };
    const Colour bg2     { 0xff1a1525 };
    const Colour panel   { 0xff1c1b26 };
    const Colour panelHi { 0xff262434 };
    const Colour text    { 0xffecebf3 };
    const Colour dim     { 0xff8d8aa3 };
    const Colour accent  { 0xffb46cff };
    const Colour accent2 { 0xffff5fa2 };
    const Colour track   { 0xff2e2c3d };
    const Colour good    { 0xff4ade80 };
}

static String midiToName (float midi)
{
    if (midi < 0) return "--";
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int n = (int) std::lround (midi);
    return String (names[((n % 12) + 12) % 12]) + String (n / 12 - 1);
}

//==============================================================================
VoxLookAndFeel::VoxLookAndFeel()
{
    setColour (ComboBox::backgroundColourId, Col::panelHi);
    setColour (ComboBox::textColourId, Col::text);
    setColour (ComboBox::outlineColourId, Col::track);
    setColour (ComboBox::arrowColourId, Col::accent);
    setColour (PopupMenu::backgroundColourId, Col::panel);
    setColour (PopupMenu::textColourId, Col::text);
    setColour (PopupMenu::highlightedBackgroundColourId, Col::accent.withAlpha (0.35f));
    setColour (PopupMenu::highlightedTextColourId, Col::text);
    setColour (Label::textColourId, Col::text);
    setColour (Slider::textBoxTextColourId, Col::text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::textBoxHighlightColourId, Col::accent.withAlpha (0.4f));
}

void VoxLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                       float startAngle, float endAngle, Slider& s)
{
    auto bounds = Rectangle<int> (x, y, w, h).toFloat().reduced (6.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    const auto centre = bounds.getCentre();
    const float lineW = jmax (3.0f, radius * 0.13f);
    const float arcR = radius - lineW * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    Path bgArc;
    bgArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (Col::track);
    g.strokePath (bgArc, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));

    // bipolar params (EQ gains) fill from the centre
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0 && std::abs (s.getMinimum() + s.getMaximum()) < 0.001;
    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    Path valArc;
    valArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, jmin (from, angle), jmax (from, angle), true);
    g.setGradientFill (ColourGradient (Col::accent, centre.x - radius, centre.y + radius,
                                       Col::accent2, centre.x + radius, centre.y - radius, false));
    g.strokePath (valArc, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));

    const float knobR = arcR - lineW * 1.4f;
    g.setGradientFill (ColourGradient (Col::panelHi.brighter (0.15f), centre.x, centre.y - knobR,
                                       Col::panel.darker (0.3f), centre.x, centre.y + knobR, false));
    g.fillEllipse (centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);
    g.setColour (Colours::black.withAlpha (0.4f));
    g.drawEllipse (centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f, 1.0f);

    Path pointer;
    pointer.addRoundedRectangle (-1.5f, -knobR + 4.0f, 3.0f, knobR * 0.45f, 1.5f);
    g.setColour (Col::text);
    g.fillPath (pointer, AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

void VoxLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState();
    if (on)
        g.setGradientFill (ColourGradient (Col::accent, r.getX(), r.getY(), Col::accent2, r.getRight(), r.getBottom(), false));
    else
        g.setColour (highlighted ? Col::panelHi.brighter (0.1f) : Col::panelHi);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (on ? Colours::transparentBlack : Col::track.brighter (0.3f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);

    g.setColour (on ? Colours::white : Col::dim);
    g.setFont (FontOptions (12.5f, Font::bold));
    g.drawText (b.getButtonText(), r, Justification::centred);
}

void VoxLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<int> (0, 0, w, h).toFloat().reduced (0.5f);
    g.setColour (box.findColour (ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (box.findColour (ComboBox::outlineColourId));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    Path arrow;
    const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 5.0f, ay - 2.5f, ax + 5.0f, ay - 2.5f, ax, ay + 3.5f);
    g.setColour (Col::accent);
    g.fillPath (arrow);
}

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& s, const String& id, const String& title)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 18);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setDoubleClickReturnValue (true, s.getParameter (id)->convertFrom0to1 (s.getParameter (id)->getDefaultValue()));
    addAndMakeVisible (slider);
    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
    slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxTextColourId, Col::text);

    label.setText (title, dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (FontOptions (12.0f, Font::bold));
    label.setColour (Label::textColourId, Col::dim);
    addAndMakeVisible (label);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    const int side = jmin (r.getWidth(), r.getHeight() - 40, 92);
    auto col = r.withSizeKeepingCentre (r.getWidth(), side + 40);
    label.setBounds (col.removeFromTop (20));
    slider.setBounds (col.withSizeKeepingCentre (r.getWidth(), col.getHeight()));
}

//==============================================================================
Knob& HooliVoxEditor::knob (const String& id, const String& title)
{
    knobs.push_back (std::make_unique<Knob> (proc.apvts, id, title));
    addAndMakeVisible (*knobs.back());
    return *knobs.back();
}

HooliVoxEditor::HooliVoxEditor (HooliVoxProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    auto* keyParam = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter ("key"));
    keyBox.addItemList (keyParam->choices, 1);
    auto* scaleParam = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter ("scale"));
    scaleBox.addItemList (scaleParam->choices, 1);
    delayTimeBox.addItemList (HooliVoxProcessor::delayTimeNames(), 1);
    for (auto* c : { &keyBox, &scaleBox, &delayTimeBox }) addAndMakeVisible (c);
    keyAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "key", keyBox);
    scaleAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "scale", scaleBox);
    delayTimeAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "dlyTime", delayTimeBox);

    addAndMakeVisible (tuneButton);
    addAndMakeVisible (pingButton);
    tuneAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "tuneOn", tuneButton);
    pingAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "dlyPing", pingButton);

    sections.push_back ({ "AUTO-TUNE", { &knob ("retune", "SPEED"), &knob ("tuneAmt", "AMOUNT") }, {} });
    sections.push_back ({ "CLEAN-UP", { &knob ("gate", "NOISE GATE"), &knob ("lowCut", "LOW CUT") }, {} });
    sections.push_back ({ "TONE", { &knob ("mud", "MUD"), &knob ("presence", "PRESENCE"), &knob ("air", "AIR") }, {} });
    sections.push_back ({ "DYNAMICS", { &knob ("deess", "DE-ESS"), &knob ("compThresh", "THRESHOLD"), &knob ("compRatio", "RATIO"),
                                        &knob ("compAttack", "ATTACK"), &knob ("compRelease", "RELEASE") }, {} });
    sections.push_back ({ "VIBE", { &knob ("sat", "SATURATION"), &knob ("doubler", "DOUBLER") }, {} });
    sections.push_back ({ "DELAY", { &delayTimeBox, &knob ("dlyFb", "FEEDBACK"), &knob ("dlyMix", "MIX") }, {} });
    sections.push_back ({ "REVERB", { &knob ("revSize", "SIZE"), &knob ("revDamp", "DARKNESS"), &knob ("revMix", "MIX") }, {} });
    sections.push_back ({ "OUTPUT", { &knob ("inGain", "INPUT"), &knob ("outGain", "OUTPUT"), nullptr }, {} });

    setSize (1080, 640);
    startTimerHz (30);
}

HooliVoxEditor::~HooliVoxEditor() { setLookAndFeel (nullptr); }

void HooliVoxEditor::resized()
{
    auto r = getLocalBounds().reduced (16);
    auto top = r.removeFromTop (64);
    top.removeFromLeft (230);
    presetBox.setBounds (top.removeFromLeft (310).withSizeKeepingCentre (310, 34));
    top.removeFromLeft (16);
    tuneButton.setBounds (top.removeFromLeft (130).withSizeKeepingCentre (130, 32));
    top.removeFromLeft (10);
    keyBox.setBounds (top.removeFromLeft (70).withSizeKeepingCentre (70, 32));
    top.removeFromLeft (8);
    scaleBox.setBounds (top.removeFromLeft (150).withSizeKeepingCentre (150, 32));
    top.removeFromLeft (12);
    noteArea = top.reduced (0, 8);

    r.removeFromTop (12);
    const int gap = 12;
    const int rowH = (r.getHeight() - gap) / 2;

    auto layoutRow = [&] (Rectangle<int> row, int first, int count)
    {
        int totalItems = 0;
        for (int s = first; s < first + count; ++s) totalItems += (int) sections[(size_t) s].items.size();
        const int avail = row.getWidth() - gap * (count - 1);
        for (int s = first; s < first + count; ++s)
        {
            auto& sec = sections[(size_t) s];
            const int w = (s == first + count - 1) ? row.getWidth()
                                                   : avail * (int) sec.items.size() / totalItems;
            sec.bounds = row.removeFromLeft (w);
            row.removeFromLeft (gap);

            auto inner = sec.bounds.reduced (8).withTrimmedTop (26);
            const int itemW = inner.getWidth() / (int) sec.items.size();
            for (auto* item : sec.items)
            {
                auto cell = inner.removeFromLeft (itemW);
                if (item == nullptr) { meterArea = cell.reduced (10, 8); continue; }
                if (item == &delayTimeBox)
                {
                    auto c = cell.reduced (4).withSizeKeepingCentre (cell.getWidth() - 8, 84);
                    delayTimeBox.setBounds (c.removeFromTop (32));
                    c.removeFromTop (16);
                    pingButton.setBounds (c.removeFromTop (32));
                    continue;
                }
                item->setBounds (cell.reduced (2));
            }
        }
    };

    layoutRow (r.removeFromTop (rowH), 0, 4);
    r.removeFromTop (gap);
    layoutRow (r, 4, 4);
}

void HooliVoxEditor::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (Col::bg2, 0, 0, Col::bg1, 0, (float) getHeight(), false));
    g.fillAll();

    // header
    g.setGradientFill (ColourGradient (Col::accent, 24, 30, Col::accent2, 200, 30, false));
    g.setFont (FontOptions (32.0f, Font::bold));
    g.drawText ("HOOLIVOX", 24, 18, 220, 40, Justification::centredLeft);
    g.setColour (Col::dim);
    g.setFont (FontOptions (11.0f));
    g.drawText ("ALL-IN-ONE VOCAL CHAIN", 26, 56, 220, 16, Justification::centredLeft);

    for (auto& sec : sections)
    {
        auto b = sec.bounds.toFloat();
        g.setColour (Col::panel);
        g.fillRoundedRectangle (b, 10.0f);
        g.setColour (Col::track);
        g.drawRoundedRectangle (b.reduced (0.5f), 10.0f, 1.0f);
        g.setColour (Col::accent);
        g.fillRoundedRectangle (b.getX() + 12.0f, b.getY() + 13.0f, 3.0f, 12.0f, 1.5f);
        g.setColour (Col::text);
        g.setFont (FontOptions (13.0f, Font::bold));
        g.drawText (sec.title, (int) b.getX() + 22, (int) b.getY() + 8, 200, 22, Justification::centredLeft);
    }

    // pitch display
    {
        auto b = noteArea.toFloat();
        g.setColour (Col::panel);
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (Col::track);
        g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.0f);
        auto half = b.reduced (8, 2);
        auto left = half.removeFromLeft (half.getWidth() * 0.5f);
        g.setFont (FontOptions (10.0f, Font::bold));
        g.setColour (Col::dim);
        g.drawText ("SINGING", left.removeFromTop (14), Justification::centred);
        g.drawText ("TARGET", half.removeFromTop (14), Justification::centred);
        g.setFont (FontOptions (20.0f, Font::bold));
        g.setColour (Col::text);
        String cents;
        if (shownDetected >= 0 && shownTarget >= 0)
        {
            const int c = (int) std::lround ((shownDetected - shownTarget) * 100.0f);
            cents = (c >= 0 ? " +" : " ") + String (c);
        }
        g.drawText (midiToName (shownDetected), left, Justification::centred);
        g.setColour (shownTarget >= 0 ? Col::accent : Col::dim);
        g.drawText (midiToName (shownTarget), half, Justification::centred);
    }

    // meters: comp GR, de-ess GR, output
    if (! meterArea.isEmpty())
    {
        auto m = meterArea;
        const int bw = (m.getWidth() - 12) / 3;
        auto drawMeter = [&] (Rectangle<int> rr, float value01, Colour c, const String& name)
        {
            auto lab = rr.removeFromBottom (16);
            g.setColour (Col::dim);
            g.setFont (FontOptions (10.0f, Font::bold));
            g.drawText (name, lab, Justification::centred);
            auto bar = rr.withSizeKeepingCentre (10, rr.getHeight()).toFloat();
            g.setColour (Col::track);
            g.fillRoundedRectangle (bar, 4.0f);
            auto fill = bar.withTrimmedTop (bar.getHeight() * (1.0f - jlimit (0.0f, 1.0f, value01)));
            g.setColour (c);
            g.fillRoundedRectangle (fill, 4.0f);
        };
        drawMeter (m.removeFromLeft (bw), shownGr / 20.0f, Col::accent, "GR");
        m.removeFromLeft (6);
        drawMeter (m.removeFromLeft (bw), shownDe / 14.0f, Col::accent2, "S");
        m.removeFromLeft (6);
        const float outDb = Decibels::gainToDecibels (shownOut, -60.0f);
        drawMeter (m, (outDb + 60.0f) / 60.0f, outDb > -1.0f ? Colours::red : Col::good, "OUT");
    }
}

void HooliVoxEditor::timerCallback()
{
    shownDetected = proc.detectedMidi.load();
    shownTarget = proc.targetMidi.load();
    shownGr = jmax (proc.compGRdB.load(), shownGr * 0.85f);
    shownDe = jmax (proc.deessGRdB.load(), shownDe * 0.85f);
    shownOut = jmax (proc.outPeak.load(), shownOut * 0.85f);
    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
    repaint (noteArea);
    repaint (meterArea.expanded (4));
}
