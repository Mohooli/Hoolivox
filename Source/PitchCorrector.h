#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <cmath>

// Real-time pitch correction ("auto-tune").
//  - YIN pitch detection on a mono analysis signal
//  - snaps to the nearest note in the chosen key/scale
//  - retune speed controls how fast the correction glides (0 ms = hard/robotic)
//  - pitch-synchronous dual-tap delay-line shifter applies the correction
class PitchCorrector
{
public:
    enum Scale { Chromatic = 0, Major, Minor, MinorPentatonic, HarmonicMinor };

    void prepare (double sampleRate, int numChannels)
    {
        sr = sampleRate;
        decim = sr > 60000.0 ? 2 : 1;
        const double asr = sr / decim;
        tauMin = juce::jmax (2, (int) (asr / 1100.0));
        tauMax = (int) (asr / 70.0);
        W = tauMax;
        anaSize = W + tauMax + 2;
        anaRing.assign ((size_t) anaSize, 0.0f);
        anaLinear.assign ((size_t) anaSize, 0.0f);
        diff.assign ((size_t) tauMax + 2, 0.0f);
        hop = juce::jmax (64, (int) (sr * 0.005));

        nominalWindow = (float) (sr * 0.028);
        windowSamples = nominalWindow;
        targetWindow = nominalWindow;
        delSize = juce::nextPowerOfTwo ((int) (sr * 0.12) + 4);
        delMask = delSize - 1;
        delayBuf.assign ((size_t) juce::jmax (1, numChannels), std::vector<float> ((size_t) delSize, 0.0f));
        windowSmooth = std::exp (-1.0f / (float) (0.04 * sr));
        reset();
    }

    void reset()
    {
        std::fill (anaRing.begin(), anaRing.end(), 0.0f);
        for (auto& b : delayBuf) std::fill (b.begin(), b.end(), 0.0f);
        anaWrite = hopCounter = delWrite = decimCount = 0;
        decimAcc = 0.0f;
        phase = 0.0f;
        currentSemis = desiredSemis = 0.0f;
        lastTargetNote = -1;
        detectedMidi = targetMidi = -1.0f;
    }

    void setParams (int key, int scale, float retuneMs, float amount01, float humanize01, float transposeSemis)
    {
        rootKey = key;
        scaleType = scale;
        amount = amount01;
        baseRetuneMs = retuneMs;
        humanize = humanize01;
        transpose = transposeSemis;
        updateRetune();
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numCh = juce::jmin (buffer.getNumChannels(), (int) delayBuf.size());
        const int n = buffer.getNumSamples();
        float* const* data = buffer.getArrayOfWritePointers();

        for (int i = 0; i < n; ++i)
        {
            // ---- analysis feed (mono, optional 2x decimation) ----
            float mono = 0.0f;
            for (int c = 0; c < numCh; ++c) mono += data[c][i];
            mono /= (float) juce::jmax (1, numCh);

            decimAcc += mono;
            if (++decimCount >= decim)
            {
                anaRing[(size_t) anaWrite] = decimAcc / (float) decim;
                anaWrite = (anaWrite + 1) % anaSize;
                decimAcc = 0.0f;
                decimCount = 0;
            }
            if (++hopCounter >= hop)
            {
                hopCounter = 0;
                analyse();
            }

            // ---- smooth correction ----
            currentSemis = retuneCoef * currentSemis + (1.0f - retuneCoef) * desiredSemis;
            windowSamples = windowSmooth * windowSamples + (1.0f - windowSmooth) * targetWindow;

            const float ratio = std::exp2 (currentSemis / 12.0f);
            phase += (1.0f - ratio) / windowSamples;
            phase -= std::floor (phase);
            float phase2 = phase + 0.5f;
            if (phase2 >= 1.0f) phase2 -= 1.0f;

            const float d1 = phase * windowSamples;
            const float d2 = phase2 * windowSamples;
            const float g1 = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * phase);
            const float g2 = 1.0f - g1;

            for (int c = 0; c < numCh; ++c)
            {
                auto& buf = delayBuf[(size_t) c];
                buf[(size_t) delWrite] = data[c][i];
                data[c][i] = g1 * read (buf, d1) + g2 * read (buf, d2);
            }
            delWrite = (delWrite + 1) & delMask;
        }
    }

    float getDetectedMidi() const { return detectedMidi; }
    float getTargetMidi() const   { return targetMidi; }

