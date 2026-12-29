# VNP60MX Image Grabber

C++17 acquisition programs for the **Vieworks VNP-604MX-C6H0** and an **Euresys Coaxlink Quad G3**. The project name follows the requested `VNP60MX_image_grabber` directory name.

Four executables are provided:

- `acquire_image`: one native Mono8/10/12 or BayerRG8/10/12 frame without pixel shifting; default BayerRG8.
- `acquire_pixel_shift`: one software trigger starts 16 distinct Bayer16Frame stage positions; the program saves every frame and reconstructs a 604 MP BGR8/10/12 image; default BayerRG8.
- `live_view`: continuous native acquisition with rectangle zoom, 1:1 focusing, live camera controls, an optional focus score, and configurable buttons for both acquisition programs.
- `flat_field_tool`: explicit flat-field Generate/Save/Load maintenance operations, separate from ordinary acquisition.

## Requirements

- Ubuntu 22.04 x86_64 on the X5000 IPC.
- Euresys eGrabber 26.10.0.11 installed at `/opt/euresys/egrabber`.
- A working C++ compiler and GNU Make.
- Qt 5 Widgets/Gui/Core development files, qmake, and moc for `live_view` (Qt 5.15.3 is installed on the X5000).
- Coaxlink Quad G3 driver loaded and the VNP-604MX connected.
- No OpenCV or Python runtime is required.

The validated CXP wiring is:

| Camera | Coaxlink |
|:---|:---|
| CH1 / Master | A |
| CH2 / Extension1 | B |
| CH3 / Extension2 | C |
| CH4 / Extension3 | D |

## Build

Run on the IPC containing the Coaxlink card:

```bash
cd ~/VNP60MX_image_grabber
source /opt/euresys/egrabber/shell/setup_gentl_paths.sh
make -j$(nproc)
```

If the SDK headers are elsewhere:

```bash
make EGRABBER_INCLUDE=/path/to/euresys/include
```

Outputs:

```text
build/acquire_image
build/acquire_pixel_shift
build/live_view
build/flat_field_tool
```

The Makefile builds object files and `build/*.d` header dependencies, so editing a public header recompiles affected targets. Use `make clean` for a from-scratch verification build.

## Configure

No configuration file is required. Settings are applied in this order:

1. Built-in defaults.
2. An optional INI preset supplied with `--config <path>`.
3. Command-line overrides, processed from left to right.

Command-line values therefore override INI values, regardless of whether `--config` appears before or after them. Repeated options use their last supplied value. Supplying `--config` more than once is an error. Operation-specific validation runs after all values are merged, so a Mono8 INI preset can be used for pixel shifting with `--pixel-format BayerRG12`, and `output.write_raw=false` can be corrected with `--write-raw true`.

`config.ini` is a sample validated preset. Copy and edit it for a repeatable setup, or omit it and use only command-line parameters for testing.

To display every option, its units, and its built-in default:

```bash
./build/acquire_image --help
./build/acquire_pixel_shift --help
```

### Camera

| Command-line option | INI key | Default | Meaning |
|:---|:---|:---|:---|
| `--pixel-format <format>` | `camera.pixel_format` | `BayerRG8` | Native: `Mono8`, `Mono10`, `Mono12`, `BayerRG8`, `BayerRG10`, `BayerRG12`. Pixel shifting: `BayerRG8`, `BayerRG10`, `BayerRG12`. |
| `--exposure-time-ms <number>` | `camera.exposure_time_ms` | `200` | Exposure in milliseconds; decimal values such as `0.5` are accepted. Range: 0.001–60000 ms. |
| `--gain <number>` | `camera.gain` | `1.0` | Camera gain, 1–32. |
| `--black-level <number>` | `camera.black_level` | `0` | Digital black offset, 0–255 at 12-bit. Keep fixed throughout a pixel-shift sequence. |
| `--frame-rate <number>` | `camera.acquisition_frame_rate` | `0` | Native free-run rate in fps. Zero leaves the camera unmanaged; positive values require `trigger.mode=Off`. |
| `--test-pattern <mode>` | `camera.test_pattern` | `Off` | Diagnostic pattern: `GreyHorizontalRamp`, `GreyDiagonalRamp`, `GreyDiagonalRampMoving`, `SensorSpecific`, or `Off`. |
| `--reverse-x <bool>` | `camera.reverse_x` | `false` | Flip image horizontally using the camera's ReverseX feature. |
| `--width <pixels>` | `camera.width` | `14192` | ROI width; positive and divisible by 16. |
| `--height <pixels>` | `camera.height` | `10640` | ROI height; positive and even. |
| `--offset-x <pixels>` | `camera.offset_x` | `0` | Horizontal ROI offset; even. |
| `--offset-y <pixels>` | `camera.offset_y` | `0` | Vertical ROI offset; even. |
| `--acquisition-timeout-ms <ms>` | `camera.acquisition_timeout_ms` | `60000` | Buffer wait timeout in milliseconds. |

Exposure is converted from milliseconds to microseconds internally for the camera SDK. Capture metadata records the camera-reported `exposure_time_us`.

Test patterns replace normal sensor data and are intended for diagnostics; keep `test_pattern=Off` for inspection. A zero frame rate does not restore the maximum or reset a previous value—it simply avoids writing `AcquisitionFrameRate`. Configuration clears ReverseX before selecting PixelFormat, then applies the requested ReverseX value; this avoids a camera firmware enumeration issue observed when reopening after Mono8 + ReverseX.

Use the full ROI for the standard 604 MP output. Smaller ROIs produce correspondingly smaller reconstructions.

### Trigger

