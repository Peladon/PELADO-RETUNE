# RE-TUNE
**A lightweight VST3 pitch-down effect for Windows, developed by Peladon Audio.**

RE-TUNE is an original JUCE-based project inspired by the feature category of modern metal transposers. It is not affiliated with or a copy of PolyChrome DSP or HyperTune.

## Current prototype (0.1.0)
- Pitch-down control: 0 to -36 semitones
- Dry/wet blend
- Focus Drive saturation
- Fast envelope gate (Threshold + Gate Amount)
- Basic pickup-noise attenuation control
- Input and output gain
- JUCE parameter state recall
- Dark metal / red-accent interface
- Windows x64 VST3 build through GitHub Actions

## Important audio note
This first prototype uses a lightweight dual-tap delay pitch shifter. It is a functional engineering starting point, not yet equivalent to a commercial high-quality polyphonic pitch-shifting engine. Extreme intervals can produce modulation/granular artifacts and the current algorithm adds a short processing window. Pickup Denoise is a simple level-dependent attenuation, not advanced spectral denoising or hum cancellation. These areas require listening tests and iterative DSP work before calling the plugin production-ready.

## Build on Windows
Requirements: Visual Studio 2022 with Desktop development with C++, CMake, Git and an internet connection for JUCE FetchContent.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target RE_TUNE_VST3
```

The VST3 output is generated under:
`build/RE_TUNE_artefacts/Release/VST3/`

GitHub Actions builds the Windows VST3 on every push to main and stores it as an Actions artifact.

## Host
Designed as a VST3 effect for Fender Studio Pro / compatible 64-bit VST3 hosts.
