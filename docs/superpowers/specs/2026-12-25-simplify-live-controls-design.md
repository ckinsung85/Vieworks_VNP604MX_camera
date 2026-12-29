# Simplified live-view controls

## Intent

Remove controls whose behavior is available through the acquisition workflow, leaving a compact live-focusing toolbar.

## Approved design

- Remove **Save raw** and **Save BMP**. **Acquire image** is the single native-capture action and can write raw, BMP, preview, and metadata.
- Remove **Exposure**, **Gain**, and **Pixel format** from the upper toolbar. Shared settings is their single editing location.
- Keep **AWB Once**, **Pause/Resume**, **Fit**, **1:1**, and **Focus score** because they remain live-view-specific.
- When Shared settings is accepted, apply exposure, gain, and pixel format to the live worker as well as retaining them for both acquisition buttons. Cancel changes nothing.
- Preserve the existing acquisition release/process/reopen behavior and constructor interfaces used by hardware validation. The now-unused snapshot thread may remain for lifecycle compatibility, but no snapshot controls or snapshot status handling remain in the window.
- Update README and add a timestamped worklog. Verify with offscreen GUI regressions and clean local/X5000 builds; hardware verification remains pending camera recovery.
