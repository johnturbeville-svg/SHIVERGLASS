# Shiverglass Plugin Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Wrap the finished engine in an iPlug2 VST3 plugin with plain controls, prove it with Steinberg's VST3 validator on Linux and Windows, and have GitHub Actions publish a Windows `Shiverglass.vst3` the owner can load in FL Studio (spec milestone 3).

**Architecture:** iPlug2 is a git submodule pinned to a known commit; the root CMake gains an opt-in `SG_BUILD_PLUGIN` that adds `plugin/`. Everything that can be tested without a host lives in two framework-free units — `ParamMap` (the 22 host parameters ↔ `sg::Params`) and `HostAdapter` (double↔float, chunking, mono/stereo) — unit-tested with doctest. The iPlug2 class is a thin shell over those two. Linux builds the same plugin locally and runs the validator; Windows CI does the same with MSVC and uploads the artifact.

**Tech Stack:** C++20, CMake ≥ 3.24, iPlug2 @ `55a2d53b5dcccbafa6ec93f3ddf6e5f8a38c65b8` (IGraphics, NanoVG/GL2 default), VST3 SDK tag `v3.8.1_build_84` (MIT), GitHub Actions `ubuntu-24.04` + `windows-2022`.

**Spec:** `docs/specs/2026-12-17-shiverglass-design.md` (sections 3, 6, 8, 11 milestone 3)

## Global Constraints

- Windows 10/11 x64 VST3 is the deliverable; Linux VST3 is a local test vehicle only. No AU/CLAP/AAX/APP targets in this plan (`FORMATS VST3`).
- Audio thread: no allocation, locks or I/O in `ProcessBlock`; all buffers sized in `OnReset`.
- Reported latency 0 (`PLUG_LATENCY 0`).
- Parameters are read inside `ProcessBlock` and passed to the engine there — the engine is only touched from the audio thread (no cross-thread `setParams`).
- Parameter ranges/defaults are exactly the spec's §6 tables (single source: `ParamMap`).
- Plugin name `Shiverglass`; manufacturer `Shiverglass` (placeholder the owner may change); unique ID `'Shv1'`, manufacturer ID `'Shgl'`. Never use Crystallizer, Crystal Echoes, H3000, Eventide, Soundtoys anywhere.
- Every commit keeps `sg_tests` green on Linux; CI must be green before the owner is asked to test.

## Review Focus

1. **Host block larger than the block size given in `OnReset`** (FL Studio can vary block size): processed in chunks, output identical to small blocks. → test in Task 2.
2. **Mono track (1-in/1-out or 1-in/2-out)**: mono input feeds both engine channels; mono output is the L/R average; no crash or silence. → test in Task 2.
3. **Host sends a NaN/Inf parameter value or calls `process` before `prepare`**: ignored / safe. → tests in Task 1.
4. **Project save/reload**: every parameter round-trips through the host state (validator state tests) — including Freeze, which reloads ON with an empty buffer (silent wet until toggled). Documented in the FL checklist, not "fixed". → Task 3 validator, Task 6 checklist.
5. **Transport stopped / tempo 0** while Sync is on: engine falls back to 120 BPM (already covered by engine tests); plugin passes `GetTempo()` through unchanged. → Task 3 step.

---

## File Structure

