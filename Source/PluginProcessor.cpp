#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

const StringArray& HooliVoxProcessor::delayTimeNames()
{
    static const StringArray names { "1/4", "1/8", "1/8 D", "1/4 D", "1/16", "1/2", "1/8 T", "1/4 T" };
    return names;
}

static String fmtValue (float v, const String& unit)
{
    if (unit == "Hz")
        return v >= 1000.0f ? String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz" : String (roundToInt (v)) + " Hz";
    if (unit == ":1") return String (v, v >= 10.0f ? 1 : 2) + ":1";
    if (unit == "st") return (v > 0 ? "+" : "") + String (roundToInt (v)) + " st";
    if (unit == "ct") return (v > 0 ? "+" : "") + String (roundToInt (v)) + " ct";
    if (unit == "Q")  return String (v, 2);
    if (unit == "%")  return String (v, 1) + " %";
    if (unit == "ms") return String (v, v >= 100.0f ? 0 : (v >= 10.0f ? 1 : 2)) + " ms";
    return String (v, 1) + (unit.isEmpty() ? "" : " " + unit);
}

AudioProcessorValueTreeState::ParameterLayout HooliVoxProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> v;

    auto F = [&v] (const char* id, const char* name, float lo, float hi, float def, const char* unit,
                   float skewCentre = -1.0f, float step = 0.0f)
    {
        NormalisableRange<float> r (lo, hi, step);
        if (skewCentre > 0.0f) r.setSkewForCentre (skewCentre);
        const String u (unit);
        v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
            AudioParameterFloatAttributes().withLabel (u)
                .withStringFromValueFunction ([u] (float val, int) { return fmtValue (val, u); })
                .withValueFromStringFunction ([] (const String& t)
                {
                    const float x = t.retainCharacters ("-0123456789.").getFloatValue();
                    return t.containsIgnoreCase ("k") ? x * 1000.0f : x;
                })));
    };
    auto B = [&v] (const char* id, const char* name, bool def)
    { v.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    auto C = [&v] (const char* id, const char* name, StringArray choices, int def)
    { v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, choices, def)); };

    // input
    F ("inGain", "Input Gain", -24, 24, 0, "dB");
    B ("phase", "Phase Invert", false);
    // gate
    B ("gateOn", "Gate On", false);
    F ("gateThresh", "Gate Threshold", -80, 0, -50, "dB");
    F ("gateRange", "Gate Range", 0, 80, 20, "dB");
    F ("gateAttack", "Gate Attack", 0.1f, 50, 1, "ms", 5);
    F ("gateHold", "Gate Hold", 0, 500, 50, "ms", 80);
    F ("gateRelease", "Gate Release", 5, 1000, 150, "ms", 150);
    // filters
    B ("filtOn", "Filters On", true);
    F ("hpfFreq", "High-Pass Freq", 20, 600, 80, "Hz", 120);
    C ("hpfSlope", "High-Pass Slope", { "12 dB/oct", "24 dB/oct", "36 dB/oct", "48 dB/oct" }, 1);
    F ("lpfFreq", "Low-Pass Freq", 2000, 20000, 20000, "Hz", 8000);
    // tune
    B ("tuneOn", "Tune On", false);
    C ("key", "Key", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0);
    C ("scale", "Scale", { "Chromatic", "Major", "Minor", "Minor Pentatonic", "Harmonic Minor" }, 2);
    F ("retune", "Retune Speed", 0, 400, 40, "ms", 60);
    F ("tuneAmt", "Tune Amount", 0, 100, 100, "%");
    F ("humanize", "Humanize", 0, 100, 0, "%");
    F ("transpose", "Transpose", -12, 12, 0, "st", -1, 1);
    F ("tuneFine", "Fine Tune", -100, 100, 0, "ct", -1, 1);
    // EQ
    B ("eqOn", "EQ On", true);
    F ("lsFreq", "Low Shelf Freq", 30, 500, 100, "Hz", 120);
    F ("lsGain", "Low Shelf Gain", -18, 18, 0, "dB");
    F ("p1Freq", "Band 1 Freq", 40, 1000, 250, "Hz", 250);
    F ("p1Gain", "Band 1 Gain", -18, 18, 0, "dB");
    F ("p1Q", "Band 1 Q", 0.1f, 12, 1, "Q", 1.2f);
    F ("p2Freq", "Band 2 Freq", 150, 4000, 800, "Hz", 800);
    F ("p2Gain", "Band 2 Gain", -18, 18, 0, "dB");
    F ("p2Q", "Band 2 Q", 0.1f, 12, 1, "Q", 1.2f);
    F ("p3Freq", "Band 3 Freq", 600, 8000, 3000, "Hz", 2500);
    F ("p3Gain", "Band 3 Gain", -18, 18, 0, "dB");
    F ("p3Q", "Band 3 Q", 0.1f, 12, 0.9f, "Q", 1.2f);
    F ("p4Freq", "Band 4 Freq", 2000, 16000, 6500, "Hz", 6000);
    F ("p4Gain", "Band 4 Gain", -18, 18, 0, "dB");
    F ("p4Q", "Band 4 Q", 0.1f, 12, 1.5f, "Q", 1.2f);
    F ("hsFreq", "High Shelf Freq", 3000, 20000, 10000, "Hz", 9000);
    F ("hsGain", "High Shelf Gain", -18, 18, 0, "dB");
    // de-esser
    B ("deessOn", "De-Esser On", true);
    F ("deessFreq", "De-Ess Freq", 2500, 12000, 6000, "Hz", 5500);
    F ("deessThresh", "De-Ess Threshold", -60, 0, -30, "dB");
    F ("deessRange", "De-Ess Range", 0, 24, 8, "dB");
    B ("deessListen", "De-Ess Listen", false);
    // comp 1 (FET / peak)
    B ("c1On", "Comp 1 On", true);
    F ("c1Thresh", "Comp 1 Threshold", -50, 0, -18, "dB");
    F ("c1Ratio", "Comp 1 Ratio", 1, 20, 4, ":1", 4);
    F ("c1Attack", "Comp 1 Attack", 0.02f, 80, 3, "ms", 5);
    F ("c1Release", "Comp 1 Release", 10, 1000, 80, "ms", 150);
    F ("c1Knee", "Comp 1 Knee", 0, 18, 3, "dB");
    F ("c1Makeup", "Comp 1 Makeup", 0, 24, 4, "dB");
    F ("c1Mix", "Comp 1 Mix", 0, 100, 100, "%");
    // comp 2 (opto / leveler)
    B ("c2On", "Comp 2 On", true);
    F ("c2Thresh", "Comp 2 Threshold", -50, 0, -20, "dB");
    F ("c2Ratio", "Comp 2 Ratio", 1, 10, 3, ":1", 3);
    F ("c2Attack", "Comp 2 Attack", 1, 100, 10, "ms", 15);
    F ("c2Release", "Comp 2 Release", 20, 2000, 200, "ms", 300);
    F ("c2Makeup", "Comp 2 Makeup", 0, 24, 3, "dB");
    F ("c2Mix", "Comp 2 Mix", 0, 100, 100, "%");
    // tamer
    B ("tamOn", "Tamer On", false);
    F ("tamFreq", "Tamer Freq", 1000, 10000, 3200, "Hz", 3500);
    F ("tamQ", "Tamer Q", 0.3f, 6, 1.5f, "Q", 1.5f);
    F ("tamThresh", "Tamer Threshold", -60, 0, -30, "dB");
    F ("tamRange", "Tamer Range", 0, 18, 6, "dB");
    // saturation
    B ("satOn", "Saturation On", true);
    C ("satType", "Saturation Type", { "Tape", "Tube", "Transistor" }, 0);
    F ("satDrive", "Saturation Drive", 0, 100, 10, "%");
    F ("satTone", "Saturation Tone", 0, 100, 70, "%");
    F ("satMix", "Saturation Mix", 0, 100, 100, "%");
    // exciter
    B ("excOn", "Exciter On", false);
    F ("excFreq", "Exciter Freq", 1500, 14000, 5000, "Hz", 5000);
    F ("excAmount", "Exciter Amount", 0, 100, 20, "%");
    // doubler + width
    B ("dblOn", "Doubler On", false);
    F ("dblAmount", "Doubler Amount", 0, 100, 30, "%");
    F ("dblDetune", "Doubler Detune", 0, 100, 40, "%");
    F ("dblSpread", "Doubler Spread", 0, 100, 80, "%");
    F ("width", "Stereo Width", 0, 200, 100, "%");
    // delay
    B ("dlyOn", "Delay On", false);
    B ("dlySync", "Delay Sync", true);
    C ("dlyTime", "Delay Time", delayTimeNames(), 1);
    F ("dlyMs", "Delay Time (ms)", 1, 2000, 350, "ms", 350);
    F ("dlyFb", "Delay Feedback", 0, 95, 25, "%");
    F ("dlyMix", "Delay Mix", 0, 100, 15, "%");
    B ("dlyPing", "Delay Ping-Pong", false);
    F ("dlyHp", "Delay High-Pass", 20, 2000, 300, "Hz", 300);
    F ("dlyLp", "Delay Low-Pass", 1000, 20000, 6000, "Hz", 6000);
    F ("dlyDuck", "Delay Ducking", 0, 100, 30, "%");
    // reverb
    B ("revOn", "Reverb On", false);
    F ("revSize", "Reverb Size", 0, 100, 60, "%");
    F ("revDamp", "Reverb Damping", 0, 100, 50, "%");
    F ("revPre", "Reverb Pre-Delay", 0, 250, 20, "ms", 60);
    F ("revWidth", "Reverb Width", 0, 100, 100, "%");
    F ("revHp", "Reverb High-Pass", 20, 2000, 300, "Hz", 300);
    F ("revLp", "Reverb Low-Pass", 1000, 20000, 9000, "Hz", 7000);
    F ("revMix", "Reverb Mix", 0, 100, 18, "%");
    F ("revDuck", "Reverb Ducking", 0, 100, 20, "%");
    // output
    F ("outGain", "Output Gain", -24, 24, 0, "dB");
    B ("limOn", "Limiter On", true);
    F ("limCeiling", "Limiter Ceiling", -12, 0, -1, "dB");

    return { v.begin(), v.end() };
}