| Command-line option | INI key | Default | Meaning |
|:---|:---|:---|:---|
| `--trigger-mode <mode>` | `trigger.mode` | `Off` | Native free-run. `On` enables triggered native capture. |
| `--trigger-source <source>` | `trigger.source` | `Software` | `Software`, `Line0`, `CXPin`, `UserOutput0`, or `Timer0Active`. |

For native capture with `On` and `Software`, the program issues `TriggerSoftware` after starting acquisition. Native auto white balance `Once` issues one trigger before each of its two frames. For an external source, it waits for one external trigger per frame and does not issue a software trigger.

Bayer16Frame always uses `TriggerMode=On` and `TriggerSource=Software`.

### White balance

| Command-line option | INI key | Default | Meaning |
|:---|:---|:---|:---|
| `--awb <mode>` | `white_balance.auto` | `off` / `Off` | `off` applies the ratios below. Native Bayer formats also accept `once`; the INI value is `Once`. |
| `--red-ratio <number>` | `white_balance.red_ratio` | `1.257160` | Red multiplier, 1–4. |
| `--green-ratio <number>` | `white_balance.green_ratio` | `1.0` | Green multiplier, 1–4. |
| `--blue-ratio <number>` | `white_balance.blue_ratio` | `2.170229` | Blue multiplier, 1–4. |
| `--awb-roi-x <pixels>` | `white_balance.data_roi_offset_x` | `0` | AWB Data ROI horizontal offset. |
| `--awb-roi-y <pixels>` | `white_balance.data_roi_offset_y` | `0` | AWB Data ROI vertical offset. |
| `--awb-roi-width <pixels>` | `white_balance.data_roi_width` | `0` | AWB Data ROI width; zero with zero height uses the Image ROI. |
| `--awb-roi-height <pixels>` | `white_balance.data_roi_height` | `0` | AWB Data ROI height; zero with zero width uses the Image ROI. |

A custom AWB Data ROI lets AWB Once measure a suitable neutral area instead of the whole scene. Width and height must both be zero or both be positive, and a custom rectangle must fit inside 14192 × 10640. When Image ROI and Data ROI overlap, the camera uses their intersection. With zero dimensions, the program explicitly sets the Data ROI equal to the current Image ROI because the tested firmware rejects direct zero-size writes; this restores whole-Image-ROI behavior after a custom selection. Metadata compares the actual Data ROI and Image ROI rectangles.

CLI AWB values are case-insensitive. With native `once`, the program uses one two-frame acquisition: the first frame conditions white balance and the second is saved. It then verifies that auto white balance returned to `Off` and prints the resulting ratios. This avoids an intermittent `AcquisitionStartReg` failure observed when stopping and restarting acquisition after the conditioning frame.

Pixel shifting applies the configured ratios before the sequence and does not run auto white balance during it.

### Image correction

| Command-line option | INI key | Default | Meaning |
|:---|:---|:---|:---|
| `--hot-pixel-correction <bool>` | `correction.hot_pixel_correction` | `true` | Camera linear hot-pixel correction; the validated camera baseline is On. |
| `--dynamic-defective-pixel-correction <bool>` | `correction.dynamic_defective_pixel_correction` | `false` | Dynamic 3 × 3 median replacement of outlier pixels. |
| `--defective-pixel-offset-threshold <number>` | `correction.defective_pixel_offset_threshold` | `256` | Dynamic-correction threshold expressed at 12-bit, 0–2048. |

Dynamic median correction may suppress real small defects, scratches, dust, or fastener edges. Keep it Off for measurement unless an On/Off comparison demonstrates acceptable behavior. The program converts the 12-bit threshold to the selected output precision: 256 becomes **16 at 8-bit**, **64 at 10-bit**, and remains **256 at 12-bit**. Metadata records both the actual output-format value and `defective_pixel_offset_threshold_12bit`.

### Flat field

| Command-line option | INI key | Default | Meaning |
|:---|:---|:---|:---|
| `--flat-field <mode>` | `flat_field.enabled` | `Off` | Enable/disable correction using the selected calibration data. |
| `--flat-field-data-selector <space>` | `flat_field.data_selector` | `Space0` | Calibration slot, Space0–Space15. |

Flat-field correction can compensate illumination non-uniformity, vignetting, and sensor response variation. Generating, saving, and loading calibration data are deliberate operations performed by `flat_field_tool`, never by ordinary acquisition.

### Cooling

| Command-line option | INI key | Default | Meaning |
|:---|:---|:---|:---|
| `--fan-operation-mode <mode>` | `cooling.fan_operation_mode` | `On` | Fan Off/On. |
| `--peltier-operation-mode <mode>` | `cooling.peltier_operation_mode` | `On` | Thermoelectric cooling Off/On. |
| `--target-temperature <number>` | `cooling.target_temperature` | `0` | Peltier target in °C, range -10–80. |

The camera's specified cooling performance is approximately 15 ± 2 °C below ambient, so choose a reachable target. Capture metadata records actual cooling modes, target, fan RPM, acquisition frame rate, and Sensor/Mainboard temperatures to support noise and stage-stability review.

### Pixel shifting

| Command-line option | INI key | Default | Meaning |
|:---|:---|:---|:---|
| `--pixel-format <format>` (final override) | `pixel_shift.pixel_format` | `BayerRG8` | Optional independent shifted format. The GUI loads it separately from native; standalone pixel shift uses it when present. |
| `--stage-mode <mode>` | `pixel_shift.stage_mode` | `Bayer16Frame` | Only this validated mode is accepted. |
| `--frame-count <count>` | `pixel_shift.frame_count` | `16` | Must be 16. |
| `--multishot-enable <bool>` | `pixel_shift.multishot_enable` | `true` | One trigger produces the complete 16-position sequence; must be true. |
| `--calibration-auto <bool>` | `pixel_shift.calibration_auto` | `true` | Camera recalibrates after each sequence. |
| `--stage-index-display <bool>` | `pixel_shift.stage_index_display` | `false` | Optional camera marker. It did not provide useful 0–15 Bayer indices on the tested unit. |

