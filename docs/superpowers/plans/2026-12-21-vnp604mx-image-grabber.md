# VNP604MX C++ Image Grabber Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build two configurable C++17 programs for native VNP-604MX acquisition and 16-frame Bayer16Frame acquisition with 604 MP BGR reconstruction.

**Architecture:** A shared library handles validated INI configuration, discovery-based eGrabber access, image output, metadata, and supplier-derived reconstruction. Two small entry points provide native and pixel-shift workflows; reconstruction occurs as each frame arrives to avoid retaining all 16 frames in RAM.

**Tech Stack:** C++17, Euresys eGrabber 26.10.0.11, Euresys FormatConverter, standard library, GNU Make.

**Spec:** `docs/superpowers/specs/2026-12-21-vnp604mx-image-grabber-design.md`

## Global Constraints

- Project root is `/home/comac/Desktop/git_program/VNP60MX_image_grabber`.
- Native formats are Mono8 and BayerRG8; pixel shifting requires BayerRG8/Bayer16Frame.
- Open cameras through `EGrabberDiscovery` and `discovery.cameras(0)`.
- Native output is 14,192 × 10,640; combined output is 28,384 × 21,280 BGR8.
- Combined raw size is exactly 1,812,034,560 bytes; each raw input frame is exactly 151,002,880 bytes at full resolution.
- Use the supplier's BayerRG source indices and BGR destination order; use `size_t` for image addresses.
- Do not add OpenCV, Python, JSON, encoder-library, or other runtime dependencies.
- Do not add permanent test files to this new project; use temporary validation harnesses outside the repository.
- Initialize Git locally, but do not commit, push, or configure a remote.
- Do not write on the X5000 without explicit permission; local builds and offline reconstruction must be verified first.

## Review Focus

- Unknown/misspelled INI keys must fail clearly; Task 1 checks this with a temporary parser harness.
- Existing capture directories must not be overwritten; Task 2 checks collision handling with a temporary directory.
- Wrong frame size, frame index, or large output addresses must not corrupt memory; Task 3 checks invalid inputs and real 604 MP output byte-for-byte.
- External native triggers must not generate a software trigger; Task 2 checks the pure trigger-decision function.
- Nonzero StageStatus must prevent a clean-success result while preserving raw frames; Task 4 checks the validation helper and hardware-facing control flow.

---

### Task 1: Project Skeleton, Configuration, and Build

**Files:**
- Create: `Makefile`
- Create: `config.ini`
- Create: `.gitignore`
- Create: `include/vnp/config.h`
- Create: `src/config.cpp`

**Interfaces:**
- Produces: `vnp::Config` with native camera, trigger, white-balance, pixel-shift, and output fields specified in the design.
- Produces: `vnp::Config vnp::loadConfig(const std::filesystem::path &path);`
- Produces: `void vnp::validateConfig(const Config &config, bool pixelShift);`
- Produces: Makefile variables `EGRABBER_INCLUDE ?= /opt/euresys/egrabber/include`, `BUILD_DIR := build`, and targets `all`, `clean`.

- [ ] **Step 1: Create a temporary config validation harness**

Outside the repository, write a small C++ harness that loads sample INI files and asserts: full defaults load; exposure/gain/ROI values parse; `pixelShift=true` rejects Mono8; unknown keys fail; invalid booleans, numbers, preview scale, and trigger values fail.

- [ ] **Step 2: Verify the harness fails before implementation**

Compile the harness with `src/config.cpp`; expected result is a compile/link failure because `loadConfig` is not implemented.

- [ ] **Step 3: Implement the INI parser and validation**

Trim whitespace, support comments beginning with `#` or `;`, require known `section.key` names, parse values into `Config`, and validate ranges/enums. Set defaults from `config.ini`, including 200000 µs exposure, gain 1.0, full ROI, 60000 ms timeout, R/G/B ratios 1.257160/1.0/2.170229, raw+PNG output, JPEG disabled, individual encoded frames disabled, and preview scale 8.

- [ ] **Step 4: Verify config behavior and build rules**

Run the temporary harness; all assertions pass. Use `CPPFLAGS=-I$(EGRABBER_INCLUDE)`, `CXXFLAGS=-std=c++17 -O2 -Wall -Wextra -pthread`, and `LDLIBS=-ldl -pthread -lrt`, matching the Euresys Linux samples. Run `make -n` after later source targets are added to confirm both executable names and flags. Ignore `build/`, `data/`, editor files, and generated binaries in `.gitignore`.

### Task 2: Camera Primitives, Native Acquisition, and Output

