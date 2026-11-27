# dsp
I attempt to learn how to make plugins for Ableton!

Audio effects in C++ for Ableton (VST3 / AU via JUCE).

## Setup

```bash
git submodule update --init --recursive
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Release builds install **DspGain**, **DspGatedReverb**, and **DspHumSuppress** (AU + VST3 + Standalone) to your user plugin folders. Rescan plugins in Ableton Preferences > Plug-Ins.

**DspHandControl** is a standalone webcam → MIDI CC app (not a Live plugin). Build it with:

```bash
cmake --build build --target DspHandControl
```

The app is at `build/plugin/hand-control/DspHandControl_artefacts/<Config>/DspHandControl.app`. It creates a virtual MIDI port named **DspHandControl**. In Ableton: Preferences > MIDI, enable that input for **Remote**, then MIDI Map:

- Open palm: CC 20 X, CC 21 Y (live follow)
- Puck 1 grab: CC 22 X, CC 23 Y
- Puck 2 grab (optional): CC 24 X, CC 25 Y

Only the active gesture's pair is sent. The other pair holds, so you can map Open X to one effect and a puck to another. Enable **Puck 2** for a second grab handle. The on-screen box is the interactive range; its edges are MIDI 0 and 127. Puck CCs move only when you grab that marker (open palm near it, then close your fist).

**Chord mode** turns the app into a two-hand chord player that sends MIDI notes, not CCs. Enable that input for **Track** in Ableton and arm an instrument track. The range box splits in two, with the wheel taking the larger left part:

- Left: a 12-segment pitch class wheel (C at the top, chromatic, clockwise). The hand there picks the root. The centre hub is silent.
- Right: a strip of qualities (maj, min, 7, dim, top to bottom). The hand there picks the quality.

The chord plays while both hands are in a segment and retriggers when either one changes. It releases when a hand leaves its area or is lost for a few frames. Chords are close-voiced in root position on the selected Channel. **Octave** sets the root's octave (3 = C3, MIDI 60). The open-palm and puck CCs are paused while chord mode is on. Raise **Range** for a bigger wheel and strip.

## Layout

- `include/dsp/` — host-agnostic DSP (`Effect`, `GainEffect`, `GatedReverbEffect`, `HumSuppressorEffect`, …)
- `plugin/` — JUCE wrappers (`DspGain`, `DspGatedReverb`, `DspHumSuppress`) and standalone **DspHandControl**

Shelved experiment: harmonizer code in `include/dsp/effects/HarmonizerEffect.hpp`, `include/dsp/PitchShifter.hpp`, and `plugin/harmonizer/` (not built).
- `JUCE/` — git submodule
