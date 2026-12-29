#include "vnp/acquisition_result.h"
#include "vnp/camera.h"
#include "vnp/camera_metadata.h"
#include "vnp/config.h"
#include "vnp/image_io.h"
#include "vnp/pixel_format.h"

#include <FormatConverter.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <sstream>

namespace {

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

void writeMetadata(const std::filesystem::path &path, vnp::Camera &camera, const vnp::Config &config,
                   const vnp::Frame &frame, double acquisitionSeconds) {
    auto &g = camera.grabber();
    std::ostringstream out;
    out << "[camera]\n"
        << "vendor = " << g.getString<Euresys::RemoteModule>("DeviceVendorName") << '\n'
        << "model = " << g.getString<Euresys::RemoteModule>("DeviceModelName") << '\n'
        << "serial = " << g.getString<Euresys::RemoteModule>("DeviceSerialNumber") << '\n'
        << "pixel_format = " << frame.pixelFormat << '\n'
        << "width = " << frame.width << '\n'
        << "height = " << frame.height << '\n'
        << "offset_x = " << g.getInteger<Euresys::RemoteModule>("OffsetX") << '\n'
        << "offset_y = " << g.getInteger<Euresys::RemoteModule>("OffsetY") << '\n'
        << "raw_layout = contiguous row-major\n"
        << "raw_channel_order = " << frame.pixelFormat << '\n'
        << "raw_bytes = " << frame.bytes.size() << '\n'
        << "raw_bits_per_sample = " << vnp::bitsPerSample(frame.pixelFormat) << '\n'
        << "raw_storage_bits_per_sample = " << vnp::bytesPerSample(frame.pixelFormat) * 8 << '\n'
        << "raw_byte_order = " << (vnp::bytesPerSample(frame.pixelFormat) == 2 ? "little-endian" : "not applicable") << '\n'
        << "exposure_time_us = " << g.getFloat<Euresys::RemoteModule>("ExposureTime") << '\n'
        << "gain = " << g.getFloat<Euresys::RemoteModule>("Gain") << '\n';
    vnp::writeCommonCameraMetadata(out, camera, config);
    out << "trigger_mode = " << g.getString<Euresys::RemoteModule>("TriggerMode") << '\n'
        << "trigger_source = " << g.getString<Euresys::RemoteModule>("TriggerSource") << '\n'
        << "stage_status = " << g.getInteger<Euresys::RemoteModule>("StageStatus") << '\n';
    if (vnp::isBayerFormat(frame.pixelFormat)) {
        const auto ratios = readBalanceRatios(g);
        out << "balance_ratio_red = " << ratios.red << '\n'
            << "balance_ratio_green = " << ratios.green << '\n'
            << "balance_ratio_blue = " << ratios.blue << '\n';
        if (config.writeBmp || config.writePreview) out << "encoded_pixel_format = RGB8\n";
    } else if (config.writeBmp || config.writePreview) {
        out << "encoded_pixel_format = Mono8\n";
    }
    out << "[acquisition]\n"
        << "frame_id = " << frame.frameId << '\n'
        << "timestamp_ns = " << frame.timestampNs << '\n'
        << "acquisition_seconds = " << acquisitionSeconds << '\n'
        << "write_raw = " << config.writeRaw << '\n'
        << "write_bmp = " << config.writeBmp << '\n'
        << "[outputs]\n";
    if (config.writeRaw) out << "raw = image.raw\n";
    if (config.writeBmp) out << "bmp = image.bmp\n";
    if (config.writePreview) {
        out << "preview = image_preview.bmp\n"
            << "preview_width = " << (frame.width + config.previewScale - 1) / config.previewScale << '\n'
            << "preview_height = " << (frame.height + config.previewScale - 1) / config.previewScale << '\n';
    }
    vnp::writeTextAtomic(path, out.str());
}

}  // namespace