Keep the camera, lens, scene, and illumination stationary throughout the sequence. `StageStatus` is checked before and after; nonzero status is an error. Raw frames are retained if later processing fails.

### Output

| Command-line option | INI key | Default | Meaning |
|:---|:---|:---|:---|
| `--output-root <directory>` | `output.data_root` | `data` | Parent directory for captures. |
| `--result-file <path>` | `output.result_file` | empty | Optional atomically published machine-readable result INI. |
| `--request-id <text>` | `output.request_id` | automatic | Caller-defined request identifier stored in the result file. |
| `--write-raw <bool>` | `output.write_raw` | `true` | Write headerless raw data. Mandatory for pixel shifting. |
| `--write-bmp <bool>` | `output.write_bmp` | `true` | Write lossless BMP output using Euresys FormatConverter. |
| `--write-individual-frames <bool>` | `output.write_individual_encoded_frames` | `false` | Encode every individual pixel-shift frame in addition to raw files. |
| `--write-preview <bool>` | `output.write_preview` | `true` | Write a downsampled preview. |
| `--preview-scale <factor>` | `output.preview_scale` | `8` | Preview subsampling factor, 1–64. |

Boolean values accept `true/false`, `on/off`, `yes/no`, or `1/0`.

Only headerless raw data and lossless BMP viewing images are produced. Eight-bit raw uses one byte per sample. Ten/twelve-bit raw uses a 16-bit little-endian word per sample, preserving values 0–1023 or 0–4095. Combined high-bit raw likewise uses three 16-bit BGR samples per pixel. BMP files and live display are always 8-bit derivatives. Full-resolution BMP files are uncompressed: approximately 453 MB for native RGB, 151 MB for native Mono, and 1.81 GB for the combined BGR image. Writing all 16 individual native color frames as BMP adds approximately 7.25 GB. The full raw reconstruction is always preserved for pixel shifting.

## Run and Usage Examples

First load the eGrabber environment and change to the project directory:

```bash
cd ~/VNP60MX_image_grabber
source /opt/euresys/egrabber/shell/setup_gentl_paths.sh
```

General command forms:

```bash
./build/acquire_image [--config <path>] [--option <value> ...]
./build/acquire_pixel_shift [--config <path>] [--option <value> ...]
./build/live_view [--config <path>] [--option <value> ...]
```

Paths containing spaces must be quoted. Every example below uses command-line options directly; the corresponding INI keys are listed in the configuration tables above.

The GUI is optional for external algorithms. `build/acquire_image` and `build/acquire_pixel_shift` remain standalone C++ executables with the same INI/CLI interface, output directory structure, raw/BMP formats, and metadata. The GUI acquisition buttons invoke these same executables through `QProcess`; they do not use a different acquisition path. Only one program may access the camera at a time.

### `live_view`: live display and optical focusing

On the X5000, double-click **VNP-604MX Live View** on the desktop. The shortcut at `/home/comac/Desktop/VNP604MX_Live_View.desktop` loads the eGrabber environment and opens the program. Its project files are `desktop/VNP604MX_Live_View.desktop` and `scripts/launch_live_view.sh`.

For terminal use, run on the X5000's graphical desktop. An SSH session needs a working display server and `DISPLAY`; the acquisition card must remain in the IPC running the program.

```bash
cd ~/VNP60MX_image_grabber
source /opt/euresys/egrabber/shell/setup_gentl_paths.sh

# Full-resolution color live view with built-in defaults.
./build/live_view

# Use the validated preset.
./build/live_view --config config.ini

# Temporary focusing settings; CLI values override the preset.
./build/live_view --config config.ini --exposure-time-ms 30 --gain 1.5 --awb off

# Monochrome live view.
./build/live_view --pixel-format Mono8 --exposure-time-ms 30

# Faster conversion/display with a smaller native acquisition ROI.
./build/live_view --width 1600 --height 1200 --offset-x 0 --offset-y 0 --exposure-time-ms 30

# Limit free-run acquisition to 2 fps and use a black offset of 4.
./build/live_view --frame-rate 2 --black-level 4

# Save acquisitions beneath another parent directory.
./build/live_view --output-root "/home/comac/camera captures/focusing"

# Show CLI options without opening the camera or a window.
./build/live_view --help
```

Live acquisition accepts `Mono8/10/12` or `BayerRG8/10/12`; its QImage display is converted to 8-bit while native child raw files retain the selected precision. The acquisition buttons asynchronously release live access, run `acquire_image` or `acquire_pixel_shift`, show progress and the persisted child result, and reopen live view after completion. Initial settings come from the normal built-in/INI/CLI precedence. Accepting Shared settings replaces the complete live-worker configuration and performs an orderly camera restart; if the worker is released, it saves the settings without forcing a reopen.

#### Window controls

| Control | Behavior |
|:---|:---|
| AWB Once | Request one automatic white-balance adjustment in color mode; current R/G/B ratios appear below the image. |
| Pause / Resume | Freeze/resume the displayed image. The worker continues draining camera buffers so resume does not show a stale queue. |
| Retry live | Restart a released or failed live worker and reset Pause. |
| Fit | Fit the complete sensor image inside the window. |
| 1:1 | Display sensor pixels at 100%, centered on the selected rectangle when present. |
| Focus score | Enable a comparative edge-strength score in the selected rectangle. |
| Acquire image (format) | Release live camera access and run `acquire_image` with the displayed native format and shared settings. |
| Acquire pixel shift (format) | Release live camera access and run the 16-frame sequence with the independently displayed shifted format. |
| Shared settings | Configure parameters shared by both acquisition buttons. |
| Pixel-shift settings | Configure shifted format, recalibration, stage marking, and individual source-frame BMP output. |
| Open folder | Open the last successfully saved capture directory; remains available after live view restarts. |

