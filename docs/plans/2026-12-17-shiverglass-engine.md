# Shiverglass Engine Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build the complete Shiverglass DSP engine (milestones 1–2 of the spec) as a framework-free C++20 library, plus a command-line render tool that turns a WAV + preset JSON into a processed WAV for listening.

**Architecture:** `engine/` is a static library with one public class `sg::Engine` driven by a plain `sg::Params` struct; each DSP block lives in its own header/source pair and is unit-tested alone. `render/` links the engine, reads/writes WAV and JSON. No iPlug2 here — the plugin wrapper is the next plan.

**Tech Stack:** C++20, CMake ≥ 3.24, doctest 2.4.11, dr_wav (dr_libs, pinned commit), nlohmann/json 3.11.3 — all via CMake `FetchContent` from GitHub. GCC/Clang on Linux; must also compile on MSVC (no GCC-only extensions).

**Spec:** `docs/specs/2026-12-17-shiverglass-design.md`

## Global Constraints

- Namespace `sg`; engine has zero dependencies outside the C++ standard library.
- Audio thread (`Engine::process`) must not allocate, lock, or do I/O; all memory allocated in `Engine::prepare`.
- Sample rates 44100–192000 Hz; any block size 1…N, including blocks larger than `maxBlock` (process in chunks).
- Splice 10–2000 ms; Delay 0–2000 ms; Sync values longer than 2000 ms are capped at 2000 ms.
- Pitch A/B −24…+24 semitones; Feedback 0–1 soft-limited (tanh) so 1.0 sustains without runaway.
- All continuous params smoothed ≈20 ms.
- Latency reported: 0.
- Never output NaN/Inf; flush denormals.
- Never use the names Crystallizer, Crystal Echoes, H3000, Eventide, Soundtoys in code, comments or output.
- Stutter and any randomness use a seeded RNG (`Engine::setSeed`); identical seed + input + params ⇒ identical output.

## Review Focus

1. **Sample-rate change mid-session** (`prepare` called again with a new rate): no crash, no stale buffer audio, tails cleared. → test in Task 12.
2. **Host block larger than `maxBlock` or of size 1**: output identical to processing in 64-sample blocks. → test in Task 12.
3. **Every parameter at its extreme at once** (Splice 10 ms, Pitch ±24, Feedback 1, Smear 1, Stutter 1, Freeze on, Vintage on): bounded output, no NaN, for 60 s. → test in Task 12.
4. **Tempo missing or ≤ 0 while Sync is on**: fall back to 120 BPM, no divide-by-zero. → test in Task 11.
5. **Pitch 0, Reverse off, Delay > 0, Smear 0**: behaves as a clean delay — an impulse comes back at exactly Delay (the forward voice at pitch 0 adds no delay) with no smearing or clicks. → test in Task 3.

---

## File Structure

```
shiverglass/
  CMakeLists.txt                      root: options, FetchContent, subdirs
  engine/CMakeLists.txt
  engine/include/sg/Params.h          Params struct + NoteValue enum + defaults
  engine/include/sg/Engine.h          public Engine class
  engine/src/Engine.cpp               orchestrates blocks, feedback loop
  engine/src/Smoother.h               one-pole parameter smoother
  engine/src/RingBuffer.h/.cpp        stereo circular buffer with Hermite read
  engine/src/PitchVoice.h/.cpp        two-head Hann-windowed reverse/pitch reader
  engine/src/DelayLine.h/.cpp         fractional delay (0–2 s)
  engine/src/Svf.h/.cpp               12 dB/oct state-variable HP/LP
  engine/src/Diffuser.h/.cpp          Smear allpass chain
  engine/src/Envelope.h/.cpp          envelope follower + onset detector
  engine/src/Stutter.h/.cpp           splice-boundary repeat logic
  engine/src/Swirl.h/.cpp             LFO autopan + pitch wobble
  engine/src/Vintage.h/.cpp           bit/sample-rate reduction + saturation
  engine/src/Sync.h/.cpp              noteToMs()
  tests/CMakeLists.txt
  tests/test_main.cpp                 doctest main
  tests/TestSignals.h                 sine(), impulse(), silence(), measureFreq(), maxJump(), rms(), hasNaN()
  tests/test_<block>.cpp              one per block (names in tasks)
  render/CMakeLists.txt
  render/main.cpp                     CLI
  render/PresetJson.h/.cpp            JSON <-> Params
  render/Wav.h/.cpp                   dr_wav wrapper
  render/ToneGen.h/.cpp               synthetic test sources (pluck, chord, drum loop)
  presets/dev/*.json                  listening-check presets (not the 40 factory ones)
```

