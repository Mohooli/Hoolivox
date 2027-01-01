#include "PluginEditor.h"

using namespace juce;

namespace Col
{
    const Colour bg1     { 0xff0c0c12 };
    const Colour bg2     { 0xff181424 };
    const Colour panel   { 0xff1b1a25 };
    const Colour panelHi { 0xff262434 };
    const Colour text    { 0xffecebf3 };
    const Colour dim     { 0xff8d8aa3 };
    const Colour accent  { 0xffb46cff };
    const Colour accent2 { 0xffff5fa2 };
    const Colour track   { 0xff2e2c3d };
    const Colour good    { 0xff4ade80 };
    const Colour warn    { 0xfffbbf24 };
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
    setColour (PopupMenu::headerTextColourId, Col::dim);
    setColour (PopupMenu::highlightedBackgroundColourId, Col::accent.withAlpha (0.35f));
    setColour (PopupMenu::highlightedTextColourId, Col::text);
    setColour (Label::textColourId, Col::text);
    setColour (TextButton::textColourOffId, Col::dim);
    setColour (TextButton::textColourOnId, Col::text);
    setColour (TextEditor::backgroundColourId, Col::panelHi);
    setColour (TextEditor::textColourId, Col::text);
    setColour (TextEditor::highlightColourId, Col::accent.withAlpha (0.4f));
    setColour (TextEditor::outlineColourId, Col::track);
    setColour (TextEditor::focusedOutlineColourId, Col::accent);
    setColour (AlertWindow::backgroundColourId, Col::panel);
    setColour (AlertWindow::textColourId, Col::text);
    setColour (AlertWindow::outlineColourId, Col::accent);
    setColour (CaretComponent::caretColourId, Col::accent);
}

void VoxLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                       float startAngle, float endAngle, Slider& s)
{
    auto bounds = Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    const auto centre = bounds.getCentre();
    const float lineW = jmax (3.0f, radius * 0.13f);
    const float arcR = radius - lineW * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    Path bgArc;
    bgArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (Col::track);
    g.strokePath (bgArc, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));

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
    g.setColour (s.isMouseOverOrDragging() ? Col::accent2 : Col::text);
    g.fillPath (pointer, AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

void VoxLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool isOn = b.getToggleState();
    const bool isPower = b.getButtonText().isEmpty();

    if (isPower)
    {
        // round power switch
        const float d = jmin (r.getWidth(), r.getHeight());
        auto c = r.withSizeKeepingCentre (d, d);
        g.setColour (isOn ? Col::accent : Col::track);
        g.fillEllipse (c);
        g.setColour (isOn ? Colours::white : Col::dim);
        auto ic = c.reduced (d * 0.28f);
        Path p;
        p.addCentredArc (ic.getCentreX(), ic.getCentreY(), ic.getWidth() / 2, ic.getHeight() / 2, 0.0f, 0.7f, MathConstants<float>::twoPi - 0.7f, true);
        g.strokePath (p, PathStrokeType (1.6f, PathStrokeType::curved, PathStrokeType::rounded));
        g.drawLine (ic.getCentreX(), ic.getY() - 1.0f, ic.getCentreX(), ic.getCentreY(), 1.6f);
        return;
    }

    if (isOn)
        g.setGradientFill (ColourGradient (Col::accent, r.getX(), r.getY(), Col::accent2, r.getRight(), r.getBottom(), false));
    else
        g.setColour (highlighted ? Col::panelHi.brighter (0.1f) : Col::panelHi);
    g.fillRoundedRectangle (r, jmin (10.0f, r.getHeight() * 0.5f));
    g.setColour (isOn ? Colours::transparentBlack : Col::track.brighter (0.3f));
    g.drawRoundedRectangle (r, jmin (10.0f, r.getHeight() * 0.5f), 1.0f);
    g.setColour (isOn ? Colours::white : Col::dim);
    g.setFont (FontOptions (12.0f, Font::bold));
    g.drawText (b.getButtonText(), r, Justification::centred);
}

void VoxLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<int> (0, 0, w, h).toFloat().reduced (0.5f);
    g.setColour (box.findColour (ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (box.isMouseOver (true) ? Col::accent.withAlpha (0.6f) : box.findColour (ComboBox::outlineColourId));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
    Path arrow;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.5f, ay - 2.5f, ax + 4.5f, ay - 2.5f, ax, ay + 3.0f);
    g.setColour (Col::accent);
    g.fillPath (arrow);
}

void VoxLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool sel = b.getToggleState();
    if (sel)
    {
        g.setColour (Col::accent.withAlpha (0.18f));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (Col::accent);
        g.fillRoundedRectangle (r.getX(), r.getY() + 6, 3.0f, r.getHeight() - 12, 1.5f);
    }
    else
    {
        g.setColour (down ? Col::panelHi.brighter (0.1f) : (highlighted ? Col::panelHi : Col::panel.brighter (0.03f)));
        g.fillRoundedRectangle (r, 6.0f);
    }
    g.setColour (Col::track);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
}

