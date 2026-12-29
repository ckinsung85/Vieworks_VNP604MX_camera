# Camera Imaging Controls Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add validated imaging, AWB ROI, correction, cooling, metadata, GUI, and explicit flat-field calibration controls while preserving existing acquisition behavior and defaults.

**Architecture:** Extend the existing `Config` and common camera configuration paths. Share camera-state metadata between standalone capture programs, pass the same fields through GUI child arguments, and use a full-config worker restart for live settings. Keep flat-field maintenance operations in a separate executable.

**Tech Stack:** C++17, Euresys eGrabber/GenICam, Qt 5, GNU Make, existing C++/shell validation harnesses.

**Spec:** `docs/superpowers/specs/2026-12-28-camera-imaging-controls-design.md`

## Global Constraints

- Preserve all existing defaults and add only the camera-baseline defaults listed in the spec.
- Zero AWB Data ROI dimensions retain whole-Image-ROI AWB; zero frame rate leaves the feature unmanaged.
- Ordinary acquisition never executes FlatFieldDataGenerate/Save/Load, UserSetSave, DeviceReset, or StageReset.
- Keep raw/BMP formats, output filenames, Bayer16Frame reconstruction, and standalone CLI compatibility.
- No new dependencies, commits, or pushes; leave branch `native-implementation` uncommitted.

## Review Focus

- Partial or out-of-bounds AWB Data ROI: reject before opening the camera; test in Task 1.
- Positive frame rate with native triggering enabled: reject, while pixel shifting retains its fixed trigger path; test in Task 1.
- Exact GenICam enum/boolean spellings and selector restoration: verify through small-ROI hardware/metadata in Task 2 and Task 4.
- GUI settings reaching live view and both standalone children: test arguments and worker restart in Task 3 and hardware in Task 4.
- Help/error paths and ordinary acquisition must not write calibration flash: test parser/control flow in Tasks 1–2; do not run flash-saving hardware operations.

---

### Task 1: Configuration and flat-field argument parsing

**Files:**
- Modify: `include/vnp/config.h`, `src/config.cpp`, `config.ini`
- Create: `include/vnp/flat_field.h`, `src/flat_field.cpp`
- Test: `.superpowers/sdd/2026-12-28-camera-imaging-controls/validation/imaging_config_tests.cpp`, `.superpowers/sdd/2026-12-28-camera-imaging-controls/validation/flat_field_args_tests.cpp`

**Interfaces:**
- Produces: the new `Config` fields and CLI/INI keys exactly as specified.
- Produces: `FlatFieldAction { Generate, Save, Load }`, `FlatFieldToolOptions { Config config; FlatFieldAction action; std::string dataSelector; bool help; }`, `parseFlatFieldToolCommandLine(int argc, char **argv)`, and `flatFieldToolHelp(const std::string &programName)`.

- [ ] **Step 1: Write failing config tests** asserting every default, every INI/CLI override, valid Space0/Space15 and all test patterns, and rejection of negative/>255 black level, invalid enums, threshold >2048, target outside -10..80, partial/out-of-bounds AWB ROI, negative frame rate, and positive frame rate with native TriggerMode On. Assert a positive rate remains valid for pixel-shift validation.
- [ ] **Step 2: Write failing flat-field parser tests** asserting required `--action`, Generate/Save/Load parsing, selector default/override, optional INI loading, help without camera, and rejection of unknown actions/options and selectors outside Space0–Space15.
- [ ] **Step 3: Compile and run both tests; expect missing-field/interface failures.**
- [ ] **Step 4: Implement fields, defaults, parsing, validation, help text, INI documentation, and flat-field argument parsing.** Use exact option/key names from the spec and retain all legacy parsing behavior.
- [ ] **Step 5: Rebuild and run both new tests plus existing `config_test` and `high_bit_config_tests`; expect PASS.**

### Task 2: Camera application, metadata, and flat-field tool

**Files:**
- Create: `include/vnp/camera_metadata.h`, `src/camera_metadata.cpp`, `src/flat_field_tool.cpp`
- Modify: `src/camera.cpp`, `src/acquire_image.cpp`, `src/acquire_pixel_shift.cpp`, `Makefile`
- Test: `.superpowers/sdd/2026-12-28-camera-imaging-controls/validation/flat_field_tool_test.sh`