```
.gitmodules                          iPlug2 submodule
external/iPlug2/                     submodule @ 55a2d53
scripts/get-vst3-sdk.sh              clones VST3 SDK v3.8.1_build_84 into external/iPlug2/Dependencies/IPlug/VST3_SDK; `--validator` also builds the validator into build-sdk/validator(.exe)
CMakeLists.txt                       + option(SG_BUILD_PLUGIN OFF) → add_subdirectory(plugin)
plugin/CMakeLists.txt                project(Shiverglass) + iplug_add_plugin(Shiverglass FORMATS VST3 LINK sg_engine)
plugin/config.h                      iPlug2 config (names, IDs, channel IO, UI size)
plugin/ParamMap.h / ParamMap.cpp     EParams enum, ParamSpec table, paramsFromValues(), defaultValues()   [no iPlug2]
plugin/HostAdapter.h / .cpp          prepare/process for double** buffers, chunking, channel configs     [no iPlug2]
plugin/Shiverglass.h / .cpp          iPlug2 Plugin subclass: params from table, OnReset, ProcessBlock, UI
plugin/resources/resource.h          font define
plugin/resources/fonts/Roboto-Regular.ttf   copied from iPlug2 example
tests/test_parammap.cpp, tests/test_hostadapter.cpp
.github/workflows/build.yml          linux + windows jobs
docs/fl-studio-test.md               owner's install + test checklist
```

## Shared Interfaces

```cpp
// plugin/ParamMap.h  (namespace sg)
enum EParams { kSplice, kDelay, kSpliceSync, kDelaySync, kReverse, kPitchA, kPitchB, kBlend, kFeedback,
               kSmear, kSwirl, kStutter, kBloom, kWidth, kFreeze, kMix,
               kLowCut, kHighCut, kGate, kDuck, kVintage, kOutput, kNumParams };   // 22
enum class ParamKind { Double, Percent, Enum, Bool };
struct ParamSpec { const char* name; ParamKind kind; double min, max, def, step; const char* unit; double shapeExp; };
const ParamSpec& paramSpec(int index);                 // table, index < kNumParams
const char* const* noteValueNames();                   // 18 names, same order as sg::NoteValue: "Off","1/64",…,"1 bar"
std::array<double, kNumParams> defaultValues();
Params paramsFromValues(const std::array<double, kNumParams>& v); // host units in (ms, %, st, Hz, dB, index, 0/1)

// plugin/HostAdapter.h  (namespace sg)
class HostAdapter {
public:
  void prepare(double sampleRate, int maxBlock);      // allocates float scratch of maxBlock
  void setTempo(double bpm); void setParams(const Params&);
  // in/out: host double buffers; nIn/nOut in {1,2}; any nFrames >= 0 (chunked by maxBlock)
  void process(double* const* in, int nIn, double* const* out, int nOut, int nFrames);
  Engine& engine();
};
```

---

### Task 1: Host-safe engine (Windows-ready)

**Files:** Modify `engine/src/Engine.cpp`, `render/main.cpp`, `.gitignore`; remove `build.log` from git; test `tests/test_host_safety.cpp`

- [ ] **Step 1: Failing tests:**
  - `process before prepare is safe`: `sg::Engine e; e.setParams({}); process 512 samples of a sine` ⇒ no crash, finite output.
  - `non-finite parameters are ignored`: set valid params (mix 0.3), then a Params with `mix = NaN`, `spliceMs = INFINITY`, `feedback = NaN` ⇒ output stays finite and equals a run that never received the bad params (within 1e-6).
- [ ] **Step 2:** Run → FAIL (first crashes/UB, second NaN).
- [ ] **Step 3:** `Engine::Engine()` calls `prepare(48000, 512)`; `setParams` replaces each non-finite float field with the previously accepted value before clamping. `render/main.cpp`: add `<algorithm>`, `<cstdint>`. `.gitignore` += `build.log`; `git rm --cached build.log`.
- [ ] **Step 4:** PASS. **Step 5:** Commit `make engine safe for hosts`.

### Task 2: ParamMap and HostAdapter (framework-free)

**Files:** Create `plugin/ParamMap.{h,cpp}`, `plugin/HostAdapter.{h,cpp}`; modify root `CMakeLists.txt` (add a `sg_plugin_core` static lib from these two files, linked by `sg_tests`, always built), `tests/CMakeLists.txt`; tests `tests/test_parammap.cpp`, `tests/test_hostadapter.cpp`