HooliVoxProcessor::HooliVoxProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput ("Input", AudioChannelSet::stereo(), true)
                        .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "HooliVox", createLayout())
{
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (prm))
            params[rp->getParameterID().toStdString()] = apvts.getRawParameterValue (rp->getParameterID());

    oversampler = std::make_unique<dsp::Oversampling<float>> (2, 1, dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
}

bool HooliVoxProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    if (out != AudioChannelSet::stereo()) return false;
    return in == AudioChannelSet::mono() || in == AudioChannelSet::stereo();
}

void HooliVoxProcessor::setLatencyFromModules()
{
    setLatencySamples (limiter.la + (int) std::lround (oversampler->getLatencyInSamples()));
}

void HooliVoxProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    blockSize = samplesPerBlock;

    pitch.prepare (sampleRate, 2);
    lastTuneOn = false;

    gateEnv = 0; gateGain = 1; gateHoldCount = 0;
    for (auto& f : hpf) f.reset();
    lpf.reset();
    for (auto& f : eq) f.reset();
    lastFilt.fill (-12345.0f);
    updateFilters (true);

    dsp::ProcessSpec spec { sampleRate, (uint32) samplesPerBlock, 2 };
    deessSplit.prepare (spec);
    deessSplit.setType (dsp::LinkwitzRileyFilterType::lowpass);
    lastDeessFreq = -1; deessEnv = 0;

    comp1.prepare (sampleRate); comp1.rms = false; comp1.opto = false;
    comp2.prepare (sampleRate); comp2.rms = true;  comp2.opto = true;

    tamerBp.reset(); tamerEnv = 0; tamerGr = 0;

    oversampler->reset();
    oversampler->initProcessing ((size_t) samplesPerBlock);
    satToneL = satToneR = 0;

    excHp1.reset(); excHp2.reset();

    dsp::ProcessSpec monoSpec { sampleRate, (uint32) samplesPerBlock, 1 };
    const int maxDbl = (int) (sampleRate * 0.06);
    dblA.setMaximumDelayInSamples (maxDbl); dblA.prepare (monoSpec); dblA.reset();
    dblB.setMaximumDelayInSamples (maxDbl); dblB.prepare (monoSpec); dblB.reset();

    dlySize = (int) (sampleRate * 4.5) + 8;
    dlyL.assign ((size_t) dlySize, 0.0f); dlyR.assign ((size_t) dlySize, 0.0f);
    dlyWrite = 0; dlySamplesSmooth = (float) (sampleRate * 0.25); duckEnv = 0;
    dlyHpF.reset(); dlyLpF.reset();

    reverb.setSampleRate (sampleRate); reverb.reset();
    revBuf.setSize (2, samplesPerBlock, false, false, true);
    preSize = (int) (sampleRate * 0.26) + 4;
    preL.assign ((size_t) preSize, 0.0f); preR.assign ((size_t) preSize, 0.0f); preWrite = 0;
    revHpF.reset(); revLpF.reset(); revDuckEnv = 0;

    limiter.prepare (sampleRate);
    setLatencyFromModules();

    inGainSm.reset (sampleRate, 0.03); outGainSm.reset (sampleRate, 0.03);
    inGainSm.setCurrentAndTargetValue (hv::dbToGain (p ("inGain")));
    outGainSm.setCurrentAndTargetValue (hv::dbToGain (p ("outGain")));
}

