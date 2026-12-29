# High-bit Acquisition Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add optional 10/12-bit native and pixel-shift acquisition while preserving BayerRG8 defaults and compatibility.

**Architecture:** A pixel-format helper centralizes format traits and high-to-8-bit viewing conversion. A typed reconstructor preserves 8-bit and 16-bit BGR outputs behind a common byte-oriented interface; CLI and GUI paths share these helpers.

**Tech Stack:** C++17, Euresys eGrabber/FormatConverter, Qt 5, existing validation harnesses.

**Spec:** `docs/superpowers/specs/2026-12-25-high-bit-acquisition-design.md`

## Global Constraints

- BayerRG8 remains the default; existing 8-bit reconstruction remains byte-for-byte compatible.
- High-bit raw uses 16-bit little-endian samples; BMP/live display are 8-bit derivatives.
- No new dependencies, commits, automatic camera resets, or output filename changes.

## Review Focus

- Samples above 255 must survive raw/reconstruction; test synthetic 10/12-bit values in Task 1 and hardware reads in Task 3.
- Native Mono formats and shifted Bayer formats must not be interchanged; test validation in Task 2.
- GUI native and shifted formats must remain independent; test QProcess arguments in Task 3.
- BMP/preview paths must receive 8-bit buffers of the correct size; test conversion sizes/values in Task 1 and inspect hardware outputs in Task 3.
- Existing 8-bit behavior must remain unchanged; run prior reconstruction/config/GUI/hardware tests in Tasks 2–3.

---

### Task 1: Pixel-format traits and typed reconstruction

**Files:**
- Create: `include/vnp/pixel_format.h`, `src/pixel_format.cpp`
- Modify: `include/vnp/pixel_shift.h`, `src/pixel_shift.cpp`, `include/vnp/image_io.h`, `src/image_io.cpp`
- Test: `.superpowers/sdd/2026-12-25-high-bit-acquisition/validation/pixel_format_tests.cpp`, existing `pixel_shift_test.cpp`

**Interfaces:**
- Produces: format predicates, bits/bytes-per-sample, image byte count, 8-bit viewing format/conversion, and raw pointer writing.
- Produces: `Bayer16ReconstructorBase`, `Bayer16Reconstructor` (8-bit), and `Bayer16Reconstructor16` (16-bit), all accepting raw byte buffers.

- [ ] **Step 1: Write failing tests** for format traits, 10→8 and 12→8 conversion, little-endian sample preservation, high-bit BGR mapping, and invalid sizes.
- [ ] **Step 2: Compile/run and observe missing-interface failures.**
- [ ] **Step 3: Implement traits, conversion, raw byte writing, and typed reconstruction.**
- [ ] **Step 4: Run new tests and existing supplier-equivalence tests; expect PASS.**

### Task 2: Standalone high-bit acquisition

**Files:**
- Modify: `include/vnp/config.h`, `src/config.cpp`, `src/camera.cpp`, `src/acquire_image.cpp`, `src/acquire_pixel_shift.cpp`, `src/image_io.cpp`, `config.ini`, `Makefile`
- Test: existing config/native-helper tests plus Task 1 tests

**Interfaces:**
- Consumes: Task 1 traits and reconstructor base.
- Preserves: `--pixel-format` and all existing output options.

- [ ] **Step 1: Add failing config/size/metadata-path tests** for all six native formats, three shifted formats, BayerRG8 defaults, and high-bit byte estimates.
- [ ] **Step 2: Observe validation failures, then implement configuration and acquisition changes.**
- [ ] **Step 3: Build and run all non-hardware acquisition/reconstruction tests locally and on X5000.**
- [ ] **Step 4: Probe small-ROI hardware formats before full-resolution runs; preserve raw diagnostic outputs.**

### Task 3: GUI settings, documentation, and end-to-end verification

**Files:**
- Modify: `src/acquisition_process.cpp`, `src/acquisition_settings_dialog.cpp`, `src/main_window.cpp`, `src/camera_worker.cpp`, `README.md`
- Test: existing acquisition settings/hardware harnesses; timestamped worklog

**Interfaces:**
- Adds `Config::pixelShiftPixelFormat` for independent GUI sequence selection; standalone behavior remains controlled by `Config::pixelFormat`.

- [ ] **Step 1: Add failing GUI tests** for all choices, independent native/shifted arguments, and unchanged defaults.
- [ ] **Step 2: Implement GUI format propagation and high-bit live conversion; run offscreen tests.**
- [ ] **Step 3: Run native/shifted high-bit hardware captures and GUI handoff; validate raw as little-endian uint16 and inspect BMP.**
- [ ] **Step 4: Review, update README/config/help/worklog, clean-build both computers, synchronize hashes, and leave uncommitted.**