**Files:**
- Create: `include/vnp/camera.h`
- Create: `src/camera.cpp`
- Create: `include/vnp/image_io.h`
- Create: `src/image_io.cpp`
- Create: `src/acquire_image.cpp`

**Interfaces:**
- Consumes: `Config`, `loadConfig`, and `validateConfig` from Task 1.
- Produces: `vnp::Frame` containing `std::vector<uint8_t> bytes`, `size_t width`, `size_t height`, `std::string pixelFormat`, `uint64_t frameId`, and `uint64_t timestampNs`.
- Produces: `vnp::Camera` owning `EGenTL`, `EGrabberDiscovery`, and `std::unique_ptr<EGrabber<CallbackOnDemand>>`; its constructor discovers and opens the first camera.
- Produces: `EGrabber<CallbackOnDemand> &vnp::Camera::grabber()` and `EGenTL &vnp::Camera::genTL()`.
- Produces: `void vnp::Camera::configureNative(const Config &config)` and `Frame vnp::Camera::captureFrame()`.
- Produces: `bool vnp::shouldIssueSoftwareTrigger(const Config &config);`
- Produces: `std::filesystem::path vnp::createCaptureDirectory(const std::filesystem::path &dataRoot);`
- Produces: `void vnp::writeRaw(const std::filesystem::path &path, const std::vector<uint8_t> &bytes);`
- Produces: `void vnp::saveEncoded(FormatConverter &converter, const std::filesystem::path &path, uint8_t *data, const std::string &inputFormat, size_t width, size_t height);`
- Produces: `std::vector<uint8_t> vnp::makePreview(const std::vector<uint8_t> &input, const std::string &format, size_t width, size_t height, size_t scale, size_t border);`

- [ ] **Step 1: Write failing temporary output/trigger harnesses**

Assert `shouldIssueSoftwareTrigger` is true only for TriggerMode On plus TriggerSource Software. Assert capture directory names match `YYMMDD_HHMM_images` and an existing directory throws. Assert Mono8/RGB8/BGR8 previews honor dimensions, scale, and border. Assert raw short writes raise an exception.

- [ ] **Step 2: Verify pre-implementation failures**

Compile the harnesses against the new source files; expected result is unresolved functions.

- [ ] **Step 3: Implement camera and output primitives**

Use discovery-based opening and a nonempty-camera check. Configure StageMode Off, MultishotEnable False, ROI, format, exposure, gain, and balance ratios. For BalanceWhiteAuto Once, use one two-frame acquisition for the conditioning and saved frames, then verify the feature returns Off. Start one buffer/frame (two buffers/frames for Once); issue TriggerSoftware for each frame only when `shouldIssueSoftwareTrigger` is true. Copy `BUFFER_INFO_DATA_SIZE` bytes before releasing ScopedBuffer and record frame metadata.

Use `FormatConverter::Auto.saveToDisk()` for PNG/JPEG. Native BayerRG8 converts to RGB8; Mono8 stays Mono8. Native raw output is `image.raw`; encoded outputs are `image.png`/`image.jpg`. Write actual settings, model/serial, frame ID/timestamp, dimensions, raw byte order, and output names to `metadata.ini`. Check disk space and existing-directory collisions before acquisition.

- [ ] **Step 4: Build and verify native behavior**

Run the temporary harnesses; all assertions pass. Build `build/acquire_image` with Euresys headers. On Computer A, obtain the headers by read-only SFTP from the X5000 into `/tmp/vnp-egrabber-include` and run `make EGRABBER_INCLUDE=/tmp/vnp-egrabber-include`; do not write to the X5000. Hardware acquisition remains pending until X5000 run permission and a writable data location are available.

### Task 3: Supplier-Compatible Bayer16 Reconstruction

**Files:**
- Create: `include/vnp/pixel_shift.h`
- Create: `src/pixel_shift.cpp`

**Interfaces:**
- Consumes: raw BayerRG8 frame bytes and dimensions from `Frame`.
- Produces: `vnp::Bayer16Reconstructor::Bayer16Reconstructor(size_t width, size_t height);`
- Produces: `void vnp::Bayer16Reconstructor::addFrame(const uint8_t *data, size_t size, size_t index);`
- Produces: `const std::vector<uint8_t> &vnp::Bayer16Reconstructor::bgr() const;`
- Produces: `size_t vnp::Bayer16Reconstructor::outputWidth() const`, `outputHeight() const`.
- Produces: `const std::array<vnp::StagePosition, 16> &vnp::bayer16StagePositions();`

- [ ] **Step 1: Write a temporary failing reference harness**

