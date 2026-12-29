# VNP604MX C++ Image Grabber Design

## Intent

Create a Git-ready C++17 project at `Desktop/git_program/VNP60MX_image_grabber` for the Vieworks VNP-604MX-C6H0 connected to the X5000's Euresys Coaxlink Quad G3. Provide one native-acquisition executable and one Bayer16Frame acquisition/reconstruction executable. Replace the inline experimental Python workflow with reusable, configurable programs.

## Verified Constraints

- Use eGrabber's `EGrabberDiscovery` and open `discovery.cameras(0)`; this was the successful acquisition path on the X5000.
- Target eGrabber 26.10.0.11 at `/opt/euresys/egrabber` and Ubuntu 22.04 x86_64.
- Native output is 14,192 × 10,640. Bayer16Frame output is 28,384 × 21,280 = 604,011,520 pixels.
- The connected color camera exposes Bayer4Frame/Bayer16Frame, not Mono4Frame.
- The initial supported formats are Mono8 for native grayscale and BayerRG8 for native color and pixel shifting. Packed 10/12-bit formats are outside this version.
- The supplier's 8-bit `PixelPosSetColorRGB888` BayerRG branch writes BGR8. Raw Bayer frames are rearranged directly without demosaicing them first.
- The supplier reconstruction leaves incomplete color in the first two output rows and columns. Preserve the full canvas and start previews at `(2,2)`.
- `StageStatus` must be zero before and after a clean Bayer16Frame sequence.
- The camera and scene must remain stationary during a 16-shot sequence.

## Goals

1. Provide `acquire_image` for native Mono8 or BayerRG8 acquisition.
2. Provide `acquire_pixel_shift` for 16 distinct Bayer16Frame captures and PC-side 604 MP BGR8 reconstruction.
3. Use a single editable `config.ini` for camera, acquisition, white-balance, output, and pixel-shift parameters.
4. Preserve raw data and use the requested filenames.
5. Include clear build/run documentation, error messages, and capture metadata.
6. Initialize a local Git repository without pushing or configuring a remote.

## Non-Goals

- Mono4Frame, Mono9Frame, Bayer4Frame, 10/12-bit reconstruction, GPU processing, a GUI, camera calibration, and device firmware changes.
- Automatic `DeviceReset` or `StageReset` on failure. Report the status and recovery instructions instead.
- Claims of calibrated optical resolution or MTF from the current defocused test scene.
- Installing dependencies or changing the X5000 during local project creation.

## Approaches

### Chosen: Shared C++ core and two executables

Use eGrabber and FormatConverter with the C++ standard library. Shared modules handle INI parsing, camera configuration/acquisition, file output, metadata, previews, and reconstruction. Euresys `FormatConverter::Auto.saveToDisk()` supports `.png`, `.jpg/.jpeg`, `.raw`, and other formats directly, so no separate encoder library is needed. This avoids duplicated camera logic and additional runtime dependencies.

### Rejected: Two independent programs

Duplicating discovery, output, and error handling would make the programs easier to diverge and harder to maintain.

### Rejected: C++ acquisition with Python reconstruction

This would add Python/NumPy deployment requirements and process/data-transfer overhead. The reconstruction is implemented directly in C++ using the validated supplier algorithm.

## Project Structure

```text
VNP60MX_image_grabber/
├── Makefile
├── config.ini
├── README.md
├── .gitignore
├── docs/superpowers/specs/
│   └── 2026-12-21-vnp604mx-image-grabber-design.md
├── include/vnp/
│   ├── config.h
│   ├── camera.h
│   ├── image_io.h
│   └── pixel_shift.h
└── src/
    ├── config.cpp
    ├── camera.cpp
    ├── image_io.cpp
    ├── pixel_shift.cpp
    ├── acquire_image.cpp
    └── acquire_pixel_shift.cpp
```

Build outputs go to `build/`; captured images go to `data/`; both are ignored by Git.

## Configuration

Use a documented, sectioned `key=value` INI file parsed by a small standard-library parser. Reject unknown sections/keys and invalid values so spelling mistakes cannot silently select unintended camera behavior.

### Camera and acquisition

- `pixel_format`: `Mono8` or `BayerRG8` for native acquisition.
- `exposure_time_us` (default 200000), `gain` (default 1.0).
- `width`, `height`, `offset_x`, `offset_y` with full-resolution defaults.
- `acquisition_timeout_ms` (default 60000).
- Native `trigger_mode` (`Off`/`On`) and `trigger_source` (default `Software`). If native triggering is On with Software, issue one software trigger per acquired frame after starting acquisition: two for white-balance `Once`, otherwise one. With an external source such as Line0 or CXPin, do not issue a software trigger; wait for each externally triggered frame until `acquisition_timeout_ms` expires.

### White balance

- `balance_white_auto`: `Off` or `Once`.
- `balance_ratio_red`, `balance_ratio_green`, `balance_ratio_blue`, defaulting to the measured values 1.257160, 1.0, and 2.170229.
- For native color capture with `Once`, use one two-frame acquisition: acquire and discard the conditioning frame, acquire the saved frame, then confirm the feature returns to Off and print the resulting ratios. Avoid a stop/restart between the frames because this camera/SDK intermittently rejects the second start.
- Pixel shifting uses the configured ratios as its starting point. It does not run auto white balance during the 16-frame sequence.

### Pixel shifting

- Fixed validated mode: `Bayer16Frame`, 16 frames, 2× horizontal and vertical resolution.
- `multishot_enable=true`, `calibration_auto=true`, `stage_index_display=false`.
- TriggerMode On and TriggerSource Software are mandatory.
- Check and record `StageStatus` before and after; a nonzero value produces an error and prevents a clean-success claim.
- The raw frames are retained even if the final stage-status check fails.