void HooliVoxProcessor::updateFilters (bool force)
{
    const float vals[] = { p ("hpfFreq"), p ("hpfSlope"), p ("lpfFreq"),
                           p ("lsFreq"), p ("lsGain"), p ("p1Freq"), p ("p1Gain"), p ("p1Q"),
                           p ("p2Freq"), p ("p2Gain"), p ("p2Q"), p ("p3Freq"), p ("p3Gain"), p ("p3Q"),
                           p ("p4Freq"), p ("p4Gain"), p ("p4Q"), p ("hsFreq"), p ("hsGain") };
    bool changed = force;
    for (size_t i = 0; i < std::size (vals); ++i)
        if (std::abs (vals[i] - lastFilt[i]) > 1.0e-6f) { changed = true; lastFilt[i] = vals[i]; }
    if (! changed) return;

    // Butterworth cascades: Q values for 2nd..8th order
    static const double qs[4][4] = { { 0.7071, 0, 0, 0 }, { 0.5412, 1.3066, 0, 0 },
                                     { 0.5176, 0.7071, 1.9319, 0 }, { 0.5098, 0.6013, 0.9000, 2.5629 } };
    const int slope = jlimit (0, 3, (int) vals[1]);
    for (int i = 0; i < 4; ++i)
        if (i <= slope) hpf[i].highPass (vals[0], qs[slope][i], sr);
    lpf.lowPass (vals[2], 0.7071, sr);

    eq[0].lowShelf (vals[3], vals[4], sr);
    eq[1].peak (vals[5], vals[7], vals[6], sr);
    eq[2].peak (vals[8], vals[10], vals[9], sr);
    eq[3].peak (vals[11], vals[13], vals[12], sr);
    eq[4].peak (vals[14], vals[16], vals[15], sr);
    eq[5].highShelf (jmin ((double) vals[17], sr * 0.45), vals[18], sr);
}

void HooliVoxProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0 || buffer.getNumChannels() < 2) return;

    if (getTotalNumInputChannels() == 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    const float fsr = (float) sr;

    // ---------- 1. input ----------
    inGainSm.setTargetValue (hv::dbToGain (p ("inGain")) * (on ("phase") ? -1.0f : 1.0f));
    float inPk = 0;
    for (int i = 0; i < n; ++i)
    {
        const float g = inGainSm.getNextValue();
        L[i] *= g; R[i] *= g;
        inPk = jmax (inPk, std::abs (L[i]), std::abs (R[i]));
    }
    inPeak.store (jmax (inPk, inPeak.load() * 0.8f));

    // ---------- 2. gate / expander ----------
    float gGr = 0;
    if (on ("gateOn"))
    {
        const float thr = hv::dbToGain (p ("gateThresh"));
        const float floorG = hv::dbToGain (-p ("gateRange"));
        const float aC = hv::timeCoef (p ("gateAttack"), sr), rC = hv::timeCoef (p ("gateRelease"), sr);
        const int holdS = (int) (p ("gateHold") * 0.001f * fsr);
        const float envRel = hv::timeCoef (20.0f, sr);
        for (int i = 0; i < n; ++i)
        {
            const float lv = jmax (std::abs (L[i]), std::abs (R[i]));
            gateEnv = lv > gateEnv ? lv : envRel * gateEnv + (1 - envRel) * lv;
            float target;
            if (gateEnv >= thr) { target = 1.0f; gateHoldCount = holdS; }
            else if (gateHoldCount > 0) { --gateHoldCount; target = 1.0f; }
            else target = floorG;
            const float c = target > gateGain ? aC : rC;
            gateGain = c * gateGain + (1 - c) * target;
            L[i] *= gateGain; R[i] *= gateGain;
            gGr = jmax (gGr, -hv::gainToDb (gateGain));
        }
    }
    else gateGain = 1.0f;
    grGate.store (gGr);

    // ---------- 3. filters ----------
    updateFilters (false);
    if (on ("filtOn"))
    {
        const int stages = jlimit (0, 3, (int) p ("hpfSlope")) + 1;
        const bool doLpf = p ("lpfFreq") < 19900.0f;
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            for (int s = 0; s < stages; ++s) { l = hpf[s].process (0, l); r = hpf[s].process (1, r); }
            if (doLpf) { l = lpf.process (0, l); r = lpf.process (1, r); }
            L[i] = l; R[i] = r;
        }
    }

    // ---------- 4. pitch correction ----------
    const bool tuneOn = on ("tuneOn");
    if (tuneOn)
    {
        if (! lastTuneOn) pitch.reset();
        pitch.setParams ((int) p ("key"), (int) p ("scale"), p ("retune"), p ("tuneAmt") / 100.0f,
                         p ("humanize") / 100.0f, p ("transpose") + p ("tuneFine") / 100.0f);
        pitch.process (buffer);
        detectedMidi.store (pitch.getDetectedMidi());
        targetMidi.store (pitch.getTargetMidi());
    }
    else { detectedMidi.store (-1); targetMidi.store (-1); }
    lastTuneOn = tuneOn;

    // ---------- 5. EQ ----------
    if (on ("eqOn"))
    {
        bool active[6];
        active[0] = std::abs (p ("lsGain")) > 0.01f; active[1] = std::abs (p ("p1Gain")) > 0.01f;
        active[2] = std::abs (p ("p2Gain")) > 0.01f; active[3] = std::abs (p ("p3Gain")) > 0.01f;
        active[4] = std::abs (p ("p4Gain")) > 0.01f; active[5] = std::abs (p ("hsGain")) > 0.01f;
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            for (int b = 0; b < 6; ++b)
                if (active[b]) { l = eq[b].process (0, l); r = eq[b].process (1, r); }
            L[i] = l; R[i] = r;
        }
    }

    // ---------- 6. de-esser ----------
    float dsGr = 0;
    if (on ("deessOn"))
    {
        const float f = p ("deessFreq");
        if (std::abs (f - lastDeessFreq) > 0.5f) { deessSplit.setCutoffFrequency (f); lastDeessFreq = f; }
        const float thr = p ("deessThresh"), range = p ("deessRange");
        const bool listen = on ("deessListen");
        const float att = hv::timeCoef (0.5f, sr), rel = hv::timeCoef (60.0f, sr);
        for (int i = 0; i < n; ++i)
        {
            float lowL, highL, lowR, highR;
            deessSplit.processSample (0, L[i], lowL, highL);
            deessSplit.processSample (1, R[i], lowR, highR);
            const float det = jmax (std::abs (highL), std::abs (highR));
            deessEnv = det > deessEnv ? att * deessEnv + (1 - att) * det : rel * deessEnv + (1 - rel) * det;
            const float envDb = hv::gainToDb (deessEnv);
            const float gr = envDb > thr ? jmin (range, (envDb - thr) * 0.8f) : 0.0f;
            dsGr = jmax (dsGr, gr);
            const float g = hv::dbToGain (-gr);
            if (listen) { L[i] = highL; R[i] = highR; }
            else { L[i] = lowL + highL * g; R[i] = lowR + highR * g; }
        }
    }
    grDeess.store (dsGr);

    // ---------- 7. compressor 1 (FET) ----------
    float c1Gr = 0;
    if (on ("c1On"))
    {
        comp1.setParams (p ("c1Thresh"), p ("c1Ratio"), p ("c1Knee"), p ("c1Attack"), p ("c1Release"), p ("c1Makeup"), p ("c1Mix") / 100.0f);
        for (int i = 0; i < n; ++i) { comp1.process (L[i], R[i]); c1Gr = jmax (c1Gr, -comp1.grDb); }
    }
    grC1.store (c1Gr);

    // ---------- 8. compressor 2 (Opto leveler) ----------
    float c2Gr = 0;
    if (on ("c2On"))
    {
        comp2.setParams (p ("c2Thresh"), p ("c2Ratio"), 10.0f, p ("c2Attack"), p ("c2Release"), p ("c2Makeup"), p ("c2Mix") / 100.0f);
        for (int i = 0; i < n; ++i) { comp2.process (L[i], R[i]); c2Gr = jmax (c2Gr, -comp2.grDb); }
    }
    grC2.store (c2Gr);

    // ---------- 9. harshness tamer (dynamic EQ cut) ----------
    float tGr = 0;
    if (on ("tamOn"))
    {
        tamerBp.bandPass (p ("tamFreq"), p ("tamQ"), sr);
        const float thr = p ("tamThresh"), range = p ("tamRange");
        const float att = hv::timeCoef (1.0f, sr), rel = hv::timeCoef (80.0f, sr);
        for (int i = 0; i < n; ++i)
        {
            const float bl = tamerBp.process (0, L[i]), br = tamerBp.process (1, R[i]);
            const float det = jmax (std::abs (bl), std::abs (br));
            tamerEnv = det > tamerEnv ? att * tamerEnv + (1 - att) * det : rel * tamerEnv + (1 - rel) * det;
            const float envDb = hv::gainToDb (tamerEnv);
            const float target = envDb > thr ? jmin (range, (envDb - thr) * 0.75f) : 0.0f;
            tamerGr = 0.995f * tamerGr + 0.005f * target;
            const float g = hv::dbToGain (-tamerGr);
            L[i] -= (1.0f - g) * bl;
            R[i] -= (1.0f - g) * br;
            tGr = jmax (tGr, tamerGr);
        }
    }
    grTamer.store (tGr);

    // ---------- 10. saturation (2x oversampled) ----------
    if (on ("satOn") && p ("satDrive") > 0.0f)
    {
        const float drive = p ("satDrive") / 100.0f;
        const float G = hv::dbToGain (drive * 24.0f);
        const int type = (int) p ("satType");
        const float mix = p ("satMix") / 100.0f;
        const float bias = type == 0 ? 0.08f * drive : (type == 1 ? 0.25f * drive : 0.0f);
        // shapers: all are ~unity slope at 0; output normalised so a -10 dBFS signal keeps its level
        auto shape = [type, bias] (float a) -> float
        {
            if (type == 0) return std::tanh (a + bias) - std::tanh (bias);
            if (type == 1) { const float b = a + bias; return (b / (1.0f + std::abs (b)) - bias / (1.0f + std::abs (bias))) * 1.6f; }
            return a / std::pow (1.0f + std::pow (std::abs (a), 2.5f), 0.4f);
        };
        const float ref = 0.32f;
        const float norm = ref / std::max (1.0e-4f, std::abs (shape (G * ref)));

        dsp::AudioBlock<float> block (buffer);
        auto stereo = block.getSubsetChannelBlock (0, 2);
        auto up = oversampler->processSamplesUp (stereo);
        for (size_t c = 0; c < 2; ++c)
        {
            float* d = up.getChannelPointer (c);
            for (size_t i = 0; i < up.getNumSamples(); ++i)
            {
                const float x = d[i];
                const float y = shape (G * x) * norm;
                d[i] = x + mix * (y - x);
            }
        }
        oversampler->processSamplesDown (stereo);

        // tone: gentle low-pass on the result (100% = open)
        const float tone = p ("satTone") / 100.0f;
        if (tone < 0.99f)
        {
            const float fc = 2500.0f * std::pow (8.0f, tone);
            const float a = std::exp (-MathConstants<float>::twoPi * fc / fsr);
            for (int i = 0; i < n; ++i)
            {
                satToneL = L[i] + a * (satToneL - L[i]); L[i] = satToneL;
                satToneR = R[i] + a * (satToneR - R[i]); R[i] = satToneR;
            }
        }
    }

    // ---------- 11. exciter ----------
    if (on ("excOn"))
    {
        const float f = p ("excFreq"), amt = p ("excAmount") / 100.0f;
        excHp1.highPass (f, 0.7071, sr);
        excHp2.highPass (f, 0.7071, sr);
        for (int i = 0; i < n; ++i)
        {
            for (int c = 0; c < 2; ++c)
            {
                float& s = c == 0 ? L[i] : R[i];
                const float h = excHp1.process (c, s);
                const float harm = std::tanh (h * 6.0f) / 6.0f + 0.5f * h * std::abs (h) * 4.0f;
                s += amt * 1.5f * excHp2.process (c, harm);
            }
        }
    }

    // ---------- 12. doubler + stereo width ----------
    {
        const bool dOn = on ("dblOn");
        const float amt = p ("dblAmount") / 100.0f, det = p ("dblDetune") / 100.0f, spread = p ("dblSpread") / 100.0f;
        const float incA = MathConstants<float>::twoPi * 0.7f / fsr, incB = MathConstants<float>::twoPi * 0.47f / fsr;
        const float baseA = fsr * 0.013f, baseB = fsr * 0.021f;
        const float depthA = fsr * (0.0003f + 0.003f * det), depthB = fsr * (0.0004f + 0.0035f * det);
        const float width = p ("width") / 100.0f;
        for (int i = 0; i < n; ++i)
        {
            const float mono = 0.5f * (L[i] + R[i]);
            dblA.pushSample (0, mono); dblB.pushSample (0, mono);
            const float a = dblA.popSample (0, baseA + depthA * std::sin (dblPhaseA));
            const float b = dblB.popSample (0, baseB + depthB * std::sin (dblPhaseB));
            dblPhaseA += incA; if (dblPhaseA > MathConstants<float>::twoPi) dblPhaseA -= MathConstants<float>::twoPi;
            dblPhaseB += incB; if (dblPhaseB > MathConstants<float>::twoPi) dblPhaseB -= MathConstants<float>::twoPi;
            if (dOn && amt > 0)
            {
                const float toL = 0.5f + 0.5f * spread, toR = 0.5f - 0.5f * spread;
                L[i] += amt * 0.7f * (a * toL + b * toR);
                R[i] += amt * 0.7f * (b * toL + a * toR);
            }
            if (std::abs (width - 1.0f) > 0.001f)
            {
                const float m = 0.5f * (L[i] + R[i]), s = 0.5f * (L[i] - R[i]) * width;
                L[i] = m + s; R[i] = m - s;
            }
        }
    }

    // keep a copy of the dry signal level for ducking
    // ---------- 13. delay ----------
    if (on ("dlyOn"))
    {
        double bpm = 120.0;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto b = pos->getBpm())
                    if (*b > 20.0) bpm = *b;
        static const float beats[] = { 1.0f, 0.5f, 0.75f, 1.5f, 0.25f, 2.0f, 1.0f / 3.0f, 2.0f / 3.0f };
        float target = on ("dlySync") ? (float) (beats[jlimit (0, 7, (int) p ("dlyTime"))] * 60.0 / bpm * sr)
                                      : p ("dlyMs") * 0.001f * fsr;
        target = jlimit (16.0f, (float) dlySize - 4.0f, target);
        const float mix = p ("dlyMix") / 100.0f, fb = p ("dlyFb") / 100.0f, duck = p ("dlyDuck") / 100.0f;
        const bool ping = on ("dlyPing");
        dlyHpF.highPass (p ("dlyHp"), 0.7071, sr);
        dlyLpF.lowPass (p ("dlyLp"), 0.7071, sr);
        const float dA = hv::timeCoef (5.0f, sr), dR = hv::timeCoef (250.0f, sr);

        auto readAt = [this] (const std::vector<float>& buf, float d)
        {
            float pos = (float) dlyWrite - d;
            while (pos < 0.0f) pos += (float) dlySize;
            const int i0 = (int) pos; const float fr = pos - (float) i0;
            const int i1 = (i0 + 1) % dlySize;
            return buf[(size_t) i0] + fr * (buf[(size_t) i1] - buf[(size_t) i0]);
        };
        for (int i = 0; i < n; ++i)
        {
            dlySamplesSmooth += 0.0005f * (target - dlySamplesSmooth);
            float rl = dlyLpF.process (0, dlyHpF.process (0, readAt (dlyL, dlySamplesSmooth)));
            float rr = dlyLpF.process (1, dlyHpF.process (1, readAt (dlyR, dlySamplesSmooth)));
            float wl, wr;
            if (ping) { wl = 0.5f * (L[i] + R[i]) + fb * rr; wr = fb * rl; }
            else      { wl = L[i] + fb * rl; wr = R[i] + fb * rr; }
            dlyL[(size_t) dlyWrite] = wl; dlyR[(size_t) dlyWrite] = wr;
            dlyWrite = (dlyWrite + 1) % dlySize;

            const float lv = jmax (std::abs (L[i]), std::abs (R[i]));
            duckEnv = lv > duckEnv ? dA * duckEnv + (1 - dA) * lv : dR * duckEnv + (1 - dR) * lv;
            const float dg = 1.0f - duck * jmin (1.0f, duckEnv * 4.0f) * 0.9f;
            L[i] += mix * dg * rl;
            R[i] += mix * dg * rr;
        }
    }

    // ---------- 14. reverb ----------
    if (on ("revOn"))
    {
        Reverb::Parameters rp;
        rp.roomSize = p ("revSize") / 100.0f;
        rp.damping = p ("revDamp") / 100.0f;
        rp.width = p ("revWidth") / 100.0f;
        rp.wetLevel = 0.33f; rp.dryLevel = 0.0f;
        reverb.setParameters (rp);
        revHpF.highPass (p ("revHp"), 0.7071, sr);
        revLpF.lowPass (p ("revLp"), 0.7071, sr);
        const int pre = jlimit (0, preSize - 2, (int) (p ("revPre") * 0.001f * fsr));
        const float mix = p ("revMix") / 100.0f, duck = p ("revDuck") / 100.0f;
        const float dA = hv::timeCoef (10.0f, sr), dR = hv::timeCoef (400.0f, sr);

        revBuf.setSize (2, n, false, false, true);
        float* sl = revBuf.getWritePointer (0);
        float* srr = revBuf.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            preL[(size_t) preWrite] = L[i]; preR[(size_t) preWrite] = R[i];
            const int rd = (preWrite - pre + preSize) % preSize;
            sl[i] = revLpF.process (0, revHpF.process (0, preL[(size_t) rd]));
            srr[i] = revLpF.process (1, revHpF.process (1, preR[(size_t) rd]));
            preWrite = (preWrite + 1) % preSize;
        }
        reverb.processStereo (sl, srr, n);
        for (int i = 0; i < n; ++i)
        {
            const float lv = jmax (std::abs (L[i]), std::abs (R[i]));
            revDuckEnv = lv > revDuckEnv ? dA * revDuckEnv + (1 - dA) * lv : dR * revDuckEnv + (1 - dR) * lv;
            const float dg = 1.0f - duck * jmin (1.0f, revDuckEnv * 4.0f) * 0.85f;
            L[i] += mix * dg * sl[i];
            R[i] += mix * dg * srr[i];
        }
    }

    // ---------- 15. output + limiter ----------
    outGainSm.setTargetValue (hv::dbToGain (p ("outGain")));
    const bool lim = on ("limOn");
    limiter.setCeiling (p ("limCeiling"));
    limiter.grDb = 0;
    float outPk = 0;
    for (int i = 0; i < n; ++i)
    {
        const float g = outGainSm.getNextValue();
        L[i] *= g; R[i] *= g;
        if (lim) limiter.process (L[i], R[i]);
        outPk = jmax (outPk, std::abs (L[i]), std::abs (R[i]));
    }
    grLim.store (lim ? -limiter.grDb : 0.0f);
    outPeak.store (jmax (outPk, outPeak.load() * 0.8f));

    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
}

