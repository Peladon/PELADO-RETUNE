# RE-TUNE Signalsmith Stretch probe

This is a separate command-line experiment. It does not modify the RE-TUNE VST3 or replace its current DSP.

## Build (Windows, Visual Studio 2022)

From this directory:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

The first configure downloads Signalsmith Stretch and its Signalsmith Linear dependency.

## Run

```powershell
.\build\Release\retune_stretch_probe.exe 44100 20 -12 0 stretch_20ms_minus12.wav
```

Arguments: sample rate (44100 or 48000), block duration in ms (8-120), transpose (-12 to +12), split-computation flag (0 or 1), output WAV path.

The generated stereo 32-bit-float WAV contains low E2, A2, an E power chord, repeated low-note attacks, and silence. Both channels carry the same signal. The console reports the library's separate input/output latency and an offline CPU estimate.

Run several block durations (for example 15, 20, 25, 30, 40 and 60 ms) at both -12 and +12. Compare the WAVs at matched loudness. The CPU estimate is a preliminary offline measurement, not a substitute for measuring real-time CPU use inside Fender Studio Pro.

The probe uses fixed 128-sample chunks to resemble the current audio-interface buffer setting, but the generated WAV is not a real guitar recording. It is a deterministic first-stage test for pitch stability, transients and latency. Guitar DI listening tests remain mandatory.

## Important

- This is a test harness only, not a production plugin engine.
- The current RE-TUNE dual-head DSP remains unchanged.
- Do not interpret reported input + output latency as a measured host round-trip latency.
