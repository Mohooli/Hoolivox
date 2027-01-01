# HooliVox — Studio Vocal Chain (VST3 for FL Studio)

One plugin on your vocal track with a full professional chain. Every module has its own page of fine controls and an on/off switch.

**Signal flow:** Input → Gate/Expander → High/Low-Pass Filters → Auto-Tune → 6-Band EQ → De-Esser → Compressor 1 (FET) → Compressor 2 (Opto) → Harshness Tamer → Saturation → Exciter → Doubler & Width → Delay → Reverb → Output & Limiter

## Modules
| Module | Controls |
|---|---|
| Input | Gain, phase invert |
| Gate / Expander | Threshold, range, attack, hold, release |
| Filters | High-pass 20–600 Hz with 12/24/36/48 dB slopes, low-pass |
| Auto-Tune | Key, scale, retune speed, amount, humanize, transpose, fine tune (cents) |
| EQ | Low shelf, 4 parametric bands, high shelf, with a draggable curve (scroll on a point to change Q) |
| De-Esser | Split-band, frequency, threshold, max reduction, LISTEN |
| Comp 1 (FET) | Fast peak compressor: threshold, ratio, attack, release, knee, makeup, parallel mix |
| Comp 2 (Opto) | Smooth RMS leveler with program-dependent release: threshold, ratio, attack, release, makeup, mix |
| Harshness Tamer | Dynamic EQ cut: frequency, width, threshold, max cut |
| Saturation | Tape / Tube / Transistor, 2x oversampled, drive, tone, mix (level-compensated) |
| Exciter | Adds high harmonics above a set frequency |
| Doubler & Width | Amount, detune, spread, mid/side stereo width |
| Delay | BPM sync or free ms, feedback, ping-pong, high/low-pass on repeats, ducking |
| Reverb | Size, darkness, pre-delay, width, high/low-pass, ducking |
| Output | Gain, look-ahead limiter with ceiling |

**Workflow:** Quick Controls strip, live IN/OUT and gain-reduction meters, a singing/target note display, resizable window, SHIFT+drag for micro adjustments, double-click to reset, click a value to type it.

## Presets
Factory: Clean Vocal, Drake Style, Travis Style, Don Toliver Style, Future Style, Young Thug Style, Lil Uzi Style, R&B Smooth Lead, Background Stack, Ad-Libs, Hard Auto-Tune Only. They're volume-matched, so switching presets doesn't just make things louder.

**SAVE** stores your own presets (they show under "MY PRESETS"). **COMPARE** switches between two settings (A/B). Presets never change your Key/Scale.

## Install
1. Open the **Actions** tab → latest green **Build HooliVox** run → download **HooliVox-Windows-VST3**.
2. Unzip and copy **HooliVox.vst3** to **C:\Program Files\Common Files\VST3**.
3. FL Studio: **Options → Manage plugins → Find plugins**, then star HooliVox.

## Notes
- Latency: about 2 ms (look-ahead limiter + oversampling), reported to FL so it's compensated automatically. Auto-Tune adds about 12–15 ms more while it's on.
- Built with JUCE. For personal use you're fine; to sell it you'd need a JUCE commercial licence or a GPL release.