**Interfaces:**
- Consumes: Task 1 `Config` and `FlatFieldToolOptions` interfaces.
- Produces: `writeCommonCameraMetadata(std::ostream &, vnp::Camera &, const vnp::Config &)` for actual imaging/cooling/temperature state.
- Produces: `build/flat_field_tool`; Generate acquires one conditioning frame at full ROI, Save/Load execute only their named command.

- [ ] **Step 1: Add a failing build/help test** for `build/flat_field_tool --help`, valid action errors that stop before camera opening, and inclusion in the default `all` target.
- [ ] **Step 2: Run the test; expect the executable/target to be missing.**
- [ ] **Step 3: Implement common camera configuration** with exact GenICam values from the spec. Skip unmanaged frame rate and zero AWB Data ROI; apply common controls to native and Bayer16Frame without changing stage sequencing.
- [ ] **Step 4: Implement shared metadata and call it from both capture programs.** Read actual values and Sensor/Mainboard temperatures, restoring the original temperature selector.
- [ ] **Step 5: Implement `flat_field_tool` and Makefile rules.** Generate validates full ROI before executing FlatFieldDataGenerate and acquiring one frame; Save/Load only select the requested Space and execute their explicit operation.
- [ ] **Step 6: Clean-build locally and on X5000, run the new tool test and all existing non-hardware acquisition/reconstruction tests; expect PASS.**

### Task 3: GUI controls, child arguments, and live restart

**Files:**
- Modify: `include/vnp/acquisition_settings_dialog.h`, `src/acquisition_settings_dialog.cpp`, `include/vnp/camera_worker.h`, `src/camera_worker.cpp`, `src/main_window.cpp`, `src/acquisition_process.cpp`
- Test: `.superpowers/sdd/2026-12-28-camera-imaging-controls/validation/imaging_gui_tests.cpp`, existing acquisition/GUI harnesses

**Interfaces:**
- Consumes: Task 1 fields and Task 2 native/live configuration.
- Produces: `CameraWorker::applyConfig(const Config &)`, a queued full-config replacement with orderly release/restart; `Config` is declared as a Qt metatype only in GUI headers.
- Preserves: existing exposure/gain/pixel-format slots and acquisition-process interfaces.

- [ ] **Step 1: Write failing GUI tests** for every new widget's default and accepted value, Cancel behavior, native and shifted child argument forwarding, and one `applyConfig` call after Shared settings acceptance. Retain independent pixel-shift format and existing toolbar/handoff assertions.
- [ ] **Step 2: Compile/run the GUI test; expect missing-widget/method failures.**
- [ ] **Step 3: Implement a scrollable Shared settings dialog, argument forwarding, Qt metatype registration, and worker `applyConfig`.** Replace the three separate accepted-settings updates with the single full-config restart while retaining existing slots for compatibility.
- [ ] **Step 4: Run new and existing offscreen GUI/acquisition/launcher tests; expect PASS.**

### Task 4: Documentation, hardware verification, and synchronization

**Files:**
- Modify: `README.md`, `config.ini`
- Create: `/home/comac/Desktop/program_readme/01_Projects/壁板紧固件视觉检测/X5000_工控机部署/worklogs/YYMMDD_HHMMSS_VNP604MX_Imaging_Controls.md`

**Interfaces:**
- Consumes: all preceding interfaces and hardware validation paths.

- [ ] **Step 1: Document every new INI/CLI/GUI parameter**, its meaning/default/range, examples for native/pixel-shift/live view, metadata fields, test-pattern caution, dynamic-median caution, cooling, and the three explicit flat-field commands. State that Generate requires a uniform target/full ROI and Save writes flash.
- [ ] **Step 2: Run small-ROI native hardware captures** with baseline settings, BlackLevel 4, hot-pixel On, a custom AWB Data ROI, GreyHorizontalRamp, and ReverseX. Return TestPattern to Off and verify metadata including both temperatures and actual imaging/cooling states.
- [ ] **Step 3: Run a small-ROI Bayer16Frame regression** with common imaging controls and verify 16 raws, StageStatus=0, combined raw, and metadata. Run the existing GUI hardware handoff harness. Do not run flat-field Generate/Save/Load hardware actions.
- [ ] **Step 4: Record commands/results in the worklog, run final clean builds and regressions, synchronize production/documentation files, compare SHA-256, check `git status`, and leave the branch uncommitted.**