private:
    void updateRetune()
    {
        // Humanize: once a note is held, let it glide more slowly so natural vibrato survives
        float ms = baseRetuneMs;
        if (noteHeldSec > 0.12f) ms += humanize * 300.0f;
        const float tau = juce::jmax (0.3f, ms) * 0.001f;
        retuneCoef = std::exp (-1.0f / (tau * (float) sr));
    }

    float read (const std::vector<float>& buf, float delay) const
    {
        const float pos = (float) delWrite - delay;
        const float fl = std::floor (pos);
        const float frac = pos - fl;
        const int i0 = ((int) fl) & delMask;
        const int i1 = (i0 + 1) & delMask;
        return buf[(size_t) i0] + frac * (buf[(size_t) i1] - buf[(size_t) i0]);
    }

    bool inScale (int note) const
    {
        static const bool scales[5][12] = {
            { 1,1,1,1,1,1,1,1,1,1,1,1 },            // chromatic
            { 1,0,1,0,1,1,0,1,0,1,0,1 },            // major
            { 1,0,1,1,0,1,0,1,1,0,1,0 },            // natural minor
            { 1,0,0,1,0,1,0,1,0,0,1,0 },            // minor pentatonic
            { 1,0,1,1,0,1,0,1,1,0,0,1 } };          // harmonic minor
        const int idx = ((note - rootKey) % 12 + 12) % 12;
        return scales[juce::jlimit (0, 4, scaleType)][idx];
    }

    void analyse()
    {
        // unroll the ring buffer, oldest sample first
        for (int k = 0; k < anaSize; ++k)
            anaLinear[(size_t) k] = anaRing[(size_t) ((anaWrite + k) % anaSize)];

        const float* x = anaLinear.data() + (anaSize - (W + tauMax));

        double energy = 0.0;
        for (int j = 0; j < W; ++j) energy += (double) x[j] * x[j];
        const double rms = std::sqrt (energy / W);

        float freq = -1.0f;
        if (rms > 0.003) // ~ -50 dBFS
            freq = yin (x);

        if (freq > 0.0f)
        {
            const float midi = 69.0f + 12.0f * std::log2 (freq / 440.0f);
            detectedMidi = midi;
            if (! std::isfinite (midi)) return;

            int target = -1;
            if (lastTargetNote >= 0 && inScale (lastTargetNote) && std::abs (midi - (float) lastTargetNote) < 0.62f)
                target = lastTargetNote; // hysteresis keeps notes from flickering
            else
            {
                const int base = (int) std::lround (midi);
                for (int off = 0; off <= 6 && target < 0; ++off)
                {
                    const int up = base + off, dn = base - off;
                    const bool upOk = inScale (up), dnOk = inScale (dn);
                    if (upOk && dnOk) target = (std::abs ((float) up - midi) < std::abs ((float) dn - midi)) ? up : dn;
                    else if (upOk) target = up;
                    else if (dnOk) target = dn;
                }
            }
            if (target == lastTargetNote) noteHeldSec += (float) hop / (float) sr;
            else noteHeldSec = 0.0f;
            updateRetune();
            lastTargetNote = target;
            targetMidi = (float) target + transpose;
            desiredSemis = juce::jlimit (-6.0f, 6.0f, ((float) target - midi) * amount) + transpose;

            // lock the shifter window to a multiple of the pitch period -> fewer phasing artefacts
            const float period = (float) (sr / freq);
            const float k = juce::jmax (1.0f, std::round (nominalWindow / (2.0f * period)));
            targetWindow = juce::jlimit ((float) (sr * 0.012), (float) (sr * 0.05), 2.0f * k * period);
        }
        else
        {
            detectedMidi = -1.0f;
            targetMidi = -1.0f;
            noteHeldSec = 0.0f;
            desiredSemis = transpose + (desiredSemis - transpose) * 0.6f; // relax on breaths / consonants
        }
    }

    float yin (const float* x)
    {
        diff[0] = 1.0f;
        double running = 0.0;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            double s = 0.0;
            for (int j = 0; j < W; ++j)
            {
                const float d = x[j] - x[j + tau];
                s += (double) d * d;
            }
            running += s;
            diff[(size_t) tau] = running > 0.0 ? (float) (s * tau / running) : 1.0f;
        }

        int best = -1;
        for (int tau = tauMin; tau < tauMax; ++tau)
        {
            if (diff[(size_t) tau] < 0.15f)
            {
                while (tau + 1 < tauMax && diff[(size_t) tau + 1] < diff[(size_t) tau]) ++tau;
                best = tau;
                break;
            }
        }
        if (best < 0)
        {
            float mn = 1.0f;
            for (int tau = tauMin; tau < tauMax; ++tau)
                if (diff[(size_t) tau] < mn) { mn = diff[(size_t) tau]; best = tau; }
            if (mn > 0.3f) return -1.0f;
        }

        float t = (float) best;
        if (best > tauMin && best < tauMax - 1)
        {
            const float a = diff[(size_t) best - 1], b = diff[(size_t) best], c = diff[(size_t) best + 1];
            const float den = a - 2.0f * b + c;
            if (std::abs (den) > 1e-9f) t += 0.5f * (a - c) / den;
        }
        return (float) (sr / decim) / t;
    }

    double sr = 44100.0;
    int decim = 1, tauMin = 2, tauMax = 600, W = 600, anaSize = 1202, hop = 220;
    std::vector<float> anaRing, anaLinear, diff;
    int anaWrite = 0, hopCounter = 0, decimCount = 0;
    float decimAcc = 0.0f;

    std::vector<std::vector<float>> delayBuf;
    int delSize = 8192, delMask = 8191, delWrite = 0;
    float phase = 0.0f, windowSamples = 1200.0f, targetWindow = 1200.0f, nominalWindow = 1200.0f, windowSmooth = 0.999f;

    int rootKey = 0, scaleType = 0, lastTargetNote = -1;
    float baseRetuneMs = 40.0f, humanize = 0.0f, transpose = 0.0f, noteHeldSec = 0.0f;
    float amount = 1.0f, retuneCoef = 0.0f, currentSemis = 0.0f, desiredSemis = 0.0f;
    float detectedMidi = -1.0f, targetMidi = -1.0f;
};
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <cmath>