Use small random and known BayerRG frames. Compare `addFrame` output byte-for-byte against a direct transcription of the BYTE/BayerRG loops in `GrabDemoDlg.cpp:1482–1543`. Assert wrong sizes and index ≥16 throw. Assert known R/G/B input phases produce the supplier's BGR result and that only the first two output rows/columns have incomplete color.

- [ ] **Step 2: Verify the harness fails before implementation**

Compile with `src/pixel_shift.cpp`; expected result is unresolved reconstruction methods.

- [ ] **Step 3: Implement on-the-fly reconstruction**

Preallocate `width*2 * height*2 * 3` BGR bytes. For each index compute `COrder=index%4`, `FOrder=index/4`, flipped HOffset, and VOffset. Implement the supplier's three BayerRG loops with `size_t` addresses. Store Appendix C's 16 X/Y positions in arrival order for metadata.

- [ ] **Step 4: Verify synthetic and real-image equivalence**

Run the temporary reference harness; all assertions pass. Then use a temporary C++ driver to reconstruct the 16 files in `/home/comac/Desktop/program_readme/Assets/captures/VNP604MX/20261221/bayer16_clean_200ms_wb/`. Compare the resulting raw output byte-for-byte and by SHA-256 against that directory's `bayer16_604mp_bgr8.raw`; expected SHA-256 is `c4b6c4d5dafbbc1e36634a87af1dc52106320617080c3104272235fd392e2976`.

### Task 4: Pixel-Shift Acquisition Program

**Files:**
- Create: `src/acquire_pixel_shift.cpp`
- Modify: `include/vnp/camera.h`
- Modify: `src/camera.cpp`
- Modify: `Makefile`

**Interfaces:**
- Consumes: camera/output primitives from Task 2 and `Bayer16Reconstructor` from Task 3.
- Produces: `void vnp::Camera::configureBayer16(const Config &config);`
- Produces: `void vnp::requireZeroStageStatus(EGrabber<CallbackOnDemand> &grabber, const std::string &when);`
- Produces: executable `build/acquire_pixel_shift`.

- [ ] **Step 1: Write a temporary failing stage-status harness**

Assert the helper accepts zero and throws an exception containing the decimal and hexadecimal value plus `when` for 262148 (`0x40004`).

- [ ] **Step 2: Verify pre-implementation failure**

Compile the harness; expected result is an unresolved stage-status helper.

- [ ] **Step 3: Implement the 16-frame workflow**

Require BayerRG8 and initial StageStatus 0. Set multishot, CalibrationAuto, StageIndexDisplay False, TriggerSource Software, TriggerMode On, and StageMode Bayer16Frame. Allocate/start 16 buffers and issue one software trigger. For each arrival index, save `image_01.raw` through `image_16.raw`, optionally encode the corresponding frame, and call `addFrame` immediately. Stop and require final StageStatus 0 before reporting clean success.

Write `image_combined.raw`, configured full encoded outputs, `image_combined_preview.png`, and `metadata.ini` with all 16 stage positions, frame IDs/timestamps, byte counts, initial/final status, acquisition time, reconstruction time, and BGR byte order. Raw frames remain on disk if later reconstruction/output/status validation fails.

- [ ] **Step 4: Build and verify program integration**

Build both executables. Run command-line/config failure cases and confirm no camera access occurs when configuration is invalid. Verify output naming and metadata using the offline reconstruction harness. Exercise real native and Bayer16Frame acquisition only with explicit X5000 write/run permission.

### Task 5: Documentation, Git Initialization, and Final Verification

**Files:**
- Create: `README.md`
- Modify: `config.ini`

**Interfaces:**
- Consumes: all completed programs and config fields.

- [ ] **Step 1: Document build and operation**

Include the Euresys prerequisite, `source /opt/euresys/egrabber/shell/setup_gentl_paths.sh`, `make -j$(nproc)`, optional config-path argument, both run commands, every config field, exact output layout, raw formats/byte order, memory/disk requirements, external-trigger behavior, static-scene requirement, supplier border behavior, and StageStatus recovery reference. Document that full 604 MP PNG/JPEG encoding may take additional time/memory.

- [ ] **Step 2: Initialize Git without committing**

Run `git init` in the project root and inspect `git status --short`. Do not add a remote, commit, or push.

- [ ] **Step 3: Run final local verification**

Build both executables, rerun all temporary harnesses, rerun the real 16-frame byte-for-byte comparison, check documentation paths and config defaults, and inspect `git status` for unintended build/data artifacts. Record any hardware-only verification that remains pending.