## Shared Interfaces (defined in Task 1, used everywhere)

```cpp
namespace sg {
enum class NoteValue { Off, N1_64, N1_32T, N1_32, N1_16T, N1_32D, N1_16, N1_8T, N1_16D,
                       N1_8, N1_4T, N1_8D, N1_4, N1_2T, N1_4D, N1_2, N1_2D, Bar1 };
struct Params {
  float spliceMs = 250, delayMs = 0;
  NoteValue spliceSync = NoteValue::Off, delaySync = NoteValue::Off;
  bool  reverse = true;
  float pitchA = 12, pitchB = 7, blend = 0;   // blend 0 = all A, 1 = all B
  float feedback = 0.4f, smear = 0, swirl = 0, stutter = 0, bloomMs = 0, width = 0.7f;
  bool  freeze = false;
  float mix = 0.5f, lowCutHz = 20, highCutHz = 20000, gateDb = -80, duck = 0;
  bool  vintage = false;
  float outputDb = 0;
};
class Engine {
public:
  void prepare(double sampleRate, int maxBlock);   // allocates; resets
  void reset();                                     // clears all state, no alloc
  void setParams(const Params&);                    // targets; smoothed internally
  void setTempo(double bpm);                        // <= 0 ⇒ 120
  void setSeed(uint32_t);
  void process(float* left, float* right, int numSamples); // in-place; left may == right (mono)
};
}
```

---

### Task 1: Project scaffold, Params, Smoother, dry/wet Mix

**Files:** Create root/engine/tests `CMakeLists.txt`, `engine/include/sg/Params.h`, `engine/include/sg/Engine.h`, `engine/src/Engine.cpp`, `engine/src/Smoother.h`, `tests/test_main.cpp`, `tests/TestSignals.h`, `tests/test_engine_basic.cpp`, `.gitignore`

**Interfaces:** Produces `Params`, `NoteValue`, `Engine` (above); `Smoother{ void reset(float sr, float ms, float value); void setTarget(float); float next(); }`; test helpers `std::vector<float> sine(float hz, float sr, int n, float amp=0.5f)`, `impulse(int n, int at=0)`, `float measureFreq(const std::vector<float>&, float sr)` (zero-crossing with interpolation), `float maxJump(...)`, `float rms(...)`, `bool hasNaN(...)`.

- [ ] **Step 1:** `git init`; root CMake fetches doctest; `ctest` target `sg_tests`.
- [ ] **Step 2: Failing tests** in `test_engine_basic.cpp`:
  - `mix 0 is identity`: sine 440 Hz in, `mix=0`, after 50 ms output equals input within 1e-6.
  - `silence in gives silence out`: 2 s of zeros, defaults ⇒ every sample == 0.
  - `mono aliasing`: `process(buf, buf, n)` doesn't crash and gives finite output.
  - `smoother reaches target`: from 0 to 1 at 48 kHz/20 ms ⇒ > 0.99 after 100 ms.