Font VoxLookAndFeel::getTextButtonFont (TextButton&, int) { return FontOptions (12.5f, Font::bold); }

//==============================================================================
static void styleLabel (Label& l, const String& text)
{
    l.setText (text, dontSendNotification);
    l.setJustificationType (Justification::centred);
    l.setFont (FontOptions (11.5f, Font::bold));
    l.setColour (Label::textColourId, Col::dim);
    l.setInterceptsMouseClicks (false, false);
}

Knob::Knob (APVTS& s, const String& id, const String& title)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 90, 18);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    auto* prm = s.getParameter (id);
    slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    slider.setMouseDragSensitivity (260);
    // hold SHIFT while dragging for micro adjustments
    slider.setVelocityModeParameters (0.12, 1, 0.0, true, ModifierKeys::shiftModifier);
    slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxTextColourId, Col::text);
    slider.setTooltip (prm->getName (64) + "  -  drag, SHIFT+drag for fine, double-click to reset, click value to type");
    addAndMakeVisible (slider);
    attachment = std::make_unique<APVTS::SliderAttachment> (s, id, slider);
    styleLabel (label, title);
    addAndMakeVisible (label);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    const int side = jmin (r.getWidth() - 10, r.getHeight() - 40, 86);
    auto col = r.withSizeKeepingCentre (r.getWidth(), side + 40);
    label.setBounds (col.removeFromTop (20));
    slider.setBounds (col);
}

ChoiceControl::ChoiceControl (APVTS& s, const String& id, const String& title)
{
    if (auto* c = dynamic_cast<AudioParameterChoice*> (s.getParameter (id)))
        box.addItemList (c->choices, 1);
    addAndMakeVisible (box);
    attachment = std::make_unique<APVTS::ComboBoxAttachment> (s, id, box);
    styleLabel (label, title);
    addAndMakeVisible (label);
}

void ChoiceControl::resized()
{
    auto r = getLocalBounds().withSizeKeepingCentre (getWidth(), 58);
    label.setBounds (r.removeFromTop (20));
    box.setBounds (r.reduced (6, 2).withHeight (30));
}

ToggleControl::ToggleControl (APVTS& s, const String& id, const String& title)
{
    button.setButtonText (title.toUpperCase());
    button.setClickingTogglesState (true);
    addAndMakeVisible (button);
    attachment = std::make_unique<APVTS::ButtonAttachment> (s, id, button);
    styleLabel (label, "");
}

void ToggleControl::resized()
{
    button.setBounds (getLocalBounds().withSizeKeepingCentre (jmin (getWidth() - 10, 130), 32));
}

//==============================================================================
EqCurve::EqCurve (HooliVoxProcessor& p, bool inter) : proc (p), interactive (inter)
{
    startTimerHz (20);
    setRepaintsOnMouseActivity (true);
}

float EqCurve::xForFreq (float f) const { return (float) getWidth() * std::log (f / 20.0f) / std::log (1000.0f); }
float EqCurve::freqForX (float x) const { return 20.0f * std::pow (1000.0f, x / (float) getWidth()); }
float EqCurve::yForDb (float db) const  { return (float) getHeight() * 0.5f * (1.0f - db / maxDb); }
float EqCurve::dbForY (float y) const   { return maxDb * (1.0f - 2.0f * y / (float) getHeight()); }

static const char* bandFreq[] = { "lsFreq", "p1Freq", "p2Freq", "p3Freq", "p4Freq", "hsFreq" };
static const char* bandGain[] = { "lsGain", "p1Gain", "p2Gain", "p3Gain", "p4Gain", "hsGain" };
static const char* bandQ[]    = { nullptr, "p1Q", "p2Q", "p3Q", "p4Q", nullptr };