//==============================================================================
void HooliVoxProcessor::resetToDefaults (bool keepKeyScale)
{
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (prm))
        {
            const auto id = rp->getParameterID();
            if (keepKeyScale && (id == "key" || id == "scale")) continue;
            rp->setValueNotifyingHost (rp->getDefaultValue());
        }
}

void HooliVoxProcessor::setCurrentProgram (int index)
{
    const auto& presets = getFactoryPresets();
    if (! isPositiveAndBelow (index, (int) presets.size())) return;
    currentPreset = index;
    resetToDefaults (true);
    for (const auto& [id, value] : presets[(size_t) index].values)
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (value));
    currentPresetName = presets[(size_t) index].name;
}

const String HooliVoxProcessor::getProgramName (int index)
{
    const auto& presets = getFactoryPresets();
    return isPositiveAndBelow (index, (int) presets.size()) ? presets[(size_t) index].name : String();
}

File HooliVoxProcessor::getUserPresetFolder()
{
    return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("HooliVox").getChildFile ("Presets");
}

StringArray HooliVoxProcessor::getUserPresetNames() const
{
    StringArray names;
    for (const auto& f : getUserPresetFolder().findChildFiles (File::findFiles, false, "*.hvpreset"))
        names.add (f.getFileNameWithoutExtension());
    names.sort (true);
    return names;
}

