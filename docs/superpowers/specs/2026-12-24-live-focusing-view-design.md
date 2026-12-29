# VNP-604MX Live Focusing View Design

## Intent

Add a native live-view program for framing and focusing the VNP-604MX while the user manually adjusts the lens aperture or focus. The full-sensor overview preserves framing; a rectangle-selected detail view uses the original pixels so downsampling does not hide focus errors.

## Goals

- Build `build/live_view` as a third C++17 executable in the existing project.
- Acquire continuous native Mono8 or BayerRG8 frames on a worker thread.
- Display a full-image fit view, rectangle zoom, mouse-wheel zoom, pan, 1:1 view, and fit reset.
- Provide exposure-ms, gain, pixel-format, AWB Once, pause/resume, and snapshot controls.
- Calculate an optional Tenengrad focus score only inside the selected sensor rectangle.
- Save the latest complete native frame as `image.raw` and `image.bmp` in the existing timestamped output layout.
- Report acquisition FPS, frame number, dimensions, zoom, and focus score.
- Reuse the current CLI/INI precedence and camera configuration.

## Non-goals

- Pixel-shift acquisition or reconstruction in the live display.
- Motorized aperture or lens control.
- A promised 30/60 FPS full-sensor display.
- Changing the camera ROI when selecting a display rectangle.
- Browser, Python, or OpenCV user interfaces.

## Constraints

- Ubuntu 22.04 x86_64 on the X5000 IPC; Euresys eGrabber 26.10.0.11.
- Qt 5.15.3 Widgets is already installed locally and on the X5000.
- Camera discovery, configuration, and capture run on the IPC with the Coaxlink card.
- No automatic `DeviceReset` or `StageReset`.
- Keep the existing no-commit/no-push repository state unless the user requests otherwise.
- Snapshot directories remain `YYMMDD_HHMMSS_images`; outputs remain raw and BMP only.

## Approaches

1. **Qt Widgets native GUI (selected).** It matches C++17, supports custom zoom/pan and camera controls, and avoids image transport and web encoding. It adds Qt build rules and generated moc sources.
2. **OpenCV HighGUI.** A smaller display prototype, but weaker controls and a new OpenCV dependency; the project deliberately has no OpenCV dependency.
3. **Browser interface.** Convenient remote access, but encoding and transporting full-resolution frames adds latency and complexity unsuitable for the initial focusing tool.

## Design

`CameraWorker` lives in a `QThread`. A single-shot `QTimer` schedules one capture at a time, allowing queued exposure, gain, AWB, pixel-format, pause, snapshot, and stop operations between frames. The worker owns `vnp::Camera` and `Euresys::FormatConverter`, validates each native frame, converts it to an owned `QImage`, and emits a shared immutable frame. GUI rendering never accesses the grabber.

`ImageView` owns display geometry only. Fit mode centers a scaled full image. Rectangle selection maps widget coordinates back to clamped sensor coordinates, emits the focus rectangle, and zooms toward that region at up to 1:1. Wheel zoom is cursor-centered, middle-drag pans, `Esc` restores fit, and toolbar buttons provide Fit and 1:1. The image buffer remains native-resolution regardless of display scale.

The focus helper computes a mean squared horizontal/vertical luminance-gradient score over the selected rectangle using the converted Mono8/RGB8 image. Uniform areas score zero. The score is comparative for a fixed scene, exposure, and rectangle; it is not an absolute focus measurement.

Snapshot requests carry the latest shared frame back to the worker. The worker writes raw, BMP, and metadata while the GUI remains responsive. Errors appear in the status area and standard error without a modal dialog that would block unattended hardware validation.

## Verification

- Pure C++ tests pin focus scores, rectangle clamping, and invalid-input behavior.
- Qt offscreen tests pin image-coordinate mapping, rectangle selection, fit/1:1 behavior, and zoom limits.
- Existing acquisition tests and clean local builds guard the shared configuration and capture code.
- On the X5000, run the GUI offscreen with real camera acquisition, exercise controls and snapshot, inspect the rendered window, and validate raw/BMP dimensions and metadata.
- Synchronize production and documentation files between both computers and compare hashes.

## Builder Decisions

- Use qmake queries rather than pkg-config because pkg-config is absent on the X5000.
- Use Qt5 Widgets/Gui/Core and moc through the existing GNU Make build.
- Save the full frame rather than the selected display crop.
- Keep a selection unchanged between frames of the same dimensions; reset view state if dimensions change.
