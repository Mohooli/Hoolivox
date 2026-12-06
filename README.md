# HooliVox — All-in-One Vocal Chain (VST3 for FL Studio)

One plugin on your vocal mixer track that covers the whole chain:

**Input → Noise Gate → Low Cut → Auto-Tune → De-Esser → Tone EQ → Compressor → Saturation → Doubler → Tempo Delay → Reverb → Output**

## Presets (top dropdown, also in FL's preset menu)
| Preset | Sound |
|---|---|
| Clean Vocal (Start Here) | Natural polish, tune off |
| Drake Style – Smooth & Moody | Natural-speed tune, warm/dark top end, 1/4 delay, big dark reverb |
| Travis Style – Hard Tune & Space | 0 ms hard tune, saturation, wide doubler, ping-pong 1/8 dotted delay, huge reverb |
| Don Toliver Style – Bright & Melodic | Fast tune, lots of air, wide chorus-y doubler, bright plate-style space |
| Future Style – Dark Hard Tune | Instant robotic tune, darker top, gritty, 1/4 echo, big dark reverb |
| Young Thug Style – Wild & Bright | Near-instant tune, bright and forward, squashed, ping-pong 1/8 |
| Lil Uzi Style – Bright & Bouncy | Hard tune, lots of air, very wide, 1/8 dotted ping-pong, bright space |
| Ad-Libs – Thin & Wide | Heavy low cut, squashed, wide, 1/16 delay |
| Hard Auto-Tune Only | Just the tune, nothing else |

Presets never change your **Key/Scale**, so set those once for the beat.

## Quick start in FL Studio
1. Route your vocal to a mixer insert, put **HooliVox** in a slot.
2. Set **Key** + **Scale** to match the beat (most trap beats: minor). Turn **AUTO-TUNE** on.
3. Pick a preset. Adjust **Input** so the COMP (GR) meter moves a few dB on loud words.
4. Tweak: **Speed** 0 ms = robotic, 30–60 ms = natural. **Air** for shine, **Darkness** for moodier reverb.
5. Delay syncs to your project BPM automatically.

The SINGING / TARGET display shows which note you hit and where it's being pulled.

## Getting the .vst3 file (no coding needed)
1. Create a free GitHub account, make a new repository, and upload everything in this folder.
2. Open the **Actions** tab — the "Build HooliVox" job starts automatically (~10 min).
3. When it's green, open the run and download **HooliVox-Windows-VST3** (or Mac).
4. Unzip and copy `HooliVox.vst3` to `C:\Program Files\Common Files\VST3\`
   (Mac: `/Library/Audio/Plug-Ins/VST3/`).
5. In FL Studio: **Options → Manage plugins → Find plugins**, then star HooliVox so it shows in your effects list.

### Building locally instead
Windows: install Visual Studio 2022 (with "Desktop development with C++") and CMake, then in this folder:
```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
JUCE is downloaded automatically. The plugin lands in `build/HooliVox_artefacts/Release/VST3/`.

## Notes
- The auto-tune adds roughly 12–15 ms of delay while it's on. If you're tracking live and it feels late, record with it off, then turn it on for mixing.
- The artist presets are a starting point for the *style* (tune speed, tone, space). The rest of that sound comes from the voice, the beat, and the performance.
- Built with JUCE (GPLv3 / JUCE licence). For personal use you're fine. To sell it, you'd need a JUCE commercial licence or a GPL release.
