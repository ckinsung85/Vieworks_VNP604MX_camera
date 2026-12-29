# Asynchronous Split Snapshot Design

## Findings

The user's `data/261224_174555_images` raw and BMP both contain valid nonzero image data. Raw is exactly 151,002,880 bytes (14,192 × 10,640 BayerRG8). BMP is exactly 453,008,694 bytes: 54-byte header + 14,192 × 10,640 × 3 RGB bytes. Its header is valid and a directly decoded 887 × 665 preview shows the correct scene. The black display is an image-viewer rendering limitation for this large BMP, not empty output.

The screenshot also shows acquisition stopped on `Native frame dimensions differ from the configured ROI` after saving. The camera worker currently writes raw and converts/writes BMP on its acquisition thread. Only three grabber buffers are allocated, so disk/conversion work can prevent buffer draining and stop live display.

## Selected Approach

Add a dedicated `SnapshotWorker` on its own `QThread`. Replace the combined button with **Save raw** and **Save BMP**. Raw saving uses the existing checked raw writer. BMP saving uses the immutable frame's already converted `QImage`, avoiding another Bayer conversion and all eGrabber access on the snapshot thread. Each click creates an independent `YYMMDD_HHMMSSmsmsms_image` directory containing only the requested image plus `metadata.ini`.

Disable both buttons while a save is active; completion/failure re-enables them. Close the camera worker first, then quit the snapshot thread in queued order and wait for outstanding disk work.

## Alternatives

- More grabber buffers: reduces overruns but display processing still stops during save.
- Keep one worker and skip invalid frames: hides the symptom while disk work continues to block acquisition.
- GUI-thread saving: blocks all user interaction and is rejected.

## Verification

- Synthetic split-save tests verify file selection, raw size, BMP dimensions/pixels, and frame-owned metadata.
- Real-camera 200 ms tests repeatedly save during live acquisition and require new frames before BMP completion, no dimension errors, separate raw/BMP outputs, and clean shutdown.
- Decode and visually inspect the newly written full BMP through a downsampled preview.
- Preserve all existing acquisition and live-view regression tests.

## Constraints

No OpenCV, Python runtime, DeviceReset, StageReset, commits, or push. Preserve native raw+BMP formats and timestamped output naming.