// Real-time pitch correction ("auto-tune").
//  - YIN pitch detection on a mono analysis signal
//  - snaps to the nearest note in the chosen key/scale
//  - retune speed controls how fast the correction glides (0 ms = hard/robotic)
//  - pitch-synchronous dual-tap delay-line shifter applies the correction
class PitchCorrector
{
public:
    enum Scale { Chromatic = 0, Major, Minor, MinorPentatonic, HarmonicMinor };

    void prepare (double sampleRate, int numChannels)
    {
        sr = sampleRate;
        decim = sr > 60000.0 ? 2 : 1;
        const double asr = sr / decim;
        tauMin = juce::jmax (2, (int) (asr / 1100.0));
        tauMax = (int) (asr / 70.0);
        W = tauMax;
        anaSize = W + tauMax + 2;
        anaRing.assign ((size_t) anaSize, 0.0f);
        anaLinear.assign ((size_t) anaSize, 0.0f);
        diff.assign ((size_t) tauMax + 2, 0.0f);
        hop = juce::jmax (64, (int) (sr * 0.005));

        nominalWindow = (float) (sr * 0.028);
        windowSamples = nominalWindow;
        targetWindow = nominalWindow;
        delSize = juce::nextPowerOfTwo ((int) (sr * 0.12) + 4);
        delMask = delSize - 1;
        delayBuf.assign ((size_t) juce::jmax (1, numChannels), std::vector<float> ((size_t) delSize, 0.0f));
        windowSmooth = std::exp (-1.0f / (float) (0.04 * sr));
        reset();
    }

