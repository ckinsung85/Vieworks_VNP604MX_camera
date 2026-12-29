# Raw and BMP Only Output Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace every PNG/JPEG option and output with BMP while preserving raw acquisition and reconstruction behavior.

**Architecture:** Make the shared `Config` expose one BMP boolean and propagate it through parsing, validation, disk estimates, acquisition output, and metadata. Keep Euresys FormatConverter for demosaicing and BMP writing, with no new dependencies.

**Tech Stack:** C++17, Euresys eGrabber 26.10 FormatConverter, standard library, GNU Make, existing ignored validation harnesses.

**Spec:** `docs/superpowers/specs/2026-12-24-raw-bmp-only-design.md`

## Global Constraints

- Only `.raw` and `.bmp` image files are produced.
- Raw remains mandatory for pixel shifting; BMP defaults to enabled for both programs.
- Removed PNG/JPEG INI keys and CLI options must fail clearly.
- Do not change camera discovery, acquisition, reconstruction, timestamp, or reset behavior.
- Do not add dependencies, commit, push, or configure a remote.

## Review Focus

- Removed options must not be silently accepted; Task 1 tests old INI keys and CLI flags.
- Disabling all three native output classes must fail; Task 1 tests validation.
- Disk estimates must count one BMP per selected output; Task 1 checks native and individual-frame estimates.
- Full 604 MP BMP must have a valid header and exact padded file size; Task 3 validates it on hardware.
- Metadata and README must not retain old output names; Tasks 2 and 3 sweep them.

---

### Task 1: BMP Configuration and Disk Estimates

**Files:**
- Modify: `include/vnp/config.h`, `src/config.cpp`, `src/image_io.cpp`
- Test: `.superpowers/sdd/2026-12-21-vnp604mx-image-grabber/validation/config_test.cpp`, `.superpowers/sdd/2026-12-21-vnp604mx-image-grabber/validation/safety_test.cpp`

**Interfaces:**
- Produces: `bool Config::writeBmp = true`, INI `output.write_bmp`, CLI `--write-bmp`.
- Removes: `writePng`, `writeJpeg`, and their user-facing options.

- [ ] **Step 1:** Update tests for BMP defaults and parsing, removed-option rejection, BMP help, output validation, and BMP disk estimates.
- [ ] **Step 2:** Compile and run both harnesses; confirm failures on missing `writeBmp` and old behavior.
- [ ] **Step 3:** Implement the configuration and estimate changes.
- [ ] **Step 4:** Recompile and run both harnesses; confirm they pass.

### Task 2: BMP Acquisition Outputs and Metadata

**Files:**
- Modify: `include/vnp/image_io.h`, `src/image_io.cpp`, `src/acquire_image.cpp`, `src/acquire_pixel_shift.cpp`

**Interfaces:**
- Produces: `saveBmp(...)` with the same image arguments as the previous encoder helper.
- Produces: the exact BMP filenames and metadata keys in the spec.

- [ ] **Step 1:** Add source-level entry-point checks that fail on old PNG/JPEG branches and require BMP paths for native, preview, individual, and combined outputs.
- [ ] **Step 2:** Run the checks and confirm the old implementation fails.
- [ ] **Step 3:** Replace output branches and metadata with BMP and rename the save helper.
- [ ] **Step 4:** Run entry-point checks and all local harnesses; confirm they pass.

### Task 3: Documentation and Hardware Verification

**Files:**
- Modify: `config.ini`, `README.md`

**Interfaces:**
- Documents: `--write-bmp`, `output.write_bmp`, and only raw+BMP outputs.

- [ ] **Step 1:** Replace sample config and README options, examples, output trees, resource estimates, and validation notes.
- [ ] **Step 2:** Run a clean local build, all five harnesses, option-coverage checks, and stale PNG/JPEG sweeps.
- [ ] **Step 3:** Deploy production files, clean-build on X5000, and compare hashes.
- [ ] **Step 4:** Acquire native BayerRG8 and Mono8 BMP, small-ROI individual BMP frames, and full 604 MP combined BMP. Validate headers, dimensions, bit depth, padded sizes, raw sizes, metadata, StageStatus, and previews.
- [ ] **Step 5:** Request a fresh read-only review, record deferred minors, check `git status`, and keep the uncommitted branch as-is.