Table values (host units → engine): Splice ms 10–2000 def 250 step 1 shape 2 (more resolution at short times); Delay ms 0–2000 def 0 step 1 shape 2; Splice/Delay Sync enum 18 def 0; Reverse bool def 1; Pitch A st −24–24 def 12 step 1; Pitch B def 7; Blend % 0–100 def 0 (A…B); Feedback % def 40; Smear/Swirl/Stutter % def 0; Bloom ms 0–2000 def 0 step 1; Width % def 70; Freeze bool def 0; Mix % def 50; Low cut Hz 20–2000 def 20 shape 3; High cut Hz 1000–20000 def 20000 shape 3; Gate dB −80–0 def −80 step 0.5; Duck % def 0; Vintage bool def 0; Output dB −24–12 def 0 step 0.1. Percent → /100 into Params.

- [ ] **Step 1: Failing tests:**
  - `defaults match engine defaults`: every field of `paramsFromValues(defaultValues())` equals `sg::Params{}`.
  - `percent and enum mapping`: Feedback 75 ⇒ 0.75; Delay Sync index 12 ⇒ `NoteValue::N1_4`; Reverse 0 ⇒ false; Freeze 0.6 ⇒ true (bools threshold 0.5).
  - `every spec has min < max and default inside`.
  - `note names match NoteValue order`: name[12] == "1/4", name[17] == "1 bar".
  - `adapter equals engine` (Review Focus 1): sine stereo, host blocks of 2048 with adapter prepared at 256 ⇒ identical (1e-6) to `Engine` processed in 256 blocks with the same params/seed.
  - `mono in stereo out` (Review Focus 2): nIn 1, nOut 2 ⇒ both outputs finite, non-silent, L == R when width 0.
  - `mono in mono out`: nIn 1, nOut 1 ⇒ out = average of engine L/R (compare against engine run).
  - `zero frames is a no-op`.
- [ ] **Step 2:** FAIL. **Step 3:** Implement (adapter copies into float scratch, chunks by `maxBlock`, duplicates mono input, averages for mono output). **Step 4:** PASS. **Step 5:** Commit `add parameter map and host adapter`.

### Task 3: iPlug2 plugin builds and passes the VST3 validator (Linux)

**Files:** Create `.gitmodules`, `external/iPlug2` (submodule), `scripts/get-vst3-sdk.sh`, `plugin/CMakeLists.txt`, `plugin/config.h`, `plugin/Shiverglass.{h,cpp}`, `plugin/resources/resource.h`, `plugin/resources/fonts/Roboto-Regular.ttf`; modify root `CMakeLists.txt`

- `git submodule add https://github.com/iPlug2/iPlug2.git external/iPlug2` and check out `55a2d53b5dcccbafa6ec93f3ddf6e5f8a38c65b8`.
- `scripts/get-vst3-sdk.sh [--validator]`: bash, `set -euo pipefail`, clones tag `v3.8.1_build_84` with the same submodules as iPlug2's `download-vst3-sdk.sh`; with `--validator` builds target `validator` (Release) into `build-sdk/` and prints its path. Idempotent (skips clone if present).
- Root CMake: `option(SG_BUILD_PLUGIN "Build the iPlug2 VST3" OFF)`; when ON: `set(IPLUG2_DIR ${CMAKE_SOURCE_DIR}/external/iPlug2)`, `add_subdirectory(plugin)`.
- `plugin/CMakeLists.txt`: `project(Shiverglass VERSION 0.1.0)`, `include(${IPLUG2_DIR}/iPlug2.cmake)`, `find_package(iPlug2 REQUIRED)`, `iplug_add_plugin(Shiverglass SOURCES Shiverglass.cpp Shiverglass.h resources/resource.h RESOURCES resources/fonts/Roboto-Regular.ttf FORMATS VST3 LINK sg_plugin_core sg_engine)`.
- `config.h`: copy of iPlug2 IPlugEffect's with: names `Shiverglass`, `PLUG_UNIQUE_ID 'Shv1'`, `PLUG_MFR_ID 'Shgl'`, `PLUG_VERSION_STR "0.1.0"`, `PLUG_CHANNEL_IO "1-1 1-2 2-2"`, `PLUG_LATENCY 0`, `PLUG_WIDTH 960`, `PLUG_HEIGHT 540`, `VST3_SUBCATEGORY "Fx|Delay"`, URL/email empty strings.
- `Shiverglass` class: constructor loops `paramSpec(i)` → `InitDouble(name, def, min, max, step, unit, 0, "", IParam::ShapePowCurve(shapeExp))` / `InitPercentage` / `InitEnum(name, def, 18, "", 0, "", names...)` (use `SetDisplayText` per index) / `InitBool`; `MakeDefaultPreset("Init", 1)`. `OnReset()` → `adapter.prepare(GetSampleRate(), GetBlockSize())`. `ProcessBlock` → fill `std::array<double,kNumParams>` from `GetParam(i)->Value()`, `adapter.setTempo(GetTempo())`, `adapter.setParams(paramsFromValues(v))`, `adapter.process(inputs, NInChansConnected(), outputs, NOutChansConnected(), nFrames)`. UI for now: panel background + title text only.