void EqCurve::paint (Graphics& g)
{
    auto& s = proc.apvts;
    auto val = [&s] (const char* id) { return s.getRawParameterValue (id)->load(); };
    const double sr = 48000.0;
    auto b = getLocalBounds().toFloat();

    g.setColour (Col::bg1.withAlpha (0.7f));
    g.fillRoundedRectangle (b, 8.0f);

    g.setFont (FontOptions (10.0f));
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        const float x = xForFreq (f);
        g.setColour (Col::track.withAlpha (0.6f));
        g.drawVerticalLine ((int) x, 0, b.getBottom());
        g.setColour (Col::dim.withAlpha (0.7f));
        g.drawText (f >= 1000 ? String ((int) (f / 1000)) + "k" : String ((int) f), (int) x + 3, getHeight() - 14, 30, 12, Justification::left);
    }
    for (float db : { -12.0f, -6.0f, 0.0f, 6.0f, 12.0f })
    {
        g.setColour (db == 0.0f ? Col::dim.withAlpha (0.5f) : Col::track.withAlpha (0.6f));
        g.drawHorizontalLine ((int) yForDb (db), 0, b.getRight());
    }

    // build filters exactly as the processor does
    hv::Biquad hpf[4], lpf, eq[6];
    static const double qs[4][4] = { { 0.7071, 0, 0, 0 }, { 0.5412, 1.3066, 0, 0 },
                                     { 0.5176, 0.7071, 1.9319, 0 }, { 0.5098, 0.6013, 0.9000, 2.5629 } };
    const int slope = jlimit (0, 3, (int) val ("hpfSlope"));
    for (int i = 0; i <= slope; ++i) hpf[i].highPass (val ("hpfFreq"), qs[slope][i], sr);
    lpf.lowPass (val ("lpfFreq"), 0.7071, sr);
    eq[0].lowShelf (val ("lsFreq"), val ("lsGain"), sr);
    for (int i = 1; i <= 4; ++i) eq[i].peak (val (bandFreq[i]), val (bandQ[i]), val (bandGain[i]), sr);
    eq[5].highShelf (val ("hsFreq"), val ("hsGain"), sr);
    const bool filtOn = val ("filtOn") > 0.5f, eqOn = val ("eqOn") > 0.5f;

    Path curve;
    for (int px = 0; px <= getWidth(); px += 2)
    {
        const double f = freqForX ((float) px);
        double mag = 1.0;
        if (filtOn)
        {
            for (int i = 0; i <= slope; ++i) mag *= hpf[i].magnitude (f, sr);
            if (val ("lpfFreq") < 19900.0f) mag *= lpf.magnitude (f, sr);
        }
        if (eqOn) for (auto& e : eq) mag *= e.magnitude (f, sr);
        const float y = jlimit (-2.0f, (float) getHeight() + 2, yForDb ((float) (20.0 * std::log10 (jmax (mag, 1e-6)))));
        if (px == 0) curve.startNewSubPath (0, y); else curve.lineTo ((float) px, y);
    }
    Path fill (curve);
    fill.lineTo ((float) getWidth(), yForDb (0)); fill.lineTo (0, yForDb (0)); fill.closeSubPath();
    g.setColour (Col::accent.withAlpha (0.12f));
    g.fillPath (fill);
    g.setGradientFill (ColourGradient (Col::accent, 0, 0, Col::accent2, (float) getWidth(), 0, false));
    g.strokePath (curve, PathStrokeType (2.0f));

    if (eqOn && interactive)
    {
        for (int i = 0; i < 6; ++i)
        {
            const float x = xForFreq (val (bandFreq[i])), y = yForDb (val (bandGain[i]));
            const bool hot = dragBand == i;
            g.setColour (hot ? Col::accent2 : Col::accent);
            g.fillEllipse (x - 8, y - 8, 16, 16);
            g.setColour (Colours::white);
            g.setFont (FontOptions (10.0f, Font::bold));
            g.drawText (i == 0 ? "L" : (i == 5 ? "H" : String (i)), (int) x - 8, (int) y - 8, 16, 16, Justification::centred);
        }
        g.setColour (Col::dim);
        g.setFont (FontOptions (10.5f));
        g.drawText ("Drag points to move bands  |  scroll on a point to change its width (Q)", getLocalBounds().reduced (8, 4), Justification::topRight);
    }
}

void EqCurve::mouseDown (const MouseEvent& e)
{
    if (! interactive) return;
    auto& s = proc.apvts;
    dragBand = -1;
    float best = 14.0f;
    for (int i = 0; i < 6; ++i)
    {
        const float x = xForFreq (s.getRawParameterValue (bandFreq[i])->load());
        const float y = yForDb (s.getRawParameterValue (bandGain[i])->load());
        const float d = e.position.getDistanceFrom ({ x, y });
        if (d < best) { best = d; dragBand = i; }
    }
    if (dragBand >= 0)
    {
        s.getParameter (bandFreq[dragBand])->beginChangeGesture();
        s.getParameter (bandGain[dragBand])->beginChangeGesture();
    }
}

void EqCurve::mouseDrag (const MouseEvent& e)
{
    if (dragBand < 0) return;
    auto& s = proc.apvts;
    auto* fp = s.getParameter (bandFreq[dragBand]);
    auto* gp = s.getParameter (bandGain[dragBand]);
    const float f = freqForX (jlimit (0.0f, (float) getWidth(), e.position.x));
    const float db = jlimit (-maxDb, maxDb, dbForY (e.position.y));
    fp->setValueNotifyingHost (fp->convertTo0to1 (jlimit (fp->getNormalisableRange().start, fp->getNormalisableRange().end, f)));
    gp->setValueNotifyingHost (gp->convertTo0to1 (db));
}

void EqCurve::mouseUp (const MouseEvent&)
{
    if (dragBand >= 0)
    {
        proc.apvts.getParameter (bandFreq[dragBand])->endChangeGesture();
        proc.apvts.getParameter (bandGain[dragBand])->endChangeGesture();
    }
    dragBand = -1;
}

