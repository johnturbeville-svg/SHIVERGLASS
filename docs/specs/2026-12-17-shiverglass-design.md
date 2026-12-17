# Shiverglass — Design

Status: draft for approval · 2026-12-17

## 1. Intent

Shiverglass is a VST3 effect that turns simple parts into reversed, pitch-shifted shimmer: audio is cut into short splices, each splice is played backwards and pitch-shifted, and the result is fed back so each repeat climbs further. It is inspired by the classic late-'80s reverse-pitch echo sound, extended with two pitch voices, Freeze, Smear (reverb wash), Swirl, Stutter and Bloom.

**Why:** for the owner's own music production in FL Studio first; built cleanly enough to be sold later.

**Who builds it:** Claude writes all code and explains it in plain language; the owner listens, judges sound, and tweaks presets.

## 2. Goals, non-goals, anti-goals

**Goals (v1.0)**
- Smooth, click-free reverse pitch-shifted echo from subtle doubling to extreme psychedelic shimmer.
- Two pitch voices for chordal shimmer; Freeze; Smear; Swirl; Stutter; Bloom; Gate; Duck; filters in the feedback loop; tempo sync; clean default with a Vintage switch.
- 40 factory presets in 5 banks of 8.
- Windows VST3 that loads and works in FL Studio.

**Non-goals (v1.0)** — deferred, not rejected
- Retrigger (slicing locked to note onsets) and full Drift → v1.1.
- macOS / AU, CLAP, AAX builds (iPlug2 supports them; we just don't test them in v1). *(Claude's call: owner is on Windows only.)*
- Code signing, installers, copy protection, licensing, website.
- MIDI note input (awkward in FL Studio for effects).
- Custom visual design (comes after the engine sounds right; mockups first).

**Anti-goals** — a failure even if it "works"
- Audible clicks at splice edges, zipper noise when turning knobs.
- Feedback that runs away into harsh, clipping noise.
- Any use of "Crystallizer", "Crystal Echoes", "H3000", "Eventide", "Soundtoys" names, or copying their interface look.
- Crashes, NaNs/denormal CPU spikes, or DAW hangs.

## 3. Constraints