    void reset()
    {
        std::fill (anaRing.begin(), anaRing.end(), 0.0f);
        for (auto& b : delayBuf) std::fill (b.begin(), b.end(), 0.0f);
        anaWrite = hopCounter = delWrite = decimCount = 0;
        decimAcc = 0.0f;
        phase = 0.0f;
        currentSemis = desiredSemis = 0.0f;
        lastTargetNote = -1;
        detectedMidi = targetMidi = -1.0f;
    }

    void setParams (int key, int scale, float retuneMs, float amount01)
    {
        rootKey = key;
        scaleType = scale;
        amount = amount01;
        const float tau = juce::jmax (0.3f, retuneMs) * 0.001f;
        retuneCoef = std::exp (-1.0f / (tau * (float) sr));
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numCh = juce::jmin (buffer.getNumChannels(), (int) delayBuf.size());
        const int n = buffer.getNumSamples();
        float* const* data = buffer.getArrayOfWritePointers();

        for (int i = 0; i < n; ++i)
        {
            // ---- analysis feed (mono, optional 2x decimation) ----
            float mono = 0.0f;
            for (int c = 0; c < numCh; ++c) mono += data[c][i];
            mono /= (float) juce::jmax (1, numCh);

            decimAcc += mono;
            if (++decimCount >= decim)
            {
                anaRing[(size_t) anaWrite] = decimAcc / (float) decim;
                anaWrite = (anaWrite + 1) % anaSize;
                decimAcc = 0.0f;
                decimCount = 0;
            }
            if (++hopCounter >= hop)
            {
                hopCounter = 0;
                analyse();
            }

            // ---- smooth correction ----
            currentSemis = retuneCoef * currentSemis + (1.0f - retuneCoef) * desiredSemis;
            windowSamples = windowSmooth * windowSamples + (1.0f - windowSmooth) * targetWindow;

            const float ratio = std::exp2 (currentSemis / 12.0f);
            phase += (1.0f - ratio) / windowSamples;
            phase -= std::floor (phase);
            float phase2 = phase + 0.5f;
            if (phase2 >= 1.0f) phase2 -= 1.0f;

            const float d1 = phase * windowSamples;
            const float d2 = phase2 * windowSamples;
            const float g1 = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * phase);
            const float g2 = 1.0f - g1;

            for (int c = 0; c < numCh; ++c)
            {
                auto& buf = delayBuf[(size_t) c];
                buf[(size_t) delWrite] = data[c][i];
                data[c][i] = g1 * read (buf, d1) + g2 * read (buf, d2);
            }
            delWrite = (delWrite + 1) & delMask;
        }
    }

    float getDetectedMidi() const { return detectedMidi; }
    float getTargetMidi() const   { return targetMidi; }

