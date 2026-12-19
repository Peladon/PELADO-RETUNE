# RE-TUNE DSP validation plan

## Objective

Select a polyphonic guitar pitch-shifting engine for the user's personal Windows computer. Preserve musical quality while keeping added latency and CPU use low. This is a personal-use project, not a commercial release or public distribution. Acceptance is based on measured audio, not on nominal window length or marketing claims.

## Candidate paths

1. Existing dual-head time-domain prototype.
2. Signalsmith Stretch (MIT-licensed public C++ library), tested at several manually configured block sizes and hop intervals.
3. Signalsmith Compose or another suitable commercial engine as a personal-use evaluation candidate, subject to the access and usage conditions that actually apply.

Signalsmith Stretch is a block-based spectral pitch/time processor. Its public API exposes separate input and output latency values. For a symmetric STFT window, the source sets both window offsets to the midpoint, so the nominal algorithmic latency is one configured block in total. The split-computation option adds one interval to output latency while spreading computation over time. The STFT supports arbitrary block lengths and zero-pads to a fast FFT size; block lengths do not have to be powers of two.

At 44.1 kHz, useful initial block-size candidates are:
- 15 ms: about 662 samples
- 20 ms: 882 samples
- 25 ms: about 1103 samples
- 30 ms: 1323 samples
- 40 ms: 1764 samples
- 50 ms: about 2205 samples
- 60 ms: 2646 samples

At 48 kHz, repeat the tests using the equivalent durations in samples. Start with an interval near one quarter of the block, then test smaller intervals only if CPU scheduling or transient continuity requires it. Measure inputLatency() and outputLatency() separately for every configuration. Also test symmetric and modestly asymmetric windows: the underlying STFT exposes an asymmetry setting which can move the analysis/synthesis window peaks and therefore alter latency. Any latency reduction from asymmetry must be checked for frequency-response and transient damage.

The values above are test points, not guaranteed latency or quality results. Real plugin/host latency must be measured end-to-end.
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


## Executable first-stage probe

A separate Windows command-line harness now lives in `prototype/stretch_probe/`. It downloads Signalsmith Stretch and its Linear dependency through CMake FetchContent, generates deterministic synthetic guitar-like test passages, processes them in 128-sample chunks, writes a stereo 32-bit-float WAV and reports input/output algorithmic latency plus an offline processing-time estimate.

Build and run instructions are in `prototype/stretch_probe/README.md`. This harness does not change or replace the RE-TUNE VST3 DSP. Its synthetic plucks/chord/palm-mute passages are only a repeatable first filter; real guitar DI tests and listening remain required. The initial CI workflow is `.github/workflows/stretch-probe.yml`.

The first test matrix should compare 15, 20, 25, 30, 40 and 60 ms blocks at -12 and +12 semitones, with split computation both off and on. Use the same sample rate, input material and loudness-matched output when comparing runs.

## Signalsmith Stretch asymmetry experiment (2026-12-19)

A 64-case Windows CI sweep tested 44.1 and 48 kHz, block lengths of 60/80/100/120 ms, transpose -12/+12, and STFT window asymmetry 0/0.25/0.5/0.75. The test-only accessor was injected into the fetched Signalsmith Stretch source during CMake configuration; it is not part of the VST3 and does not modify the upstream dependency in the repository.

Workflow run: 50497464208, commit `b17309380b16355f35a56a0c4341213a35667a50`. The probe compiled and all 64 renders completed. Benchmark artifact: `RE-TUNE-Stretch-Benchmark` (ID 17313069627).

Results:
- Symmetric windows report algorithmic latency equal to the configured block duration (60-120 ms).
- Asymmetry reduces reported latency substantially. At 0.25, tested latency was about 45-90 ms; at 0.5, about 30-60 ms; at 0.75, about 15-30 ms.
- The latency reduction came with inconsistent and often severe pitch errors. Across the tested matrix, downward octave shifts showed errors ranging from roughly -144 to +67 cents depending on sample rate, block size and asymmetry. Upward shifts also had errors that frequently exceeded 10 cents.
- At 48 kHz, 60 ms / asymmetry 0.75 reached about 15 ms reported latency, but the -12 semitone Low E2 test was approximately -144 cents off. This is an unequivocal rejection.
- The offline processing-time estimate was generally around 1.4-2.1% of one core. This is not a real-time DAW CPU measurement and does not compensate for the pitch-accuracy failures.

Decision: do not integrate this Signalsmith Stretch configuration into the plugin. No tested combination passed the pitch-accuracy requirement in both transpose directions, and the asymmetry parameter is not a safe latency shortcut for this application. Keep the probe and results as a rejected comparison, not as the selected DSP engine. The next investigation should compare a different low-latency polyphonic pitch-shifting approach and validate low-register -12/+12 behavior before optimizing latency.

The RE-TUNE VST3 build workflow for the same commit also completed the VST3 build and uploaded artifact `RE-TUNE-Windows-VST3` (ID 17313193108). This confirms compilation only; the plugin DSP remains experimental and was not changed by the asymmetry test.

