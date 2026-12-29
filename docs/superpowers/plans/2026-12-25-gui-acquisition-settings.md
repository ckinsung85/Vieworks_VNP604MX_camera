# GUI Acquisition Settings and Desktop Launcher Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add shared and pixel-shift-specific GUI settings and a one-click X5000 desktop launcher.

**Architecture:** Two Qt dialogs edit the existing `Config`; `MainWindow` continues to translate it into native child-process arguments. A shell launcher establishes the eGrabber environment and a freedesktop `.desktop` file opens it.

**Tech Stack:** C++17, Qt 5 Widgets, QProcess, GNU Make, Bash, freedesktop desktop entries.

**Spec:** `docs/superpowers/specs/2026-12-25-gui-acquisition-settings-design.md`

## Global Constraints

- Preserve the release → acquisition → live-view restart workflow and do not add camera/stage resets.
- Keep the working tree uncommitted.
- Do not run hardware tests until the user confirms recovery from the camera fault.
- Reuse existing project tests and C++/Qt conventions; add no dependencies.

## Review Focus

- All native outputs disabled must be rejected before releasing the camera; test in Task 1.
- Pixel-shift-only settings must not affect native arguments; test in Task 1.
- Pixel shifting must retain mandatory raw, BayerRG8, fixed ratios, and software triggering; test in Task 1 and existing acquisition tests.
- Closing either dialog with Cancel must leave the previous configuration unchanged; test in Task 1.
- Launcher paths and environment must work from a fresh graphical login shell; verify in Task 2 without opening the camera.

---

### Task 1: Acquisition settings dialogs

**Files:**
- Create: `include/vnp/acquisition_settings_dialog.h`, `src/acquisition_settings_dialog.cpp`
- Modify: `include/vnp/main_window.h`, `src/main_window.cpp`, `Makefile`
- Test: `.superpowers/sdd/2026-12-25-gui-acquisition-settings/validation/acquisition_settings_tests.cpp`

**Interfaces:**
- Produces: `vnp::SharedAcquisitionSettingsDialog(Config &, QWidget *)` and `vnp::PixelShiftSettingsDialog(Config &, QWidget *)`; accepted dialogs update the referenced config, rejected dialogs do not.
- Consumes: existing `vnp::acquisitionArguments(const Config &, bool)` and `MainWindow::startAcquisition(bool)`.

- [ ] **Step 1: Write the failing offscreen GUI test**
  Assert that both settings buttons exist; shared exposure/gain, format, ROI, timeout, trigger, AWB/ratios, output root, raw/BMP/preview and preview scale propagate to native arguments; pixel-specific recalibration, stage display, and individual BMP propagate only to shifted arguments; Cancel preserves config; all native outputs disabled leaves the camera untouched and reports an error; controls disable during acquisition.
- [ ] **Step 2: Compile and run the test to verify missing-dialog failure**
  Compile against the current GUI sources with Qt 5 and run with `QT_QPA_PLATFORM=offscreen`; expect missing header/object failures before implementation.
- [ ] **Step 3: Implement the dialogs and MainWindow integration**
  Use form layouts and range-checked Qt widgets. Add `sharedSettingsButton` and `pixelShiftSettingsButton`, update `config_` only on acceptance, synchronize shared exposure/gain with the main controls, and validate native output selection before `releaseCamera`.
- [ ] **Step 4: Run new and existing non-hardware tests**
  Build `live_view`; run the new test, acquisition process tests, snapshot worker tests, MainWindow save-state tests, and configuration tests. Expect PASS and no compiler warnings from changed files.

### Task 2: Desktop launcher and operator documentation

**Files:**
- Create: `scripts/launch_live_view.sh`, `desktop/VNP604MX_Live_View.desktop`
- Modify: `README.md`
- Create remotely: `/home/comac/Desktop/VNP604MX_Live_View.desktop`
- Create: timestamped worklog under `/home/comac/Desktop/program_readme/01_Projects/壁板紧固件视觉检测/X5000_工控机部署/worklogs`

**Interfaces:**
- Produces: `scripts/launch_live_view.sh` loads `/opt/euresys/egrabber/shell/setup_gentl_paths.sh`, resolves the project root from its own location, and execs `build/live_view` with forwarded arguments.
- Produces: X5000 desktop entry named `VNP-604MX Live View`, executable and pointing to `/home/comac/VNP60MX_image_grabber/scripts/launch_live_view.sh`.

- [ ] **Step 1: Add launcher syntax/path tests**
  Run `bash -n` and a non-camera `--help` launch; verify it prints normal CLI help and exits zero from a working directory outside the project.
- [ ] **Step 2: Install and inspect the X5000 shortcut**
  Synchronize the project, make both scripts executable, run the same `--help` launch remotely, and verify the desktop entry with `desktop-file-validate` when installed or by checking its required keys otherwise.
- [ ] **Step 3: Document the GUI parameters and launcher**
  Add shared/pixel-specific control tables, fixed pixel-shift invariants, session lifetime, storage warning for individual BMP frames, and desktop-launch instructions to README. Record implementation and verification evidence in the worklog.
- [ ] **Step 4: Build and regress on both computers**
  Run clean local and X5000 builds and all non-hardware harnesses affected by shared GUI code. After user-confirmed camera recovery, run `gui_acquisition_hardware_test`; verify native capture, 16 source raws plus combined raw, live-view restart, close rejection, and immediate post-close native acquisition.
- [ ] **Step 5: Review and synchronize**
  Review QProcess and dialog lifetimes, fix actionable findings with regressions, synchronize production/docs files, compare hashes, and leave all changes uncommitted.