- [ ] **Step 3:** Run `cmake -B build && cmake --build build && ctest --test-dir build` → FAIL.
- [ ] **Step 4:** Implement: Engine with smoothed equal-power Mix (`dry*cos(m·π/2) + wet*sin(m·π/2)`), wet = 0 for now, Output gain, denormal flush (`_mm_setcsr` FTZ/DAZ guarded by `#if defined(__SSE__)||defined(_M_X64)`).
- [ ] **Step 5:** Tests PASS. Commit `scaffold engine with mix and smoothing`.

### Task 2: RingBuffer + PitchVoice (reverse & pitch, click-free)

**Files:** Create `engine/src/RingBuffer.{h,cpp}`, `engine/src/PitchVoice.{h,cpp}`, `tests/test_pitchvoice.cpp`

**Interfaces:**
- `RingBuffer{ void allocate(int channels, int size); void clear(); void write(int ch, float x); float readHermite(int ch, double samplesAgo) const; int size() const; }` — write advances one shared head after all channels written via `advance()`.
- `PitchVoice{ void prepare(double sr); void reset(); float process(const RingBuffer&, int ch, float spliceSamples, float semitones, bool reverse); }` — two read heads, half-splice offset, Hann windows summing to 1.

Algorithm (not determined by tests): each head has phase `p∈[0,1)` advancing by `1/spliceSamples` per sample. With `r = 2^(st/12)`, read position (samples ago): forward `ago = 1 + |1−r|·spliceSamples·(r > 1 ? 1−p : p)`; reverse `ago = 1 + (1+r)·spliceSamples·p`. Window `w = sin²(π·p)`. Head 2 phase = p+0.5.

- [ ] **Step 1: Failing tests:**
  - `pitch +12 doubles frequency`: 220 Hz sine through voice, reverse off, splice 100 ms, 48 kHz ⇒ `measureFreq` 440 ± 1%.
  - `pitch -12 halves`: ⇒ 110 ± 1%.
  - `pitch 0 reverse reverses ramp`: input linear ramp up; output segments within a splice are decreasing (check mean slope < 0 over middle of window).
  - `no clicks`: 220 Hz sine, splices {10, 50, 250, 2000} ms, pitch {−24, 0, +7, +24} ⇒ `maxJump` < 0.1 (input amp 0.5).
- [ ] **Step 2:** Run → FAIL. **Step 3:** Implement. **Step 4:** PASS. **Step 5:** Commit `add click-free reverse pitch voice`.

### Task 3: Core loop — DelayLine, Svf filters, Feedback with soft limit

**Files:** Create `engine/src/DelayLine.{h,cpp}`, `engine/src/Svf.{h,cpp}`; modify `Engine.cpp`; test `tests/test_core_loop.cpp`

**Interfaces:** `DelayLine{ void allocate(int ch, int maxSamples); void clear(); float process(int ch, float x, float delaySamples); }`; `Svf{ void prepare(double sr); void reset(); float lowpass(float x, float hz); float highpass(float x, float hz); }` (Q = 0.707, TPT/Cytomic form). Engine loop per spec: `bufferIn = gatedInput + tanh(feedback * loopOut)`; voice A → DelayLine → HP(lowCut) → LP(highCut) → `loopOut`; wet = loopOut. (Stutter, Smear slots added later — leave them as pass-through call sites.)

- [ ] **Step 1: Failing tests:**
  - `clean delay (Review Focus 5)`: pitch 0, reverse off, splice 100 ms, delay 200 ms, feedback 0, mix 1 ⇒ impulse returns with peak at 200 ms ± 2 ms, and RMS outside ±20 ms of that point < 0.01.
  - `feedback repeats decay`: feedback 0.5 ⇒ second repeat peak between 0.35 and 0.65 of first.
  - `feedback 1 bounded`: pitch +12, feedback 1, 60 s of pink-ish noise burst then silence ⇒ max |out| ≤ 2.0, no NaN.
  - `high cut darkens`: white noise, highCut 1 kHz ⇒ energy above 4 kHz ≥ 20 dB below energy below 1 kHz (simple FFT or two Svf-based band measures).