- **Framework:** iPlug2 (free for commercial use). Chosen over JUCE to avoid licence cost if sold.
- **Platform:** Windows 10/11 x64, VST3, tested in FL Studio.
- **Build:** iPlug2's Linux support is weak, so the plugin is built by GitHub Actions on Windows runners in a private GitHub repo. The owner downloads the built `.vst3` from GitHub.
- **Engine portability:** the DSP engine is plain C++20 with no iPlug2 dependency so it builds and is tested on Linux (this cloud session) and in CI.
- **Sample rates:** 44.1–192 kHz; any host block size (including 1 and variable).
- **Real-time safety:** no allocation, locks or I/O on the audio thread; all buffers sized in `prepare()`.
- **CPU target:** under ~3% of one core at 48 kHz, 256-sample blocks, on a mid-range PC. *(Claude's call.)*
- **Name:** "Shiverglass" cleared by web search only; trademark/domain checks required before any sale (see `reports/Shimmer plugin name scan.md`).

## 4. Approaches considered

| Approach | Trade-off | Decision |
|---|---|---|
| JUCE | Biggest community; free only if open source (AGPL), paid otherwise | Rejected — licence cost if sold |
| **iPlug2** | Free commercial use, VST3/AU/CLAP, built-in graphics; smaller community, weak Linux support | **Chosen** |
| DPF | Light, free; more UI work | Rejected — less UI help |
| Bare VST3 SDK | Free (MIT); VST3 only, most plumbing ourselves | Rejected — too much plumbing |
| Write our own framework | Years of work | Rejected |

## 5. Signal flow

```
Input ─┬──────────────────────────────────────────────── Dry ──┐
       │                                                        │
       └─ Gate ─► (+) ─► Splice buffer ─► Voice A (pitch, rev) ─┐│
                   ▲                    └► Voice B (pitch, rev) ─┤│
                   │                                    Blend/Width
                   │                                         │   │
                   │                     Delay ─► Stutter ◄────────┘   │
                   │                           │                 │
                   │                         Smear (diffuser)    │
                   │                           │                 │
                   │                     Low cut / High cut      │
                   │                           │                 │
                   └── Feedback (soft-limited) ┤                 │
                                               │                 │
                                    Swirl ─► Bloom ─► Duck ─► Vintage ─► Wet
                                                                 │
                                                       Mix (equal power) ─► Output gain
```

## 6. Controls

### Main panel (15)

| Control | Range / default | Behaviour |
|---|---|---|
| **Splice** | 10–2000 ms, default 250 ms | Length of each slice. |
| **Delay** | 0–2000 ms, default 0 | Gap before each repeat. 0 = continuous overlapping wash; higher = distinct reversed echoes with space between them. With Reverse on, repeats arrive about Splice + Delay apart; with Reverse off, Delay alone sets the spacing. |
| **Sync** | Off / note values 1/64–1 bar incl. dotted & triplet | When on, Splice and Delay snap to host tempo note values. Values longer than 2 s are capped at 2 s. *(Claude's call.)* |
| **Reverse** | On/Off, default On | Splices play backwards. |
| **Pitch A** | −24…+24 st, default +12 | Voice A transposition. |
| **Pitch B** | −24…+24 st, default +7 | Voice B transposition. |
| **Blend** | A 100% … B 100%, default A 100% | Equal-power balance between voices. Fully A = classic single voice. |
| **Feedback** | 0–100%, default 40% | Amount of wet fed back into the buffer, so pitch accumulates. Soft-limited (tanh) in the loop; 100% sustains without running away. |
| **Smear** | 0–100%, default 0 | Allpass diffuser in the loop: 0 = clean echoes, 100 = dense shimmer-reverb wash. |
| **Swirl** | 0–100%, default 0 | Slow stereo rotation plus slight pitch wobble (up to ±15 cents); rate rises gently with amount (≈0.1–1 Hz). |
| **Stutter** | 0–100%, default 0 | Probability at each splice boundary that the splice repeats 2–8 times (tempo-locked subdivisions when Sync is on). |
| **Bloom** | 0–2000 ms, default 0 | After a note onset, wet signal swells in over this time ("attack swirl"). Re-arms only after ~150 ms of quiet input, so fast or legato playing doesn't pump. *(Claude's call.)* |
| **Width** | 0–100%, default 70% | 0 = mono wet; 100 = Voice A hard left, Voice B hard right, plus small L/R splice offset. |
| **Freeze** | On/Off, automatable | Holds current shimmer indefinitely; input is not written; dry still passes. Turning off restores the Feedback setting so the loop decays naturally. |
| **Mix** | 0–100%, default 50% | Equal-power dry/wet. |

### Utility strip (6)

| Control | Range / default | Behaviour |
|---|---|---|
| **Low cut** | 20 Hz–2 kHz, default 20 Hz | 12 dB/oct high-pass inside the feedback loop. |
| **High cut** | 1–20 kHz, default 20 kHz | 12 dB/oct low-pass inside the feedback loop. |
| **Gate** | −80…0 dB threshold, default off (−80) | Input is written to the buffer only when above threshold (with hold/release so notes aren't chopped). |
| **Duck** | 0–100%, default 0 | Wet is reduced while input is loud; recovers when you stop playing. |
| **Vintage** | On/Off, default Off | Lo-fi grit: reduced bit depth and sample rate, gentle saturation and top-end roll-off. |
| **Output** | −24…+12 dB, default 0 | Final gain. |

All continuous parameters are smoothed (≈20 ms) to avoid zipper noise.

## 7. Engine design (for the builder)

- **Splice buffer:** stereo circular buffer, max length covers 2 s splice × stutter repeats × safety margin at 192 kHz; allocated in `prepare()`.
- **Delay line:** stereo, up to 2 s, sits after the voices inside the feedback loop; fractional, smoothed delay time.
- **Pitch/reverse voices:** each voice, per channel, uses two read heads offset by half a splice, each windowed with a raised-cosine (Hann) crossfade, reading at rate `2^(st/12)` (negative direction when Reverse is on). This is the standard click-free granular/"rotating head" pitch shift. Fractional reads use cubic (Hermite) interpolation.
- **Feedback loop order:** voices → Delay → Stutter → Smear → filters → soft limiter → back into buffer input sum.
- **Smear:** 4–8 series allpass stages with mutually prime delay lengths; Smear sets coefficient and stage count.
- **Onset/envelope detector:** one shared envelope follower drives Gate, Duck and Bloom onset detection.
- **Stutter randomness:** seeded RNG; seed fixed per render in tests so renders are reproducible.
- **Freeze:** stop buffer writes, force loop gain to unity (bypass soft limiter decay), keep filters active so a frozen pad can still be shaped.
- **Latency:** report 0 to the host (the wet signal is inherently delayed; dry stays aligned).
- **Safety:** flush denormals; clamp/guard against NaN; reset on transport/sample-rate change.

## 8. Code layout

```
shiverglass/
  engine/        plain C++20 DSP, no framework deps
  tests/         unit tests (doctest, header-only)
  render/        command-line tool: WAV in + preset → WAV out (dr_wav, header-only)
  presets/       40 presets as JSON (source of truth) in 5 bank folders
  plugin/        iPlug2 project wrapping engine; factory presets generated from JSON
  .github/workflows/  Linux: build+test+render; Windows: build VST3 artifact
  docs/
```
*(Claude's call: test library, WAV library, JSON-as-source-of-truth for presets.)*

## 9. Presets — 40 in 5 banks of 8

Banks: **Glitter** (bright octave sparkle), **Dream** (slow pads, Freeze), **Haunting** (eerie, detuned, minor intervals), **Shivers** (fast trembling glitch, Stutter, drums, attack swirls via Bloom), **Hallucination** (extreme, disorienting). Swirling-reverse and reverb (Smear) presets appear throughout all banks. Words like Tripping, Delusion, Hallucination, Crystal and Shimmer may be used as preset names.

Every preset doubles as a listening test: rendered against a dry guitar and vocal clip for the owner to judge.

## 10. Testing

Automated (engine, runs on Linux CI):
- silence in → silence out (after tails); no NaN/Inf ever, including at extremes.
- impulse through Reverse: output is time-reversed within splice; with Reverse off and pitch 0, an impulse returns at exactly Delay.
- sine through Pitch ±12 st: measured frequency within ±1%.
- click detector: no sample-to-sample jumps above threshold on a sine at all splice sizes.
- Feedback 100% and Freeze: bounded level over 60 s.
- block-size independence: same output for block sizes 1, 64, 512 (fixed seed).
- parameter sweeps don't crash or produce NaN.

Manual (owner): listen to rendered WAVs per milestone; load the VST3 in FL Studio for automation, tempo sync and CPU checks.

## 11. Milestones

1. **Engine core:** splice buffer, reverse, Pitch A, Delay, feedback, filters, Mix. Rendered WAVs for listening.
2. **Engine complete:** Pitch B/Blend/Width, Smear, Swirl, Stutter, Bloom, Gate, Duck, Freeze, Vintage, Sync (in render tool via fixed BPM).
3. **Plugin:** iPlug2 wrapper with plain controls; GitHub Actions builds Windows VST3; owner tests in FL Studio.
4. **Presets:** 40 presets, rendered for review, iterated with owner.
5. **Interface:** mockups → custom look.
6. (Later) v1.1: Retrigger, Drift. Commercial prep: trademark search, signing, installer.

## 12. Left to the builder

Exact DSP coefficients, smoothing times, envelope attack/release values, allpass delay lengths, Vintage algorithm details, Stutter subdivision table, and preset values — tuned by ear with the owner.

## 13. Open items needing the owner

- A GitHub account and a private repo named `shiverglass` (Claude will check access and create it).
- A dry guitar and/or vocal clip for listening tests (optional; Claude can synthesize test tones otherwise).
