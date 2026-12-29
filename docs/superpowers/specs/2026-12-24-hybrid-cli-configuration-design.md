# Hybrid Command-Line Configuration Design

## Intent

Make the two acquisition programs convenient for both repeatable captures and temporary experiments. Running without arguments uses built-in defaults; an optional INI file supplies a validated setup; explicit command-line options override individual settings without editing that file.

## Configuration Precedence

Apply settings in this order:

1. Values initialized by `vnp::Config`.
2. Values from an optional file supplied with `--config <path>`.
3. Command-line overrides, processed from left to right.

`--help` prints all supported options, units, allowed values, and built-in defaults without opening the camera. Unknown options, missing values, repeated `--config`, and invalid values fail before capture-directory creation or camera discovery. Both executables accept the same configuration options, then apply their existing native or pixel-shift validation.

## Exposure Units

The user-facing INI key is `camera.exposure_time_ms` and the CLI option is `--exposure-time-ms <milliseconds>`. Decimal values are accepted. The default is 200 ms, with a valid range of 0.001–60000 ms. Internally, `Config::exposureTimeUs` remains in microseconds for the eGrabber API; parsing multiplies milliseconds by 1000. The legacy `camera.exposure_time_us` key is rejected so configuration units are unambiguous.

## Command-Line Mapping

Camera options are `--pixel-format`, `--exposure-time-ms`, `--gain`, `--width`, `--height`, `--offset-x`, `--offset-y`, and `--acquisition-timeout-ms`. Trigger options are `--trigger-mode` and `--trigger-source`. White-balance options are `--awb`, `--red-ratio`, `--green-ratio`, and `--blue-ratio`; `off` and `once` are accepted case-insensitively and converted to the camera values `Off` and `Once`.

Pixel-shift options are `--stage-mode`, `--frame-count`, `--multishot-enable`, `--calibration-auto`, and `--stage-index-display`. Output options are `--output-root`, `--write-raw`, `--write-png`, `--write-jpeg`, `--write-individual-frames`, `--write-preview`, and `--preview-scale`. Boolean options accept the same true/false, on/off, yes/no, and 1/0 values as INI files.

## Capture Names and Records

Capture directories use local time and the exact pattern `YYMMDD_HHMMSS_images`. An existing directory still causes an error rather than overwriting data. `metadata.ini` continues to record actual camera settings and gains, including camera-reported exposure in microseconds. The sample `config.ini` and README use milliseconds and document precedence, defaults, examples, and the second-resolution directory pattern.

## Approaches

The chosen hybrid approach preserves built-in defaults and repeatable INI presets while adding explicit overrides. A CLI-only design would make long repeated setups harder to reproduce; retaining positional config paths alongside flags would make invocation less clear, so configuration files require `--config`.

## Verification

Use the existing ignored validation-harness convention. Test default-only parsing, partial INI loading, CLI-only parsing, config-plus-CLI precedence, decimal milliseconds, case-insensitive AWB, every option mapping, help output, and malformed invocations. Test the six-second timestamp pattern and collision behavior. Build cleanly on Computer A and the X5000, then exercise help and error paths without hardware and a real native acquisition on the X5000 if the camera is available.
