# Kantus DSP spec

The contract for everything in `src/dsp/`. Claude owns this file. Workers code to it and never edit it. They may make a test stricter, never looser. When a number here can't be met, stop and report the measured numbers.

Reference: "DSP for Vibecoders" (`c:\Users\Xharv\Projects\dsp-for-vibecoders\README.md`, MIT per its author). Adapted code carries `// Adapted from DSP for Vibecoders (github.com/georgi/dsp-for-vibecoders), MIT`.

## 1. Audio-thread rules (every processor)

- No allocation, lock, log, file access or `std::function` creation on the audio thread. Size every buffer in `prepare`/`initialise` for the largest block and for 192 kHz.
- Every coefficient, time and length comes from the sample rate: a time in ms or a frequency in Hz, converted in `prepare`. Never use a constant counted in samples. One-pole: `a = 1 - exp(-1 / (tau * fs))`. Low-pass from Hz: `a = 1 - exp(-2*pi*fc / fs)`.
- A zero-sample block returns at once and changes no state: no clock, phase, smoother or counter moves.
- `ScopedNoDenormals` at every entry point (already in place; keep it).
- Report the real latency to Tracktion, and keep it constant across modes and bypass.

## 2. Level

- **Unity at neutral.** At neutral settings, output equals input within ±0.05 dB. Neutral means: drive 0; mix 0 or wet off; EQ gains 0 with the filters off; trim 0 dB; dynamics thresholds above the signal.
- **No hidden soft clippers.** Remove the output `tanh(x * 0.92)` from the instrument (`StarterInstrumentPlugin`) and from `QuickSamplerPlugin`. The master limiter is the only safety stage. Sample-for-sample, an instrument at velocity 127 plays a 0 dBFS sample at 0 dBFS, within ±0.05 dB.
- **Drive law, for every waveshaper** (the Studio Drive tube, tape and console modes, the instrument drive, the Studio Filter drive):

  `y = T(g) * f(g*x) / (g * f'(0))`, where `g = G*d` and `T(g) = (1 + g²)^(1/4)`

  The shaper alone has a small-signal slope of 1. As d → 0, g → 0 and `f(g*x) / (g*f'(0))` → x for every input level, so the law reaches identity continuously: drive 0.001 is within ±0.05 dB of bypass even at 0 dBFS. (Revised 2026-12-08: the first version had g = 1 + G'd, so g(0) = 1 and drive 0+ was already `tanh(x)`, -0.67 dB at -6 dBFS.) `T(g)` is the makeup trim: T(0) = 1, and once g passes 1 it is close to sqrt(g), +10·log10(g) dB, half the peak loss, so quiet parts grow a little and peaks drop a little as drive rises. Write T as `sqrt(sqrt(1 + g*g))`, never `pow`. Compute with g floored at 1e-6; drive exactly 0 is a bypass reached through the 10 ms gate (section 3). Every `f` is monotonic, bounded and C1. G keeps each stage's old gain at full drive.

  | Stage | G (g at d = 1) | f(u) | ADAA1 antiderivative F(u) |
  |---|---|---|---|
  | Tube | 8.5 | `tanh(u + b) - tanh(b)`, b = 0.14d; f'(0) = sech²(b) | `lncosh(u + b) - u*tanh(b)` |
  | Tape | 5.5 | `u / sqrt(1 + u²)` (replaces the curve that folds back) | `u² / (1 + sqrt(1 + u²))`, which is `sqrt(1 + u²) - 1` without the cancellation |
  | Console | 3.4 | `u - k*u³` up to u_t = 1/sqrt(3k), then flat at ±(2/3)·u_t; k = 0.12 | `u²/2 - k*u⁴/4` inside; linear beyond |
  | Instrument drive | 5.5 | `tanh(u)` | `lncosh(u)` |
  | Filter drive | 4.5 | `tanh(u)` | `lncosh(u)` |

  Write `lncosh(x) = |x| + log1p(exp(-2|x|)) - ln 2`; never `log(cosh(x))`. ADAA1 falls back to `f(mid)` when |Δu| < 1e-5, and its arithmetic runs in double.
- **Bitcrush** is exempt from the drive law. Its hold time is in seconds: `(1 + 14d) / 48000` s, times fs. When the hold engages (over 1.25 samples), it takes the current sample at once; holding the value left from the last time it ran was a step of up to the signal's full swing (revised 2026-12-08).
- **Oversampling.** Studio Drive runs at 8× with `juce::dsp::Oversampling` (half-band FIR equiripple, max quality, `useIntegerLatency = true`). It runs in every mode and at every setting, so the latency never changes. 8×, not 4× (revised 2026-12-08): at drive 1.0 the tube mode folds a 15 kHz sine back to 3 kHz at -66.7 dBFS at 4× and -88.6 dBFS at 8×, simulated with ADAA1 before the change; ADAA2 at 4× was the other option, but for `tanh` it needs a dilogarithm every sample. Bitcrush runs at the base rate on the same delayed path. The dry path for Mix is delayed by the same whole number of samples. The instrument drive and the filter drive use ADAA1 at the base rate.
- **DC blocker** after each drive stage: `y = x - x1 + R*y1`, `R = exp(-2*pi*7 / fs)`. It is linear: no reset when the input is exactly zero.
- **Instrument Space echo:** taps at 59.2 ms (left) and 87.0 ms (right), and the tap low-pass at 3.3 kHz, all from fs. The buffer covers 87 ms at 192 kHz.
- **Additive partials** (electric piano and the other built-in synths): each partial's gain is `clamp((0.45*fs - f) / (0.05*fs), 0, 1)`, so a partial fades out before it can alias.
- **PolyBLEP:** a saw is `naive - polyBlep(t)`. A square or pulse of width w is `naive + polyBlep(t) - polyBlep(frac(t - w + 1))`, using the shared helper (`renderLayerBOsc` already does it right). Fix `funkyClav`, `junoBrass` and `brassSection`, including brass's missing falling edge.

## 3. Smoothing and switching

- Every continuous parameter gets per-sample one-pole smoothing, with exactly one smoothing stage. The time constants:
  - gain, mix, width and drive: 10 ms;
  - cutoff: 20 ms, smoothed in octaves;
  - delay time and reverb size: 50 ms, or the tape's existing glide, done once.
- Smoothers jump straight to the target in `prepare` and on reset, so nothing glides when playback starts.
- **Branch gates.** Wherever a threshold switches a stage in or out, either the stage runs all the time, or the switch crossfades linearly over 10 ms. The gates to cover:
  - the instrument's post-shaping and 17.9 kHz filter gates;
  - every drive's on/off gate;
  - reverb mode changes (old and new paths run through a 20 ms crossfade on the smoothstep curve, and the incoming path, which starts empty, takes its input through the same 20 ms smoothstep fade-in; revised 2026-12-08: without the fade-in the input's abrupt start was echoed after the crossfade, at -56.1 dBFS);
  - limiter bypass.
- **Channel EQ:** each band is a Cytomic (Andrew Simper) trapezoidal SVF: `g = tan(pi f / fs)`, `k = 1/Q`, output `m0 v0 + m1 v1 + m2 v2` (revised 2026-12-08, replacing the RBJ biquads; the magnitudes match them within 0.05 dB). Frequency, gain and Q glide per sample. The coefficients are recomputed on a fixed 16-sample grid that runs on across blocks, and each new set is reached by a linear ramp over those 16 samples, so the output doesn't depend on where blocks split. When no glide is moving and no ramp is running, the rest of the block runs in one pass. The UI curve still evaluates the RBJ magnitudes.

## 4. Voices

- **Fade shape** for steals and chokes: the fade position falls linearly, and the gain follows smoothstep `t²(3 - 2t)`, so its slope is zero at both ends and the fade has no slope corner (revised 2026-12-08). T5 reads a full-scale tone choked this way at -71.7 dBFS. The choking note in that test plays at -48.2 dB, like the steal test's 65th note, because a full-level tone.wav onset is the content's own transient (-48.7 dBFS), not a click.
- **Steal:** the stolen voice fades out over 5 ms (3 to 8 ms allowed) alongside the new note. Keep spare voice slots for the fades.
- **Choke** (`off_by` groups, `note_polyphony`, drum-machine pad siblings): the smoothstep fade, 5 ms unless the content says otherwise. An `off_by` choke keeps its region's `off_mode` time: fast 5 ms, normal 40 ms, an SF2 exclusive class 8 ms (revised 2026-12-08: a library's `off_mode=normal` asks for a gentler cut). `KitPadFilterPlugin` sends a choke (CC 119 = 127), not All Sound Off. CC120, All Sound Off and panic stay hard clears.
- **`note_polyphony`** counts only the voices started before this note-on (`age <= ageBeforeNote`), so it spares the other layers of the same note-on.
- **Plain `cutoff_onccN`** without an ARIA `var`: apply it at the CC's default (`set_ccN`, else 0) instead of bypassing the filter.
- **Idle point:** after its last voice stops, the instrument runs its post chain for a tail: 50 ms, or with Space on, until the echo loop has fallen 120 dB (each pass scales it by the feedback and takes at most 87 ms). The tail counts per sample and the instrument goes idle on the exact sample it ends, so the cut never depends on block boundaries (T2). Idle resets the drive history and the master filter, and outputs exact zeros. (Revised 2026-12-08: the idle check ran per segment, and Space cut off after a fixed 1.1 s, near -40 dB.)
- **Event capacity:** the instrument and the MIDI FX reserve 4096 events in `prepare`. When a buffer fills, note-offs go first and a note-off is never dropped. Every event keeps its exact sample position.

## 5. Dynamics

- **Master limiter:** min-hold over the lookahead window, then a moving average of the same length. Audio is delayed by exactly that length. Release is a one-pole after the average, applied only while the gain rises. The output never passes the ceiling, and the gain never steps.
- **True peak:** a 4× windowed-sinc interpolator (48 taps, Kaiser β = 8, built in `prepare`), used for detection only. Check: a sine at fs/4 with a 45° phase (sample peak -3.01 dB) reads 0 dBTP within ±0.3 dB. If that can't be met, remove the true-peak claim instead.
- **Limiter bypass** keeps the delay running and crossfades over 10 ms; the reported latency doesn't change.
- **Channel limiter:** a one-pole attack at the preset's time (at least 0.1 ms) instead of an instant one. It is not a safety stage; T4 reports its overshoot.
- **Channel compressor detector:** the smooth decoupled peak detector on the gain reduction in dB (Giannoulis, Massberg and Reiss 2012). A release one-pole that never falls below the target, then an attack one-pole on that held value. Settled, the gain reduction equals the static curve, so T4 measures the curve and not a detector offset. Both stages snap to the target within 1e-4 dB.

## 6. Reverb, delay, modulation, tempo

- **Reverb:** delay lengths and diffusers glide per sample over 50 ms with cubic Hermite reads, and every read index wraps by mask. (2026-12-08: the Shimmer octaver's read could land exactly on the buffer end after rounding and read past it, which made Shimmer render differently run to run.) The IR counts as ready only once the convolution holds more than its one-sample default (`getCurrentIRSize() > 1`), read on the audio thread. Headless renders wait up to 2 s for it: the test harness calls `waitForImpulseResponse`, and an offline render (export, freeze, analysis) waits inside `initialise` while the Edit's render status is held, since that status frees the live playback context. Switching to IR mode at run time issues the load from the audio thread, which is allowed because JUCE's file load only pushes a fixed-size command to its background queue (`juce_Convolution.cpp:894`, `:921`), then crossfades it in once ready. The convolution latency is 0 with JUCE's default engine, and the plugin reports it.
- **Tape delay:** one smoothing stage, per sample.
- **Tempo:** read it per block at the block's own edit time, through a `tempo::Sequence::Position` the plugin creates on the message thread (`createPosition (edit.tempoSequence)`, then `set (fc.editTime.getStart())` and `getTempo()`), as Tracktion's own LFO and step modifiers do. No timer or playhead snapshot: an offline bounce doesn't move the transport, so tempo changes would be lost. (Revised 2026-12-08: the audit called the per-block read a data race, but this Tracktion swaps the sequence under the audio-callback lock, `tracktion_TempoSequence.cpp:589-594`, and `Position::set` clamps its index.)
- **LFO modulator:** sends CCs on a fixed time grid of 1.33 ms anchored to the song position, skipping repeated values, so the stream doesn't depend on the block size. Its phase follows the edit's beat position while playing, so a tempo change bends the rate without a jump; while stopped it follows the plugin's own sample clock.

## 7. Tests: `src/tests/DspContractSelfTests.cpp`, suite `dsp-contract`

One harness reuses `PerfDspSelfTests`' render helpers and `RtAllocationProbe`. Every check prints its raw numbers. Each processor runs at 44.1, 48 and 96 kHz.

| Test | Pass when | Guard |
|---|---|---|
| T1 Unity | ±0.05 dB at neutral; nothing clips below +24 dBFS. The master limiter is measured at -6 dBFS. An instrument at velocity 127 plays a 0 dBFS sample at 0 dB ±0.05, and a +12 dBFS four-voice sum is not clipped. Studio Drive is measured at 1 kHz with its filters open. | Drive 0.001 as well as 0. |
| T2 Block size | One block against random prime blocks (1, 3, 7, 13 … 257): difference ≤ -120 dBFS. The reverb FDN alone is allowed -100 dBFS. | Parameters automated mid-stream; the wet signal must not be silent. |
| T3 Silence and impulse | 10 s of silence, then a full-scale impulse: no NaN or Inf; silence costs under 1.2× the CPU of steady signal; no allocation. A live switch 48 → 96 → 44.1 kHz; zero-sample and double-size blocks. | The tail must decay below -100 dBFS, not be gated to zero. Measured in 1 ms windows: any non-zero window below -100 dBFS counts as crossing (at 96 kHz a filter tail can drop more than 40 dB in one window), and a gate is the tail's last non-zero window sitting above -140 dBFS with exact zero after it. Exact-zero gaps that more signal follows are the silence between a feedback effect's echoes, not a gate. |
| T4 Level sweep | 1 kHz bursts from -60 to +18 dBFS in 3 dB steps, each settled ≥ 5 time constants, within ±0.2 dB of the intended curve (channel dynamics, master limiter). A left-only impulse checks the stereo link. | The fixed grid includes +18 dBFS. |
| T5 Clicks | 440 Hz sine, then an 8th-order Butterworth 2 kHz high-pass (revised 2026-12-08: a 4th-order one let the test tone through at -55 to -59 dBFS). Smooth sweeps and bypass crossfades stay ≤ -60 dBFS; steal and choke fades ≤ -50 dBFS. Sweep across every gate in section 3. Bitcrush makes high-frequency content by design, so its sweeps pass when the peak around the change is no more than 1 dB above its settled output (and never need to be below -60 dBFS). | Step jumps and 20 ms sweeps, not only slow ramps. |
| T6 Aliasing | A 15 kHz sine at -1 dBFS through each drive mode (Bitcrush exempt) at 48 kHz: every component that isn't a harmonic is ≤ -70 dBFS. MIDI note 96 on every built-in synth's oscillator core (`setOscillatorCoreTest`: envelope held at 1, filters and noise off; layer B, LFO and detune off): rendered at 48 and at 192 kHz, the 48 kHz spectrum exceeds the 192 kHz one by no more than -35 dB under the fundamental anywhere from 20 Hz to 16 kHz. The drum kit has no pitched core and is skipped. | At drive 0.28, 0.65 and 1.0, the 15 kHz fundamental stays within ±1.5 dB of the 1 kHz fundamental through the same setting. The synth limit still fails a naive saw (-24 dB) and an inverted BLEP (-18.5 dB). |

Keep the `tests::count…` performance counters counting the hot-path calls. Where this spec changes a count, update the expected value in `PerfDspSelfTests` and say why in the commit.

**Why the synth limit is -35 dB, not -70 (2026-12-08).** A two-sample PolyBLEP can't reach -70 dB at note 96: a correct PolyBLEP saw there aliases at -41 dB under the fundamental below 16 kHz and -30 dB over the full band (simulated 2026-12-08). Comparing against a 192 kHz render separates the aliases from the harmonics, and the 16 kHz cut keeps the measurement off the band edge. Reaching -70 needs minBLEP or oversampled oscillators. Doc decided on 2026-12-08 to keep PolyBLEP: the presets' own filters cut most of the residue, and the upgrade would cost CPU and re-voice every synth preset.