### Output

- `data_root=data`.
- `write_raw=true`, `write_png=true`, `write_jpeg=false`.
- `write_individual_encoded_frames=false` by default; raw frames are always retained for pixel shifting.
- `write_preview=true`, `preview_scale=8`.
- Creating a capture directory that already exists fails rather than overwriting an earlier capture.

## Outputs and Metadata

Each run creates `data/YYMMDD_HHMM_images/` using local time.

### Native program

- `image.raw`: exact native bytes, Mono8 or BayerRG8.
- `image.png` and/or `image.jpg`: Mono8 or converted RGB8 according to configuration.
- `metadata.ini`: actual camera settings, model/serial, dimensions, raw format and byte count, frame ID, timestamp, exposure, balance ratios, and output filenames.

### Pixel-shift program

- `image_01.raw` through `image_16.raw`: the 16 individual BayerRG8 frames in arrival/stage order.
- Optional `image_01.png`/`image_01.jpg` through `image_16.png`/`image_16.jpg` when individual encoded output is enabled.
- `image_combined.raw`: full 28,384 × 21,280 BGR8, exactly 1,812,034,560 bytes.
- `image_combined.png` and/or `image_combined.jpg` when enabled.
- `image_combined_preview.png`: downsampled RGB-viewable preview excluding the supplier's incomplete top/left two-pixel border.
- `metadata.ini`: all native fields plus stage positions, per-frame IDs/timestamps/byte counts, initial/final StageStatus, reconstruction time, and combined format/byte order.

Raw files are headerless and cannot be interpreted correctly without the metadata; README examples will show how to read them.

## Acquisition and Reconstruction Flow

### Native

1. Parse and validate config.
2. Source eGrabber environment before starting the program (documented command).
3. Discover cameras and open the first discovered camera.
4. Stop stage operation and configure native settings.
5. Apply white-balance settings.
6. Allocate/start two buffers and frames for color white-balance `Once`, otherwise one.
7. Capture the conditioning frame first when applicable, then capture the saved frame and verify white balance returned to Off.
8. Save raw and configured encoded outputs and metadata.

### Bayer16Frame

1. Parse config and require BayerRG8.
2. Discover/open camera, configure full ROI, exposure, gain, and balance ratios.
3. Set StageMode Off, multishot/calibration settings, TriggerSource Software, and TriggerMode On.
4. Require initial StageStatus 0, then set Bayer16Frame.
5. Allocate 16 eGrabber buffers and start a 16-frame acquisition.
6. Issue one software trigger. The camera internally moves to the 16 distinct Appendix C positions.
7. For each buffer, copy the bytes, save `image_NN.raw`, optionally write an encoded frame, and interleave that frame directly into the preallocated BGR8 output.
8. Require final StageStatus 0 before labeling the capture clean.
9. Save the combined raw/encoded outputs, preview, metadata, and measured acquisition/reconstruction durations.

On-the-fly interleaving requires approximately one 151 MB frame plus the 1.812 GB output, rather than retaining all 16 frames plus the output. Encoders may allocate additional temporary memory.

## C++ Reconstruction

Implement the BYTE/BayerRG branch of `PixelPosSetColorRGB888` from `GrabDemoDlg.cpp` lines 1482–1543. Use 64-bit `size_t` for all output addresses. For each arrival index:

```text
COrder = index % 4
FOrder = index / 4
HOffset = 1 - (FOrder % 2)
VOffset = FOrder / 2
```

Implement the supplier's Green, Red, and Blue loops with the BayerRG source-index formulas and BGR destination channels 1, 2, and 0. Validate offsets and dimensions before allocation or processing.

## Error Handling

- Use exceptions with the failing operation and configuration key where applicable.
- Stop acquisition and release buffers on failure where possible.
- Never silently continue with missing frames, unexpected dimensions/format, or a short write.
- Check available disk space before capture and report estimated requirements.
- Do not automatically reset the camera. On nonzero StageStatus, report the decimal/hex code and reference the worklog's recovery procedure.

## Verification

1. Build both executables with the same include and linker conventions as Euresys' Linux samples.
2. Run C++ reconstruction against small known BayerRG patterns and random frames; compare byte-for-byte with a direct supplier-loop reference executed as a temporary validation harness, without adding permanent test scaffolding. The supplier source is readable inside `/home/comac/Desktop/program_readme/Assets/software/VNP604MX/VNP_604MX_PixelShift_Example_using_Euresys_FG_20200825.zip` at `Source/VN_PixelShift_Demo_with_Euresys/GrabDemoDlg.cpp`.
3. Reconstruct the existing validated 16 real raw frames from `/home/comac/Desktop/program_readme/Assets/captures/VNP604MX/20261221/bayer16_clean_200ms_wb/` on Computer A and compare the output byte-for-byte with that directory's `bayer16_604mp_bgr8.raw` (SHA-256 `c4b6c4d5dafbbc1e36634a87af1dc52106320617080c3104272235fd392e2976`).
4. Verify output names, byte counts, metadata, config validation, collision handling, and preview dimensions.
5. Exercise the real native and Bayer16Frame programs end-to-end on the X5000 only when write/run permission for the project and its data directory is explicitly available. Until then, report hardware execution as pending rather than claiming it passed.

## Implementation Calls

- Project name follows the user's requested `VNP60MX_image_grabber` spelling, while documentation identifies the camera as VNP-604MX.
- Use C++17 and a Makefile matching the existing Euresys sample toolchain.
- No OpenCV, JSON library, Python runtime, or additional package dependency.
- Initialize Git locally, but do not commit, push, or configure a remote without a separate user request.