**Shared settings** is the scrollable editor for native format, exposure, gain, black level, frame rate, test pattern, ReverseX, image ROI/timeout, native triggering, hot-pixel and dynamic-defect correction, AWB mode/ratios/Data ROI, flat-field mode/slot, cooling, capture directory, and output selection. Native capture must have at least one of raw, full BMP, or preview enabled; invalid settings are reported before live camera access is released. Scrolling over an unfocused combo/spin control scrolls the form without changing its value. OK, Cancel, and validation feedback remain visible outside the scrolling form. Flat-field calibration commands are intentionally kept in the separate maintenance tool.

**Pixel-shift settings** independently selects `BayerRG8`, `BayerRG10`, or `BayerRG12` and contains automatic recalibration after the sequence, the optional camera stage-index marker, and individual source-frame BMP output. This selection does not change the native format in Shared settings. The fixed sequence remains Bayer16Frame, 16 positions, multishot enabled, software triggering, fixed white-balance ratios, and mandatory raw source frames plus combined raw output. Full-resolution individual source BMP files require about 7.25 GB in addition to raw and combined outputs.

Dialog settings last for the current application session. For persistent independent startup formats, set `camera.pixel_format` and `pixel_shift.pixel_format` in an INI preset. All acquisition and settings controls are disabled during camera handoff and child acquisition; the window cannot close during that process. Live view resumes automatically after success or failure. Live status and last-capture status are separate, so restart messages do not erase the saved path or error. An active diagnostic test pattern produces a persistent warning.

Mouse and keyboard controls:

- **Left drag:** select a sensor rectangle and zoom toward it. The same rectangle is used for the optional focus score.
- **Mouse wheel:** zoom around the cursor, from fit scale to 16×.
- **Middle-button drag:** pan a zoomed image.
- **Esc:** return to fit view.

For precise focusing, select a small detail and use **1:1**. The fit overview is downsampled and can hide small focus errors. The focus score is the mean squared adjacent-pixel luminance gradient in the selection; compare it for the same scene, exposure, and rectangle. A uniform or covered image scores zero. The score supplements visual inspection and is not an absolute focus measurement.

The window reports format, native dimensions, frame ID, measured display-loop FPS, zoom, white-balance ratios, and focus score. Full-resolution RGB conversion and display are computationally significant; measured full-sensor operation was approximately **3.7 FPS** at 30 ms exposure in the validation scene. Smooth 30/60 FPS video is not expected at 151 MP. A smaller native ROI reduces acquisition and conversion work.

Zoom and focus selection affect only the display and focus score. **Acquire image** uses the ROI and output formats selected in Shared settings; it can write raw and BMP together with metadata in one acquisition directory.

### `flat_field_tool`: explicit calibration maintenance

Use a uniform calibration target and the final lens, illumination, exposure, gain, and full-sensor ROI. Keep the camera and target stationary. Review the generated correction before enabling it for measurement.

```bash
# Show maintenance commands without opening the camera.
./build/flat_field_tool --help

# Generate correction data in volatile memory using Space0.
# Requires offset 0,0 and full 14192 x 10640 ROI; does not write flash.
./build/flat_field_tool --action generate --config config.ini --data-selector Space0

# Explicitly save the generated volatile data to camera flash in Space0.
./build/flat_field_tool --action save --data-selector Space0

# Load previously saved data from camera flash into volatile memory.
./build/flat_field_tool --action load --data-selector Space0

# Use loaded calibration data for subsequent native acquisition.
./build/acquire_image --flat-field On --flat-field-data-selector Space0
```

Generate acquires one conditioning frame after `FlatFieldDataGenerate`. It never saves automatically. Generate and Load resolve their slot as explicit CLI, then INI `flat_field.data_selector`, then Space0. **Save writes camera non-volatile memory**, always requires an explicit `--data-selector`, and should only be run after confirming the generated data and selected slot. Load reads non-volatile data into the active volatile location. These commands are not run by `acquire_image`, `acquire_pixel_shift`, or GUI acquisition buttons.

### `acquire_image` examples

#### Help and built-in defaults

```bash
# Display all options, allowed values, and defaults without opening the camera.
./build/acquire_image --help

# Capture with every built-in default.
./build/acquire_image
```

#### Saved presets and temporary overrides

```bash
# Use every value from a preset.
./build/acquire_image --config config.ini

# Use an absolute preset path.
./build/acquire_image --config /home/comac/VNP60MX_image_grabber/config.ini

# Use a preset, but change only exposure.
./build/acquire_image --config config.ini --exposure-time-ms 50

# --config may appear after overrides; the CLI value still wins.
./build/acquire_image --exposure-time-ms 50 --config config.ini

# Quote paths containing spaces.
./build/acquire_image --config "/home/comac/camera presets/laboratory.ini"

# Override several preset values for one run without editing the file.
./build/acquire_image --config config.ini --exposure-time-ms 100 --gain 2 --awb off

# When an option is repeated, its last value is used: this captures at 50 ms.
./build/acquire_image --exposure-time-ms 100 --exposure-time-ms 50
```

#### Exposure, gain, pixel format, and white balance

