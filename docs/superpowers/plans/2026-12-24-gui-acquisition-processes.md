# GUI Acquisition Processes Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add safe native and pixel-shift acquisition buttons to live view with deterministic camera release and automatic live-view reopening.

**Architecture:** MainWindow coordinates QProcess and camera-worker lifetime. Existing executables run sequentially with full effective CLI arguments; CameraWorker synchronously releases SDK objects before handoff and creates fresh objects on restart.

**Tech Stack:** C++17, Qt5 QProcess, existing CameraWorker/MainWindow and acquisition executables.

**Spec:** `docs/superpowers/specs/2026-12-24-gui-acquisition-processes-design.md`

## Global Constraints

- Never run live view and an acquisition process concurrently.
- Pixel shifting forces BayerRG8; native preserves configured Mono8/BayerRG8.
- No DeviceReset, StageReset, commits, or push.
- Current GUI exposure/gain override startup values for acquisition and live restart.

## Review Focus

- Camera SDK objects must be destroyed before QProcess starts and before GUI close returns; hardware-test in Task 2.
- Process failure must be visible and must still attempt live reopen; test in Task 2.
- Pixel-shift completion must not race an early live reopen; hardware-test in Task 2.
- GUI close during external acquisition must not terminate the child; test in Task 2.
- Existing snapshot completion must not use a deleted camera worker; existing harness in Task 2.

---

### Task 1: Arguments and Explicit Camera Release

**Files:**
- Create: `include/vnp/acquisition_process.h`, `src/acquisition_process.cpp`
- Modify: `include/vnp/camera_worker.h`, `src/camera_worker.cpp`, `Makefile`
- Test: `.superpowers/sdd/2026-12-24-gui-acquisition-processes/validation/acquisition_process_tests.cpp`

**Interfaces:**
- Produces: `QStringList vnp::acquisitionArguments(const Config &, bool pixelShift)`.
- Produces: `CameraWorker::releaseCamera()`; idempotent stop + converter/camera destruction. `start()` reuses its QTimer safely.

- [ ] Write argument tests for native Mono8, pixel-shift BayerRG8, current exposure/gain, ROI, trigger/WB, and output options; confirm missing-function failure.
- [ ] Implement arguments and release/start lifecycle; run unit and existing logic tests.

### Task 2: QProcess Buttons and Hardware Handoff

**Files:**
- Modify: `include/vnp/main_window.h`, `src/main_window.cpp`
- Test: `.superpowers/sdd/2026-12-24-gui-acquisition-processes/validation/gui_acquisition_hardware_test.cpp`

**Interfaces:**
- Buttons: `acquireImageButton`, `acquirePixelShiftButton`.
- Signals: `acquisitionStarted(bool pixelShift)`, `acquisitionFinished(bool pixelShift, int exitCode)` for automation/status.

- [ ] Write the real-camera handoff test for native success/live resume, pixel-shift success/live resume, immediate native acquisition after GUI close, and close rejection while QProcess is active; confirm it fails on missing controls.
- [ ] Implement QProcess lifecycle, visible output/error handling, control disabling, and normal-close release.
- [ ] Clean-build locally/X5000 and run native, pixel-shift, snapshot, and immediate-close hardware regressions after camera recovery.

### Task 3: Documentation and Review

**Files:**
- Modify: `README.md`
- Create: timestamped X5000 diagnosis/worklog

- [ ] Document persistent-fault evidence, why waiting did not recover it, button workflow, process output, and exact verification.
- [ ] Synchronize/hash files, request a read-only review, fix Critical/Important findings with regressions, and inspect repository state without committing.
