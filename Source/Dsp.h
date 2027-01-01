#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <vector>
#include <deque>
#include <complex>

namespace hv
{
inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g)  { return 20.0f * std::log10 (std::max (g, 1.0e-7f)); }
inline float timeCoef (float ms, double sr) { return ms <= 0.0f ? 0.0f : std::exp (-1.0f / (ms * 0.001f * (float) sr)); }

//==============================================================================
// RBJ biquad, stereo state, double-precision coefficients
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1[2] {}, z2[2] {};

    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }

    inline float process (int ch, float xin)
    {
        const double x = xin;
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return (float) y;
    }

    void set (double nb0, double nb1, double nb2, double na0, double na1, double na2)
    {
        b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0;
    }

    static double w0 (double f, double sr) { return juce::MathConstants<double>::twoPi * juce::jlimit (5.0, sr * 0.49, f) / sr; }

    void lowPass (double f, double q, double sr)
    {
        const double w = w0 (f, sr), c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highPass (double f, double q, double sr)
    {
        const double w = w0 (f, sr), c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void bandPass (double f, double q, double sr) // 0 dB peak gain
    {
        const double w = w0 (f, sr), c = std::cos (w), al = std::sin (w) / (2 * q);
        set (al, 0, -al, 1 + al, -2 * c, 1 - al);
    }
    void peak (double f, double q, double db, double sr)
    {
        const double A = std::pow (10.0, db / 40.0), w = w0 (f, sr), c = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void lowShelf (double f, double db, double sr, double s = 0.8)
    {
        const double A = std::pow (10.0, db / 40.0), w = w0 (f, sr), c = std::cos (w), sn = std::sin (w);
        const double al = sn / 2 * std::sqrt ((A + 1 / A) * (1 / s - 1) + 2), sa = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) - (A - 1) * c + sa), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sa),
             (A + 1) + (A - 1) * c + sa, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sa);
    }
    void highShelf (double f, double db, double sr, double s = 0.8)
    {
        const double A = std::pow (10.0, db / 40.0), w = w0 (f, sr), c = std::cos (w), sn = std::sin (w);
        const double al = sn / 2 * std::sqrt ((A + 1 / A) * (1 / s - 1) + 2), sa = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + sa), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sa),
             (A + 1) - (A - 1) * c + sa, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sa);
    }

    double magnitude (double f, double sr) const
    {
        const double w = juce::MathConstants<double>::twoPi * f / sr;
        const std::complex<double> z1c = std::polar (1.0, -w), z2c = std::polar (1.0, -2 * w);
        const auto num = b0 + b1 * z1c + b2 * z2c;
        const auto den = 1.0 + a1 * z1c + a2 * z2c;
        return std::abs (num / den);
    }
};

//==============================================================================
// Feed-forward compressor with soft knee, peak or RMS detection, optional opto-style release
struct Compressor
{
    double sr = 44100;
    float grDb = 0, rmsState = 0, rmsCoef = 0;
    float thr = -20, ratio = 4, knee = 6, attC = 0, relC = 0, relSlowC = 0, makeup = 0, mix = 1;
    bool rms = false, opto = false;

    void prepare (double s) { sr = s; grDb = 0; rmsState = 0; rmsCoef = timeCoef (8.0f, sr); }

    void setParams (float threshold, float rat, float kneeDb, float attackMs, float releaseMs, float makeupDb, float mix01)
    {
        thr = threshold; ratio = std::max (1.0f, rat); knee = kneeDb;
        attC = timeCoef (attackMs, sr); relC = timeCoef (releaseMs, sr); relSlowC = timeCoef (releaseMs * 6.0f, sr);
        makeup = makeupDb; mix = mix01;
    }

    float staticCurve (float x) const
    {
        const float over = x - thr;
        if (2.0f * over < -knee) return x;
        if (knee > 0.0f && 2.0f * std::abs (over) <= knee)
            return x + (1.0f / ratio - 1.0f) * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
        return thr + over / ratio;
    }

    // processes a stereo sample pair in place (linked detection)
    inline void process (float& l, float& r)
    {
        float level = std::max (std::abs (l), std::abs (r));
        float xDb;
        if (rms)
        {
            rmsState = rmsCoef * rmsState + (1.0f - rmsCoef) * level * level;
            xDb = gainToDb (std::sqrt (rmsState));
        }
        else xDb = gainToDb (level);

        const float target = staticCurve (xDb) - xDb; // <= 0
        float c;
        if (target < grDb) c = attC;
        else c = (opto && grDb < -3.0f) ? relSlowC : relC; // opto: deep reduction lets go slowly
        grDb = c * grDb + (1.0f - c) * target;
        const float g = dbToGain (grDb + makeup);
        const float dryW = 1.0f - mix;
        l = l * (dryW + mix * g);
        r = r * (dryW + mix * g);
    }
};

//==============================================================================
// Look-ahead brickwall-style limiter (adds a few ms of look-ahead latency)
struct Limiter
{
    int la = 64;
    std::vector<float> bufL, bufR, gainBuf;
    int pos = 0;
    std::deque<std::pair<long long, float>> minQ;
    long long idx = 0;
    float g = 1.0f, relC = 0.999f, attC = 0.9f, ceiling = 1.0f, grDb = 0;

    void prepare (double sr)
    {
        la = std::max (16, (int) (sr * 0.0015));
        bufL.assign ((size_t) la, 0); bufR.assign ((size_t) la, 0);
        pos = 0; minQ.clear(); idx = 0; g = 1; grDb = 0;
        relC = timeCoef (80.0f, sr);
        attC = std::exp (-1.0f / (la / 4.0f));
    }

    void setCeiling (float db) { ceiling = dbToGain (db); }

    inline void process (float& l, float& r)
    {
        const float peak = std::max (std::abs (l), std::abs (r));
        const float need = peak > ceiling ? ceiling / peak : 1.0f;
        // sliding-window minimum of required gain over the look-ahead window
        while (! minQ.empty() && minQ.back().second >= need) minQ.pop_back();
        minQ.emplace_back (idx, need);
        while (! minQ.empty() && minQ.front().first <= idx - la) minQ.pop_front();
        ++idx;
        const float target = minQ.empty() ? 1.0f : minQ.front().second;

        if (target < g) g = attC * g + (1.0f - attC) * target;
        else g = relC * g + (1.0f - relC) * target;

        const float dl = bufL[(size_t) pos], dr = bufR[(size_t) pos];
        bufL[(size_t) pos] = l; bufR[(size_t) pos] = r;
        pos = (pos + 1) % la;

        l = juce::jlimit (-ceiling, ceiling, dl * g);
        r = juce::jlimit (-ceiling, ceiling, dr * g);
        grDb = std::min (grDb, gainToDb (g));
    }
};
} // namespace hv
