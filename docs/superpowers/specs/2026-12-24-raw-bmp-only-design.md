# Raw and BMP Only Output Design

## Intent

Limit both acquisition programs to exact raw bytes and lossless, directly viewable BMP images. Remove JPEG and PNG user options, output files, configuration keys, and README examples to simplify acquisition and avoid lossy compression or expensive PNG encoding.

## Configuration

Replace `Config::writePng` and `Config::writeJpeg` with `Config::writeBmp = true`. Replace INI keys `output.write_png` and `output.write_jpeg` with `output.write_bmp`; the old keys become unknown-key errors. Replace CLI options `--write-png` and `--write-jpeg` with `--write-bmp`; old options become unknown-option errors. Update `--help`, output validation, and disk estimates accordingly.

`output.write_individual_encoded_frames` and `--write-individual-frames` retain their existing names but now produce only BMP source frames. Raw output remains mandatory for pixel shifting. At least one of raw, BMP, or preview must be enabled for native acquisition.

## Files and Metadata

Native outputs are `image.raw`, `image.bmp`, `image_preview.bmp`, and `metadata.ini`. Pixel-shift outputs are `image_01.raw` through `image_16.raw`, optional `image_01.bmp` through `image_16.bmp`, `image_combined.raw`, `image_combined.bmp`, `image_combined_preview.bmp`, and `metadata.ini`.

Use Euresys `FormatConverter::Auto.saveToDisk()` with `.bmp` paths. Native BayerRG8 is still converted to RGB8; Mono8 remains Mono8; combined reconstruction remains BGR8. Metadata uses `write_bmp`, `bmp`, `combined_bmp`, and BMP preview filenames. Existing capture timestamps, collision protection, acquisition, reconstruction, and camera behavior remain unchanged.

## Documentation and Compatibility

Replace the sample configuration and every README usage example with raw+BMP equivalents. Document uncompressed sizes and individual-frame storage requirements. Old PNG/JPEG options are deliberately removed rather than silently ignored; users must update old presets to `write_bmp`.

## Verification

Use failing-first updates to the existing ignored config, native-helper, and safety harnesses. Check BMP defaults, option parsing, rejection of removed options, help, and option-aware disk estimates. Clean-build locally and on the X5000. On hardware, verify native color BMP, native Mono8 BMP, full 604 MP combined BMP, and small-ROI individual BMP frames. Validate BMP signatures, dimensions, bit depth, file sizes, raw sizes, metadata, StageStatus, and preview appearance.