```bash
# Color capture at 200 ms with gain 1 and manual white-balance ratios.
./build/acquire_image \
  --pixel-format BayerRG8 \
  --exposure-time-ms 200 \
  --gain 1.0 \
  --awb off \
  --red-ratio 1.257160 \
  --green-ratio 1.0 \
  --blue-ratio 2.170229

# Run automatic white balance once; discard the conditioning frame and save the second.
./build/acquire_image --awb once

# Automatic white balance plus a different exposure and gain.
./build/acquire_image --exposure-time-ms 100 --gain 1.5 --awb once

# Monochrome capture; white-balance options are not applied to Mono formats.
./build/acquire_image --pixel-format Mono8 --exposure-time-ms 100 --gain 1.0

# Optional 10-bit and 12-bit native captures; raw samples use 16-bit words.
./build/acquire_image --pixel-format Mono10
./build/acquire_image --pixel-format Mono12
./build/acquire_image --pixel-format BayerRG10
./build/acquire_image --pixel-format BayerRG12

# Decimal milliseconds allow sub-millisecond exposure; 0.5 ms becomes 500 us internally.
./build/acquire_image --exposure-time-ms 0.5

# Minimum and maximum accepted exposure values.
./build/acquire_image --exposure-time-ms 0.001
./build/acquire_image --exposure-time-ms 60000

# Increase gain, for example when illumination is low.
./build/acquire_image --exposure-time-ms 50 --gain 4
```

#### Imaging controls, correction, and cooling

```bash
# Black offset 4 and a 2 fps free-run rate.
./build/acquire_image --black-level 4 --frame-rate 2

# AWB Once using a 1600 x 1200 neutral measurement region at offset (0, 0).
./build/acquire_image \
  --awb once \
  --awb-roi-x 0 --awb-roi-y 0 \
  --awb-roi-width 1600 --awb-roi-height 1200

# Restore whole-Image-ROI AWB behavior.
./build/acquire_image --awb-roi-width 0 --awb-roi-height 0 --awb once

# Camera-generated diagnostic ramp; return to normal sensor data afterward.
./build/acquire_image --test-pattern GreyHorizontalRamp --write-raw true
./build/acquire_image --test-pattern Off

# Horizontal orientation and hot-pixel control.
./build/acquire_image --reverse-x true
./build/acquire_image --hot-pixel-correction Off
./build/acquire_image --hot-pixel-correction On

# Dynamic 3x3 median correction is optional; the inspection default is Off.
./build/acquire_image \
  --dynamic-defective-pixel-correction true \
  --defective-pixel-offset-threshold 256
./build/acquire_image --dynamic-defective-pixel-correction false

# Cooling controls; values shown are the validated defaults.
./build/acquire_image \
  --fan-operation-mode On \
  --peltier-operation-mode On \
  --target-temperature 0
```

#### Native ROI and acquisition timeout

```bash
# Capture a 1600 x 1200 BayerRG8 ROI starting at offset (16, 20).
./build/acquire_image \
  --width 1600 \
  --height 1200 \
  --offset-x 16 \
  --offset-y 20

# Return to the full sensor ROI explicitly.
./build/acquire_image --width 14192 --height 10640 --offset-x 0 --offset-y 0

# Wait up to 120 seconds for each frame.
./build/acquire_image --acquisition-timeout-ms 120000
```

ROI width must be positive and divisible by 16; height and both offsets must be even. The complete rectangle must remain on the sensor: `offset_x + width <= 14192` and `offset_y + height <= 10640`.

#### Native triggering

```bash
# Free-running capture with no trigger signal.
./build/acquire_image --trigger-mode Off

# Issue one software trigger for a normal capture.
./build/acquire_image --trigger-mode On --trigger-source Software

# AWB Once requires two frames, so the program issues two software triggers.
./build/acquire_image --trigger-mode On --trigger-source Software --awb once

# Wait for an external trigger instead of issuing a software trigger.
./build/acquire_image --trigger-mode On --trigger-source Line0
./build/acquire_image --trigger-mode On --trigger-source CXPin
./build/acquire_image --trigger-mode On --trigger-source UserOutput0
./build/acquire_image --trigger-mode On --trigger-source Timer0Active
```

With an external source, normal capture waits for one trigger. AWB `once` waits for two triggers, one for the conditioning frame and one for the saved frame.

#### Native output directory and file selection

```bash
# Save beneath a different parent directory.
./build/acquire_image --output-root /home/comac/captures

# Quote an output path containing spaces.
./build/acquire_image --output-root "/home/comac/camera captures/native"

# Raw only.
./build/acquire_image --write-raw true --write-bmp false --write-preview false

# BMP only; native color BMP is converted from BayerRG8 to RGB8.
./build/acquire_image --write-raw false --write-bmp true --write-preview false

# Downsampled BMP preview only.
./build/acquire_image --write-raw false --write-bmp false --write-preview true

# Raw, full BMP, and BMP preview together.
./build/acquire_image --write-raw true --write-bmp true --write-preview true

# Raw and full BMP without a preview.
./build/acquire_image --write-raw true --write-bmp true --write-preview false

# Raw and preview without a full BMP.
./build/acquire_image --write-raw true --write-bmp false --write-preview true

# Save a finer preview by subsampling every fourth pixel instead of every eighth.
./build/acquire_image --write-preview true --preview-scale 4

# Full-size preview sampling; the preview has the native image dimensions.
./build/acquire_image --write-preview true --preview-scale 1

# Boolean options also accept on/off, yes/no, and 1/0.
./build/acquire_image --write-bmp yes --write-preview 1
```

At least one output must remain enabled. For example, setting raw, BMP, and preview all to `false` is rejected.

### `acquire_pixel_shift` examples

#### Help, defaults, presets, and overrides

