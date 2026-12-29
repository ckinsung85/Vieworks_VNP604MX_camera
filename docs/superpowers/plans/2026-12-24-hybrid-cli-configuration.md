# Hybrid Command-Line Configuration Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add built-in defaults, optional `--config` presets, command-line overrides in milliseconds, and second-resolution capture directory names to both acquisition programs.

**Architecture:** Extend the shared configuration module with a small standard-library command-line parser layered over the existing INI parser. Keep camera and output behavior unchanged after the validated `Config` is produced; update only the two entry points, timestamp formatting, metadata units, sample configuration, and documentation.

**Tech Stack:** C++17, standard library, Euresys eGrabber 26.10, GNU Make, existing ignored C++ validation harnesses.

**Spec:** `docs/superpowers/specs/2026-12-24-hybrid-cli-configuration-design.md`

## Global Constraints

- Preserve the existing camera discovery, acquisition, reconstruction, and raw-output behavior.
- Precedence is built-in defaults, optional `--config`, then left-to-right CLI overrides.
- Exposure accepts 0.001–60000 ms and is stored internally as microseconds.
- Do not add runtime dependencies or automatic device/stage resets.
- Keep validation harnesses under ignored `.superpowers/`; do not commit, push, or add a remote.

## Review Focus

- Missing option values and unknown options must fail before camera access; Task 1 tests both.
- A partial INI file must retain unspecified built-in defaults; Task 1 tests this explicitly.
- CLI values must override INI values regardless of option order; Task 1 tests `--config` first and last.
- Decimal millisecond conversion must remain finite and in range; Task 1 tests 0.5 ms and invalid values.
- Second-resolution folders must never overwrite an existing capture; Task 2 tests the pattern and collision.

---

### Task 1: Hybrid Configuration Parser

**Files:**
- Modify: `include/vnp/config.h`
- Modify: `src/config.cpp`
- Modify: `src/acquire_image.cpp`
- Modify: `src/acquire_pixel_shift.cpp`
- Test: `.superpowers/sdd/2026-12-21-vnp604mx-image-grabber/validation/config_test.cpp`

**Interfaces:**
- Produces: `struct CommandLineResult { Config config; bool help; };`
- Produces: `CommandLineResult parseCommandLine(int argc, char **argv);`
- Produces: `std::string commandLineHelp(const std::string &programName);`
- Changes: INI files use `camera.exposure_time_ms` instead of `camera.exposure_time_us`.

- [ ] **Step 1:** Extend the config harness with assertions for all defaults, every CLI mapping, partial INI loading, config/CLI precedence in either order, 0.5 ms conversion, AWB case conversion, help, duplicate config, unknown options, missing values, and invalid numbers.
- [ ] **Step 2:** Compile and run the harness; confirm it fails because the new interfaces do not exist.
- [ ] **Step 3:** Implement the parser and help text, and make both entry points return after help or validate the parsed config before capture.
- [ ] **Step 4:** Recompile and run the harness; confirm all parser assertions pass.

### Task 2: Seconds-Based Capture Names

**Files:**
- Modify: `src/image_io.cpp`
- Test: `.superpowers/sdd/2026-12-21-vnp604mx-image-grabber/validation/native_helpers_test.cpp`

**Interfaces:**
- Preserves: `std::filesystem::path createCaptureDirectory(const std::filesystem::path &dataRoot);`

- [ ] **Step 1:** Change the timestamp assertion to `[0-9]{6}_[0-9]{6}_images`, retaining the immediate collision assertion.
- [ ] **Step 2:** Compile and run the native-helper harness; confirm the new timestamp assertion fails against the old formatter.
- [ ] **Step 3:** Add `%S` to the capture formatter; retain the existing camera-reported microsecond metadata.
- [ ] **Step 4:** Recompile and run the native-helper harness; confirm timestamp, collision, preview, trigger, and raw-output checks pass.

### Task 3: Documentation and End-to-End Verification

**Files:**
- Modify: `config.ini`
- Modify: `README.md`

**Interfaces:**
- Documents: `acquire_image [--config <path>] [--option <value> ...]` and the equivalent pixel-shift invocation.

- [ ] **Step 1:** Update the sample INI and README with precedence, all option names/defaults, millisecond examples, help commands, and `YYMMDD_HHMMSS_images` output examples.
- [ ] **Step 2:** Run a clean local build and all existing validation harnesses; confirm no compiler warnings or regressions.
- [ ] **Step 3:** Deploy the changed production files to the X5000, run a clean build, and compare local/remote production files.
- [ ] **Step 4:** On the X5000, verify both help paths, invalid invocation failure before capture, and a real native acquisition using config plus a CLI exposure override. Confirm the output folder includes seconds and metadata records the camera-reported exposure corresponding to the override.
- [ ] **Step 5:** Check `git status`, remove only temporary artifacts created for this change that are not needed, and report verification evidence.
