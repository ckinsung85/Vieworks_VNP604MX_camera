# Simplify Live Controls Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Remove snapshot buttons and duplicated live camera controls while preserving acquisition and focusing behavior.

**Architecture:** `MainWindow` retains only live-specific controls. `SharedAcquisitionSettingsDialog` remains the single editor for exposure, gain, and format, and accepted values are queued to the existing worker slots.

**Tech Stack:** C++17, Qt 5 Widgets, existing offscreen test harnesses.

**Spec:** `docs/superpowers/specs/2026-12-25-simplify-live-controls-design.md`

## Global Constraints

- Keep changes uncommitted and preserve the MainWindow constructor used by hardware tests.
- Do not access the camera before user-confirmed recovery.
- Keep AWB Once, Pause/Resume, Fit, 1:1, Focus score, both acquisition buttons, and both settings buttons.

## Review Focus

- Removed controls must be absent while all live-specific controls remain; test in Task 1.
- Accepted shared settings must still reach native and pixel-shift arguments; reuse the fake-process assertions in Task 1.
- No snapshot completion/error may overwrite acquisition status; remove snapshot signal handling in Task 1 and retain status checks in the existing GUI test.

---

### Task 1: Simplified toolbar

**Files:**
- Modify: `include/vnp/main_window.h`, `src/main_window.cpp`, `README.md`
- Test: `.superpowers/sdd/2026-12-25-gui-acquisition-settings/validation/acquisition_settings_tests.cpp`

**Interfaces:**
- Consumes: existing `SharedAcquisitionSettingsDialog`, `CameraWorker::setExposureTimeMs`, `setGain`, and `setPixelFormat`.
- Preserves: existing MainWindow constructor and acquisition signals.

- [ ] **Step 1: Add the failing regression**
  Assert `saveRawButton`, `saveBmpButton`, `exposureSpinBox`, `gainSpinBox`, and `pixelFormatComboBox` are absent; assert AWB, pause, focus, acquisition, and settings controls remain.
- [ ] **Step 2: Run the offscreen test and observe failure**
  Expect the removed-control assertion to fail against the current window.
- [ ] **Step 3: Implement the simplified toolbar**
  Remove those widgets, snapshot button state/signal handling, and `startSave`. On accepted shared settings, queue exposure, gain, and format to the worker. Acquisition reads `config_` directly.
- [ ] **Step 4: Verify and document**
  Run the GUI, acquisition argument, worker, launcher, and config tests; clean-build locally and on X5000; synchronize hashes. Update README and create a timestamped worklog. Run hardware handoff only after camera recovery.