void EqCurve::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    if (! interactive) return;
    auto& s = proc.apvts;
    for (int i = 1; i <= 4; ++i)
    {
        const float x = xForFreq (s.getRawParameterValue (bandFreq[i])->load());
        const float y = yForDb (s.getRawParameterValue (bandGain[i])->load());
        if (e.position.getDistanceFrom ({ x, y }) < 16.0f)
        {
            auto* qp = s.getParameter (bandQ[i]);
            qp->setValueNotifyingHost (jlimit (0.0f, 1.0f, qp->getValue() + w.deltaY * 0.15f));
            return;
        }
    }
}

//==============================================================================
void Page::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (Col::panel);
    g.fillRoundedRectangle (b, 12.0f);
    g.setColour (Col::track);
    g.drawRoundedRectangle (b.reduced (0.5f), 12.0f, 1.0f);
    g.setColour (Col::accent);
    g.fillRoundedRectangle (20.0f, 20.0f, 4.0f, 20.0f, 2.0f);
    g.setColour (Col::text);
    g.setFont (FontOptions (20.0f, Font::bold));
    g.drawText (title, 34, 14, 500, 30, Justification::centredLeft);
    g.setColour (Col::dim);
    g.setFont (FontOptions (12.5f));
    g.drawFittedText (description, 34, 44, getWidth() - 60, 34, Justification::topLeft, 2);
}

void Page::resized()
{
    auto r = getLocalBounds().reduced (20).withTrimmedTop (60);
    if (curve) { curve->setBounds (r.removeFromTop (title == "EQ" ? 170 : 150)); r.removeFromTop (6); }
    const int n = (int) controls.size();
    const int rows = (n + columns - 1) / columns;
    const int cw = r.getWidth() / columns;
    const int ch = jmin (175, r.getHeight() / jmax (1, rows));
    for (int i = 0; i < n; ++i)
        if (controls[(size_t) i])
            controls[(size_t) i]->setBounds (r.getX() + (i % columns) * cw, r.getY() + (i / columns) * ch, cw, ch);
}

//==============================================================================
MainPanel::MainPanel (HooliVoxProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    buildPages();

    // quick controls
    const std::pair<const char*, const char*> quick[] = {
        { "retune", "TUNE SPEED" }, { "c1Thresh", "COMPRESS" }, { "c2Thresh", "LEVEL" }, { "hsGain", "AIR" },
        { "satDrive", "WARMTH" }, { "dblAmount", "DOUBLE" }, { "dlyMix", "DELAY" }, { "revMix", "REVERB" }, { "outGain", "OUTPUT" } };
    for (auto& [id, name] : quick)
    {
        quickKnobs.push_back (std::make_unique<Knob> (proc.apvts, id, name));
        addAndMakeVisible (*quickKnobs.back());
    }

    // header
    refreshPresetList();
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id <= 0) return;
        if (id < 1000) proc.setCurrentProgram (id - 1);
        else proc.loadUserPreset (userPresets[id - 1000]);
    };
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (1); };
    saveButton.onClick = [this] { savePresetDialog(); };
    deleteButton.onClick = [this] { deletePresetDialog(); };
    abButton.onClick = [this] { proc.toggleAB(); abButton.setButtonText (proc.isOnB() ? "COMPARE: B" : "COMPARE: A"); };
    abButton.setTooltip ("Compare two settings: switch between slot A and slot B");
    for (auto* c : std::initializer_list<Component*> { &presetBox, &prevButton, &nextButton, &saveButton, &deleteButton, &abButton, &keyBox, &scaleBox })
        addAndMakeVisible (c);

    keyBox.addItemList (dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter ("key"))->choices, 1);
    scaleBox.addItemList (dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter ("scale"))->choices, 1);
    keyAtt = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, "key", keyBox);
    scaleAtt = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, "scale", scaleBox);

    setSize (HooliVoxEditor::baseW, HooliVoxEditor::baseH);
    selectPage (0);
    startTimerHz (30);
}

MainPanel::~MainPanel() { setLookAndFeel (nullptr); }

