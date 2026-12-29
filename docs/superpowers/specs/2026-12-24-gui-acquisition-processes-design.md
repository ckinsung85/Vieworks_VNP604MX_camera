# GUI Acquisition Process Design

## Findings

The current GenTL `-10100` does not clear after more than 30 minutes idle, so waiting alone is not a recovery for the latched camera/frame-grabber fault. CXP links and StageStatus are healthy at inspection, while recorded stream-size/tag/CRC errors remain from earlier malformed acquisition.

The GUI's `CameraWorker::stop()` stops the grabber but retains the Camera/EGenTL object until worker deletion. Explicit destruction before process close or handoff is required for deterministic camera release. This does not explain or clear the already latched hardware fault; recovery must be verified separately after camera power-cycle.

## Selected Approach

Add **Acquire image** and **Acquire pixel shift** buttons to live view. On click, the GUI applies current exposure/gain settings to its effective config, stops and destroys the camera worker's Camera/FormatConverter objects, and launches the corresponding existing executable with `QProcess`. The GUI remains open with the last displayed frame and reports process output/status. When the process finishes, live view creates a fresh camera worker session automatically.

Normal GUI close also destroys the camera objects synchronously before thread exit. Closing while an external acquisition process is active is deferred until that process finishes so QProcess destruction cannot terminate a sequence unexpectedly.

## Alternatives

- StartDetached and close immediately: simpler, but hides acquisition output and makes camera-destructor timing less deterministic.
- Implement acquisition inside the camera worker: duplicates the already validated native/pixel-shift applications and increases concurrency risk.
- Concurrent live preview during external acquisition: invalid because both paths require exclusive camera access.

## Verification

- Unit-test native/pixel-shift argument generation, including current exposure/gain, ROI, output root, Mono8 native handling, and forced BayerRG8 pixel shifting.
- Real-camera test: native button completes and live resumes; pixel-shift button produces 16 raw frames + combined output and live resumes.
- Immediately after GUI close, native command succeeds without an idle delay.
- Existing snapshot/acquisition/logic harnesses remain green.
- Document that the pre-existing latched fault required camera power-cycle and was not cleared by waiting.

## Constraints

No concurrent camera access, DeviceReset, StageReset, new runtime dependency, commit, or push. Existing acquisition executables and their file formats remain authoritative.
