# Asynchronous Split Snapshot Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [x]`) syntax for tracking.

**Goal:** Prevent snapshot disk work from stopping live acquisition and provide independent Save raw and Save BMP buttons.

**Architecture:** A dedicated SnapshotWorker QThread writes immutable LiveFrame data. BMP output reuses its QImage; no camera SDK object is touched by the snapshot thread. MainWindow owns two save buttons and orderly shutdown of both worker threads.

**Tech Stack:** C++17, Qt5 Widgets/Gui/Core, existing raw/output helpers, GNU Make.

**Spec:** `docs/superpowers/specs/2026-12-24-async-split-snapshot-design.md`

## Global Constraints

- Preserve `YYMMDD_HHMMSSmsmsms_image`, full-native dimensions, and frame-owned metadata.
- Raw click writes raw+metadata only; BMP click writes BMP+metadata only.
- No camera SDK calls, DeviceReset, or StageReset on the snapshot thread.
- No commits or push.

## Review Focus

- BMP saving must continue frame delivery; hardware-test in Task 2.
- A raw-only directory must not contain BMP and vice versa; test in Task 1.
- BMP pixels must match the converted display image; test in Tasks 1 and 2.
- Closing during queued disk work must finish orderly without deleting output; hardware-test in Task 2.
- Existing frame metadata must remain attached to the saved frame; test in Task 1.

---

### Task 1: SnapshotWorker and Split Output

**Files:**
- Create: `include/vnp/snapshot_worker.h`, `src/snapshot_worker.cpp`
- Modify: `Makefile`
- Test: `.superpowers/sdd/2026-12-24-async-split-snapshot/validation/snapshot_worker_tests.cpp`

**Interfaces:**
- Consumes: `vnp::LiveFramePtr`, `createCaptureDirectory`, `writeRaw`.
- Produces: `SnapshotWorker::saveRaw(LiveFramePtr, QString)`, `saveBmp(LiveFramePtr, QString)`, `snapshotSaved(QString)`, `snapshotFailed(QString)`.

- [x] Write a synthetic-frame test for raw-only and BMP-only directories, exact raw bytes, QImage-decoded BMP pixels/dimensions, and old-frame exposure/gain metadata.
- [x] Compile and confirm failure because SnapshotWorker is missing.
- [x] Implement the worker, QImage BMP output, metadata, and Make/moc rules.
- [x] Run the test and existing logic suite to green.

### Task 2: GUI Wiring and Nonblocking Hardware Regression

**Files:**
- Modify: `include/vnp/main_window.h`, `src/main_window.cpp`, `src/live_view.cpp`, `include/vnp/camera_worker.h`, `src/camera_worker.cpp`
- Create: `.superpowers/sdd/2026-12-24-async-split-snapshot/validation/gui_hardware_test.cpp`

**Interfaces:**
- MainWindow receives CameraWorker and SnapshotWorker plus their QThreads.
- Buttons are `saveRawButton` and `saveBmpButton`; no combined `snapshotButton` remains.

- [x] Change the harness to require both buttons, raw-only/BMP-only outputs, new live frames during BMP writing, repeated 200 ms saves, no dimension errors, and clean shutdown; confirm it fails on the old interface/behavior.
- [x] Remove camera-worker snapshot code and route queued requests to SnapshotWorker; disable both buttons during writes and drain the snapshot thread on close.
- [x] Clean-build locally and on X5000; run the complete real-camera harness and inspect a preview decoded from the new BMP.
- [x] Run all existing and new regressions.

### Task 3: Documentation and Final Review

**Files:**
- Modify: `README.md`, existing live-view worklog
- Create: new timestamped X5000 worklog for this correction

- [x] Document the verified raw/BMP arithmetic, viewer limitation evidence, separate buttons/directories, asynchronous design, commands, failures, and new hardware results.
- [x] Synchronize files and compare SHA-256 hashes.
- [x] Request one read-only review, fix Critical/Important findings with regressions, inspect git status, and retain the zero-commit working tree.