void MainPanel::buildPages()
{
    struct C { char type; const char* id; const char* label; };
    struct Spec { const char* title; const char* side; const char* power; int cols; bool curve; const char* desc; std::vector<C> ctl; };

    const std::vector<Spec> specs = {
        { "INPUT", "Input", nullptr, 4, false,
          "Set the level going into the chain. Aim for peaks around -12 to -6 dB on the IN meter.",
          { { 'k', "inGain", "INPUT GAIN" }, { 't', "phase", "Phase Invert" } } },
        { "GATE / EXPANDER", "Gate", "gateOn", 5, false,
          "Turns down room noise and headphone bleed between phrases. Use Range instead of fully closing for a natural sound.",
          { { 'k', "gateThresh", "THRESHOLD" }, { 'k', "gateRange", "RANGE" }, { 'k', "gateAttack", "ATTACK" },
            { 'k', "gateHold", "HOLD" }, { 'k', "gateRelease", "RELEASE" } } },
        { "FILTERS", "Filters", "filtOn", 3, true,
          "High-pass removes rumble, plosives and mud. Low-pass tames hiss or makes ad-libs sit back.",
          { { 'k', "hpfFreq", "HIGH-PASS" }, { 'c', "hpfSlope", "SLOPE" }, { 'k', "lpfFreq", "LOW-PASS" } } },
        { "AUTO-TUNE", "Auto-Tune", "tuneOn", 4, false,
          "Set the song's key and scale. Speed 0 ms = hard robotic tune, 20-60 ms = natural. Humanize keeps vibrato on held notes.",
          { { 'c', "key", "KEY" }, { 'c', "scale", "SCALE" }, { 'k', "retune", "RETUNE SPEED" }, { 'k', "tuneAmt", "AMOUNT" },
            { 'k', "humanize", "HUMANIZE" }, { 'k', "transpose", "TRANSPOSE" }, { 'k', "tuneFine", "FINE TUNE" } } },
        { "EQ", "EQ", "eqOn", 6, true,
          "6-band parametric EQ. Cut mud around 200-400 Hz, boxiness around 800 Hz, add presence at 2-5 kHz and air above 10 kHz.",
          { { 'k', "lsFreq", "LOW SHELF" }, { 'k', "p1Freq", "BAND 1" }, { 'k', "p2Freq", "BAND 2" }, { 'k', "p3Freq", "BAND 3" }, { 'k', "p4Freq", "BAND 4" }, { 'k', "hsFreq", "HIGH SHELF" },
            { 'k', "lsGain", "GAIN" }, { 'k', "p1Gain", "GAIN" }, { 'k', "p2Gain", "GAIN" }, { 'k', "p3Gain", "GAIN" }, { 'k', "p4Gain", "GAIN" }, { 'k', "hsGain", "GAIN" },
            { '-', nullptr, nullptr }, { 'k', "p1Q", "Q" }, { 'k', "p2Q", "Q" }, { 'k', "p3Q", "Q" }, { 'k', "p4Q", "Q" }, { '-', nullptr, nullptr } } },
        { "DE-ESSER", "De-Esser", "deessOn", 4, false,
          "Turns down harsh S, T and SH sounds only. Use LISTEN to hear exactly what's being detected, then set the frequency.",
          { { 'k', "deessFreq", "FREQUENCY" }, { 'k', "deessThresh", "THRESHOLD" }, { 'k', "deessRange", "MAX REDUCTION" }, { 't', "deessListen", "Listen" } } },
        { "COMPRESSOR 1  -  FET / PEAK", "Comp 1 (FET)", "c1On", 4, false,
          "Fast peak control with attitude, like an 1176. Catches the loud words first. Use Mix for parallel compression.",
          { { 'k', "c1Thresh", "THRESHOLD" }, { 'k', "c1Ratio", "RATIO" }, { 'k', "c1Attack", "ATTACK" }, { 'k', "c1Release", "RELEASE" },
            { 'k', "c1Knee", "KNEE" }, { 'k', "c1Makeup", "MAKEUP" }, { 'k', "c1Mix", "MIX" } } },
        { "COMPRESSOR 2  -  OPTO / LEVELER", "Comp 2 (Opto)", "c2On", 3, false,
          "Smooth, slow leveling like an LA-2A. Evens out the whole performance after Comp 1 catches the peaks.",
          { { 'k', "c2Thresh", "THRESHOLD" }, { 'k', "c2Ratio", "RATIO" }, { 'k', "c2Attack", "ATTACK" },
            { 'k', "c2Release", "RELEASE" }, { 'k', "c2Makeup", "MAKEUP" }, { 'k', "c2Mix", "MIX" } } },
        { "HARSHNESS TAMER", "Tamer", "tamOn", 4, false,
          "A dynamic EQ band that only dips harsh frequencies (usually 2-5 kHz) when they poke out, so the vocal stays bright but never piercing.",
          { { 'k', "tamFreq", "FREQUENCY" }, { 'k', "tamQ", "WIDTH (Q)" }, { 'k', "tamThresh", "THRESHOLD" }, { 'k', "tamRange", "MAX CUT" } } },
        { "SATURATION", "Saturation", "satOn", 4, false,
          "Analog-style harmonics (2x oversampled). Tape = smooth glue, Tube = warm and round, Transistor = edgy and aggressive.",
          { { 'c', "satType", "TYPE" }, { 'k', "satDrive", "DRIVE" }, { 'k', "satTone", "TONE" }, { 'k', "satMix", "MIX" } } },
        { "EXCITER / AIR", "Exciter", "excOn", 3, false,
          "Generates fresh high harmonics above the chosen frequency for expensive-sounding sparkle, without harsh EQ boosts.",
          { { 'k', "excFreq", "FREQUENCY" }, { 'k', "excAmount", "AMOUNT" } } },
        { "DOUBLER & WIDTH", "Doubler / Width", "dblOn", 4, false,
          "Creates a double-tracked, wider vocal. Width (mid/side) works even with the doubler off. Check in mono!",
          { { 'k', "dblAmount", "AMOUNT" }, { 'k', "dblDetune", "DETUNE" }, { 'k', "dblSpread", "SPREAD" }, { 'k', "width", "STEREO WIDTH" } } },
        { "DELAY", "Delay", "dlyOn", 5, false,
          "Tempo-synced or free delay. Filters keep repeats out of the way, Ducking lowers repeats while you sing and brings them up in the gaps.",
          { { 't', "dlySync", "Sync to BPM" }, { 'c', "dlyTime", "NOTE" }, { 'k', "dlyMs", "TIME (FREE)" }, { 'k', "dlyFb", "FEEDBACK" }, { 'k', "dlyMix", "MIX" },
            { 't', "dlyPing", "Ping-Pong" }, { 'k', "dlyHp", "HIGH-PASS" }, { 'k', "dlyLp", "LOW-PASS" }, { 'k', "dlyDuck", "DUCKING" } } },
        { "REVERB", "Reverb", "revOn", 4, false,
          "Pre-delay keeps the vocal upfront before the space blooms. Filter the reverb so it doesn't muddy the beat; Ducking keeps words clear.",
          { { 'k', "revSize", "SIZE / DECAY" }, { 'k', "revDamp", "DARKNESS" }, { 'k', "revPre", "PRE-DELAY" }, { 'k', "revWidth", "WIDTH" },
            { 'k', "revHp", "HIGH-PASS" }, { 'k', "revLp", "LOW-PASS" }, { 'k', "revMix", "MIX" }, { 'k', "revDuck", "DUCKING" } } },
        { "OUTPUT & LIMITER", "Output / Limiter", "limOn", 3, false,
          "Final level and a look-ahead limiter that stops any peak going over the ceiling. -1 dB is a safe ceiling.",
          { { 'k', "outGain", "OUTPUT GAIN" }, { 'k', "limCeiling", "CEILING" } } },
    };

    int idx = 0;
    for (const auto& s : specs)
    {
        auto page = std::make_unique<Page>();
        page->title = s.title;
        page->description = s.desc;
        page->columns = s.cols;
        if (s.curve) { page->curve = std::make_unique<EqCurve> (proc, String (s.title) == "EQ"); page->addAndMakeVisible (*page->curve); }
        for (const auto& c : s.ctl)
        {
            std::unique_ptr<Component> comp;
            if (c.type == 'k') comp = std::make_unique<Knob> (proc.apvts, c.id, c.label);
            else if (c.type == 'c') comp = std::make_unique<ChoiceControl> (proc.apvts, c.id, c.label);
            else if (c.type == 't') comp = std::make_unique<ToggleControl> (proc.apvts, c.id, c.label);
            if (comp) page->addAndMakeVisible (*comp);
            page->controls.push_back (std::move (comp));
        }
        addChildComponent (*page);
        pages.push_back (std::move (page));

        auto btn = std::make_unique<TextButton> (s.side);
        btn->setClickingTogglesState (false);
        const int thisIdx = idx;
        btn->onClick = [this, thisIdx] { selectPage (thisIdx); };
        addAndMakeVisible (*btn);
        pageButtons.push_back (std::move (btn));

        auto pw = std::make_unique<ToggleButton>();
        if (s.power)
        {
            pw->setTooltip ("Turn this module on/off");
            addAndMakeVisible (*pw);
            powerAttachments.push_back (std::make_unique<APVTS::ButtonAttachment> (proc.apvts, s.power, *pw));
        }
        powerButtons.push_back (std::move (pw));
        ++idx;
    }
}

