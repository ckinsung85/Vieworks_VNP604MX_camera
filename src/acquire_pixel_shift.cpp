#include "vnp/acquisition_result.h"
#include "vnp/camera.h"
#include "vnp/camera_metadata.h"
#include "vnp/checked_math.h"
#include "vnp/config.h"
#include "vnp/image_io.h"
#include "vnp/pixel_shift.h"
#include "vnp/pixel_format.h"

#include <FormatConverter.h>

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <sstream>
#include <vector>

namespace {

struct FrameInfo {
    std::uint64_t frameId;
    std::uint64_t timestampNs;
    std::size_t bytes;
};

struct BalanceRatios {
    double red;
    double green;
    double blue;
};

BalanceRatios readBalanceRatios(Euresys::EGrabber<Euresys::CallbackOnDemand> &grabber) {
    BalanceRatios ratios{};
    const std::pair<const char *, double *> channels[] = {
        {"Red", &ratios.red}, {"Green", &ratios.green}, {"Blue", &ratios.blue},
    };
    for (const auto &channel : channels) {
        grabber.setString<Euresys::RemoteModule>("BalanceRatioSelector", channel.first);
        *channel.second = grabber.getFloat<Euresys::RemoteModule>("BalanceRatio");
    }
    return ratios;
}

std::filesystem::path framePath(const std::filesystem::path &directory, std::size_t index, const std::string &extension) {
    char name[64];
    std::snprintf(name, sizeof(name), "image_%02zu.%s", index + 1, extension.c_str());
    return directory / name;
}

void writeMetadata(const std::filesystem::path &path, vnp::Camera &camera, const vnp::Config &config,
                   const std::vector<FrameInfo> &frames, std::int64_t initialStatus, std::int64_t finalStatus,
                   double acquisitionSeconds, double reconstructionSeconds, std::size_t outputBytes) {
    auto &g = camera.grabber();
    const auto ratios = readBalanceRatios(g);
    std::ostringstream out;
    out << "[camera]\n"
        << "vendor = " << g.getString<Euresys::RemoteModule>("DeviceVendorName") << '\n'
        << "model = " << g.getString<Euresys::RemoteModule>("DeviceModelName") << '\n'
        << "serial = " << g.getString<Euresys::RemoteModule>("DeviceSerialNumber") << '\n'
        << "pixel_format = " << config.pixelFormat << '\n'
        << "width = " << config.width << '\n'
        << "height = " << config.height << '\n'
        << "offset_x = " << g.getInteger<Euresys::RemoteModule>("OffsetX") << '\n'
        << "offset_y = " << g.getInteger<Euresys::RemoteModule>("OffsetY") << '\n'
        << "raw_layout = contiguous row-major\n"
        << "raw_channel_order = " << config.pixelFormat << '\n'
        << "raw_bits_per_sample = " << vnp::bitsPerSample(config.pixelFormat) << '\n'
        << "raw_storage_bits_per_sample = " << vnp::bytesPerSample(config.pixelFormat) * 8 << '\n'
        << "raw_byte_order = " << (vnp::bytesPerSample(config.pixelFormat) == 2 ? "little-endian" : "not applicable") << '\n'
        << "exposure_time_us = " << g.getFloat<Euresys::RemoteModule>("ExposureTime") << '\n'
        << "gain = " << g.getFloat<Euresys::RemoteModule>("Gain") << '\n';
    vnp::writeCommonCameraMetadata(out, camera, config);
    out << "balance_ratio_red = " << ratios.red << '\n'
        << "balance_ratio_green = " << ratios.green << '\n'
        << "balance_ratio_blue = " << ratios.blue << '\n'
        << "stage_mode = " << g.getString<Euresys::RemoteModule>("StageMode") << '\n'
        << "multishot_enable = " << g.getString<Euresys::RemoteModule>("MultishotEnable") << '\n'
        << "calibration_auto = " << g.getString<Euresys::RemoteModule>("CalibrationAuto") << '\n'
        << "stage_index_display = " << g.getString<Euresys::RemoteModule>("StageIndexDisplay") << '\n'
        << "trigger_mode = On\ntrigger_source = Software\n"
        << "[acquisition]\n"
        << "frame_count = " << frames.size() << '\n'
        << "initial_stage_status = " << initialStatus << '\n'
        << "final_stage_status = " << finalStatus << '\n'
        << "acquisition_wall_seconds = " << acquisitionSeconds << '\n'
        << "reconstruction_seconds = " << reconstructionSeconds << '\n'
        << "combined_width = " << config.width * 2 << '\n'
        << "combined_height = " << config.height * 2 << '\n'
        << "combined_pixel_format = " << vnp::bgrFormat(config.pixelFormat) << '\n'
        << "combined_channel_order = B,G,R\n"
        << "combined_bits_per_sample = " << vnp::bitsPerSample(config.pixelFormat) << '\n'
        << "combined_storage_bits_per_sample = " << vnp::bytesPerSample(config.pixelFormat) * 8 << '\n'
        << "combined_byte_order = " << (vnp::bytesPerSample(config.pixelFormat) == 2 ? "little-endian" : "not applicable") << '\n'
        << "combined_raw_bytes = " << outputBytes << '\n'
        << "incomplete_color_border = top 2 rows and left 2 columns\n"
        << "[outputs]\n"
        << "combined_raw = image_combined.raw\n";
    if (config.writeBmp) out << "combined_bmp = image_combined.bmp\n";
    if (config.writePreview) {
        out << "combined_preview = image_combined_preview.bmp\n"
            << "preview_width = " << (config.width * 2 - 2 + config.previewScale - 1) / config.previewScale << '\n'
            << "preview_height = " << (config.height * 2 - 2 + config.previewScale - 1) / config.previewScale << '\n';
    }
    out << "individual_raw_pattern = image_NN.raw\n"
        << "individual_encoded_frames = " << config.writeIndividualEncodedFrames << '\n';
    const auto &positions = vnp::bayer16StagePositions();
    for (std::size_t i = 0; i < frames.size(); ++i) {
        out << "[frame_" << std::setw(2) << std::setfill('0') << i + 1 << std::setfill(' ') << "]\n"
            << "filename = image_" << std::setw(2) << std::setfill('0') << i + 1 << std::setfill(' ') << ".raw\n"
            << "stage_x_pixels = " << positions[i].x << '\n'
            << "stage_y_pixels = " << positions[i].y << '\n'
            << "frame_id = " << frames[i].frameId << '\n'
            << "timestamp_ns = " << frames[i].timestampNs << '\n'
            << "raw_bytes = " << frames[i].bytes << '\n';
    }
    vnp::writeTextAtomic(path, out.str());
}

}  // namespace