int main(int argc, char **argv) {
    vnp::Config config;
    std::filesystem::path captureDirectory;
    try {
        const auto arguments = vnp::parseCommandLine(argc, argv);
        if (arguments.help) {
            std::cout << vnp::commandLineHelp(argv[0]);
            return 0;
        }
        config = arguments.config;
        if (config.requestId.empty()) config.requestId = vnp::makeRequestId();
        vnp::validateConfig(config, false);
        captureDirectory = vnp::createCaptureDirectory(config.dataRoot);
        vnp::requireFreeSpace(captureDirectory, vnp::estimateNativeBytes(config));

        vnp::Camera camera;
        camera.configureNative(config);
        auto &grabber = camera.grabber();

        const bool conditionWhiteBalance = vnp::isBayerFormat(config.pixelFormat) && config.balanceWhiteAuto == "Once";
        grabber.reallocBuffers(conditionWhiteBalance ? 2 : 1);
        const auto start = std::chrono::steady_clock::now();
        grabber.start(conditionWhiteBalance ? 2 : 1);
        if (conditionWhiteBalance) {
            if (vnp::shouldIssueSoftwareTrigger(config)) grabber.execute<Euresys::RemoteModule>("TriggerSoftware");
            (void)camera.captureFrame();
        }
        if (vnp::shouldIssueSoftwareTrigger(config)) grabber.execute<Euresys::RemoteModule>("TriggerSoftware");
        auto frame = camera.captureFrame();
        camera.stop();
        if (conditionWhiteBalance) {
            if (grabber.getString<Euresys::RemoteModule>("BalanceWhiteAuto") != "Off") {
                throw std::runtime_error("BalanceWhiteAuto did not return to Off after conditioning frame");
            }
            const auto ratios = readBalanceRatios(grabber);
            std::cout << "White balance: R=" << ratios.red << " G=" << ratios.green << " B=" << ratios.blue << '\n';
        }
        vnp::validateNativeFrame(frame, config);
        const double acquisitionSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

        if (config.writeRaw) vnp::writeRaw(captureDirectory / "image.raw", frame.bytes);
        Euresys::FormatConverter converter(camera.genTL());
        if (config.writeBmp) {
            vnp::saveBmp(converter, captureDirectory / "image.bmp", frame.bytes.data(), frame.pixelFormat,
                         frame.width, frame.height);
        }
        if (config.writePreview) {
            std::vector<std::uint8_t> highBitView;
            std::uint8_t *viewData = frame.bytes.data();
            std::string viewFormat = frame.pixelFormat;
            if (vnp::bitsPerSample(frame.pixelFormat) > 8) {
                highBitView = vnp::convertTo8Bit(frame.bytes, frame.pixelFormat);
                viewData = highBitView.data();
                viewFormat = vnp::eightBitFormat(frame.pixelFormat);
            }
            std::unique_ptr<Euresys::FormatConverter::Auto> converted;
            if (vnp::isBayerFormat(frame.pixelFormat)) {
                converted = std::make_unique<Euresys::FormatConverter::Auto>(
                    converter, Euresys::FormatConverter::OutputFormat("RGB8"), viewData,
                    viewFormat, frame.width, frame.height);
                viewData = converted->getBuffer();
                viewFormat = "RGB8";
            }
            std::vector<std::uint8_t> view(viewData, viewData + frame.width * frame.height *
                                           (vnp::isMonoFormat(frame.pixelFormat) ? 1 : 3));
            auto preview = vnp::makePreview(view, viewFormat, frame.width, frame.height, config.previewScale, 0);
            const auto previewWidth = (frame.width + config.previewScale - 1) / config.previewScale;
            const auto previewHeight = (frame.height + config.previewScale - 1) / config.previewScale;
            vnp::saveBmp(converter, captureDirectory / "image_preview.bmp", preview.data(), viewFormat,
                         previewWidth, previewHeight);
        }
        writeMetadata(captureDirectory / "metadata.ini", camera, config, frame, acquisitionSeconds);
        if (!config.resultFile.empty()) {
            vnp::AcquisitionResult result;
            result.requestId = config.requestId;
            result.mode = "native";
            result.success = true;
            result.captureDirectory = captureDirectory;
            result.metadataPath = captureDirectory / "metadata.ini";
            vnp::writeAcquisitionResult(config.resultFile, result);
        }
        std::cout << "Saved native capture to " << captureDirectory << '\n'
                  << "Acquisition time: " << acquisitionSeconds << " s\n";
        return 0;
    } catch (const std::exception &e) {
        if (!config.resultFile.empty()) {
            try {
                vnp::AcquisitionResult result;
                result.requestId = config.requestId;
                result.mode = "native";
                result.captureDirectory = captureDirectory;
                if (!captureDirectory.empty()) result.metadataPath = captureDirectory / "metadata.ini";
                result.error = e.what();
                vnp::writeAcquisitionResult(config.resultFile, result);
            } catch (const std::exception &resultError) {
                std::cerr << "acquire_image: cannot write failure result: " << resultError.what() << '\n';
            }
        }
        std::cerr << "acquire_image: " << e.what() << '\n';
        return 1;
    }
}