void MainPanel::selectPage (int index)
{
    currentPage = index;
    for (size_t i = 0; i < pages.size(); ++i)
    {
        pages[i]->setVisible ((int) i == index);
        pageButtons[i]->setToggleState ((int) i == index, dontSendNotification);
    }
}

void MainPanel::refreshPresetList()
{
    presetBox.clear (dontSendNotification);
    presetBox.addSectionHeading ("FACTORY");
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    userPresets = proc.getUserPresetNames();
    if (! userPresets.isEmpty())
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("MY PRESETS");
        for (int i = 0; i < userPresets.size(); ++i)
            presetBox.addItem (userPresets[i], 1000 + i);
    }
    presetBox.setText (proc.currentPresetName, dontSendNotification);
}

void MainPanel::stepPreset (int delta)
{
    const int total = proc.getNumPrograms() + userPresets.size();
    int cur = -1;
    for (int i = 0; i < proc.getNumPrograms(); ++i) if (proc.getProgramName (i) == proc.currentPresetName) cur = i;
    for (int i = 0; i < userPresets.size(); ++i) if (userPresets[i] == proc.currentPresetName) cur = proc.getNumPrograms() + i;
    const int next = ((cur < 0 ? 0 : cur + delta) % total + total) % total;
    if (next < proc.getNumPrograms()) proc.setCurrentProgram (next);
    else proc.loadUserPreset (userPresets[next - proc.getNumPrograms()]);
    presetBox.setText (proc.currentPresetName, dontSendNotification);
}