- [ ] **Step 2–4:** FAIL → implement → PASS. **Step 5:** Commit `add delay, filters and soft-limited feedback loop`.

### Task 4: Render tool + Milestone 1 listening check

**Files:** Create `render/CMakeLists.txt`, `render/main.cpp`, `render/PresetJson.{h,cpp}`, `render/Wav.{h,cpp}`, `render/ToneGen.{h,cpp}`, `presets/dev/{octave_up,fifth_reverse,clean_delay,huge_feedback}.json`, `tests/test_preset_json.cpp`

**Interfaces:**
- `Params paramsFromJson(const nlohmann::json&)` — missing keys keep defaults; unknown keys ignored; keys = Params field names exactly; NoteValue as strings `"off","1/64",…,"1/8T","1/8D",…,"1bar"`.
- `nlohmann::json paramsToJson(const Params&)`.
- CLI: `sg_render --in <wav|tone:pluck|tone:chord|tone:drums> --preset <json> --out <wav> [--bpm 120] [--seed 1] [--tail-sec 6]`. Output is 24-bit stereo WAV at input sample rate (tones: 48 kHz).
- `ToneGen`: `pluck` (Karplus-Strong guitar-ish notes, 8 s), `chord` (3 sustained saw notes), `drums` (kick/snare/hat loop 120 BPM).

- [ ] **Step 1: Failing tests:** `json round trip` (all fields survive `toJson→fromJson`); `missing keys use defaults`; `bad NoteValue string throws std::invalid_argument`.
- [ ] **Step 2–4:** FAIL → implement → PASS.
- [ ] **Step 5:** Render each dev preset × {pluck, chord, drums} into `renders/m1/` (gitignored). Verify files exist, non-silent, no clipping above 0 dBFS.
- [ ] **Step 6:** Commit `add render tool and dev presets`.
- [ ] **Step 7: CHECKPOINT — owner listens.** Send the renders; collect feedback before Task 5. Fix sound issues found here first.

### Task 5: Voice B, Blend, Width

**Files:** modify `Engine.cpp`; test `tests/test_voices.cpp`

Voice B = second `PitchVoice` per channel reading the same buffer. Equal-power blend. Width: mid/side — `wetL = A_L·gA·panL(A) + B_L·gB·panL(B)` where at width 1 A is hard left and B hard right, at width 0 both centered; plus L/R splice offset = `width × 3%` of splice on right channel.

- [ ] **Step 1: Failing tests:** `blend 0 has no voice B` (pitchA 0, pitchB +12, 220 Hz in ⇒ measured 220 Hz); `blend 1 is voice B` (⇒ 440 Hz); `width 1 separates` (blend 0.5: left channel dominant freq = A's, right = B's); `width 0 is mono` (L == R within 1e-5).
- [ ] **Step 2–5:** FAIL → implement → PASS → commit `add second voice, blend and width`.

### Task 6: Smear diffuser

**Files:** Create `engine/src/Diffuser.{h,cpp}`; test `tests/test_diffuser.cpp`

`Diffuser{ void prepare(double sr); void reset(); float process(int ch, float x, float amount); }` — 8 Schroeder allpasses, delays (ms at 48k, scale by sr) {4.77, 3.59, 12.73, 9.31, 17.1, 23.3, 29.9, 37.1}, right channel delays ×1.07; amount sets `stages = 1 + round(7·amount)` crossfaded and `g = 0.5 + 0.2·amount`; amount 0 ⇒ exact passthrough.

- [ ] **Step 1: Failing tests:** `amount 0 passthrough` (bit-identical); `amount 1 spreads impulse` (energy spread over > 50 ms: fewer than 10% of energy in first 1 ms); `allpass preserves energy` (total energy ratio 0.9–1.1 over 2 s).
- [ ] **Step 2–5:** FAIL → implement, insert in loop after Stutter slot → PASS → commit `add smear diffuser`.

