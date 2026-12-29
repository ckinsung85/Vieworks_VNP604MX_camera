#pragma once

#include "vnp/camera.h"
#include "vnp/config.h"

#include <QImage>
#include <QMetaType>
#include <QObject>
#include <QRect>
#include <QString>

#include <chrono>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class QTimer;

namespace Euresys {
class FormatConverter;
}

namespace vnp {

struct LiveFrame {
    QImage image;
    std::vector<std::uint8_t> raw;
    std::size_t width = 0;
    std::size_t height = 0;
    std::string pixelFormat;
    std::uint64_t frameId = 0;
    std::uint64_t timestampNs = 0;
    double fps = 0.0;
    double exposureTimeUs = 0.0;
    double gain = 0.0;
    QRect focusRect;
    double focusScore = 0.0;
    QString whiteBalance;
};
using LiveFramePtr = std::shared_ptr<const LiveFrame>;

class CameraWorker : public QObject {
    Q_OBJECT

public:
    explicit CameraWorker(const Config &config, QObject *parent = nullptr);
    ~CameraWorker() override;

public slots:
    virtual void start();
    void stop();
    virtual void releaseCamera();
    virtual void applyConfig(const Config &config);
    void setExposureTimeMs(double exposureMs);
    void setGain(double gain);
    void setPixelFormat(const QString &format);
    void runWhiteBalanceOnce();
    void setPaused(bool paused);
    void setFocusRect(const QRect &rect);
    void setFocusEnabled(bool enabled);
    void frameConsumed();

signals:
    void frameReady(const vnp::LiveFramePtr &frame);
    void errorOccurred(const QString &message);
    void statusMessage(const QString &message);

private:
    void captureNext();
    void scheduleCapture(int delayMs = 0);
    QString whiteBalanceSummary();

    Config config_;
    std::unique_ptr<Camera> camera_;
    std::unique_ptr<Euresys::FormatConverter> converter_;
    QTimer *timer_ = nullptr;
    bool running_ = false;
    bool paused_ = false;
    bool focusEnabled_ = false;
    bool framePending_ = false;
    QRect focusRect_;
    std::chrono::steady_clock::time_point previousFrame_;
};

}  // namespace vnp

Q_DECLARE_METATYPE(vnp::LiveFramePtr)
Q_DECLARE_METATYPE(vnp::Config)