private:
    float read (const std::vector<float>& buf, float delay) const
    {
        const float pos = (float) delWrite - delay;
        const float fl = std::floor (pos);
        const float frac = pos - fl;
        const int i0 = ((int) fl) & delMask;
        const int i1 = (i0 + 1) & delMask;
        return buf[(size_t) i0] + frac * (buf[(size_t) i1] - buf[(size_t) i0]);
    }

    bool inScale (int note) const
    {
        static const bool scales[5][12] = {
            { 1,1,1,1,1,1,1,1,1,1,1,1 },            // chromatic
            { 1,0,1,0,1,1,0,1,0,1,0,1 },            // major
            { 1,0,1,1,0,1,0,1,1,0,1,0 },            // natural minor
            { 1,0,0,1,0,1,0,1,0,0,1,0 },            // minor pentatonic
            { 1,0,1,1,0,1,0,1,1,0,0,1 } };          // harmonic minor
        const int idx = ((note - rootKey) % 12 + 12) % 12;
        return scales[juce::jlimit (0, 4, scaleType)][idx];
    }

    void analyse()
    {
        // unroll the ring buffer, oldest sample first
        for (int k = 0; k < anaSize; ++k)
            anaLinear[(size_t) k] = anaRing[(size_t) ((anaWrite + k) % anaSize)];

        const float* x = anaLinear.data() + (anaSize - (W + tauMax));

        double energy = 0.0;
        for (int j = 0; j < W; ++j) energy += (double) x[j] * x[j];
        const double rms = std::sqrt (energy / W);

        float freq = -1.0f;
        if (rms > 0.003) // ~ -50 dBFS
            freq = yin (x);

        if (freq > 0.0f)
        {
            const float midi = 69.0f + 12.0f * std::log2 (freq / 440.0f);
            detectedMidi = midi;

            int target = -1;
            if (lastTargetNote >= 0 && inScale (lastTargetNote) && std::abs (midi - (float) lastTargetNote) < 0.62f)
                target = lastTargetNote; // hysteresis keeps notes from flickering
            else
            {
                const int base = (int) std::lround (midi);
                for (int off = 0; off <= 6 && target < 0; ++off)
                {
                    const int up = base + off, dn = base - off;
                    const bool upOk = inScale (up), dnOk = inScale (dn);
                    if (upOk && dnOk) target = (std::abs ((float) up - midi) < std::abs ((float) dn - midi)) ? up : dn;
                    else if (upOk) target = up;
                    else if (dnOk) target = dn;
                }
            }
            lastTargetNote = target;
            targetMidi = (float) target;
            desiredSemis = juce::jlimit (-6.0f, 6.0f, ((float) target - midi) * amount);

            // lock the shifter window to a multiple of the pitch period -> fewer phasing artefacts
            const float period = (float) (sr / freq);
            const float k = juce::jmax (1.0f, std::round (nominalWindow / (2.0f * period)));
            targetWindow = juce::jlimit ((float) (sr * 0.012), (float) (sr * 0.05), 2.0f * k * period);
        }
        else
        {
            detectedMidi = -1.0f;
            targetMidi = -1.0f;
            desiredSemis *= 0.6f; // relax toward no shift on breaths / consonants
        }
    }

    float yin (const float* x)
    {
        diff[0] = 1.0f;
        double running = 0.0;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            double s = 0.0;
            for (int j = 0; j < W; ++j)
            {
                const float d = x[j] - x[j + tau];
                s += (double) d * d;
            }
            running += s;
            diff[(size_t) tau] = running > 0.0 ? (float) (s * tau / running) : 1.0f;
        }

        int best = -1;
        for (int tau = tauMin; tau < tauMax; ++tau)
        {
            if (diff[(size_t) tau] < 0.15f)
            {
                while (tau + 1 < tauMax && diff[(size_t) tau + 1] < diff[(size_t) tau]) ++tau;
                best = tau;
                break;
            }
        }
        if (best < 0)
        {
            float mn = 1.0f;
            for (int tau = tauMin; tau < tauMax; ++tau)
                if (diff[(size_t) tau] < mn) { mn = diff[(size_t) tau]; best = tau; }
            if (mn > 0.3f) return -1.0f;
        }

        float t = (float) best;
        if (best > tauMin && best < tauMax - 1)
        {
            const float a = diff[(size_t) best - 1], b = diff[(size_t) best], c = diff[(size_t) best + 1];
            const float den = a - 2.0f * b + c;
            if (std::abs (den) > 1e-9f) t += 0.5f * (a - c) / den;
        }
        return (float) (sr / decim) / t;
    }

    double sr = 44100.0;
    int decim = 1, tauMin = 2, tauMax = 600, W = 600, anaSize = 1202, hop = 220;
    std::vector<float> anaRing, anaLinear, diff;
    int anaWrite = 0, hopCounter = 0, decimCount = 0;
    float decimAcc = 0.0f;

    std::vector<std::vector<float>> delayBuf;
    int delSize = 8192, delMask = 8191, delWrite = 0;
    float phase = 0.0f, windowSamples = 1200.0f, targetWindow = 1200.0f, nominalWindow = 1200.0f, windowSmooth = 0.999f;

    int rootKey = 0, scaleType = 0, lastTargetNote = -1;
    float amount = 1.0f, retuneCoef = 0.0f, currentSemis = 0.0f, desiredSemis = 0.0f;
    float detectedMidi = -1.0f, targetMidi = -1.0f;
};
