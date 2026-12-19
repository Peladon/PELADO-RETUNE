# RE-TUNE
**A low-tuning VST3 pitch transposer for Windows by UNDER MUSIC AUDIO.**

RE-TUNE is an original JUCE-based project for the user's personal use on a Windows computer. It is not being developed for commercial release or public distribution. It is independently developed and is not affiliated with or a copy of PolyChrome DSP or HyperTune.

## Current engineering prototype

- Transpose range: **-12 to +12 semitones**, in one-semitone steps.
- Dry/wet blend and input/output gain.
- Focus Drive, gate threshold/amount and basic pickup-noise attenuation.
- JUCE parameter-state recall.
- Windows x64 VST3 build through GitHub Actions.
- Current interface is provisional. The final visual design is based on the original HyperTune pedal layout, with a black enclosure, red lettering/indicators and a silver metal frame.

## Audio-engine status

The current pitch engine is an experimental, low-CPU dual-head time-domain shifter with a 20 ms modulation window. It has **not** yet passed listening tests or objective measurements for pitch accuracy, latency, CPU use, chord quality or transient preservation. The shorter window is an experiment, not a confirmed quality improvement.

The next DSP milestone is a controlled comparison of candidate engines and window sizes using:
- Sustained single notes across the guitar range.
- Low-register notes and bass fundamentals.
- Clean and distorted power chords and full chords.
- Palm mutes, pick attacks and fast note changes.
- Pitch accuracy, unwanted sidebands/modulation, transient smearing and stereo alignment.
- Added algorithmic latency and real-time CPU load at 44.1 kHz and 48 kHz.

Sound quality is the primary acceptance criterion. Latency and CPU optimisations must not make the transpose audibly worse. No claim of zero latency or commercial-equivalent quality is made until measured and verified.

## Build on Windows

Requirements: Visual Studio 2022 with Desktop development with C++, CMake, Git and an internet connection for JUCE FetchContent.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target RE_TUNE_VST3
```

The VST3 output is generated under:
`build/RE_TUNE_artefacts/Release/VST3/`

GitHub Actions builds the Windows VST3 on pushes to the configured branch and stores it as an Actions artifact.

## Host

Designed as a VST3 effect for Fender Studio Pro and compatible 64-bit VST3 hosts.