```bash
# Display options and defaults without opening the camera.
./build/acquire_pixel_shift --help

# Capture 16 frames and reconstruct using every built-in default.
./build/acquire_pixel_shift

# Use a saved preset.
./build/acquire_pixel_shift --config config.ini

# Use a preset but temporarily change exposure.
./build/acquire_pixel_shift --config config.ini --exposure-time-ms 200

# Config placement does not change CLI precedence.
./build/acquire_pixel_shift --exposure-time-ms 200 --config config.ini

# Override several values without editing the preset.
./build/acquire_pixel_shift --config config.ini --exposure-time-ms 100 --gain 2 --awb off
```

#### Explicit pixel-shift sequence settings

```bash
# Explicitly state the validated 16-position color sequence settings.
./build/acquire_pixel_shift \
  --pixel-format BayerRG8 \
  --stage-mode Bayer16Frame \
  --frame-count 16 \
  --multishot-enable true

# Optional 10-bit and 12-bit sequences and combined reconstruction.
./build/acquire_pixel_shift --pixel-format BayerRG10
./build/acquire_pixel_shift --pixel-format BayerRG12

# Disable automatic recalibration after the sequence.
./build/acquire_pixel_shift --calibration-auto false

# Enable the camera's optional stage-index marker for investigation.
./build/acquire_pixel_shift --stage-index-display true

# Explicitly disable the stage-index marker for normal captures.
./build/acquire_pixel_shift --stage-index-display false
```

The supported mode is exactly `Bayer16Frame` with 16 frames and multishot enabled. One software trigger starts all 16 positions. The program fixes triggering to `TriggerMode=On` and `TriggerSource=Software`; external triggering is not used by this program.

#### Exposure, gain, and fixed white balance

```bash
# Use the same exposure, gain, and white-balance ratios for all 16 frames.
./build/acquire_pixel_shift \
  --exposure-time-ms 200 \
  --gain 1.0 \
  --awb off \
  --red-ratio 1.257160 \
  --green-ratio 1.0 \
  --blue-ratio 2.170229

# Shorter exposure and higher gain.
./build/acquire_pixel_shift --exposure-time-ms 50 --gain 2

# Decimal millisecond exposure.
./build/acquire_pixel_shift --exposure-time-ms 0.5
```

Pixel shifting always applies fixed white-balance ratios and does not run AWB during the sequence. Keep exposure, gain, illumination, focus, camera position, and scene constant throughout all 16 frames.

Shared imaging controls are applied to every source frame. For example:

```bash
./build/acquire_pixel_shift \
  --black-level 4 \
  --hot-pixel-correction On \
  --dynamic-defective-pixel-correction false \
  --test-pattern Off \
  --reverse-x false \
  --flat-field Off \
  --awb-roi-x 0 --awb-roi-y 0 \
  --awb-roi-width 1600 --awb-roi-height 1200
```

The custom AWB Data ROI is configured for consistency with native acquisition, but no automatic white-balance adjustment occurs during the sequence. `--frame-rate` is not applied to the fixed software-triggered Bayer16Frame path.

#### Pixel-shift ROI and acquisition timeout

```bash
# Capture a 1600 x 1200 native ROI and reconstruct a 3200 x 2400 output.
./build/acquire_pixel_shift \
  --width 1600 \
  --height 1200 \
  --offset-x 16 \
  --offset-y 20

# Full native ROI, producing 28384 x 21280 output pixels.
./build/acquire_pixel_shift --width 14192 --height 10640 --offset-x 0 --offset-y 0

# Wait up to 120 seconds for each sequence frame.
./build/acquire_pixel_shift --acquisition-timeout-ms 120000
```

#### Pixel-shift output directory and file selection

```bash
# Save beneath a different parent directory.
./build/acquire_pixel_shift --output-root /home/comac/captures

# Quote an output path containing spaces.
./build/acquire_pixel_shift --output-root "/home/comac/camera captures/pixel shift"

# Raw source frames and raw combined output only; no BMP images or preview.
./build/acquire_pixel_shift --write-bmp false --write-preview false

# Source raw frames, combined raw, combined BMP, and BMP preview.
./build/acquire_pixel_shift --write-bmp true --write-preview true

# Source raw frames, combined raw, and combined BMP without a preview.
./build/acquire_pixel_shift --write-bmp true --write-preview false

# Raw outputs and a preview without a full combined BMP.
./build/acquire_pixel_shift --write-bmp false --write-preview true

# Encode each of the 16 source frames and the combined image as BMP.
./build/acquire_pixel_shift --write-bmp true --write-individual-frames true

# Write individual BMP frames without a full combined BMP or preview.
./build/acquire_pixel_shift --write-bmp false --write-individual-frames true --write-preview false

# Explicitly disable individual BMP frames while retaining the combined BMP.
./build/acquire_pixel_shift --write-bmp true --write-individual-frames false

# Generate a finer preview alongside raw outputs without full BMP writing.
./build/acquire_pixel_shift \
  --write-bmp false \
  --write-preview true \
  --preview-scale 4

# Boolean options also accept on/off, yes/no, and 1/0.
./build/acquire_pixel_shift --write-bmp yes --write-preview 1
```

Raw output is mandatory for pixel shifting, so `--write-raw false` is rejected. `--write-bmp` controls the combined BMP, while `--write-individual-frames true` additionally writes the 16 source images as BMP.

Full-resolution source-frame BMP output adds approximately 7.25 GB, and the full combined BMP adds approximately 1.81 GB. Start with raw combined output and a preview when testing a new configuration.

The complete effective camera settings are recorded in each capture's `metadata.ini`: camera-reported exposure, gain, black level, white-balance ratios, AWB Data ROI mode/rectangle, hot/dynamic correction states, actual and 12-bit defect thresholds, test pattern, ReverseX, flat-field state/slot, acquisition frame rate, cooling modes/target, fan RPM, and Sensor/Mainboard temperatures.

## Output Files

