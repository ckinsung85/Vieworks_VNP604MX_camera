#include "vnp/camera.h"

#include "vnp/checked_math.h"
#include "vnp/pixel_format.h"

#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace vnp {
namespace {

void configureImagingControls(Euresys::EGrabber<Euresys::CallbackOnDemand> &g, const Config &config, bool pixelShift) {
    const auto step = [&](const char *name, auto &&operation) {
        try {
            operation();
        } catch (const std::exception &e) {
            throw std::runtime_error(std::string(name) + ": " + e.what());
        }
    };
    step("BlackLevelSelector", [&] { g.setString<Euresys::RemoteModule>("BlackLevelSelector", "DigitalAll"); });
    step("BlackLevel", [&] { g.setFloat<Euresys::RemoteModule>("BlackLevel", config.blackLevel); });
    step("HotPixelCorrection", [&] { g.setString<Euresys::RemoteModule>("HotPixelCorrection", config.hotPixelCorrection ? "On" : "Off"); });
    step("DynamicDefectivePixelCorrection", [&] {
        g.setString<Euresys::RemoteModule>("DynamicDefectivePixelCorrection", config.dynamicDefectivePixelCorrection ? "True" : "False");
    });
    step("DefectivePixelOffsetThreshold", [&] {
        g.setFloat<Euresys::RemoteModule>("DefectivePixelOffsetThreshold",
                                         defectivePixelThresholdForFormat(config.defectivePixelOffsetThreshold, config.pixelFormat));
    });
    step("TestPattern", [&] { g.setString<Euresys::RemoteModule>("TestPattern", config.testPattern); });
    step("ReverseX", [&] { g.setString<Euresys::RemoteModule>("ReverseX", config.reverseX ? "True" : "False"); });
    step("FlatFieldDataSelector", [&] { g.setString<Euresys::RemoteModule>("FlatFieldDataSelector", config.flatFieldDataSelector); });
    step("FlatFieldCorrection", [&] { g.setString<Euresys::RemoteModule>("FlatFieldCorrection", config.flatFieldCorrection); });
    step("TargetTemperature", [&] { g.setFloat<Euresys::RemoteModule>("TargetTemperature", config.targetTemperature); });
    step("FanOperationMode", [&] { g.setString<Euresys::RemoteModule>("FanOperationMode", config.fanOperationMode); });
    step("PeltierOperationMode", [&] { g.setString<Euresys::RemoteModule>("PeltierOperationMode", config.peltierOperationMode); });
    if (!pixelShift && config.acquisitionFrameRate > 0.0) {
        step("AcquisitionFrameRate", [&] { g.setFloat<Euresys::RemoteModule>("AcquisitionFrameRate", config.acquisitionFrameRate); });
    }
    const bool useImageRoi = config.awbDataRoiWidth == 0;
    const auto awbOffsetX = useImageRoi ? config.offsetX : config.awbDataRoiOffsetX;
    const auto awbOffsetY = useImageRoi ? config.offsetY : config.awbDataRoiOffsetY;
    const auto awbWidth = useImageRoi ? config.width : config.awbDataRoiWidth;
    const auto awbHeight = useImageRoi ? config.height : config.awbDataRoiHeight;
    step("RoiSelector", [&] { g.setString<Euresys::RemoteModule>("RoiSelector", "WhiteBalanceAuto"); });
    step("RoiOffsetX", [&] { g.setInteger<Euresys::RemoteModule>("RoiOffsetX", awbOffsetX); });
    step("RoiOffsetY", [&] { g.setInteger<Euresys::RemoteModule>("RoiOffsetY", awbOffsetY); });
    step("RoiWidth", [&] { g.setInteger<Euresys::RemoteModule>("RoiWidth", awbWidth); });
    step("RoiHeight", [&] { g.setInteger<Euresys::RemoteModule>("RoiHeight", awbHeight); });
}

}  // namespace

Camera::Camera()
    : discovery_(genTL_) {
    discovery_.discover();
    if (discovery_.cameraCount() == 0) throw std::runtime_error("No camera discovered; check CXP master/extension wiring");
    grabber_ = std::make_unique<Euresys::EGrabber<Euresys::CallbackOnDemand>>(discovery_.cameras(0));
}

Camera::~Camera() {
    stop();
}

Euresys::EGrabber<Euresys::CallbackOnDemand> &Camera::grabber() {
    return *grabber_;
}

Euresys::EGenTL &Camera::genTL() {
    return genTL_;
}

void Camera::configureNative(const Config &config) {
    timeoutMs_ = config.acquisitionTimeoutMs;
    auto &g = grabber();
    g.setString<Euresys::RemoteModule>("StageMode", "Off");
    g.setString<Euresys::RemoteModule>("MultishotEnable", "False");
    g.setString<Euresys::RemoteModule>("TriggerSource", config.triggerSource);
    g.setString<Euresys::RemoteModule>("TriggerMode", config.triggerMode);
    g.setInteger<Euresys::RemoteModule>("OffsetX", config.offsetX);
    g.setInteger<Euresys::RemoteModule>("OffsetY", config.offsetY);
    g.setInteger<Euresys::RemoteModule>("Width", config.width);
    g.setInteger<Euresys::RemoteModule>("Height", config.height);
    g.setString<Euresys::RemoteModule>("ReverseX", "False");
    g.setString<Euresys::RemoteModule>("PixelFormat", config.pixelFormat);
    g.setFloat<Euresys::RemoteModule>("ExposureTime", config.exposureTimeUs);
    g.setFloat<Euresys::RemoteModule>("Gain", config.gain);
    configureImagingControls(g, config, false);

    try {
        if (isBayerFormat(config.pixelFormat)) {
            g.setString<Euresys::RemoteModule>("BalanceWhiteAuto", "Off");
            const std::pair<const char *, double> ratios[] = {
                {"Red", config.balanceRatioRed},
                {"Green", config.balanceRatioGreen},
                {"Blue", config.balanceRatioBlue},
            };
            for (const auto &ratio : ratios) {
                g.setString<Euresys::RemoteModule>("BalanceRatioSelector", ratio.first);
                g.setFloat<Euresys::RemoteModule>("BalanceRatio", ratio.second);
            }
            if (config.balanceWhiteAuto == "Once") g.setString<Euresys::RemoteModule>("BalanceWhiteAuto", "Once");
        }
    } catch (const std::exception &e) {
        throw std::runtime_error("white-balance configuration: " + std::string(e.what()));
    }
}