### Task 7: Envelope, Gate, Duck, Bloom

**Files:** Create `engine/src/Envelope.{h,cpp}`; test `tests/test_dynamics.cpp`

`Envelope{ void prepare(double sr); float process(float absInput); bool onset() const; }` — attack 1 ms, release 80 ms; onset = envelope crosses −40 dBFS upward after ≥150 ms below it (re-arm rule from spec). Gate: writes input to buffer only while env > gateDb (hold 50 ms, release 20 ms ramp). Duck: `wet *= 1 - duck·clamp(envLinear·4, 0, 1)` with its own 200 ms release. Bloom: on onset, wet gain ramps 0→1 linearly over `bloomMs` (0 ⇒ always 1).

- [ ] **Step 1: Failing tests:** `gate blocks quiet input` (−60 dB sine, gate −40 ⇒ wet RMS < −90 dB); `gate passes loud input`; `duck lowers wet while playing` (duck 1: wet during input ≥ 12 dB lower than 300 ms after input stops); `bloom swells` (bloom 1000 ms: wet RMS in first 100 ms after onset < 20% of RMS at 900–1000 ms); `bloom no pump on legato` (notes every 100 ms for 2 s, bloom 500 ms ⇒ only 1 onset detected).
- [ ] **Step 2–5:** FAIL → implement → PASS → commit `add gate, duck and bloom`.

### Task 8: Swirl

**Files:** Create `engine/src/Swirl.{h,cpp}`; test `tests/test_swirl.cpp`

`Swirl{ void prepare(double sr); void reset(); struct Out{ float panL, panR, centsOffset; }; Out next(float amount); }` — sine LFO, rate `0.1 + 0.9·amount` Hz, pan rotation depth = amount, pitch wobble ±15·amount cents applied to both voices (A +, B − for spread).

- [ ] **Step 1: Failing tests:** `amount 0 is neutral` (pan 1/1 equal-power center, cents 0 always); `amount 1 rotates` (over 10 s left/right RMS ratio swings > 6 dB); `wobble bounded` (|cents| ≤ 15).
- [ ] **Step 2–5:** FAIL → implement → PASS → commit `add swirl`.

### Task 9: Stutter

**Files:** Create `engine/src/Stutter.{h,cpp}`; test `tests/test_stutter.cpp`

`Stutter{ void prepare(double sr, int maxSamples); void reset(); void setSeed(uint32_t); float process(int ch, float x, float spliceSamples, float probability); }` — at each splice boundary, with probability p, capture the next `spliceSamples / n` samples (n ∈ {2,3,4,6,8}, uniform from seeded `std::mt19937`) and repeat that fragment n times with 2 ms crossfades; otherwise pass through. Same decision for both channels.

- [ ] **Step 1: Failing tests:** `probability 0 passthrough`; `probability 1 always repeats` (impulse train input ⇒ autocorrelation shows repeat at fragment length); `seeded deterministic` (two runs same seed ⇒ identical; different seeds ⇒ differ); `no clicks` (`maxJump` < 0.1 on sine).
- [ ] **Step 2–5:** FAIL → implement in loop after DelayLine → PASS → commit `add stutter`.

### Task 10: Freeze and Vintage

**Files:** Create `engine/src/Vintage.{h,cpp}`; modify `Engine.cpp`; test `tests/test_freeze_vintage.cpp`

Freeze: stop writing input to buffer; loop gain → 1 (smoothed 50 ms) bypassing tanh decay but keeping filters; on release, gain returns to Feedback. Vintage `{ void prepare(double sr); float process(int ch, float x); }`: sample-and-hold to 31250 Hz, quantize to 12 bits with TPDF dither, `tanh(1.5x)/tanh(1.5)`, LP 10 kHz. Applied to wet only after Duck.

