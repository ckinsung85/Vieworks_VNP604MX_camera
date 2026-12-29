#pragma once

#include "vnp/camera_worker.h"
#include "vnp/config.h"

#include <QMainWindow>
#include <QString>

#include <functional>

class QCheckBox;
class QCloseEvent;
class QLabel;
class QProcess;
class QPushButton;
class QThread;

namespace vnp {

class ImageView;
class SnapshotWorker;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(CameraWorker *worker, QThread *workerThread, SnapshotWorker *snapshotWorker,
               QThread *snapshotThread, const Config &config, QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

signals:
    void acquisitionStarted(bool pixelShift);
    void acquisitionFinished(bool pixelShift, int exitCode);

private:
    void showFrame(const LiveFramePtr &frame);
    void showError(const QString &message);
    void showCameraError(const QString &message);
    void startAcquisition(bool pixelShift);
    void launchAcquisition();
    void finishAcquisition(QProcess *process, int exitCode);
    void releaseCameraAsync(const std::function<void()> &callback);
    void setAcquisitionControlsEnabled(bool enabled);
    void updateAcquisitionLabels();
    void setCaptureStatus(const QString &message, bool error = false);

    CameraWorker *worker_;
    QThread *workerThread_;
    SnapshotWorker *snapshotWorker_;
    QThread *snapshotThread_;
    Config config_;
    ImageView *view_;
    QPushButton *awb_;
    QPushButton *pause_;
    QCheckBox *focus_;
    QPushButton *acquireImage_;
    QPushButton *acquirePixelShift_;
    QPushButton *sharedSettings_;
    QPushButton *pixelShiftSettings_;
    QProcess *acquisitionProcess_ = nullptr;
    bool acquisitionPixelShift_ = false;
    bool acquisitionReleasePending_ = false;
    bool closeReleasePending_ = false;
    Config acquisitionConfig_;
    QString acquisitionOutput_;
    bool cameraErrorActive_ = false;
    QLabel *frameStatus_;
    QLabel *focusStatus_;
    QLabel *messageStatus_;
    QLabel *captureStatus_;
    QString captureText_ = "No acquisition yet";
    QString lastCaptureDirectory_;
    QPushButton *openCaptureFolder_;
    QPushButton *retryLive_;
};

}  // namespace vnp