void Camera::configureBayer16(const Config &config) {
    timeoutMs_ = config.acquisitionTimeoutMs;
    auto &g = grabber();
    g.setString<Euresys::RemoteModule>("StageMode", "Off");
    g.setString<Euresys::RemoteModule>("ReverseX", "False");
    g.setString<Euresys::RemoteModule>("PixelFormat", config.pixelFormat);
    g.setInteger<Euresys::RemoteModule>("OffsetX", config.offsetX);
    g.setInteger<Euresys::RemoteModule>("OffsetY", config.offsetY);
    g.setInteger<Euresys::RemoteModule>("Width", config.width);
    g.setInteger<Euresys::RemoteModule>("Height", config.height);
    g.setFloat<Euresys::RemoteModule>("ExposureTime", config.exposureTimeUs);
    g.setFloat<Euresys::RemoteModule>("Gain", config.gain);
    configureImagingControls(g, config, true);
    g.setString<Euresys::RemoteModule>("BalanceWhiteAuto", "Off");
    const std::pair<const char *, double> ratios[] = {
        {"Red", config.balanceRatioRed},
        {"Green", config.balanceRatioGreen},
        {"Blue", config.balanceRatioBlue},
    };
    for (const auto &ratio : ratios) {
        g.setString<Euresys::RemoteModule>("BalanceRatioSelector", ratio.first);
        g.setFloat<Euresys::RemoteModule>("BalanceRatio", ratio.second);
    }
    g.setString<Euresys::RemoteModule>("MultishotEnable", config.multishotEnable ? "True" : "False");
    g.setString<Euresys::RemoteModule>("CalibrationAuto", config.calibrationAuto ? "True" : "False");
    g.setString<Euresys::RemoteModule>("StageIndexDisplay", config.stageIndexDisplay ? "True" : "False");
    g.setString<Euresys::RemoteModule>("TriggerSource", "Software");
    g.setString<Euresys::RemoteModule>("TriggerMode", "On");
    requireZeroStageStatus(g, "before enabling Bayer16Frame mode");
    g.setString<Euresys::RemoteModule>("StageMode", config.stageMode);
}

Frame Camera::captureFrame() {
    Euresys::ScopedBuffer buffer(*grabber_, timeoutMs_);
    Frame frame;
    frame.width = buffer.getInfo<std::size_t>(Euresys::gc::BUFFER_INFO_WIDTH);
    frame.height = buffer.getInfo<std::size_t>(Euresys::gc::BUFFER_INFO_DELIVERED_IMAGEHEIGHT);
    const auto pixelFormat = buffer.getInfo<std::uint64_t>(Euresys::gc::BUFFER_INFO_PIXELFORMAT);
    frame.pixelFormat = genTL_.imageGetPixelFormat(pixelFormat);
    frame.frameId = buffer.getInfo<std::uint64_t>(Euresys::gc::BUFFER_INFO_FRAMEID);
    frame.timestampNs = buffer.getInfo<std::uint64_t>(Euresys::gc::BUFFER_INFO_TIMESTAMP_NS);
    const auto size = buffer.getInfo<std::size_t>(Euresys::gc::BUFFER_INFO_DATA_SIZE);
    const auto data = buffer.getInfo<std::uint8_t *>(Euresys::gc::BUFFER_INFO_BASE);
    frame.bytes.assign(data, data + size);
    return frame;
}

void Camera::stop() noexcept {
    if (!grabber_) return;
    try {
        grabber_->stop();
    } catch (...) {
    }
}

void requireZeroStageStatusValue(std::int64_t status, const std::string &when) {
    if (status == 0) return;
    std::ostringstream message;
    message << "StageStatus " << when << " is " << status << " (0x" << std::hex << status
            << "); retain raw frames and consult the Vieworks recovery procedure";
    throw std::runtime_error(message.str());
}

void requireZeroStageStatus(Euresys::EGrabber<Euresys::CallbackOnDemand> &grabber, const std::string &when) {
    requireZeroStageStatusValue(grabber.getInteger<Euresys::RemoteModule>("StageStatus"), when);
}

void validateNativeFrame(const Frame &frame, const Config &config) {
    if (frame.width != config.width || frame.height != config.height) {
        throw std::runtime_error("Native frame dimensions differ from the configured ROI");
    }
    if (frame.pixelFormat != config.pixelFormat) {
        throw std::runtime_error("Native frame pixel format differs from camera.pixel_format");
    }
    if (frame.bytes.size() != imageBytes(frame.pixelFormat, frame.width, frame.height)) {
        throw std::runtime_error("Native frame byte count is inconsistent with its dimensions");
    }
}

bool shouldIssueSoftwareTrigger(const Config &config) {
    return config.triggerMode == "On" && config.triggerSource == "Software";
}

}  // namespace vnp
