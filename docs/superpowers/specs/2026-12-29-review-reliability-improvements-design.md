# Review Reliability Improvements Design

## Purpose

Address the verified 29 December review findings while retaining the four existing executables, current defaults, raw formats, image filenames, and command-line acquisition interface.

## Configuration

Configuration is resolved as built-in defaults, then INI, then command-line overrides. INI syntax and scalar errors are reported while loading; operation-specific validation runs on the merged result. Direct `loadConfig` callers retain immediate validation.

`camera.pixel_format` selects native acquisition. The GUI additionally recognizes `pixel_shift.pixel_format`; standalone `acquire_pixel_shift` uses that value when present, with `--pixel-format` remaining the final override. Both acquisition button labels display their effective format.

For flat-field maintenance, Generate and Load resolve a slot as CLI, INI, then Space0. Save requires an explicit `--data-selector` so a maintenance default cannot silently select a flash target. Verification will not execute these hardware actions.

## Results and files

Both acquisition programs accept optional `--result-file` and `--request-id`. A versioned INI result records mode, request ID, success/failure, capture and metadata paths, and error details. Write a same-directory temporary file, flush and close it, then atomically rename it. Metadata uses the same publication pattern. Existing human-readable output and image names remain compatible.

Capture directories retain `YYMMDD_HHMMSS_images`. If that name already exists, append `_02`, `_03`, and so on instead of overwriting or failing a valid second attempt.

`imageBytes` counts one sample per pixel for Mono/Bayer and three for RGB/BGR. Make generates and includes header dependency files.

## GUI

Unfocused combo-box and spin-box wheel events scroll the settings dialog without editing values. Validation feedback and OK/Cancel remain outside the scrolling form. A diagnostic test pattern produces a persistent warning in acquisition status.

Live status and last-capture status are separate. Child stdout/stderr updates progress immediately; successful completion preserves the capture path and enables Open folder. Failure details remain visible. Retry live restarts a released or failed worker and Pause resets after a restart.

Camera release for acquisition and close is queued to the worker thread. The GUI starts the child or completes shutdown only after release returns, keeping its own event loop responsive. Conflicting controls remain disabled during handoff.

Changing image geometry clears both the visible focus rectangle and the worker's stored selection.

## Verification

Use new parser, result, size-helper, Make, and offscreen Qt regression tests followed by all applicable legacy suites. Perform clean local and X5000 builds and compare deployed file hashes. On hardware, test native and 16-position shifted acquisition, GUI handoff, immediate standalone acquisition after close, frame ordering and brightness stability, and controlled startup/recovery behavior. Do not execute calibration flash actions or treat acquisition checks as proof of optical resolving power.
