#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

const StringArray& HooliVoxProcessor::delayTimeNames()
{
    static const StringArray names { "1/4", "1/8", "1/8 D", "1/4 D", "1/16", "1/2" };
    return names;
}

AudioProcessorValueTreeState::ParameterLayout HooliVoxProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> v;

    auto addF = [&v] (const char* id, const char* name, float lo, float hi, float def, const char* label, float skewCentre = -1.0f, float step = 0.01f)
    {
        NormalisableRange<float> r (lo, hi, step);
        if (skewCentre > 0.0f) r.setSkewForCentre (skewCentre);
        v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                            AudioParameterFloatAttributes().withLabel (label)
                                                                .withStringFromValueFunction ([label] (float val, int)
                                                                {
                                                                    const String u (label);
                                                                    if (u.isEmpty()) return String (roundToInt (val * 100.0f)) + "%";
                                                                    return String (val, std::abs (val) >= 100.0f ? 0 : 1) + (u == ":1" ? ":1" : " " + u);
                                                                })));
    };

    addF ("inGain", "Input Gain", -24.0f, 24.0f, 0.0f, "dB");

    v.push_back (std::make_unique<AudioParameterBool> (ParameterID { "tuneOn", 1 }, "Tune On", false));
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key",
        StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Scale",
        StringArray { "Chromatic", "Major", "Minor", "Minor Pentatonic", "Harmonic Minor" }, 2));
    addF ("retune", "Retune Speed", 0.0f, 400.0f, 40.0f, "ms", 60.0f, 0.1f);
    addF ("tuneAmt", "Tune Amount", 0.0f, 100.0f, 100.0f, "%");

    addF ("gate", "Gate", -80.0f, -10.0f, -60.0f, "dB");
    addF ("lowCut", "Low Cut", 20.0f, 500.0f, 90.0f, "Hz", 120.0f, 1.0f);
    addF ("mud", "Mud (300Hz)", -12.0f, 12.0f, -2.0f, "dB");
    addF ("presence", "Presence (3.5k)", -12.0f, 12.0f, 1.5f, "dB");
    addF ("air", "Air (10k+)", -12.0f, 12.0f, 2.0f, "dB");

    addF ("deess", "De-Esser", 0.0f, 100.0f, 35.0f, "%");
    addF ("compThresh", "Comp Threshold", -48.0f, 0.0f, -20.0f, "dB");
    addF ("compRatio", "Comp Ratio", 1.0f, 20.0f, 3.0f, ":1", 4.0f);
    addF ("compAttack", "Comp Attack", 0.3f, 60.0f, 10.0f, "ms", 8.0f);
    addF ("compRelease", "Comp Release", 20.0f, 600.0f, 120.0f, "ms", 120.0f);

    addF ("sat", "Saturation", 0.0f, 100.0f, 10.0f, "%");
    addF ("doubler", "Doubler", 0.0f, 100.0f, 0.0f, "%");

    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "dlyTime", 1 }, "Delay Time", delayTimeNames(), 1));
    addF ("dlyFb", "Delay Feedback", 0.0f, 90.0f, 20.0f, "%");
    addF ("dlyMix", "Delay Mix", 0.0f, 100.0f, 0.0f, "%");
    v.push_back (std::make_unique<AudioParameterBool> (ParameterID { "dlyPing", 1 }, "Ping-Pong", false));

    addF ("revSize", "Reverb Size", 0.0f, 1.0f, 0.5f, "");
    addF ("revDamp", "Reverb Damping", 0.0f, 1.0f, 0.5f, "");
    addF ("revMix", "Reverb Mix", 0.0f, 100.0f, 10.0f, "%");

    addF ("outGain", "Output Gain", -24.0f, 24.0f, 0.0f, "dB");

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
            params[rp->getParameterID()] = apvts.getRawParameterValue (rp->getParameterID());
}

bool HooliVoxProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    if (out != AudioChannelSet::stereo()) return false;
    return in == AudioChannelSet::mono() || in == AudioChannelSet::stereo();
}

void HooliVoxProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    dsp::ProcessSpec spec { sampleRate, (uint32) samplesPerBlock, 2 };

    pitch.prepare (sampleRate, 2);

    gate.prepare (spec);
    gate.setRatio (8.0f);
    gate.setAttack (1.0f);
    gate.setRelease (120.0f);

    for (auto* f : { &lowCut1, &lowCut2, &mudEq, &presenceEq, &airEq, &revSendHp })
    {
        f->prepare (spec);
        f->reset();
    }
    *revSendHp.state = *Coefs::makeHighPass (sampleRate, 250.0f, 0.707f);
    lastLowCut = -1.0f; lastMud = lastPres = lastAir = -100.0f;
    updateFilters();

    deessSplit.prepare (spec);
    deessSplit.setType (dsp::LinkwitzRileyFilterType::lowpass);
    deessSplit.setCutoffFrequency (5500.0f);
    deessEnv = 0.0f; deessGain = 1.0f;
    compGrSmooth = 0.0f;

    dsp::ProcessSpec monoSpec { sampleRate, (uint32) samplesPerBlock, 1 };
    const int maxDbl = (int) (sampleRate * 0.05);
    dblA.setMaximumDelayInSamples (maxDbl); dblA.prepare (monoSpec); dblA.reset();
    dblB.setMaximumDelayInSamples (maxDbl); dblB.prepare (monoSpec); dblB.reset();

    dlySize = (int) (sampleRate * 4.5) + 8;
    dlyL.assign ((size_t) dlySize, 0.0f);
    dlyR.assign ((size_t) dlySize, 0.0f);
    dlyWrite = 0;
    dlySamplesSmooth = (float) (sampleRate * 0.25);
    fbLpL = fbLpR = fbHpL = fbHpR = 0.0f;

    reverb.setSampleRate (sampleRate);
    reverb.reset();
    scratch.setSize (2, samplesPerBlock, false, false, true);

    inGainSm.reset (sampleRate, 0.03);
    outGainSm.reset (sampleRate, 0.03);
    inGainSm.setCurrentAndTargetValue (Decibels::decibelsToGain (p ("inGain")));
    outGainSm.setCurrentAndTargetValue (Decibels::decibelsToGain (p ("outGain")));
}

void HooliVoxProcessor::updateFilters()
{
    const float lc = p ("lowCut"), mud = p ("mud"), pres = p ("presence"), air = p ("air");
    if (lc != lastLowCut)
    {
        *lowCut1.state = *Coefs::makeHighPass (sr, lc, 0.54f);
        *lowCut2.state = *Coefs::makeHighPass (sr, lc, 1.31f); // 4th-order Butterworth
        lastLowCut = lc;
    }
    if (mud != lastMud)   { *mudEq.state = *Coefs::makePeakFilter (sr, 300.0f, 1.0f, Decibels::decibelsToGain (mud)); lastMud = mud; }
    if (pres != lastPres) { *presenceEq.state = *Coefs::makePeakFilter (sr, 3500.0f, 0.8f, Decibels::decibelsToGain (pres)); lastPres = pres; }
    if (air != lastAir)   { *airEq.state = *Coefs::makeHighShelf (sr, jmin (10000.0, sr * 0.4), 0.7f, Decibels::decibelsToGain (air)); lastAir = air; }
}

void HooliVoxProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0) return;

    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() >= 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, n); // mono mic -> both sides

    if (buffer.getNumChannels() < 2) return;
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    dsp::AudioBlock<float> block (buffer);
    auto stereoBlock = block.getSubsetChannelBlock (0, 2);
    dsp::ProcessContextReplacing<float> ctx (stereoBlock);

    // 1. input gain
    inGainSm.setTargetValue (Decibels::decibelsToGain (p ("inGain")));
    for (int i = 0; i < n; ++i) { const float g = inGainSm.getNextValue(); L[i] *= g; R[i] *= g; }

    // 2. noise gate
    const float gateThr = p ("gate");
    if (gateThr > -79.5f) { gate.setThreshold (gateThr); gate.process (ctx); }

    // 3. low cut
    updateFilters();
    lowCut1.process (ctx);
    lowCut2.process (ctx);

    // 4. pitch correction
    if (p ("tuneOn") > 0.5f)
    {
        pitch.setParams ((int) p ("key"), (int) p ("scale"), p ("retune"), p ("tuneAmt") / 100.0f);
        pitch.process (buffer);
        detectedMidi.store (pitch.getDetectedMidi());
        targetMidi.store (pitch.getTargetMidi());
    }
    else
    {
        detectedMidi.store (-1.0f);
        targetMidi.store (-1.0f);
    }

    // 5. de-esser (split-band, only the highs get turned down)
    const float deAmt = p ("deess") / 100.0f;
    float maxDeGr = 0.0f;
    if (deAmt > 0.0f)
    {
        const float thr = -12.0f - deAmt * 33.0f;
        const float att = std::exp (-1.0f / (0.0005f * (float) sr));
        const float rel = std::exp (-1.0f / (0.06f * (float) sr));
        for (int i = 0; i < n; ++i)
        {
            float lowL, highL, lowR, highR;
            deessSplit.processSample (0, L[i], lowL, highL);
            deessSplit.processSample (1, R[i], lowR, highR);
            const float det = jmax (std::abs (highL), std::abs (highR));
            deessEnv = det > deessEnv ? att * deessEnv + (1.0f - att) * det : rel * deessEnv + (1.0f - rel) * det;
            const float envDb = Decibels::gainToDecibels (deessEnv, -100.0f);
            const float gr = envDb > thr ? jmin (14.0f, (envDb - thr) * 0.8f) : 0.0f;
            maxDeGr = jmax (maxDeGr, gr);
            const float g = Decibels::decibelsToGain (-gr);
            L[i] = lowL + highL * g;
            R[i] = lowR + highR * g;
        }
    }
    deessGRdB.store (maxDeGr);

    // 6. tone EQ
    mudEq.process (ctx);
    presenceEq.process (ctx);
    airEq.process (ctx);

    // 7. compressor (feed-forward, soft knee, auto make-up)
    const float thr = p ("compThresh"), ratio = p ("compRatio");
    float maxGr = 0.0f;
    if (ratio > 1.01f && thr < -0.1f)
    {
        const float knee = 6.0f;
        const float attC = std::exp (-1.0f / (p ("compAttack") * 0.001f * (float) sr));
        const float relC = std::exp (-1.0f / (p ("compRelease") * 0.001f * (float) sr));
        const float makeup = -thr * (1.0f - 1.0f / ratio) * 0.4f;
        for (int i = 0; i < n; ++i)
        {
            const float x = Decibels::gainToDecibels (jmax (std::abs (L[i]), std::abs (R[i])), -120.0f);
            const float over = x - thr;
            float y;
            if (2.0f * over < -knee)           y = x;
            else if (2.0f * std::abs (over) <= knee) y = x + (1.0f / ratio - 1.0f) * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
            else                               y = thr + over / ratio;
            const float grT = y - x;
            const float c = grT < compGrSmooth ? attC : relC;
            compGrSmooth = c * compGrSmooth + (1.0f - c) * grT;
            maxGr = jmax (maxGr, -compGrSmooth);
            const float g = Decibels::decibelsToGain (compGrSmooth + makeup);
            L[i] *= g; R[i] *= g;
        }
    }
    compGRdB.store (maxGr);

    // 8. saturation (warm tape-style, slightly asymmetric)
    const float sat = p ("sat") / 100.0f;
    if (sat > 0.0f)
    {
        const float G = Decibels::decibelsToGain (sat * 18.0f);
        const float b = 0.15f * sat;
        const float tb = std::tanh (b);
        for (int i = 0; i < n; ++i)
        {
            const float wl = (std::tanh (G * L[i] + b) - tb) / G;
            const float wr = (std::tanh (G * R[i] + b) - tb) / G;
            L[i] += sat * (wl - L[i]);
            R[i] += sat * (wr - R[i]);
        }
    }

    // 9. doubler (two modulated short delays spread left/right)
    const float dbl = p ("doubler") / 100.0f;
    {
        const float incA = MathConstants<float>::twoPi * 0.7f / (float) sr;
        const float incB = MathConstants<float>::twoPi * 0.47f / (float) sr;
        const float baseA = (float) sr * 0.013f, baseB = (float) sr * 0.021f;
        const float depthA = (float) sr * 0.0016f, depthB = (float) sr * 0.0021f;
        for (int i = 0; i < n; ++i)
        {
            const float mono = 0.5f * (L[i] + R[i]);
            dblA.pushSample (0, mono);
            dblB.pushSample (0, mono);
            const float a = dblA.popSample (0, baseA + depthA * std::sin (dblPhaseA));
            const float bb = dblB.popSample (0, baseB + depthB * std::sin (dblPhaseB));
            dblPhaseA += incA; if (dblPhaseA > MathConstants<float>::twoPi) dblPhaseA -= MathConstants<float>::twoPi;
            dblPhaseB += incB; if (dblPhaseB > MathConstants<float>::twoPi) dblPhaseB -= MathConstants<float>::twoPi;
            if (dbl > 0.0f)
            {
                L[i] += dbl * 0.65f * a - dbl * 0.15f * bb;
                R[i] += dbl * 0.65f * bb - dbl * 0.15f * a;
            }
        }
    }

    // 10. tempo-synced delay
    {
        double bpm = 120.0;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto b = pos->getBpm())
                    if (*b > 20.0) bpm = *b;

        static const float beats[] = { 1.0f, 0.5f, 0.75f, 1.5f, 0.25f, 2.0f };
        const int idx = jlimit (0, 5, (int) p ("dlyTime"));
        const float target = jlimit (16.0f, (float) dlySize - 4.0f, (float) (beats[idx] * 60.0 / bpm * sr));
        const float mix = p ("dlyMix") / 100.0f;
        const float fb = p ("dlyFb") / 100.0f;
        const bool ping = p ("dlyPing") > 0.5f;
        const float lpA = std::exp (-MathConstants<float>::twoPi * 5000.0f / (float) sr);
        const float hpA = std::exp (-MathConstants<float>::twoPi * 250.0f / (float) sr);

        auto readAt = [this] (const std::vector<float>& buf, float d)
        {
            float pos = (float) dlyWrite - d;
            while (pos < 0.0f) pos += (float) dlySize;
            const int i0 = (int) pos;
            const float fr = pos - (float) i0;
            const int i1 = (i0 + 1) % dlySize;
            return buf[(size_t) i0] + fr * (buf[(size_t) i1] - buf[(size_t) i0]);
        };

        for (int i = 0; i < n; ++i)
        {
            dlySamplesSmooth += 0.0005f * (target - dlySamplesSmooth);
            float rl = readAt (dlyL, dlySamplesSmooth);
            float rr = readAt (dlyR, dlySamplesSmooth);
            // darker, thinner repeats so they sit behind the vocal
            fbLpL = rl + lpA * (fbLpL - rl);  fbHpL = fbLpL + hpA * (fbHpL - fbLpL);  rl = fbLpL - fbHpL;
            fbLpR = rr + lpA * (fbLpR - rr);  fbHpR = fbLpR + hpA * (fbHpR - fbLpR);  rr = fbLpR - fbHpR;

            float wl, wr;
            if (ping) { wl = 0.5f * (L[i] + R[i]) + fb * rr; wr = fb * rl; }
            else      { wl = L[i] + fb * rl;                  wr = R[i] + fb * rr; }
            dlyL[(size_t) dlyWrite] = wl;
            dlyR[(size_t) dlyWrite] = wr;
            dlyWrite = (dlyWrite + 1) % dlySize;

            L[i] += mix * rl;
            R[i] += mix * rr;
        }
    }

    // 11. reverb (send-style, low end filtered out of the send)
    {
        const float mix = p ("revMix") / 100.0f;
        Reverb::Parameters rp;
        rp.roomSize = p ("revSize");
        rp.damping = p ("revDamp");
        rp.wetLevel = 0.33f;
        rp.dryLevel = 0.0f;
        rp.width = 1.0f;
        reverb.setParameters (rp);

        scratch.setSize (2, n, false, false, true);
        scratch.copyFrom (0, 0, buffer, 0, 0, n);
        scratch.copyFrom (1, 0, buffer, 1, 0, n);
        dsp::AudioBlock<float> sb (scratch);
        dsp::ProcessContextReplacing<float> sctx (sb);
        revSendHp.process (sctx);
        reverb.processStereo (scratch.getWritePointer (0), scratch.getWritePointer (1), n);
        buffer.addFrom (0, 0, scratch, 0, 0, n, mix);
        buffer.addFrom (1, 0, scratch, 1, 0, n, mix);
    }

    // 12. output
    outGainSm.setTargetValue (Decibels::decibelsToGain (p ("outGain")));
    float peak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float g = outGainSm.getNextValue();
        L[i] *= g; R[i] *= g;
        peak = jmax (peak, std::abs (L[i]), std::abs (R[i]));
    }
    outPeak.store (jmax (peak, outPeak.load() * 0.85f));

    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
}

void HooliVoxProcessor::setCurrentProgram (int index)
{
    const auto& presets = getFactoryPresets();
    if (! isPositiveAndBelow (index, (int) presets.size())) return;
    currentPreset = index;
    for (const auto& [id, value] : presets[(size_t) index].values)
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (value));
}

const String HooliVoxProcessor::getProgramName (int index)
{
    const auto& presets = getFactoryPresets();
    return isPositiveAndBelow (index, (int) presets.size()) ? presets[(size_t) index].name : String();
}

void HooliVoxProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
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
            apvts.replaceState (state);
        }
}

AudioProcessorEditor* HooliVoxProcessor::createEditor() { return new HooliVoxEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HooliVoxProcessor(); }
