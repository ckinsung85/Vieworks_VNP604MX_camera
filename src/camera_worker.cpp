#include "vnp/camera_worker.h"

#include "vnp/focus_metric.h"
#include "vnp/pixel_format.h"

#include <FormatConverter.h>
#include <QTimer>

#include <cmath>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace vnp {
namespace {

QImage copyMonoImage(const std::vector<std::uint8_t> &raw, std::size_t width, std::size_t height) {
    QImage image(static_cast<int>(width), static_cast<int>(height), QImage::Format_Grayscale8);
    for (std::size_t y = 0; y < height; ++y) {
        std::memcpy(image.scanLine(static_cast<int>(y)), raw.data() + y * width, width);
    }
    return image;
}

QImage copyRgbImage(const std::uint8_t *data, std::size_t width, std::size_t height) {
    QImage image(static_cast<int>(width), static_cast<int>(height), QImage::Format_RGB888);
    for (std::size_t y = 0; y < height; ++y) {
        std::memcpy(image.scanLine(static_cast<int>(y)), data + y * width * 3, width * 3);
    }
    return image;
}

}  // namespace

CameraWorker::CameraWorker(const Config &config, QObject *parent) : QObject(parent), config_(config) {
}

CameraWorker::~CameraWorker() {
    stop();
}

void CameraWorker::start() {
    if (running_) return;
    try {
        camera_ = std::make_unique<Camera>();
        camera_->configureNative(config_);
        converter_ = std::make_unique<Euresys::FormatConverter>(camera_->genTL());
        auto &grabber = camera_->grabber();
        grabber.reallocBuffers(3);
        grabber.start();
        if (!timer_) {
            timer_ = new QTimer(this);
            timer_->setSingleShot(true);
            connect(timer_, &QTimer::timeout, this, &CameraWorker::captureNext);
        }
        running_ = true;
        paused_ = false;
        previousFrame_ = {};
        emit statusMessage("Live acquisition started");
        scheduleCapture();
    } catch (const std::exception &e) {
        emit errorOccurred(QString("Cannot start live acquisition: %1").arg(e.what()));
        releaseCamera();
    }
}

void CameraWorker::releaseCamera() {
    stop();
    framePending_ = false;
    converter_.reset();
    camera_.reset();
}

void CameraWorker::stop() {
    if (timer_) timer_->stop();
    running_ = false;
    paused_ = false;
    if (camera_) camera_->stop();
}

void CameraWorker::scheduleCapture(int delayMs) {
    if (running_ && timer_) timer_->start(delayMs);
}

void CameraWorker::captureNext() {
    if (!running_ || !camera_) return;
    try {
        auto &grabber = camera_->grabber();
        if (shouldIssueSoftwareTrigger(config_)) grabber.execute<Euresys::RemoteModule>("TriggerSoftware");
        Frame captured = camera_->captureFrame();
        validateNativeFrame(captured, config_);
        if (paused_ || framePending_) {
            scheduleCapture();
            return;
        }
        if (captured.width > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
            captured.height > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
            throw std::runtime_error("Frame dimensions exceed Qt image limits");
        }

        auto frame = std::make_shared<LiveFrame>();
        frame->width = captured.width;
        frame->height = captured.height;
        frame->pixelFormat = captured.pixelFormat;
        frame->frameId = captured.frameId;
        frame->timestampNs = captured.timestampNs;
        frame->exposureTimeUs = grabber.getFloat<Euresys::RemoteModule>("ExposureTime");
        frame->gain = grabber.getFloat<Euresys::RemoteModule>("Gain");
        frame->raw = std::move(captured.bytes);
        std::vector<std::uint8_t> highBitView;
        std::uint8_t *viewData = frame->raw.data();
        std::string viewFormat = frame->pixelFormat;
        if (bitsPerSample(frame->pixelFormat) > 8) {
            highBitView = convertTo8Bit(frame->raw, frame->pixelFormat);
            viewData = highBitView.data();
            viewFormat = eightBitFormat(frame->pixelFormat);
        }
        if (isBayerFormat(frame->pixelFormat)) {
            Euresys::FormatConverter::Auto converted(
                *converter_, Euresys::FormatConverter::OutputFormat("RGB8"), viewData,
                viewFormat, frame->width, frame->height);
            frame->image = copyRgbImage(converted.getBuffer(), frame->width, frame->height);
            frame->whiteBalance = whiteBalanceSummary();
        } else if (bitsPerSample(frame->pixelFormat) > 8) {
            frame->image = copyMonoImage(highBitView, frame->width, frame->height);
        } else {
            frame->image = copyMonoImage(frame->raw, frame->width, frame->height);
        }

        const auto now = std::chrono::steady_clock::now();
        if (previousFrame_.time_since_epoch().count() != 0) {
            const double seconds = std::chrono::duration<double>(now - previousFrame_).count();
            if (seconds > 0.0) frame->fps = 1.0 / seconds;
        }
        previousFrame_ = now;
        if (focusEnabled_ && focusRect_.isValid() && !focusRect_.isEmpty()) {
            frame->focusRect = focusRect_;
            const std::size_t channels = frame->image.format() == QImage::Format_RGB888 ? 3 : 1;
            frame->focusScore = focusScore(frame->image.constBits(), frame->width, frame->height, channels,
                                           static_cast<std::size_t>(frame->image.bytesPerLine()),
                                           {focusRect_.x(), focusRect_.y(), focusRect_.width(), focusRect_.height()});
        }
        framePending_ = true;
        emit frameReady(frame);
        scheduleCapture();
    } catch (const std::exception &e) {
        emit errorOccurred(QString("Live acquisition stopped: %1").arg(e.what()));
        stop();
    }
}