void MainPanel::savePresetDialog()
{
    auto* w = new AlertWindow ("Save Preset", "Name your preset:", MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel (&lnf);
    w->addTextEditor ("name", proc.currentPresetName);
    w->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    w->enterModalState (true, ModalCallbackFunction::create ([this, w] (int r)
    {
        if (r == 1 && proc.saveUserPreset (w->getTextEditorContents ("name")))
            refreshPresetList();
    }), true);
}

void MainPanel::deletePresetDialog()
{
    if (! userPresets.contains (proc.currentPresetName))
    {
        auto* w = new AlertWindow ("Delete Preset", "Factory presets can't be deleted. Load one of your saved presets first.", MessageBoxIconType::NoIcon, this);
        w->setLookAndFeel (&lnf);
        w->addButton ("OK", 0, KeyPress (KeyPress::returnKey));
        w->enterModalState (true, nullptr, true);
        return;
    }
    const auto name = proc.currentPresetName;
    auto* w = new AlertWindow ("Delete Preset", "Delete \"" + name + "\"? This can't be undone.", MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel (&lnf);
    w->addButton ("Delete", 1);
    w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    w->enterModalState (true, ModalCallbackFunction::create ([this, name] (int r)
    {
        if (r == 1 && proc.deleteUserPreset (name))
        {
            proc.currentPresetName = "Custom";
            refreshPresetList();
        }
    }), true);
}

void MainPanel::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop (72).reduced (16, 14);
    header.removeFromLeft (190);
    prevButton.setBounds (header.removeFromLeft (30));
    header.removeFromLeft (4);
    presetBox.setBounds (header.removeFromLeft (270));
    header.removeFromLeft (4);
    nextButton.setBounds (header.removeFromLeft (30));
    header.removeFromLeft (10);
    saveButton.setBounds (header.removeFromLeft (64));
    header.removeFromLeft (6);
    deleteButton.setBounds (header.removeFromLeft (72));
    header.removeFromLeft (6);
    abButton.setBounds (header.removeFromLeft (112));
    header.removeFromLeft (18);
    keyBox.setBounds (header.removeFromLeft (64));
    header.removeFromLeft (6);
    scaleBox.setBounds (header.removeFromLeft (140));
    header.removeFromLeft (12);
    noteArea = header;

    r.reduce (16, 0);
    r.removeFromBottom (16);
    sidebarArea = r.removeFromLeft (196);
    {
        auto s = sidebarArea;
        const int rowH = jmin (44, s.getHeight() / (int) pageButtons.size());
        for (size_t i = 0; i < pageButtons.size(); ++i)
        {
            auto row = s.removeFromTop (rowH).reduced (0, 2);
            powerButtons[i]->setBounds (row.removeFromRight (30).withSizeKeepingCentre (26, 26));
            row.removeFromRight (4);
            pageButtons[i]->setBounds (row);
        }
    }
    r.removeFromLeft (12);
    meterArea = r.removeFromRight (140);
    r.removeFromRight (12);
    quickArea = r.removeFromBottom (150);
    r.removeFromBottom (12);
    for (auto& pg : pages) pg->setBounds (r);

    auto q = quickArea.reduced (10).withTrimmedTop (22);
    const int qw = q.getWidth() / (int) quickKnobs.size();
    for (auto& k : quickKnobs) k->setBounds (q.removeFromLeft (qw));
}

void MainPanel::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (Col::bg2, 0, 0, Col::bg1, 0, (float) getHeight(), false));
    g.fillAll();

    g.setGradientFill (ColourGradient (Col::accent, 20, 30, Col::accent2, 190, 30, false));
    g.setFont (FontOptions (30.0f, Font::bold));
    g.drawText ("HOOLIVOX", 20, 12, 190, 36, Justification::centredLeft);
    g.setColour (Col::dim);
    g.setFont (FontOptions (10.5f));
    g.drawText ("STUDIO VOCAL CHAIN", 22, 46, 190, 14, Justification::centredLeft);

    // quick panel
    g.setColour (Col::panel);
    g.fillRoundedRectangle (quickArea.toFloat(), 12.0f);
    g.setColour (Col::track);
    g.drawRoundedRectangle (quickArea.toFloat().reduced (0.5f), 12.0f, 1.0f);
    g.setColour (Col::dim);
    g.setFont (FontOptions (11.0f, Font::bold));
    g.drawText ("QUICK CONTROLS", quickArea.getX() + 16, quickArea.getY() + 10, 300, 14, Justification::centredLeft);
    g.drawText ("SHIFT+drag = fine  |  double-click = reset  |  click a value to type it",
                quickArea.getRight() - 470, quickArea.getY() + 10, 454, 14, Justification::centredRight);


    // pitch display
    {
        auto b = noteArea.toFloat();
        g.setColour (Col::panel);
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (Col::track);
        g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.0f);
        auto half = b.reduced (6, 2);
        auto left = half.removeFromLeft (half.getWidth() * 0.5f);
        g.setFont (FontOptions (9.5f, Font::bold));
        g.setColour (Col::dim);
        g.drawText ("SINGING", left.removeFromTop (13), Justification::centred);
        g.drawText ("TARGET", half.removeFromTop (13), Justification::centred);
        g.setFont (FontOptions (18.0f, Font::bold));
        g.setColour (Col::text);
        g.drawText (midiToName (shownDetected), left, Justification::centred);
        g.setColour (shownTarget >= 0 ? Col::accent : Col::dim);
        g.drawText (midiToName (shownTarget), half, Justification::centred);
    }

    // meters
    {
        auto m = meterArea;
        g.setColour (Col::panel);
        g.fillRoundedRectangle (m.toFloat(), 12.0f);
        g.setColour (Col::track);
        g.drawRoundedRectangle (m.toFloat().reduced (0.5f), 12.0f, 1.0f);
        m.reduce (12, 12);
        g.setColour (Col::dim);
        g.setFont (FontOptions (11.0f, Font::bold));
        g.drawText ("LEVELS", m.removeFromTop (16), Justification::centredLeft);
        auto lv = m.removeFromTop (m.getHeight() / 2);
        auto drawV = [&] (Rectangle<int> rr, float gain, const String& name)
        {
            auto lab = rr.removeFromBottom (30);
            const float db = hv::gainToDb (jmax (gain, 1e-6f));
            g.setColour (Col::dim);
            g.setFont (FontOptions (10.0f, Font::bold));
            g.drawText (name, lab.removeFromTop (14), Justification::centred);
            g.setColour (Col::text);
            g.drawText (db < -59 ? "-inf" : String (db, 1), lab, Justification::centred);
            auto bar = rr.withSizeKeepingCentre (14, rr.getHeight() - 4).toFloat();
            g.setColour (Col::track);
            g.fillRoundedRectangle (bar, 4.0f);
            const float v = jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
            auto fill = bar.withTrimmedTop (bar.getHeight() * (1.0f - v));
            g.setColour (db > -1.0f ? Colours::red : (db > -6.0f ? Col::warn : Col::good));
            g.fillRoundedRectangle (fill, 4.0f);
        };
        drawV (lv.removeFromLeft (lv.getWidth() / 2), shownIn, "IN");
        drawV (lv, shownOut, "OUT");

        m.removeFromTop (10);
        g.setColour (Col::dim);
        g.setFont (FontOptions (11.0f, Font::bold));
        g.drawText ("REDUCTION", m.removeFromTop (16), Justification::centredLeft);
        const char* names[] = { "GATE", "DE-ESS", "COMP 1", "COMP 2", "TAMER", "LIMIT" };
        const int rowH = m.getHeight() / 6;
        for (int i = 0; i < 6; ++i)
        {
            auto row = m.removeFromTop (rowH);
            g.setColour (Col::dim);
            g.setFont (FontOptions (9.5f, Font::bold));
            g.drawText (names[i], row.removeFromTop (12), Justification::centredLeft);
            g.drawText (String (shownGr[i], 1), row.getX(), row.getY() - 12, row.getWidth(), 12, Justification::centredRight);
            auto bar = row.removeFromTop (6).toFloat();
            g.setColour (Col::track);
            g.fillRoundedRectangle (bar, 3.0f);
            g.setColour (i == 5 ? Col::accent2 : Col::accent);
            g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * jlimit (0.0f, 1.0f, shownGr[i] / 20.0f)), 3.0f);
        }
    }
}

