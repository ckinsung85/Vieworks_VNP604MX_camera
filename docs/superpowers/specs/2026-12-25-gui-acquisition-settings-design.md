# GUI acquisition settings and desktop launcher

## Intent

Let the user configure native and pixel-shift captures from `live_view` without editing an INI file or opening a terminal, and open the application from the X5000 desktop.

## Design

- Keep the existing Exposure and Gain controls as shared acquisition settings. Their current values are already copied into the native child process.
- Add **Shared settings** beside the acquisition buttons. A modal dialog edits native format, ROI, acquisition timeout, native trigger, white-balance mode and ratios, output directory, raw/BMP/preview selection, and preview scale. Values apply to both acquisition buttons where the mode supports them.
- Add **Pixel-shift settings** in the same row. Its dialog edits automatic recalibration, stage-index display, and individual source-frame BMP output. It displays the enforced Bayer16Frame, 16-frame, multishot sequence as read-only information.
- Pixel shifting continues to force BayerRG8, fixed white-balance ratios, raw source frames, and software triggering. Native-only controls are documented as such in the shared dialog.
- Validate output selection before releasing the live camera: native capture needs at least one output; preview scale and numeric widgets enforce their accepted ranges. Pixel-shift raw output is mandatory and need not be editable.
- Preserve the existing release → child `QProcess` → result → live-view restart workflow. Disable settings and acquisition controls while a child runs. Settings last for the current application session; the INI remains the persistent-preset mechanism.
- Add a project launcher script that loads the eGrabber environment, enters the project, and execs `build/live_view`. Install an executable `VNP604MX_Live_View.desktop` shortcut on the X5000 desktop, using that script and the project icon/name.

## Approaches considered

- **Dialogs plus a launcher (selected):** keeps the focusing window compact while exposing all meaningful controls, and reuses the validated command-line argument path.
- **Every field permanently in the toolbar:** avoids an extra click but makes the full-resolution focusing display too crowded.
- **Separate duplicated settings for each mode:** makes common values disagree and contradicts the requested sharing.

## Constraints and verification

- No camera or stage reset is added.
- No hardware run until the existing camera fault has been cleared by the user.
- Add offscreen GUI regression tests for control presence, shared/pixel-specific propagation, invalid native output rejection, and disabled controls during acquisition.
- Rebuild and run existing non-hardware harnesses locally and on X5000. Run the full hardware handoff harness after camera recovery.
- Update README usage and the timestamped X5000 worklog. Keep the working tree uncommitted.