- [ ] **Step 1:** Add submodule, script, CMake, plugin files. Run `scripts/get-vst3-sdk.sh --validator`.
- [ ] **Step 2:** Build: `cmake -B build-plugin -G Ninja -DSG_BUILD_PLUGIN=ON -DIPLUG2_DISABLE_DEPRECATION_WARNINGS=ON -DIPLUG_DEPLOY_PLUGINS=OFF && cmake --build build-plugin --target Shiverglass-vst3 sg_tests`. Expected: `build-plugin/out/Shiverglass.vst3/Contents/x86_64-linux/Shiverglass.so` exists.
- [ ] **Step 3:** Validate: `build-sdk/validator build-plugin/out/Shiverglass.vst3`. Expected: last line reports `0 tests failed` (all state, parameter, bus and process tests pass). Fix any failure in plugin code (never by skipping a test).
- [ ] **Step 4:** `./build-plugin/tests/sg_tests` → all pass.
- [ ] **Step 5:** Commit `add iPlug2 VST3 plugin shell`.

### Task 4: Plain control panel

**Files:** Modify `plugin/Shiverglass.cpp`

Layout at 960×540: title strip 50 px; main panel 3 rows × 5 cells (row 1: Splice, Delay, Splice Sync, Delay Sync, Reverse; row 2: Pitch A, Pitch B, Blend, Feedback, Smear; row 3: Swirl, Stutter, Bloom, Width, Mix); Freeze is a large toggle at the right of the title strip; utility strip 90 px at bottom: Low cut, High cut, Gate, Duck, Vintage, Output. Controls: `IVKnobControl` for Double/Percent, `IVMenuButtonControl` for Enum, `IVToggleControl` for Bool; every control linked to its `EParams` index; one shared `IVStyle` (dark background, light labels). Use `IRECT::GetGridCell(row, col, nRows, nCols)`.

- [ ] **Step 1: Failing test** in `tests/test_parammap.cpp`: `every parameter has exactly one UI slot` — `plugin/Layout.h` exports `constexpr std::array<int, kNumParams> kLayoutOrder` (main panel left-to-right, top-to-bottom, then Freeze, then utility strip); test checks it is a permutation of 0..kNumParams-1.
- [ ] **Step 2:** Run → FAIL (Layout.h missing). Create `Layout.h`; run → PASS.
- [ ] **Step 3:** Implement the layout in `Shiverglass.cpp` driven by `kLayoutOrder`.
- [ ] **Step 4:** Build (Task 3 step 2 command) → no warnings in `plugin/`; validator (Task 3 step 3) → 0 failed.
- [ ] **Step 5:** Commit `add plain control panel`.