Each acquisition run creates a local-time directory named `data/YYMMDD_HHMMSS_images/`. Existing directories are never overwritten. If two captures start within the same second, subsequent directories receive `_02`, `_03`, and so on.

### Native example

```text
data/260621_143025_images/
├── image.raw
├── image.bmp                  # when enabled
├── image_preview.bmp          # when enabled
└── metadata.ini
```

`image.raw` contains the selected Mono or Bayer format without a header. Eight-bit samples use one byte; 10/12-bit samples use 16-bit little-endian words. Native color BMP output is converted to 8-bit RGB regardless of raw precision.

### Pixel-shift example

```text
data/260621_143025_images/
├── image_01.raw
├── image_02.raw
├── ...
├── image_16.raw
├── image_01.bmp               # optional individual BMP frames
├── ...
├── image_combined.raw
├── image_combined.bmp         # when enabled
├── image_combined_preview.bmp # when enabled
└── metadata.ini
```

At full ROI:

- Each 8-bit `image_NN.raw` is BayerRG8, 14,192 × 10,640, **151,002,880 bytes**; 10/12-bit source raws are **302,005,760 bytes**.
- Eight-bit `image_combined.raw` is BGR8, 28,384 × 21,280, **1,812,034,560 bytes**. Ten/twelve-bit combined raw is BGR10/BGR12 with 16-bit samples, **3,624,069,120 bytes**.
- The combined image has **604,011,520 pixels**.
- The supplier algorithm leaves incomplete color in the top two rows and left two columns. The preview excludes that border.
- `metadata.ini` records dimensions, formats, camera settings, frame IDs, timestamps, stage positions, StageStatus, and timing.

Raw files have no header. Use the metadata dimensions and format when reading them. For 10/12-bit files, read little-endian unsigned 16-bit samples rather than bytes; for example, NumPy uses `dtype='<u2'`. Metadata records `raw_bits_per_sample`, `raw_storage_bits_per_sample`, byte order, and corresponding combined-output fields. Metadata is published by atomic rename after image output completes.

### Optional acquisition result

Both acquisition programs can write a result file for external callers:

```bash
./build/acquire_image \
  --output-root /home/comac/inspection/part-042/native \
  --result-file /home/comac/inspection/part-042/native-result.ini \
  --request-id part-042-native-001

./build/acquire_pixel_shift \
  --output-root /home/comac/inspection/part-042/shifted \
  --result-file /home/comac/inspection/part-042/shifted-result.ini \
  --request-id part-042-shifted-001
```

The version 1 INI contains a `[result]` section with `version`, `request_id`, `mode` (`native` or `pixel_shift`), `outcome` (`success` or `failure`), `capture_directory`, `metadata_path`, and `error`. It is written through a same-directory temporary file and atomic rename. A generated request ID is used when the option is omitted. No result file is created unless `--result-file` or `output.result_file` is supplied. Handled acquisition failures after successful option parsing also publish a failure result.

## Resource Requirements

The reconstruction interleaves each frame as it arrives. It retains approximately one native frame plus the combined output rather than all 16 frames plus the output: about 1.812 GB combined for BGR8 or 3.624 GB for BGR10/BGR12 at full resolution. High-bit BMP/preview conversion can allocate additional full-resolution temporary buffers.

Live view retains full native raw and converted images for the current displayed frame. A GUI acknowledgement permits at most one unconsumed display frame; while it awaits consumption, the worker drains camera buffers without converting or queueing more RGB frames. At full color resolution, one owned display frame contains approximately 151 MB raw for 8-bit or 302 MB for 10/12-bit, plus 453 MB RGB display data, in addition to grabber buffers and temporary conversion memory. Close other acquisition programs before running live view.

At full ROI, the 16 raw frames plus combined BGR output require about **4.23 GB** for 8-bit or **8.46 GB** for 10/12-bit before BMP images. The program checks available space before acquisition and refuses short writes.

## Troubleshooting

### No camera discovered

Check external camera power, the CXP master/extension order, and the Coaxlink driver. The camera does not use PoCXP in this setup.

### AcquisitionStart or DevGetPort invalid-address errors

Use this project's discovery-based opening path. Check link order and camera state. Do not replace it with an assumed interface/device index.

### PixelFormat invalid enumeration after ReverseX

On the tested firmware, reopening after Mono8 with `ReverseX=True` could make `PixelFormat=BayerRG8` report an invalid enumeration. The programs clear ReverseX before setting PixelFormat and then apply the requested value. External integrations should use the same ordering.

### Nonzero StageStatus

The program reports the decimal and hexadecimal code. Keep the raw frames and provide the code to Vieworks or the local dealer. During characterization, `StageReset` did not clear a persistent `0x40000` fault, while the manual's `DeviceReset` operation restored `StageStatus=0` after CXP rediscovery. DeviceReset physically power-cycles the camera and releases its link; use it only as a deliberate maintenance operation.

### Color patches immediately after camera power-up or reconnection

A first post-reconnection sequence had substantial frame-to-frame brightness variation and produced color patches even though `StageStatus` remained zero. An unchanged repeat was coherent. Warm up the camera with an initial sequence, inspect its individual frames and preview, and use a repeat for measurement. Keep illumination constant throughout the sequence; stage health alone does not establish photometric consistency.

### Black live image or zero focus score

Check that the lens cover is removed, the aperture and illumination are open/on, and exposure is adequate. During validation, both live view and the established `acquire_image` program produced all-zero raw frames while the lens was covered; uncovering the lens restored normal nonzero pixels without a code change.

### Full-size BMP opens black in an image viewer

First verify the file size and decode it with another viewer or a downsampled preview. At full color resolution, `image.raw` is exactly **151,002,880 bytes** (14,192 × 10,640 BayerRG8) and `image.bmp` is exactly **453,008,694 bytes** (54-byte header + 14,192 × 10,640 × 3 RGB bytes). The user's 2026-12-24 BMP with these sizes contained valid nonzero pixels and decoded to the correct scene even though the default viewer showed it black at 8% zoom.