int main(int argc, char **argv) {
    vnp::Config config;
    std::filesystem::path captureDirectory;
    try {
        const auto arguments = vnp::parseCommandLine(argc, argv, true);
        if (arguments.help) {
            std::cout << vnp::commandLineHelp(argv[0]);
            return 0;
        }
        config = arguments.config;
        if (config.requestId.empty()) config.requestId = vnp::makeRequestId();
        vnp::validateConfig(config, true);
        captureDirectory = vnp::createCaptureDirectory(config.dataRoot);
        const std::uintmax_t frameBytes = vnp::imageBytes(config.pixelFormat, config.width, config.height);
        vnp::requireFreeSpace(captureDirectory, vnp::estimatePixelShiftBytes(config));

        vnp::Camera camera;
        camera.configureBayer16(config);
        auto &grabber = camera.grabber();
        vnp::requireZeroStageStatus(grabber, "before Bayer16Frame acquisition");
        const auto initialStatus = grabber.getInteger<Euresys::RemoteModule>("StageStatus");
        Euresys::FormatConverter converter(camera.genTL());
        std::unique_ptr<vnp::Bayer16ReconstructorBase> reconstructor;
        if (vnp::bytesPerSample(config.pixelFormat) == 1) {
            reconstructor = std::make_unique<vnp::Bayer16Reconstructor>(config.width, config.height);
        } else {
            reconstructor = std::make_unique<vnp::Bayer16Reconstructor16>(config.width, config.height);
        }
        std::vector<FrameInfo> frameInfo;
        frameInfo.reserve(config.frameCount);
        double reconstructionSeconds = 0.0;

        grabber.reallocBuffers(config.frameCount);
        const auto acquisitionStart = std::chrono::steady_clock::now();
        grabber.start(config.frameCount);
        grabber.execute<Euresys::RemoteModule>("TriggerSoftware");
        for (std::size_t index = 0; index < config.frameCount; ++index) {
            auto frame = camera.captureFrame();
            if (frame.width != config.width || frame.height != config.height || frame.pixelFormat != config.pixelFormat ||
                frame.bytes.size() != frameBytes) {
                throw std::runtime_error("Unexpected frame dimensions, format, or byte count at sequence index " +
                                         std::to_string(index));
            }
            vnp::writeRaw(framePath(captureDirectory, index, "raw"), frame.bytes);
            if (config.writeIndividualEncodedFrames) {
                vnp::saveBmp(converter, framePath(captureDirectory, index, "bmp"), frame.bytes.data(),
                             frame.pixelFormat, frame.width, frame.height);
            }
            const auto reconstructionStart = std::chrono::steady_clock::now();
            reconstructor->addFrame(frame.bytes.data(), frame.bytes.size(), index);
            reconstructionSeconds += std::chrono::duration<double>(std::chrono::steady_clock::now() - reconstructionStart).count();
            frameInfo.push_back({frame.frameId, frame.timestampNs, frame.bytes.size()});
            std::cout << "Captured and reconstructed frame " << index + 1 << '/' << config.frameCount << '\n';
        }
        camera.stop();
        const double acquisitionSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - acquisitionStart).count();
        vnp::requireZeroStageStatus(grabber, "after Bayer16Frame acquisition");
        const auto finalStatus = grabber.getInteger<Euresys::RemoteModule>("StageStatus");

        const auto *combined = reconstructor->bgrData();
        const auto combinedBytes = reconstructor->bgrBytes();
        const auto combinedBmpBytes = vnp::checkedImageBytes(reconstructor->outputWidth(), reconstructor->outputHeight(), 3);
        std::uintmax_t remainingOutput = vnp::checkedAdd(16ULL * 1024ULL * 1024ULL, combinedBytes);
        if (config.writeBmp) remainingOutput = vnp::checkedAdd(remainingOutput, combinedBmpBytes);
        if (config.writePreview) {
            const auto w = vnp::checkedPreviewDimension(reconstructor->outputWidth() - 2, config.previewScale);
            const auto h = vnp::checkedPreviewDimension(reconstructor->outputHeight() - 2, config.previewScale);
            remainingOutput = vnp::checkedAdd(remainingOutput, vnp::checkedImageBytes(w, h, 3));
        }
        vnp::requireFreeSpace(captureDirectory, remainingOutput);
        vnp::writeRaw(captureDirectory / "image_combined.raw", combined, combinedBytes);
        const std::string combinedFormat = vnp::bgrFormat(config.pixelFormat);
        if (config.writeBmp) {
            vnp::saveBmp(converter, captureDirectory / "image_combined.bmp",
                         const_cast<std::uint8_t *>(combined), combinedFormat,
                         reconstructor->outputWidth(), reconstructor->outputHeight());
        }
        if (config.writePreview) {
            std::vector<std::uint8_t> view(combined, combined + combinedBytes);
            if (vnp::bitsPerSample(combinedFormat) > 8) view = vnp::convertTo8Bit(view, combinedFormat);
            auto preview = vnp::makePreview(view, "BGR8", reconstructor->outputWidth(), reconstructor->outputHeight(),
                                            config.previewScale, 2);
            const auto previewWidth = (reconstructor->outputWidth() - 2 + config.previewScale - 1) / config.previewScale;
            const auto previewHeight = (reconstructor->outputHeight() - 2 + config.previewScale - 1) / config.previewScale;
            vnp::saveBmp(converter, captureDirectory / "image_combined_preview.bmp", preview.data(), "BGR8",
                         previewWidth, previewHeight);
        }
        writeMetadata(captureDirectory / "metadata.ini", camera, config, frameInfo, initialStatus, finalStatus,
                      acquisitionSeconds, reconstructionSeconds, combinedBytes);
        if (!config.resultFile.empty()) {
            vnp::AcquisitionResult result;
            result.requestId = config.requestId;
            result.mode = "pixel_shift";
            result.success = true;
            result.captureDirectory = captureDirectory;
            result.metadataPath = captureDirectory / "metadata.ini";
            vnp::writeAcquisitionResult(config.resultFile, result);
        }
        std::cout << "Saved 16 frames and 604 MP reconstruction to " << captureDirectory << '\n'
                  << "Acquisition wall time: " << acquisitionSeconds << " s\n"
                  << "Reconstruction CPU time: " << reconstructionSeconds << " s\n";
        return 0;
    } catch (const std::exception &e) {
        if (!config.resultFile.empty()) {
            try {
                vnp::AcquisitionResult result;
                result.requestId = config.requestId;
                result.mode = "pixel_shift";
                result.captureDirectory = captureDirectory;
                if (!captureDirectory.empty()) result.metadataPath = captureDirectory / "metadata.ini";
                result.error = e.what();
                vnp::writeAcquisitionResult(config.resultFile, result);
            } catch (const std::exception &resultError) {
                std::cerr << "acquire_pixel_shift: cannot write failure result: " << resultError.what() << '\n';
            }
        }
        std::cerr << "acquire_pixel_shift: " << e.what() << '\n';
        return 1;
    }
}
