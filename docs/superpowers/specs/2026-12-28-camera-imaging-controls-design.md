# Camera imaging controls and calibration design

## Intent

Add the VNP-604MX controls that are useful for repeatable fastener inspection while preserving the existing standalone programs, CLI/INI override model, GUI acquisition workflow, raw formats, and validated defaults. The source is the original Vieworks VNP-604MX V1.0 manual, especially §8 and §9.

## Approved approach

Use the existing hybrid configuration: built-in defaults, optional INI preset, CLI overrides, and GUI Shared settings. Apply common imaging settings in both native and Bayer16Frame paths. Record actual camera state and temperature in capture metadata. Keep flat-field generation, flash saving, and flash loading in a separate `flat_field_tool`; ordinary acquisition never generates or saves calibration data.

A single full-config worker update is preferable to adding a large set of independent Qt slots. Accepting Shared settings replaces the worker config and performs an orderly live-camera restart. A scrollable Shared settings dialog accommodates the additional controls without changing the main toolbar.

## Defaults read from the camera on 2026-12-28

| Setting | Default |
|:---|:---|
| `blackLevel` | 0.0; range 0–255 |
| `hotPixelCorrection` | true (`On`) |
| `dynamicDefectivePixelCorrection` | false (`False`) |
| `defectivePixelOffsetThreshold` | 256; range 0–2048 |
| `flatFieldCorrection` | `Off` |
| `flatFieldDataSelector` | `Space0` |
| `testPattern` | `Off` |
| `reverseX` | false (`False`) |
| `acquisitionFrameRate` | 0.0 in software, meaning do not configure the camera feature |
| AWB Data ROI offsets/size | all zero in software; zero width and height together apply a Data ROI matching the current Image ROI |
| `fanOperationMode` | `On` |
| `peltierOperationMode` | `On` |
| `targetTemperature` | 0.0 °C; range -10–80 °C |

The existing exposure, gain, pixel format, image ROI, trigger, white-balance ratio, stage, and output defaults remain unchanged.

## Configuration and CLI

Add INI keys and matching CLI options:

- `[camera] black_level`, `acquisition_frame_rate`, `test_pattern`, `reverse_x`
- `[correction] hot_pixel_correction`, `dynamic_defective_pixel_correction`, `defective_pixel_offset_threshold`
- `[white_balance] data_roi_offset_x`, `data_roi_offset_y`, `data_roi_width`, `data_roi_height`
- `[flat_field] enabled`, `data_selector`
- `[cooling] fan_operation_mode`, `peltier_operation_mode`, `target_temperature`

CLI names are `--black-level`, `--frame-rate`, `--test-pattern`, `--reverse-x`, `--hot-pixel-correction`, `--dynamic-defective-pixel-correction`, `--defective-pixel-offset-threshold`, `--awb-roi-x`, `--awb-roi-y`, `--awb-roi-width`, `--awb-roi-height`, `--flat-field`, `--flat-field-data-selector`, `--fan-operation-mode`, `--peltier-operation-mode`, and `--target-temperature`.

`acquisition_frame_rate=0` skips the feature. A positive rate is valid only for native free-run (`trigger.mode=Off`) and is ignored for the fixed software-triggered Bayer16Frame path. AWB Data ROI width and height must either both be zero or both be positive; custom rectangles must fit within 14192 × 10640. Flat-field selectors are Space0–Space15. Test patterns are Off, GreyHorizontalRamp, GreyDiagonalRamp, GreyDiagonalRampMoving, and SensorSpecific.

## Camera and metadata behavior

Use the manual's exact GenICam values: On/Off for hot-pixel and flat-field controls, True/False for dynamic correction and ReverseX, and DigitalAll for black level. Configure the AWB selector and custom Data ROI only when custom dimensions are supplied. Do not alter the validated stage/reset sequence.

Native and pixel-shift metadata record actual black level, correction states/threshold, test pattern, ReverseX, AWB Data ROI, flat-field state/selector, cooling state/target, fan RPM where readable, acquisition frame rate where applicable, and Sensor/Mainboard temperatures. Temperature selector reads restore the original selector.

## Flat-field maintenance tool

Build `build/flat_field_tool` with:

```text
flat_field_tool --action generate [--config path] [--data-selector Space0]
flat_field_tool --action save [--config path] [--data-selector Space0]
flat_field_tool --action load [--config path] [--data-selector Space0]
```

`generate` requires full-sensor ROI and a supported acquisition trigger, executes `FlatFieldDataGenerate`, and acquires one conditioning frame. It does not save to flash. `save` explicitly executes `FlatFieldDataSave`; `load` explicitly executes `FlatFieldDataLoad`. Help and invalid arguments do not open the camera. Hardware validation will not generate or overwrite calibration data without a suitable uniform target and a separate deliberate request.

## GUI

Shared settings exposes the new fields in Camera, Image correction, White balance, Flat field, and Cooling groups inside a scrollable dialog. Pixel-shift settings remains independent. The acquisition argument list forwards every common field to both child programs. Accepting Shared settings performs an orderly live-worker config replacement/restart so the new controls affect live view as well as child acquisition.

## Verification

- Test-first config defaults, all INI/CLI overrides, enum/range/ROI validation, and unchanged legacy behavior.
- Test-first flat-field tool argument parsing and help; no camera access for help/errors.
- Existing reconstruction, native helper, acquisition process, GUI, launcher, and high-bit tests remain green.
- Clean local/X5000 builds for all four executables.
- Small-ROI hardware captures verify custom black level, hot-pixel correction, AWB Data ROI, test pattern, ReverseX, metadata temperatures, and a Bayer16Frame regression with common settings.
- GUI hardware handoff verifies that child arguments and live restart still work.
- Do not hardware-test flat-field Generate/Save or User Set writes without a separate explicit request.
- Update README/config.ini and a timestamped worklog. Synchronize and hash production files; leave the branch uncommitted.