## Clean DI input requirement and bass validation (2026-12-19)

The intended RE-TUNE signal chain is explicitly clean instrument input into the plugin, followed by amp simulation, distortion and other nonlinear effects. Therefore DSP validation uses clean, unclipped guitar/bass DI-style waveforms with pluck transients and harmonic partials; no amplifier model, clipping, saturation or distortion is applied before either candidate shifter. This is the correct test condition for the product. Real recorded clean DI tracks and listening tests are still required before final selection.

Both independent probes now use matching clean guitar/bass passages. The shared test material covers guitar E2, A2, E power chord, open E and open G, repeated muted low-note attacks, plus bass B0 (5-string low B), E1, A1 and a B power chord. Both transpose directions (-12/+12 semitones) and 44.1/48 kHz are tested. The BACF probe checks nominal latency targets of 10 and 20 ms; the Signalsmith Stretch probe retains its block/asymmetry matrix. Bass B0 is important because a -12-semitone shift moves its fundamental to about 15.43 Hz, which stresses low-frequency tracking.

The first BACF guitar-only run (workflow 50498001634) compiled and completed successfully. It reported about 0.34-0.48% offline processing load on the hosted Windows runner, with nominal 10/20 ms settings reporting approximately 11/21 ms attack latency. Isolated-note frequency estimates were very close to target, but some open-chord component estimates differed by several cents and one Open G component by roughly 10-11 cents. These are preliminary synthetic-signal results only, not real-time CPU measurements and not proof of musical quality. The updated BACF run includes bass and must be evaluated separately.

The expanded clean-bass runs are tracked by workflows 50498381505 (BACF) and 50498384575 (Signalsmith Stretch). Do not integrate either candidate based on a successful build alone. Compare low-register pitch accuracy, chord note preservation, transient behavior, latency and real-time CPU under the same clean DI input.


## Separate VST3 products and first guitar-focused comparison (2026-12-19)

The Windows Release workflow now builds two separate VST3 bundles from the shared codebase:
- `RE-TUNE GUITAR.vst3`, manufacturer/product identity `Under Music Audio / RE-TUNE GUITAR`.
- `RE-TUNE BASS.vst3`, manufacturer/product identity `Under Music Audio / RE-TUNE BASS`.

Workflow run: 50498928612, commit `bfe801af4fffb0fccb0f29bdac2813934bdf8c3f`. Both build targets completed successfully and the uploaded artifact (ID 17314206436, 5,479,979 bytes) contains both x64 Windows VST3 bundles. This is a packaging/build milestone only. The BASS compile definition currently changes product identity; it does not yet select a bass-specific DSP implementation.

A closer inspection of the expanded BACF clean-DI benchmark (workflow 50498381505, artifact ID 17313688365) supports a guitar-first investigation:
- Isolated synthetic guitar E2 and A2 tests were extremely close to the expected frequencies at both 44.1 and 48 kHz, for -12 and +12 semitones.
- An independent FFT re-check of the rendered chord passages found most guitar chord components within a few cents, but some components in the octave-down open E/open G tests were around 10-14 cents off. Octave-up guitar chord components were generally closer, with several around 2-5 cents.
- The BACF probe's 10 ms latency target reported about 11 ms attack latency; the 20 ms target reported about 21 ms. The hosted-runner offline timing estimate was below 0.5% of one core, but is not a real-time DAW CPU result.
- The synthetic low-B bass power chord did not preserve its expected fundamentals reliably in the BACF render. Do not select BACF for BASS from the excellent isolated-note results alone.

Signalsmith Stretch's expanded clean-DI sweep (workflow 50498384575, artifact ID 17313519749) continued to show substantial and inconsistent pitch errors in both guitar and bass passages. Its tested configurations remain rejected for integration.

Decision for the next development stage: focus on the GUITAR profile first, using BACF only as a candidate for further validation, not as the chosen production engine. Add more clean guitar DI material and stronger polyphonic/transient measurements before integrating it. Keep the BASS plugin as a separate product target, but do not claim that it has a dedicated or validated bass engine yet. The current in-plugin dual-head shifter remains experimental and is not promoted to production status.


## BACF latency sweep and expanded chord analysis (2026-12-19)

The BACF latency sweep workflow (run 50500037318, commit `4d6958085d81b6b31059c90379398061788ef50c`) completed successfully for 44.1/48 kHz, nominal latency targets 0/5/10/15/20 ms and transpose -12/-5/0/+5/+12. The reported attack latency was approximately 1/6/11/16/21 ms respectively. These are library-reported algorithmic values, not end-to-end host/interface measurements. Offline runner timing remained below 0.5% of one core and is not a real-time CPU measurement.

The frequency-error measurements did not show a consistent improvement from increasing the configured latency. For the tested guitar chord components, the worst measured errors across the semitone sweep remained about 10-11 cents at -12 semitones, about 3-4 cents at -5, around 2-3 cents at +5 and around 5-6 cents at +12. The same -12 errors appeared across the latency settings. This means the latency control cannot be assumed to fix the current chord-tracking weakness.