bool HooliVoxProcessor::saveUserPreset (const String& name)
{
    const auto clean = File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    auto folder = getUserPresetFolder();
    folder.createDirectory();
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
    {
        if (xml->writeTo (folder.getChildFile (clean + ".hvpreset")))
        {
            currentPresetName = clean;
            return true;
        }
    }
    return false;
}

bool HooliVoxProcessor::loadUserPreset (const String& name)
{
    auto file = getUserPresetFolder().getChildFile (name + ".hvpreset");
    if (auto xml = XmlDocument::parse (file))
    {
        auto state = ValueTree::fromXml (*xml);
        if (! state.isValid()) return false;
        const int key = (int) p ("key"), scale = (int) p ("scale");
        apvts.replaceState (state);
        // keep the song's key/scale
        apvts.getParameter ("key")->setValueNotifyingHost (apvts.getParameter ("key")->convertTo0to1 ((float) key));
        apvts.getParameter ("scale")->setValueNotifyingHost (apvts.getParameter ("scale")->convertTo0to1 ((float) scale));
        currentPresetName = name;
        return true;
    }
    return false;
}

bool HooliVoxProcessor::deleteUserPreset (const String& name)
{
    return getUserPresetFolder().getChildFile (name + ".hvpreset").deleteFile();
}

void HooliVoxProcessor::toggleAB()
{
    auto current = apvts.copyState();
    if (otherSlot.isValid()) apvts.replaceState (otherSlot.createCopy());
    otherSlot = current;
    abIsB = ! abIsB;
}

void HooliVoxProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", currentPresetName, nullptr);
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void HooliVoxProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = ValueTree::fromXml (*xml);
            currentPreset = state.getProperty ("preset", 0);
            currentPresetName = state.getProperty ("presetName", getProgramName (currentPreset)).toString();
            apvts.replaceState (state);
        }
}

AudioProcessorEditor* HooliVoxProcessor::createEditor() { return new HooliVoxEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HooliVoxProcessor(); }