void CameraWorker::applyConfig(const Config &config) {
    try {
        validateConfig(config, false);
    } catch (const std::exception &e) {
        emit errorOccurred(QString("Cannot apply shared imaging settings: %1").arg(e.what()));
        return;
    }
    const bool restart = running_ || static_cast<bool>(camera_);
    releaseCamera();
    config_ = config;
    emit statusMessage("Applying shared imaging settings");
    if (restart) start();
}

void CameraWorker::setExposureTimeMs(double exposureMs) {
    try {
        if (!std::isfinite(exposureMs) || exposureMs < 0.001 || exposureMs > 60000.0) {
            throw std::invalid_argument("Exposure must be 0.001..60000 ms");
        }
        config_.exposureTimeUs = exposureMs * 1000.0;
        if (camera_) camera_->grabber().setFloat<Euresys::RemoteModule>("ExposureTime", config_.exposureTimeUs);
        emit statusMessage(QString("Exposure set to %1 ms").arg(exposureMs));
    } catch (const std::exception &e) {
        emit errorOccurred(QString("Cannot set exposure: %1").arg(e.what()));
    }
}

void CameraWorker::setGain(double gain) {
    try {
        if (!std::isfinite(gain) || gain < 1.0 || gain > 32.0) throw std::invalid_argument("Gain must be 1..32");
        config_.gain = gain;
        if (camera_) camera_->grabber().setFloat<Euresys::RemoteModule>("Gain", gain);
        emit statusMessage(QString("Gain set to %1").arg(gain));
    } catch (const std::exception &e) {
        emit errorOccurred(QString("Cannot set gain: %1").arg(e.what()));
    }
}

void CameraWorker::setPixelFormat(const QString &format) {
    const std::string requested = format.toStdString();
    if (requested == config_.pixelFormat) return;
    try {
        if (!isMonoFormat(requested) && !isBayerFormat(requested)) throw std::invalid_argument("Unsupported pixel format");
        config_.pixelFormat = requested;
        if (!camera_ || !running_) {
            emit statusMessage(QString("Pixel format set to %1").arg(format));
            return;
        }
        if (timer_) timer_->stop();
        camera_->stop();
        converter_.reset();
        camera_.reset();
        camera_ = std::make_unique<Camera>();
        camera_->configureNative(config_);
        converter_ = std::make_unique<Euresys::FormatConverter>(camera_->genTL());
        auto &grabber = camera_->grabber();
        grabber.reallocBuffers(3);
        grabber.start();
        paused_ = false;
        previousFrame_ = {};
        emit statusMessage(QString("Pixel format set to %1").arg(format));
        scheduleCapture();
    } catch (const std::exception &e) {
        emit errorOccurred(QString("Cannot change pixel format: %1").arg(e.what()));
        stop();
    }
}

void CameraWorker::runWhiteBalanceOnce() {
    try {
        if (!camera_) throw std::runtime_error("Camera is not initialized");
        if (!isBayerFormat(config_.pixelFormat)) throw std::runtime_error("AWB requires a Bayer color format");
        camera_->grabber().setString<Euresys::RemoteModule>("BalanceWhiteAuto", "Once");
        emit statusMessage("Auto white balance requested; watch the reported ratios");
    } catch (const std::exception &e) {
        emit errorOccurred(QString("Cannot run AWB: %1").arg(e.what()));
    }
}

void CameraWorker::setPaused(bool paused) {
    if (!camera_ || !running_ || paused_ == paused) return;
    paused_ = paused;
    if (!paused) previousFrame_ = {};
    emit statusMessage(paused ? "Display paused; camera buffers continue to drain" : "Display resumed");
}

void CameraWorker::setFocusRect(const QRect &rect) {
    focusRect_ = rect;
}

void CameraWorker::setFocusEnabled(bool enabled) {
    focusEnabled_ = enabled;
}

void CameraWorker::frameConsumed() {
    framePending_ = false;
}

QString CameraWorker::whiteBalanceSummary() {
    if (!camera_ || !isBayerFormat(config_.pixelFormat)) return QString();
    auto &grabber = camera_->grabber();
    double ratios[3] = {0.0, 0.0, 0.0};
    const char *channels[] = {"Red", "Green", "Blue"};
    for (int i = 0; i < 3; ++i) {
        grabber.setString<Euresys::RemoteModule>("BalanceRatioSelector", channels[i]);
        ratios[i] = grabber.getFloat<Euresys::RemoteModule>("BalanceRatio");
    }
    return QString::asprintf("AWB ratios R %.4f  G %.4f  B %.4f", ratios[0], ratios[1], ratios[2]);
}

}  // namespace vnp