The probe was then expanded to measure every fundamental in the synthetic E power, open E and open G chords, rather than only two selected notes. The expanded benchmark (workflow 50500522070, artifact ID 17314139242) confirms:
- E power chord components remained close to target, generally within about 1.5 cents.
- The octave-down open E G#3 component was about +12.6 to +13.4 cents off at 44.1/48 kHz.
- The octave-down open G chord had several components around 6-10 cents off.
- At +12 semitones, the open E G#3 component was about -6.3 to -6.7 cents off; open G components included errors around 5 cents.
- The open-chord weaknesses were consistent at nominal 10 and 20 ms, so simply increasing the configured latency did not resolve them.

Decision: BACF remains a plausible GUITAR research candidate because isolated notes and power chords are strong, but it is not accepted as the production engine. Open-chord note preservation at the octave extremes still fails the current quality target. Continue testing with richer chord metrics and real recorded clean DI; do not integrate BACF into the main plugin yet. The BASS decision remains separate and unresolved.


The expanded all-note analysis was also rerun across the complete 0/5/10/15/20 ms latency matrix (workflow 50500522118, artifact ID 17315135929). It confirms that the worst guitar chord component is consistently the G#3 string of the open E chord during octave-down processing: about +13.4 cents at 44.1 kHz and +12.6 cents at 48 kHz, essentially unchanged at every latency target. At +12 semitones this same component is about -6.3 to -6.7 cents. The 0 ms target reports about 1 ms internal latency, but it does not correct this chord error. The result reinforces that the current BACF limitation is note tracking/selection in a complex chord, not simply an insufficient latency setting.


## BACF algorithmic behavior and chord-onset limitation (2026-12-19)

A review of the upstream Q v1.6-beta.1 BACF Pitch Shifter reference clarifies an important distinction between the configured maximum latency and the time until a complex chord is actually transposed:
- The library reports `max_latency + 1 ms` as the maximum delay for an upward-shifted attack when no period is already available.
- With `max_latency = 0`, an upward attack is passed at its original pitch until the chord period is found; it is not instantly shifted from the first sample.
- The upstream reference gives an open E chord a common period of about 24.3 ms and an open G chord about 41 ms. It states that a wide open G shifted upward may not be matched until that period plus the match window, and may only be shifted from about 50 ms after the attack.
- For downward shifts, the attack itself is passed about 1 ms behind input, but the read position between attacks can lag by 14-20 ms on chords.
- The reference reports low average CPU use on an Apple M2 (14-17 ns/sample for its E-chord test at 48 kHz), but this is vendor hardware data, not a Windows/DAW measurement.
- The Q v1.6-beta.1 reference explicitly marks the BACF shifter API as new and unstable.

This explains why choosing a nominal 0 ms setting purely from the `latency()` report would be misleading for the product. The next probe should measure time-to-correct-pitch after the attack, separately from attack audibility and the library's maximum-latency accessor. The current frequency tests analyze settled portions of chords and do not yet measure that transition directly.

Reference: Q Audio DSP Library v1.6-beta.1, BACF Pitch Shifter documentation: https://cycfi.github.io/q/q/v1.6/reference/pitch_shifting/bacf_pitch_shifter.html


## Expanded semitone sweep and attack-lock measurement (2026-12-19)

The clean-DI guitar semitone sweep (workflow 50500887453, artifact ID 17315201395) completed successfully at 44.1 and 48 kHz, with a nominal 10 ms BACF latency setting and shifts -12, -7, -5, -1, 0, +1, +5, +7 and +12.

Steady-state results:
- The E power chord and Drop-D / low-B guitar power chords generally remained within roughly 1.5 cents in the tested windows.
- The open E chord's G#3 component was the most repeatable weak point: approximately +13.4 cents at -12 semitones, +6.3 to +6.7 cents at +12, and smaller but still measurable errors at +5/+7.
- The open G chord had additional component errors, most clearly around +/-5 cents at several transpositions.
- The strummed-open-G B2 FFT estimate showed large inconsistent errors in some 44.1 kHz cases but not the corresponding 48 kHz cases. This suggests the current single-peak FFT estimator can select the wrong spectral component during overlapping strummed notes; those isolated large values must not be treated as confirmed pitch-shifter errors until a multi-pitch/time-varying estimator or listening confirms them.
- At 0 semitones, the rendered output remains essentially unity/accurate, as expected.

The sweep confirms BACF is promising for power chords and near-unity shifts, but the current evidence is not strong enough to approve it across the full +/-12 range on open chords. The strummed-chord measurement method also needs improvement before final decisions.

A new analysis metric was added in commit `6bce32b6eeb7f641733c1d84f749332157f17ff4`: time from a clean E2 attack until the estimated output pitch remains within +/-20 cents for three consecutive 100 ms windows (5 ms hop). This is explicitly an analysis estimate, not the plugin's reported latency or an end-to-end real-time measurement. It will help distinguish audible attack passthrough from the time at which the pitch has actually settled.