- [ ] **Step 1: Failing tests:** `freeze sustains` (input 1 s then silence, freeze on at 0.9 s ⇒ wet RMS at 30 s within 3 dB of RMS at 2 s); `freeze ignores new input` (new loud tone while frozen ⇒ its frequency absent from wet); `freeze off decays` (feedback 0.3 ⇒ wet RMS 5 s after release < −40 dB of frozen level); `vintage off is bit-identical`; `vintage adds roll-off` (energy above 12 kHz drops ≥ 20 dB).
- [ ] **Step 2–5:** FAIL → implement → PASS → commit `add freeze and vintage`.

### Task 11: Tempo Sync

**Files:** Create `engine/src/Sync.{h,cpp}`; test `tests/test_sync.cpp`

`float noteToMs(NoteValue v, double bpm)` — quarter = 60000/bpm; T = ×2/3, D = ×1.5; result capped at 2000; `bpm <= 0` ⇒ 120. Engine uses it for Splice and Delay when their sync ≠ Off; Splice still floored at 10 ms.

- [ ] **Step 1: Failing tests:** `quarter at 120 = 500`; `1/8T at 120 ≈ 166.667`; `1/4D at 120 = 750`; `1 bar at 60 capped at 2000`; `bpm 0 falls back to 120` (Review Focus 4); `engine uses synced delay` (delaySync 1/4 at 120 BPM, reverse off, pitch 0, feedback 0, with delay synced 1/4 and splice 100 ms ⇒ impulse returns at 500 ms ± 2 ms).
- [ ] **Step 2–5:** FAIL → implement → PASS → commit `add tempo sync`.

### Task 12: Robustness + performance

**Files:** test `tests/test_robustness.cpp`; `tests/bench_engine.cpp` (separate executable `sg_bench`)

- [ ] **Step 1: Failing/guard tests:**
  - `block size independence (Review Focus 2)`: fixed seed, all features on moderate values, 10 s pluck; outputs with block sizes 1, 64, 512, 4096 (maxBlock 512) identical within 1e-5.
  - `sample rate change (Review Focus 1)`: prepare 48k, run 2 s, prepare 96k ⇒ first 100 ms output with silent input is all zeros; works at 44.1k and 192k.
  - `all extremes (Review Focus 3)`: 60 s noise bursts at extremes listed ⇒ no NaN, max |out| ≤ 4.
  - `random param sweep`: 200 random Params (seeded), 1 s each, changed mid-block stream ⇒ no NaN, max |out| ≤ 4.
- [ ] **Step 2:** Run; fix any failures (chunk blocks > maxBlock; `reset` on prepare; clamp all params on `setParams`).
- [ ] **Step 3:** `sg_bench`: 60 s stereo at 48 kHz, 256 blocks, all features on ⇒ print real-time factor; expected CPU < 3% of one core (record number in `docs/perf.md`; if over, report — don't silently optimize away features).
- [ ] **Step 4:** Commit `add robustness tests and benchmark`.

### Task 13: Milestone 2 listening check

**Files:** Create `presets/dev/{chord_fifths,smear_wash,swirl_reverse,shiver_stutter,bloom_swell,frozen_pad,vintage_classic,gapped_echo}.json`

- [ ] **Step 1:** Render each × {pluck, chord, drums} (and owner's clip if provided) to `renders/m2/`.
- [ ] **Step 2:** Verify non-silent, peak ≤ 0 dBFS, no NaN (render tool exits non-zero on NaN).
- [ ] **Step 3:** Commit presets. **CHECKPOINT — owner listens**; log feedback in `docs/listening-notes.md`; fixes become tasks before the plugin plan starts.

---

## Next plans (not in this plan)
2. Plugin wrapper (iPlug2) + GitHub Actions Windows VST3 build + FL Studio test.
3. 40 factory presets in 5 banks (Glitter, Dream, Haunting, Shivers, Hallucination).
4. Interface mockups → custom look.
