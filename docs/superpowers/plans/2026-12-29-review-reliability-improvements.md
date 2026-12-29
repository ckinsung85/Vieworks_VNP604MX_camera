# Review Reliability Improvements Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [x]`) syntax for tracking.

**Goal:** Make native and pixel-shift acquisition repeatable, safer to operate, and easier to integrate without changing the existing executable-based architecture.

**Architecture:** Keep `acquire_image` and `acquire_pixel_shift` as Qt-independent child programs and `live_view` as their GUI front end. Parse defaults, INI and CLI values before mode-specific validation; publish optional atomic INI results; preserve independent native and GUI pixel-shift formats. Add focused regression tests under a new `.superpowers/sdd/2026-12-29-review-reliability-improvements/validation` directory.

**Tech Stack:** C++17, Qt 5 Widgets, Euresys eGrabber, GNU Make, existing C++/shell validation programs.

**Spec:** `docs/superpowers/specs/2026-12-29-review-reliability-improvements-design.md`; review evidence in `../../../program_readme/01_Projects/壁板紧固件视觉检测/Codex Review/261229_VNP604MX_Review_Evidence.md`.

## Global Constraints

- Preserve `build/acquire_image`, `build/acquire_pixel_shift`, `build/live_view`, and `build/flat_field_tool` interfaces and existing defaults.
- Native supports Mono8/10/12 and BayerRG8/10/12; pixel shifting supports BayerRG8/10/12 and exactly 16 source frames.
- High-bit raw samples remain 16-bit little-endian; BMP and live display remain 8-bit derivatives.
- Do not run flat-field Generate/Save/Load or write camera flash during verification.
- Keep all work uncommitted and do not push.
- Existing simulated and hardware tests must remain separate; fake child programs must not replace deployed executables.

## Review Focus

- A valid final configuration can contain an INI value that is invalid only before CLI overrides: validate the merged configuration.
- A calibration Save request can target flash: require an explicit selector for Save and reject ambiguity.
- Two captures can begin within one second and failed writes can leave plausible files: use unique attempt IDs and atomic result/metadata publication.
- A missing external trigger can occupy the worker until its timeout: camera handoff must return control to the GUI event loop.
- Header-only edits can leave stale binaries: compile with generated dependency files and force a clean verification build.

---

### Task 1: Configuration precedence and calibration safety

**Files:**
- Modify: `src/config.cpp`, `src/flat_field.cpp`, `include/vnp/config.h`, `README.md`, `config.ini`
- Test: `.superpowers/sdd/2026-12-29-review-reliability-improvements/validation/review_config_tests.cpp`, `calibration_args_tests.cpp`

**Interfaces:**
- Produces: `Config::pixelShiftPixelFormat` loaded from INI key `pixel_shift.pixel_format`; `output.result_file` and `output.request_id` reserved for Task 2.
- Keeps: `loadConfig(path, bool pixelShift=false)` validates its own callers; `parseCommandLine` validates only after overrides.
- Produces: flat-field `--action save` requires explicit `--data-selector`; Generate/Load retain Space0 default and honor INI when no CLI selector is supplied.

- [x] Add failing cases for Mono8 INI + shifted `--pixel-format BayerRG12`, `write_raw=false` INI + `--write-raw true`, native frame-rate 2/trigger On + `--trigger-mode Off`, and `--output-root --help` being a missing output value.
- [x] Add failing parser cases proving independent `pixel_shift.pixel_format`, standalone shifted selection, Save without an explicit selector, and correct CLI/INI/default selector precedence.
- [x] Run the new test executables and confirm the expected assertions fail.
- [x] Split raw INI parsing from validation, merge CLI overrides before final validation, recognize help only in option position, and implement the calibration selector rules.
- [x] Re-run new and legacy configuration/calibration tests; update help and preset documentation.

### Task 2: Acquisition result and output integrity

**Files:**
- Create: `include/vnp/acquisition_result.h`, `src/acquisition_result.cpp`
- Modify: `src/acquire_image.cpp`, `src/acquire_pixel_shift.cpp`, `src/image_io.cpp`, `include/vnp/image_io.h`, `Makefile`
- Test: `.superpowers/sdd/2026-12-29-review-reliability-improvements/validation/acquisition_result_tests.cpp`, `output_integrity_tests.cpp`

**Interfaces:**
- Produces: `writeAcquisitionResult(path, fields)` writing version 1 INI through a same-directory temporary file and atomic rename.
- Produces: optional `--result-file <path>` and `--request-id <text>` for both acquisition programs; result contains request ID, mode, outcome, capture/metadata paths and error text.
- Keeps: capture directory format `YYMMDD_HHMMSS_images`, with a numeric collision suffix only when needed; existing image filenames unchanged.

