// Offline test: feeds a synthetic, slightly off-key "voice" through every preset,
// checks the auto-tune snaps to the scale, checks levels are sane, and saves a UI screenshot.
#include "../Source/PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>

using namespace juce;

static void makeVoice (AudioBuffer<float>& b, double sr, float freq)
{
    Random rnd (1);
    double ph = 0;
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const double t = i / sr;
        const double f = freq * (1.0 + 0.004 * std::sin (2 * MathConstants<double>::pi * 5.5 * t));
        ph += f / sr;
        float s = 0;
        for (int h = 1; h <= 12; ++h)  // harmonic-rich, formant-ish rolloff
            s += (float) (std::sin (2 * MathConstants<double>::pi * ph * h) / (h * (h > 3 ? 1.6 : 1.0)));
        s *= 0.18f;
        if ((i / (int) (sr * 0.5)) % 4 == 3) s *= 0.0f; // gaps (breaths)
        s += (rnd.nextFloat() - 0.5f) * 0.002f;
        b.setSample (0, i, s);
        b.setSample (1, i, s);
    }
}

static float estimatePitch (const float* x, int n, double sr)
{
    // simple autocorrelation on a steady chunk
    int best = 0; double bestV = -1;
    for (int lag = (int) (sr / 1000); lag < (int) (sr / 70); ++lag)
    {
        double s = 0, e1 = 0, e2 = 0;
        for (int i = 0; i < n - lag; ++i) { s += x[i] * x[i + lag]; e1 += x[i] * x[i]; e2 += x[i + lag] * x[i + lag]; }
        const double v = s / std::sqrt (e1 * e2 + 1e-12);
        if (v > bestV + 1e-4) { bestV = v; best = lag; }
        if (bestV > 0.95 && v < bestV - 0.1) break;
    }
    return (float) (sr / best);
}

int main()
{
    ScopedJuceInitialiser_GUI gui;
    const double sr = 48000.0;
    const int block = 512;
    const int total = (int) (sr * 4);

    HooliVoxProcessor proc;
    proc.setPlayConfigDetails (2, 2, sr, block);
    proc.prepareToPlay (sr, block);

    // A3 = 220 Hz in key of A minor; sing 228 Hz (~ +63 cents sharp => between A3 and A#3, A# not in scale)
    AudioBuffer<float> input (2, total);
    makeVoice (input, sr, 228.0f);

    WavAudioFormat wav;
    auto writeWav = [&] (const AudioBuffer<float>& b, const String& name)
    {
        File f = File::getCurrentWorkingDirectory().getChildFile (name);
        f.deleteFile();
        std::unique_ptr<AudioFormatWriter> w (wav.createWriterFor (new FileOutputStream (f), sr, 2, 24, {}, 0));
        w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    };
    writeWav (input, "test_input.wav");

    bool ok = true;
    for (int pi = 0; pi < proc.getNumPrograms(); ++pi)
    {
        proc.setCurrentProgram (pi);
        proc.apvts.getParameter ("key")->setValueNotifyingHost (proc.apvts.getParameter ("key")->convertTo0to1 (9)); // A
        proc.apvts.getParameter ("scale")->setValueNotifyingHost (proc.apvts.getParameter ("scale")->convertTo0to1 (2)); // minor
        proc.prepareToPlay (sr, block);

        AudioBuffer<float> buf;
        buf.makeCopyOf (input);
        MidiBuffer midi;
        for (int pos = 0; pos < total; pos += block)
        {
            const int n = jmin (block, total - pos);
            AudioBuffer<float> sub (buf.getArrayOfWritePointers(), 2, pos, n);
            proc.processBlock (sub, midi);
        }

        bool finite = true;
        float peak = 0;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < total; ++i)
            {
                const float v = buf.getSample (c, i);
                if (! std::isfinite (v)) finite = false;
                peak = jmax (peak, std::abs (v));
            }
        const double rmsIn = input.getRMSLevel (0, 0, total), rmsOut = buf.getRMSLevel (0, 0, total);

        // pitch of a steady sung region (0.6s - 0.9s, after tune has settled)
        const int s0 = (int) (sr * 0.6), len = (int) (sr * 0.3);
        // measure on a dry render with only tune to avoid reverb smearing
        String name = proc.getProgramName (pi);
        String line = name.paddedRight (' ', 40) + " peak " + String (Decibels::gainToDecibels (peak), 1) + " dBFS"
                    + "  rms change " + String (Decibels::gainToDecibels ((float) (rmsOut / rmsIn)), 1) + " dB";
        if (! finite || peak > 4.0f) { line << "  <-- FAIL"; ok = false; }
        std::cout << line << std::endl;
        writeWav (buf, "test_out_" + String (pi) + ".wav");
        ignoreUnused (s0, len);
    }

    // Focused tuning test: Hard Auto-Tune Only preset (no effects) => pitch should land on A3 (220 Hz)
    {
        proc.setCurrentProgram (proc.getNumPrograms() - 1);
        proc.prepareToPlay (sr, block);
        AudioBuffer<float> buf; buf.makeCopyOf (input);
        MidiBuffer midi;
        for (int pos = 0; pos < total; pos += block)
        {
            AudioBuffer<float> sub (buf.getArrayOfWritePointers(), 2, pos, jmin (block, total - pos));
            proc.processBlock (sub, midi);
        }
        const float inF = estimatePitch (input.getReadPointer (0, (int) (sr * 0.6)), (int) (sr * 0.25), sr);
        const float outF = estimatePitch (buf.getReadPointer (0, (int) (sr * 0.6)), (int) (sr * 0.25), sr);
        std::cout << "\nTune test (A minor): in " << inF << " Hz -> out " << outF << " Hz (target 220 Hz)" << std::endl;
        if (std::abs (outF - 220.0f) > 3.0f) { std::cout << "TUNE FAIL" << std::endl; ok = false; }
        writeWav (buf, "test_hardtune.wav");
    }

    // UI snapshot
    {
        proc.setCurrentProgram (2);
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        ed->setVisible (true);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        File f = File::getCurrentWorkingDirectory().getChildFile ("ui.png");
        f.deleteFile();
        FileOutputStream os (f);
        PNGImageFormat().writeImageToStream (img, os);
    }

    std::cout << (ok ? "\nALL OK" : "\nSOME FAILURES") << std::endl;
    return ok ? 0 : 1;
}
