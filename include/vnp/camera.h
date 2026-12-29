#pragma once

#include "vnp/config.h"

#include <EGrabber.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace vnp {

struct Frame {
    std::vector<std::uint8_t> bytes;
    std::size_t width = 0;
    std::size_t height = 0;
    std::string pixelFormat;
    std::uint64_t frameId = 0;
    std::uint64_t timestampNs = 0;
};

class Camera {
public:
    Camera();
    ~Camera();

    Euresys::EGrabber<Euresys::CallbackOnDemand> &grabber();
    Euresys::EGenTL &genTL();
    void configureNative(const Config &config);
    void configureBayer16(const Config &config);
    Frame captureFrame();
    void stop() noexcept;

private:
    Euresys::EGenTL genTL_;
    Euresys::EGrabberDiscovery discovery_;
    std::unique_ptr<Euresys::EGrabber<Euresys::CallbackOnDemand>> grabber_;
    std::uint64_t timeoutMs_ = 60000;
};

bool shouldIssueSoftwareTrigger(const Config &config);
void validateNativeFrame(const Frame &frame, const Config &config);
void requireZeroStageStatusValue(std::int64_t status, const std::string &when);
void requireZeroStageStatus(Euresys::EGrabber<Euresys::CallbackOnDemand> &grabber, const std::string &when);

}  // namespace vnp