void MainPanel::timerCallback()
{
    shownDetected = proc.detectedMidi.load();
    shownTarget = proc.targetMidi.load();
    shownIn = proc.inPeak.load();
    shownOut = proc.outPeak.load();
    const float grs[] = { proc.grGate.load(), proc.grDeess.load(), proc.grC1.load(), proc.grC2.load(), proc.grTamer.load(), proc.grLim.load() };
    for (int i = 0; i < 6; ++i) shownGr[i] = jmax (grs[i], shownGr[i] * 0.85f);
    if (presetBox.getText() != proc.currentPresetName && ! presetBox.isPopupActive())
        presetBox.setText (proc.currentPresetName, dontSendNotification);
    abButton.setButtonText (proc.isOnB() ? "COMPARE: B" : "COMPARE: A");
    repaint (noteArea);
    repaint (meterArea);
}

//==============================================================================
HooliVoxEditor::HooliVoxEditor (HooliVoxProcessor& p) : AudioProcessorEditor (&p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 3 / 2, baseH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / baseH);
    setSize (baseW * 85 / 100, baseH * 85 / 100);
}

void HooliVoxEditor::resized()
{
    const float scale = (float) getWidth() / (float) baseW;
    panel.setTransform (AffineTransform::scale (scale));
    panel.setBounds (0, 0, baseW, baseH);
}
