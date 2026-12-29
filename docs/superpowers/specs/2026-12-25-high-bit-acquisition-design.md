# Optional 10-bit and 12-bit acquisition

## Intent and approved behavior

Keep `BayerRG8` as the default everywhere. Add `Mono8`, `Mono10`, `Mono12`, `BayerRG8`, `BayerRG10`, and `BayerRG12` to native acquisition, and `BayerRG8`, `BayerRG10`, and `BayerRG12` to Bayer16Frame acquisition. Standalone programs use `--pixel-format`; the GUI Shared settings controls native format and Pixel-shift settings independently controls sequence format.

## Design

- Preserve existing command forms, output filenames, raw/BMP options, and 8-bit output byte-for-byte.
- Store 10/12-bit raw samples in 16-bit little-endian words, with valid ranges 0–1023 and 0–4095. Verify the camera/SDK layout on hardware.
- Reconstruct high-bit sequences into BGR10/BGR12 with three 16-bit little-endian samples per pixel. Keep the supplier position mapping and existing 8-bit reconstruction path.
- Convert high-bit data to 8-bit only for QImage live display, full BMP, and BMP previews. Raw outputs retain full precision.
- Record actual pixel format, valid bits, storage bits, endianness, and channel order in metadata. Update free-space estimates and README examples.
- Add a pixel-format traits helper and a typed reconstructor behind a common base interface. No new dependency.
- Update configuration, GUI argument propagation, camera/live conversion, native and shifted output paths, and synthetic/hardware tests.

## Approaches

- **16-bit raw plus 8-bit viewing outputs (selected):** preserves precision, keeps BMP/live workflows, and requires no new library.
- **Packed 10/12-bit raw:** uses less storage but complicates reconstruction/external readers and is not listed in the camera manual's format table.
- **16-bit TIFF/PNG everywhere:** convenient for some readers but changes filenames/dependencies and is unnecessary for the requested raw+BMP workflow.

## Verification

- Defaults and all CLI/GUI choices, including independent GUI native/shifted formats.
- Synthetic 10/12-bit values above 255, endianness, 8-bit viewing conversion, exact reconstruction mapping, and existing 8-bit equivalence.
- Clean local/X5000 builds and existing regressions.
- Hardware native Mono10/Mono12/BayerRG10/BayerRG12 and shifted BayerRG10/BayerRG12, with small-ROI tests first and full-resolution 12-bit proof where practical.
- External 16-bit raw reading, metadata, output sizes, BMP previews, and GUI handoff after changes.
- Working tree remains uncommitted.
