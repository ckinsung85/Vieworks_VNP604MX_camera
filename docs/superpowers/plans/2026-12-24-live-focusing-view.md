# Live Focusing View Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [x]`) syntax for tracking.

**Goal:** Build a Qt live-view program for native VNP-604MX focusing with rectangle zoom, camera controls, focus scoring, and raw+BMP snapshots.

**Architecture:** A worker QObject owns all eGrabber operations on a QThread and emits immutable QImage frames. A QWidget handles sensor-coordinate view geometry; a main window connects camera controls and snapshot operations. Pure focus-score code remains independently testable without Qt.

**Tech Stack:** C++17, Qt 5.15 Widgets/Gui/Core, Euresys eGrabber 26.10, GNU Make, existing ignored C++ validation harnesses.

**Spec:** `docs/superpowers/specs/2026-12-24-live-focusing-view-design.md`

## Global Constraints

- Produce `build/live_view`; preserve `acquire_image` and `acquire_pixel_shift` behavior.
- Use native Mono8/BayerRG8 only; no pixel shifting, OpenCV, Python GUI, DeviceReset, or StageReset.
- Preserve built-in defaults → optional `--config` → CLI overrides and exposure in milliseconds.
- Snapshot layout is `YYMMDD_HHMMSS_images/image.raw`, `image.bmp`, and `metadata.ini`.
- Do not commit or push.

## Review Focus

- Selection outside image bounds must clamp to valid sensor coordinates; test in Task 2.
- A uniform or tiny focus region must produce a defined zero score; test in Task 1.
- GUI shutdown and pixel-format changes must stop/restart acquisition without device resets; inspect and hardware-test in Task 3.
- Snapshot must retain full native dimensions even while zoomed; hardware-test in Task 4.
- New-frame dimensions must reset stale zoom/selection state; test in Task 2.

---

### Task 1: Focus Metric

**Files:**
- Create: `include/vnp/focus_metric.h`, `src/focus_metric.cpp`
- Test: `.superpowers/sdd/2026-12-24-live-focusing-view/validation/focus_metric_tests.cpp`

**Interfaces:**
- Produces: `vnp::ImageRect {int x,y,width,height}`.
- Produces: `vnp::ImageRect clampRect(ImageRect, std::size_t imageWidth, std::size_t imageHeight)`.
- Produces: `double focusScore(const std::uint8_t *, std::size_t width, std::size_t height, std::size_t channels, std::size_t rowStride, ImageRect)`.

- [x] Write tests for uniform zero, edge greater than uniform, RGB equivalence to Mono8 luminance, clamped rectangles, empty/tiny regions, null data, unsupported channels, and short strides.
- [x] Compile and run the test; confirm missing-header failure before implementation.
- [x] Implement clamping and mean squared adjacent-pixel luminance gradients, excluding the rectangle's last row/column.
- [x] Rebuild and confirm all assertions pass.

### Task 2: Sensor-Coordinate Image View

**Files:**
- Create: `include/vnp/image_view.h`, `src/image_view.cpp`
- Test: `.superpowers/sdd/2026-12-24-live-focusing-view/validation/image_view_tests.cpp`

**Interfaces:**
- Consumes: `QImage` Mono8/RGB8 frames.
- Produces: `ImageView::setImage(const QImage &)`, `setFit()`, `setActualSize()`, `zoom()`, `selectedRect()`, `imagePoint(QPoint)`, and `selectionChanged(QRect)`.
- Uses Task 1 clamping semantics for selection coordinates.

- [x] Write an offscreen Qt harness for fit mapping, rectangle selection, clamped drag, 1:1, wheel zoom bounds, dimension-change reset, and same-dimension selection retention.
- [x] Build with Qt5 and `QT_QPA_PLATFORM=offscreen`; confirm missing-header failure.
- [x] Implement paint, fit/fixed-scale geometry, left-drag selection, cursor-centered wheel zoom, middle-drag pan, and Escape fit reset.
- [x] Rebuild and run the harness; confirm all checks pass.

### Task 3: Camera Worker, Main Window, and Build

**Files:**
- Create: `include/vnp/camera_worker.h`, `src/camera_worker.cpp`, `include/vnp/main_window.h`, `src/main_window.cpp`, `src/live_view.cpp`
- Modify: `Makefile`
- Test: `.superpowers/sdd/2026-12-24-live-focusing-view/validation/gui_hardware_test.cpp`

**Interfaces:**
- Consumes: existing `vnp::Camera`, `Config`, `Frame`, `saveBmp`, `writeRaw`, and output-directory helpers.
- Produces: `CameraWorker` queued slots for start/stop, exposure, gain, AWB Once, pixel format, pause, focus rectangle/enable, and snapshot.
- Produces: `LiveFrame` containing QImage, raw bytes, dimensions/format, frame/timestamp, FPS, focus rectangle/score, and white-balance summary.

- [x] Add qmake-derived Qt5 include/library/moc rules and a failing build target for the not-yet-implemented sources.
- [x] Implement one-frame-at-a-time QTimer acquisition, native validation, QImage ownership/copy, immutable frame emission, queued camera controls, error reporting, and orderly stop.
- [x] Implement toolbar/status controls, nonmodal errors, snapshot worker requests, closeEvent shutdown, and `live_view` CLI entry point.
- [x] Clean-build locally; run all existing and new logic tests.
- [x] Deploy to X5000, clean-build, and run real-camera offscreen GUI validation including exposure/gain changes, AWB, Mono8/BayerRG8 restart, pause/resume, focus selection, and shutdown.

### Task 4: Snapshot, Documentation, and End-to-End Verification

**Files:**
- Modify: `README.md`
- Create: X5000 worklog `/home/comac/Desktop/program_readme/01_Projects/壁板紧固件视觉检测/X5000_工控机部署/worklogs/YYMMDD_HHMMSS_VNP604MX_Live_Focusing_GUI.md`
- Test: X5000 hardware validation output

- [x] Snapshot a zoomed live frame; validate 14,192×10,640 raw/BMP sizes, metadata, and no crop.
- [x] Inspect an offscreen window capture and verify overview, controls, rectangle detail, FPS/focus labels, and saved image readability.
- [x] Document build/run commands, every control, mouse interaction, performance expectations, focus-score interpretation, snapshot layout, and troubleshooting.
- [x] Record commands, environment, verification evidence, limitations, and output paths in the timestamped worklog.
- [x] Synchronize production/docs, compare SHA-256 hashes, rerun clean builds/tests after the last code change, and inspect repository status without committing.