### Task 5: GitHub Actions builds, validates and publishes the Windows VST3

**Files:** Create `.github/workflows/build.yml`

Jobs (trigger: push to any branch, pull_request, workflow_dispatch):
- `linux` (`ubuntu-24.04`): checkout with `submodules: recursive`; apt packages exactly as iPlug2's CI list (`pkg-config libgdk-pixbuf-2.0-dev libglib2.0-dev libgtk-3-dev libfreetype-dev libfontconfig-dev libasound2-dev libjack-jackd2-dev libpulse-dev libgl-dev libx11-dev libx11-xcb-dev libxcb1-dev libxi-dev libxext-dev libxrender-dev libxrandr-dev libxfixes-dev libxcursor-dev ninja-build`); cache `external/iPlug2/Dependencies/IPlug/VST3_SDK` + `build-sdk` keyed on `hashFiles('scripts/get-vst3-sdk.sh')`; `scripts/get-vst3-sdk.sh --validator`; configure+build as Task 3; run `sg_tests`; run validator.
- `windows` (`windows-2022`): checkout recursive; same cache; `bash scripts/get-vst3-sdk.sh --validator`; `cmake -B build-plugin -G "Visual Studio 17 2022" -A x64 -DSG_BUILD_PLUGIN=ON -DIPLUG2_DISABLE_DEPRECATION_WARNINGS=ON -DIPLUG_DEPLOY_PLUGINS=OFF`; `cmake --build build-plugin --config Release --target Shiverglass-vst3 sg_tests`; run `build-plugin/tests/Release/sg_tests.exe`; run validator on `build-plugin/out/Shiverglass.vst3`; upload artifact `Shiverglass-windows-vst3` = `build-plugin/out/Shiverglass.vst3/**` + `docs/fl-studio-test.md`.

- [ ] **Step 1:** Write workflow; validate YAML locally (`python3 -c "import yaml,sys; yaml.safe_load(open('.github/workflows/build.yml'))"`).
- [ ] **Step 2:** Push branch; read the run with `gh api repos/johnturbeville-svg/shiverglass/actions/runs?branch=plugin-plan`. Expected: both jobs `success`; Windows artifact contains `Shiverglass.vst3/Contents/x86_64-win/Shiverglass.vst3`.
- [ ] **Step 3:** If red: read the failing job log (`gh api .../actions/jobs/<id>/logs`), fix root cause (MSVC errors in our code are fixed in our code), push again. No skipped tests, no `continue-on-error`.
- [ ] **Step 4:** Commit is the workflow itself (plus fixes).

### Task 6: FL Studio checklist + owner checkpoint

**Files:** Create `docs/fl-studio-test.md`

Contents: (1) download artifact from the Actions run page; (2) copy the whole `Shiverglass.vst3` folder to `C:\Program Files\Common Files\VST3\`; (3) FL Studio → Options → Manage plugins → Find more plugins; (4) put Shiverglass on a mixer insert with a guitar/vocal sample; checks: loads with UI, default sound = octave reverse shimmer, every knob responds and is automatable, Sync follows project tempo (try 90 and 140 BPM), Freeze holds, bypass/unbypass no click, CPU meter reasonable, save project → reopen → settings restored (note: Freeze reloads ON with no held sound — toggle it off/on); (5) how to report a problem (what you did, what you heard, screenshot of FL's plugin error if any).

- [ ] **Step 1:** Write the checklist. **Step 2:** Commit `add FL Studio test checklist`; push; confirm CI green and artifact present. **Step 3: CHECKPOINT — owner installs and tests in FL Studio**; results go in `docs/listening-notes.md` under "Plugin — FL Studio".

---

## Next plans (not in this plan)
3. 40 factory presets in 5 banks (Glitter, Dream, Haunting, Shivers, Hallucination) — needs `PLUG_DOES_STATE_CHUNKS` decision and a JSON→preset generator.
4. Interface mockups → custom look.
