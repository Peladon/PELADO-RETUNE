# RE-TUNE DSP validation plan

## Objective

Select a polyphonic guitar pitch-shifting engine for the user's personal Windows computer. Preserve musical quality while keeping added latency and CPU use low. This is a personal-use project, not a commercial release or public distribution. Acceptance is based on measured audio, not on nominal window length or marketing claims.

## Candidate paths

1. Existing dual-head time-domain prototype.
2. Signalsmith Stretch (MIT-licensed public C++ library), tested at several manually configured block sizes and hop intervals.
3. Signalsmith Compose or another suitable commercial engine as a personal-use evaluation candidate, subject to the access and usage conditions that actually apply.

Signalsmith Stretch is a block-based spectral pitch/time processor. Its public API exposes inputLatency() and outputLatency(). With the current STFT implementation's centred analysis/synthesis offsets, a configured block length of N samples contributes N samples of algorithmic latency in total. This must still be measured in a host-like test because buffering and plugin block scheduling add further delay.

At 44.1 kHz, candidate block lengths correspond to:
- 20 ms: 882 samples
- 30 ms: 1323 samples
- 40 ms: 1764 samples
- 60 ms: 2646 samples
- 80 ms: 3528 samples
- 120 ms: 5292 samples

Do not assume the shortest block wins. Shorter windows reduce frequency resolution and may damage low notes, chord stability and tone.

## Test material

Generate deterministic test signals and use the same source files for every engine/configuration:
- Sine tones at guitar fundamentals from low E2 (82.41 Hz) through high-register notes.
- Harmonic-rich synthetic plucks with a sharp attack and decaying partials.
- Low E/A power chords and multi-note chords.
- Clean guitar DI recordings.
- High-gain distorted DI recordings.
- Palm-muted low notes and repeated fast attacks.
- Stereo dual-mono and polarity-sensitive checks.

Use transpose values -12, -7, -5, +5, +7 and +12 semitones, plus 0 as a unity/bypass reference. The user-facing range remains exactly -12 to +12 in one-semitone steps.

## Measurements

For each test, record:
- Fundamental-frequency error in cents after the attack settles.
- Pitch stability over time.
- Unwanted sideband/intermodulation energy and modulation artifacts.
- Attack delay and transient-smearing duration.
- RMS and peak level changes, with loudness-matched listening comparisons.
- Algorithmic latency in samples and milliseconds.
- Real-time CPU load and worst-case processing time at 44.1 and 48 kHz.
- Mono/stereo consistency and channel alignment.

Latency must be measured with an impulse/transient loopback or a deterministic correlation test. Report plugin algorithm latency separately from audio-interface buffer latency.

## Acceptance gates

A candidate is not accepted just because it compiles or has low CPU use.
1. No pitch errors or unstable octave jumps on sustained notes.
2. No objectionable metallic/granular modulation on distorted chords.
3. Pick attacks and palm mutes remain defined.
4. Low notes remain stable at -12 and +12 semitones.
5. CPU remains safely below real-time limits on the target Windows machine.
6. Latency is documented from measurements, not inferred from a parameter name.

If a lower-latency setting fails the audio-quality gates, reject it and use the longer setting or another engine.

## Commercial low-latency option

Signalsmith Compose is a proprietary spectral-processing framework. Its official product page advertises a polyphonic pitch shifter with a typical 5-10 ms latency range and specifically lists guitars, piano and multi-voice input. It also describes transient handling and complex-chord performance as target use cases. This makes it a strong candidate for a technical evaluation, but the public page does not establish the licensing price, redistribution terms, API access, supported host integration details or measured performance on our target machine. For this personal project, evaluate whether a trial, direct purchase or other permitted personal-use access is available. Do not spend time preparing redistribution or commercial licensing. Contact listed by the vendor: licensing@signalsmith-audio.co.uk.

Signalsmith Stretch remains the open-source comparison candidate under MIT. It is not interchangeable with Compose: Stretch is a general block-based pitch/time library, while Compose is the vendor's proprietary low-latency framework.

## Current status

The in-plugin dual-head shifter remains experimental. No candidate has yet passed the complete listening and measurement suite. The 20 ms window is provisional and must not be described as a validated improvement.