- [x] Test successful/failed result contents, atomic replacement, same-second directory uniqueness, option parsing and no result file when the option is absent.
- [x] Run the tests and confirm failure before implementation.
- [x] Implement atomic result/metadata helpers and result publication on both success and handled failure; publish metadata through temporary files after image completion.
- [x] Run result, output, safety and existing CLI tests.

### Task 3: Pixel-size helper and reproducible builds

**Files:**
- Modify: `src/pixel_format.cpp`, `include/vnp/pixel_format.h`, `Makefile`
- Test: `.superpowers/sdd/2026-12-29-review-reliability-improvements/validation/review_pixel_format_tests.cpp`, `make_dependency_test.sh`

**Interfaces:**
- Keeps: `imageBytes(format,width,height)` but makes Mono/Bayer one sample per pixel and RGB/BGR three samples per pixel, with overflow checks.
- Produces: `build/*.d` included through `-MMD -MP`; `make clean` removes them.

- [x] Add BGR8/BGR12 size assertions, including the full 28,384 × 21,280 BGR12 size of 3,624,069,120 bytes.
- [x] Add a Make dry-run check proving a touched public header schedules every dependent executable for rebuilding.
- [x] Confirm the tests fail, implement channel-aware sizing and generated dependencies, then re-run all pixel-format and native helper tests.

### Task 4: Safe and visible GUI settings

**Files:**
- Modify: `src/acquisition_settings_dialog.cpp`, `src/main_window.cpp`, `include/vnp/main_window.h`, `src/image_view.cpp`
- Test: `.superpowers/sdd/2026-12-29-review-reliability-improvements/validation/review_gui_settings_tests.cpp`

**Interfaces:**
- Keeps: independent `Config::pixelFormat` and `Config::pixelShiftPixelFormat` values.
- Produces: acquisition button labels showing the effective format and an Open folder action for the last successful capture.

- [x] Add offscreen tests for independent 12-bit formats, labels after dialog acceptance, an unfocused wheel event leaving Test pattern unchanged while scrolling, visible OK/Cancel controls, and geometry-change focus selection clearing.
- [x] Confirm the new tests fail.
- [x] Forward unfocused wheel events to the scroll viewport, place validation and dialog buttons outside the scrolling form, update effective format labels, and clear stale focus selections.
- [x] Run the new GUI test plus existing imaging/acquisition GUI suites.

### Task 5: Asynchronous handoff and persistent operator feedback

**Files:**
- Modify: `src/main_window.cpp`, `include/vnp/main_window.h`, `src/acquisition_process.cpp`, `include/vnp/acquisition_process.h`
- Test: `.superpowers/sdd/2026-12-29-review-reliability-improvements/validation/review_gui_lifecycle_tests.cpp`

**Interfaces:**
- Consumes: Task 2 result files and Task 4 labels/actions.
- Produces: queued worker release followed by child launch; separate live and last-capture status; Retry live action; no second capture or normal close while release/acquisition is pending.

- [x] Use a virtual 650 ms fake-worker release to prove the GUI timer runs before release completes; test progress visibility, persistent saved path, failure details, Retry live and pause reset.
- [x] Confirm the lifecycle test fails against synchronous release.
- [x] Implement queued handoff for capture and close, incremental progress, persistent result/error display, result-file parsing, Open folder and Retry live.
- [x] Run all GUI tests in an isolated build/test directory.

### Task 6: Documentation and full verification

**Files:**
- Modify: `README.md`, `config.ini`, relevant worklog under `program_readme/01_Projects/壁板紧固件视觉检测/X5000_工控机部署/worklogs`
- Test: all existing local suites and X5000 hardware harness

- [x] Document effective preset precedence, independent GUI shift format, result schema, collision behavior, GUI recovery and operator warnings.
- [x] Run a clean local build and all legacy/new unit and offscreen integration tests.
- [x] Synchronize production/documentation files to `/home/comac/VNP60MX_image_grabber` on the X5000 and compare hashes.
- [x] Build cleanly on the X5000, run non-hardware suites, then real native/pixel-shift captures and GUI handoff/close tests with the lens uncovered.
- [x] Check recorded frame IDs/order and brightness stability without imposing universal thresholds; exercise controlled failure recovery without calibration flash operations.
- [x] Record commands, timestamps, output directories, hashes and remaining limitations in the worklog.