### Blurry output

Check optical focus and use a calibrated resolution target. The validated acquisition scene was defocused, so it does not establish calibrated optical 604 MP resolving power.

## Validation Status

The reconstruction module passed synthetic supplier-loop equivalence and known-color/border checks. C++ reconstruction of the 16 validated real frames matched the earlier NumPy output byte-for-byte, with SHA-256:

```text
c4b6c4d5dafbbc1e36634a87af1dc52106320617080c3104272235fd392e2976
```

Both acquisition programs and the Qt live-view program compile locally and on the X5000 against eGrabber 26.10. Hardware verification on 2026-12-23 passed for full-resolution Mono8 and BayerRG8 native captures, automatic white balance, and 16-frame Bayer16Frame reconstruction. The accepted raw/preview pixel-shift run took 6.11213 s for acquisition and 1.42697 s for reconstruction. Detailed evidence is in the X5000 worklog `261223_152622_VNP604MX_CPP_Hardware_Validation.md`.

Raw+BMP hardware verification on 2026-12-24 passed for full-resolution native color, native Mono8, individual pixel-shift source frames, and the full combined image. The native color BMP is 453,008,694 bytes; the 28,384 × 21,280 combined BMP is 1,812,034,614 bytes. The full run took 4.52587 s for acquisition and 1.45692 s for reconstruction; total process time was 23.17 s with 9,947,412 KiB maximum resident memory. Metadata reported `StageStatus=0`, BMP headers and exact padded file sizes passed, and previews were visually inspected.

Live-view hardware verification on 2026-12-24 passed for native color and Mono8 display, exposure/gain changes, AWB Once, GUI rectangle zoom and focus scoring, pause/resume, pixel-format reopening, orderly shutdown, bounded one-frame delivery, and frame-owned metadata. Independent snapshot tests at 200 ms exposure confirmed that raw and BMP buttons create separate outputs and that live frames continue during full BMP writes. The final asynchronous test produced BMP `data/live_view_validation_async/261224_184654475_image/image.bmp` (453,008,694 bytes) during window close, with complete metadata and no raw file; its writer's earlier decoded preview was visually inspected. See worklogs `261224_164608_VNP604MX_Live_Focusing_GUI.md` and `261224_183010_VNP604MX_Async_Split_Snapshot_Fix.md`.

On 2026-12-25, the simplified toolbar passed clean local/X5000 builds and offscreen regressions, including accepted Shared settings updating the live worker. Standalone full-resolution hardware runs passed for `acquire_image` (0.385662 s acquisition) and `acquire_pixel_shift` (16 frames, 3.38843 s acquisition and 1.44279 s reconstruction). After physical camera recovery, `build/gui_acquisition_hardware_test` passed native-button capture, pixel-shift-button capture with 16 source raws plus combined raw, live-view restart after each, close rejection during acquisition, and immediate standalone acquisition after orderly GUI close. Details are in `261225_123600_VNP604MX_Simplified_GUI_and_Three_Program_Validation.md`.

Optional high-bit hardware validation also passed on 2026-12-25. Small-ROI native captures passed for Mono8/10/12 and BayerRG8/10/12; 16-position pixel-shift captures passed for BayerRG8/10/12 with `StageStatus=0`, distinct source frames, exact raw sizes, and readable BMP/preview outputs. Full-resolution BayerRG12 native acquisition produced a 302,005,760-byte raw in 0.429046 s. Full BayerRG12 pixel shifting produced sixteen 302,005,760-byte source raws and a 3,624,069,120-byte BGR12 combined raw at 28,384 × 21,280; acquisition took 6.1955 s and reconstruction took 2.89126 s. External NumPy `<u2` reads retained values above 255 and below 4096. The full 604 MP BMP decoded successfully as an 8-bit derivative. GUI live view, both acquisition buttons, live restart, close rejection, and immediate standalone handoff passed in separate BayerRG8 and BayerRG12 runs. Details are in `261225_145044_VNP604MX_Optional_10bit_12bit_Acquisition.md`.

On 2026-12-28, hardware validation of the imaging controls passed for BlackLevel 4, 2 fps free-run acquisition, hot-pixel On, custom AWB Data ROI, cooling/temperature metadata, diagnostic patterns, and ReverseX. Full-scene ReverseX comparison gave horizontal-flip MAE 0.985 versus 7.683 direct. Default and custom small-ROI Bayer16Frame runs each produced 16 source raws and a combined raw with StageStatus=0. GUI hardware validation passed full-config Shared-settings restart, both acquisition buttons, live restart, close rejection, and immediate standalone handoff. The 12-bit dynamic-threshold conversion and ReverseX/PixelFormat reopening issue were found and corrected during testing. Flat-field Generate/Save/Load were validated for CLI/error handling only; no calibration target acquisition or flash write was performed. Details are in `261228_125110_VNP604MX_Imaging_Controls.md`.

On 2026-12-29, the review reliability improvements passed the same 22-test C++ and four-shell-test suite locally and on X5000, with 63/63 deployed files matching by SHA-256. Real BayerRG12 standalone native and 16-position shifted captures produced exact expected raw sizes, ordered distinct frames, and StageStatus=0. The GUI hardware harness passed asynchronous handoff/close, both acquisition buttons, persistent result paths, Open folder state, and immediate standalone capture after close. Controlled delayed-worker and failed-child tests covered progress, failure details, Retry live, and UI responsiveness. No calibration flash operation was performed. Details are in `261229_151934_VNP604MX_Review_Reliability_Improvements.md`.
