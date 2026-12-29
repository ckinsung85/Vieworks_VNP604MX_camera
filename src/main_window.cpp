#include "vnp/main_window.h"

#include "vnp/acquisition_process.h"
#include "vnp/acquisition_settings_dialog.h"
#include "vnp/image_view.h"
#include "vnp/snapshot_worker.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QMetaObject>
#include <QPushButton>
#include <QProcess>
#include <QSettings>
#include <QThread>
#include <QUrl>
#include <QUuid>
#include <QVBoxLayout>
#include <QWidget>

#include <iomanip>
#include <iostream>
#include <sstream>

namespace vnp {

MainWindow::MainWindow(CameraWorker *worker, QThread *workerThread, SnapshotWorker *snapshotWorker,
                       QThread *snapshotThread, const Config &config, QWidget *parent)
    : QMainWindow(parent), worker_(worker), workerThread_(workerThread), snapshotWorker_(snapshotWorker),
      snapshotThread_(snapshotThread), config_(config) {
    qRegisterMetaType<vnp::Config>("Config");
    setWindowTitle("VNP-604MX Live Focusing View");
    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    auto *controls = new QHBoxLayout();

    awb_ = new QPushButton("AWB Once", central);
    awb_->setObjectName("awbButton");
    controls->addWidget(awb_);
    pause_ = new QPushButton("Pause", central);
    pause_->setObjectName("pauseButton");
    controls->addWidget(pause_);
    retryLive_ = new QPushButton("Retry live", central);
    retryLive_->setObjectName("retryLiveButton");
    controls->addWidget(retryLive_);
    auto *fit = new QPushButton("Fit", central);
    controls->addWidget(fit);
    auto *actual = new QPushButton("1:1", central);
    controls->addWidget(actual);
    focus_ = new QCheckBox("Focus score", central);
    focus_->setObjectName("focusCheckBox");
    controls->addWidget(focus_);
    controls->addStretch();
    layout->addLayout(controls);
    auto *acquisitionControls = new QHBoxLayout();
    acquireImage_ = new QPushButton("Acquire image", central);
    acquireImage_->setObjectName("acquireImageButton");
    acquisitionControls->addWidget(acquireImage_);
    acquirePixelShift_ = new QPushButton("Acquire pixel shift", central);
    acquirePixelShift_->setObjectName("acquirePixelShiftButton");
    acquisitionControls->addWidget(acquirePixelShift_);
    sharedSettings_ = new QPushButton("Shared settings", central);
    sharedSettings_->setObjectName("sharedSettingsButton");
    acquisitionControls->addWidget(sharedSettings_);
    pixelShiftSettings_ = new QPushButton("Pixel-shift settings", central);
    pixelShiftSettings_->setObjectName("pixelShiftSettingsButton");
    acquisitionControls->addWidget(pixelShiftSettings_);
    acquisitionControls->addStretch();
    layout->addLayout(acquisitionControls);

    view_ = new ImageView(central);
    view_->setObjectName("imageView");
    layout->addWidget(view_, 1);
    auto *instructions = new QLabel("Left drag: rectangle zoom/focus   Wheel: zoom   Middle drag: pan   Esc: fit", central);
    layout->addWidget(instructions);
    frameStatus_ = new QLabel("Waiting for camera", central);
    layout->addWidget(frameStatus_);
    focusStatus_ = new QLabel("Enable focus score and drag a rectangle", central);
    layout->addWidget(focusStatus_);
    messageStatus_ = new QLabel("Starting acquisition", central);
    messageStatus_->setObjectName("messageStatusLabel");
    messageStatus_->setWordWrap(true);
    layout->addWidget(messageStatus_);
    auto *captureLayout = new QHBoxLayout();
    captureStatus_ = new QLabel(central);
    captureStatus_->setObjectName("captureStatusLabel");
    captureStatus_->setWordWrap(true);
    captureLayout->addWidget(captureStatus_, 1);
    openCaptureFolder_ = new QPushButton("Open folder", central);
    openCaptureFolder_->setObjectName("openCaptureFolderButton");
    openCaptureFolder_->setEnabled(false);
    captureLayout->addWidget(openCaptureFolder_);
    layout->addLayout(captureLayout);
    updateAcquisitionLabels();
    setCaptureStatus(captureText_);
    setCentralWidget(central);

    connect(worker_, &CameraWorker::frameReady, this, &MainWindow::showFrame);
    connect(worker_, &CameraWorker::errorOccurred, this, &MainWindow::showCameraError);
    connect(worker_, &CameraWorker::statusMessage, this, [&](const QString &message) {
        if (!cameraErrorActive_) messageStatus_->setText(message);
    });
    connect(awb_, &QPushButton::clicked, worker_, &CameraWorker::runWhiteBalanceOnce);
    connect(pause_, &QPushButton::clicked, this, [&] {
        const bool resume = pause_->text() == "Resume";
        pause_->setText(resume ? "Pause" : "Resume");
        QMetaObject::invokeMethod(worker_, "setPaused", Qt::QueuedConnection, Q_ARG(bool, !resume));
    });
    connect(fit, &QPushButton::clicked, view_, &ImageView::setFit);
    connect(actual, &QPushButton::clicked, view_, &ImageView::setActualSize);
    connect(focus_, &QCheckBox::toggled, worker_, &CameraWorker::setFocusEnabled);
    connect(view_, &ImageView::selectionChanged, worker_, &CameraWorker::setFocusRect);
    connect(openCaptureFolder_, &QPushButton::clicked, this, [&] {
        if (!lastCaptureDirectory_.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(lastCaptureDirectory_));
    });
    connect(retryLive_, &QPushButton::clicked, this, [&] {
        if (acquisitionProcess_ || acquisitionReleasePending_ || !worker_ || !workerThread_ || !workerThread_->isRunning()) return;
        cameraErrorActive_ = false;
        pause_->setText("Pause");
        messageStatus_->setStyleSheet(QString());
        messageStatus_->setText("Retrying live acquisition");
        QMetaObject::invokeMethod(worker_, "start", Qt::QueuedConnection);
    });
    connect(acquireImage_, &QPushButton::clicked, this, [&] { startAcquisition(false); });
    connect(acquirePixelShift_, &QPushButton::clicked, this, [&] { startAcquisition(true); });
    connect(sharedSettings_, &QPushButton::clicked, this, [&] {
        SharedAcquisitionSettingsDialog dialog(config_, this);
        if (dialog.exec() == QDialog::Accepted) {
            updateAcquisitionLabels();
            pause_->setText("Pause");
            QMetaObject::invokeMethod(worker_, "applyConfig", Qt::QueuedConnection,
                                      Q_ARG(Config, config_));
        }
    });
    connect(pixelShiftSettings_, &QPushButton::clicked, this, [&] {
        PixelShiftSettingsDialog dialog(config_, this);
        if (dialog.exec() == QDialog::Accepted) updateAcquisitionLabels();
    });
}

void MainWindow::setAcquisitionControlsEnabled(bool enabled) {
    awb_->setEnabled(enabled);
    pause_->setEnabled(enabled);
    acquireImage_->setEnabled(enabled);
    acquirePixelShift_->setEnabled(enabled);
    sharedSettings_->setEnabled(enabled);
    pixelShiftSettings_->setEnabled(enabled);
    retryLive_->setEnabled(enabled);
}

void MainWindow::updateAcquisitionLabels() {
    acquireImage_->setText(QString("Acquire image (%1)").arg(QString::fromStdString(config_.pixelFormat)));
    acquirePixelShift_->setText(QString("Acquire pixel shift (%1)").arg(QString::fromStdString(config_.pixelShiftPixelFormat)));
    if (captureStatus_) setCaptureStatus(captureText_);
}

void MainWindow::setCaptureStatus(const QString &message, bool error) {
    captureText_ = message;
    QString text = message;
    if (config_.testPattern != "Off") {
        text = QString("WARNING: diagnostic test pattern %1 replaces the live scene\n%2")
                   .arg(QString::fromStdString(config_.testPattern), message);
    }
    captureStatus_->setStyleSheet(error || config_.testPattern != "Off" ? "color: #b00020; font-weight: bold;" : QString());
    captureStatus_->setText(text);
}

void MainWindow::startAcquisition(bool pixelShift) {
    if (acquisitionProcess_ || acquisitionReleasePending_ || !worker_) return;
    acquisitionPixelShift_ = pixelShift;
    acquisitionConfig_ = config_;
    if (pixelShift) {
        acquisitionConfig_.pixelFormat = config_.pixelShiftPixelFormat;
        acquisitionConfig_.triggerMode = "On";
        acquisitionConfig_.triggerSource = "Software";
        acquisitionConfig_.balanceWhiteAuto = "Off";
        acquisitionConfig_.writeRaw = true;
    }
    try {
        validateConfig(acquisitionConfig_, pixelShift);
    } catch (const std::exception &e) {
        cameraErrorActive_ = true;
        messageStatus_->setStyleSheet("color: #b00020; font-weight: bold;");
        messageStatus_->setText(QString("Invalid acquisition settings: %1").arg(e.what()));
        return;
    }
    const QString outputRoot = QDir(QString::fromStdString(acquisitionConfig_.dataRoot.string())).absolutePath();
    acquisitionConfig_.dataRoot = outputRoot.toStdString();
    acquisitionConfig_.requestId = QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
    acquisitionConfig_.resultFile = QDir(outputRoot)
        .filePath(QString(".vnp-%1-result.ini").arg(QString::fromStdString(acquisitionConfig_.requestId)))
        .toStdString();
    acquisitionReleasePending_ = true;
    setAcquisitionControlsEnabled(false);
    cameraErrorActive_ = false;
    messageStatus_->setStyleSheet(QString());
    messageStatus_->setText("Releasing live camera before acquisition");
    setCaptureStatus("Releasing live camera before acquisition");
    releaseCameraAsync([this] {
        acquisitionReleasePending_ = false;
        launchAcquisition();
    });
}

void MainWindow::releaseCameraAsync(const std::function<void()> &callback) {
    if (!worker_ || !workerThread_ || !workerThread_->isRunning()) {
        callback();
        return;
    }
    QMetaObject::invokeMethod(worker_, [this, callback] {
        if (worker_) worker_->releaseCamera();
        QMetaObject::invokeMethod(this, callback, Qt::QueuedConnection);
    }, Qt::QueuedConnection);
}

void MainWindow::launchAcquisition() {
    acquisitionOutput_.clear();
    auto *process = new QProcess(this);
    acquisitionProcess_ = process;
    process->setWorkingDirectory(QDir::cleanPath(QCoreApplication::applicationDirPath() + "/.."));
    process->setProgram(QCoreApplication::applicationDirPath() +
                        (acquisitionPixelShift_ ? "/acquire_pixel_shift" : "/acquire_image"));
    process->setArguments(acquisitionArguments(acquisitionConfig_, acquisitionPixelShift_));
    const auto showProgress = [this](const QString &chunk) {
        acquisitionOutput_.append(chunk);
        const auto lines = acquisitionOutput_.split('\n', Qt::SkipEmptyParts);
        if (!lines.isEmpty()) setCaptureStatus(lines.constLast().trimmed());
    };
    connect(process, &QProcess::readyReadStandardOutput, this, [this, process, showProgress] {
        showProgress(QString::fromUtf8(process->readAllStandardOutput()));
    });
    connect(process, &QProcess::readyReadStandardError, this, [this, process, showProgress] {
        showProgress(QString::fromUtf8(process->readAllStandardError()));
    });
    connect(process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this, process](int exitCode, QProcess::ExitStatus) { finishAcquisition(process, exitCode); });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            acquisitionOutput_.append(process->errorString());
            finishAcquisition(process, -1);
        }
    });
    setCaptureStatus(acquisitionPixelShift_ ? "Starting 16-position pixel-shift acquisition" : "Starting native acquisition");
    emit acquisitionStarted(acquisitionPixelShift_);
    process->start();
}

void MainWindow::finishAcquisition(QProcess *process, int exitCode) {
    if (process != acquisitionProcess_) return;
    acquisitionProcess_ = nullptr;
    process->deleteLater();
    setAcquisitionControlsEnabled(true);
    pause_->setText("Pause");
    const QString output = acquisitionOutput_.trimmed();
    const QString resultPath = QString::fromStdString(acquisitionConfig_.resultFile.string());
    const bool hasResult = !resultPath.isEmpty() && QFile::exists(resultPath);
    QSettings result(resultPath, QSettings::IniFormat);
    const QString outcome = hasResult ? result.value("result/outcome").toString() : QString();
    const QString captureDirectory = hasResult ? result.value("result/capture_directory").toString() : QString();
    const QString resultError = hasResult ? result.value("result/error").toString() : QString();
    if (exitCode == 0) {
        if (outcome == "success" && !captureDirectory.isEmpty()) {
            lastCaptureDirectory_ = captureDirectory;
            openCaptureFolder_->setEnabled(true);
            setCaptureStatus(QString("%1 acquisition succeeded\nFormat: %2\nSaved: %3\nRequest: %4")
                .arg(acquisitionPixelShift_ ? "Pixel-shift" : "Native",
                     QString::fromStdString(acquisitionConfig_.pixelFormat), captureDirectory,
                     QString::fromStdString(acquisitionConfig_.requestId)));
        } else {
            setCaptureStatus(QString("Acquisition completed with exit code 0\n%1").arg(output));
        }
    } else {
        const QString details = !resultError.isEmpty() ? resultError : output;
        setCaptureStatus(QString("Acquisition failed with exit code %1\n%2").arg(exitCode).arg(details), true);
    }
    if (hasResult) QFile::remove(resultPath);
    messageStatus_->setStyleSheet(QString());
    messageStatus_->setText("Restarting live view");
    emit acquisitionFinished(acquisitionPixelShift_, exitCode);
    if (worker_ && workerThread_ && workerThread_->isRunning()) {
        QMetaObject::invokeMethod(worker_, "start", Qt::QueuedConnection);
    }
}

void MainWindow::showFrame(const LiveFramePtr &frame) {
    view_->setImage(frame->image);
    std::ostringstream status;
    status << frame->pixelFormat << "  " << frame->width << " x " << frame->height << "  |  frame "
           << frame->frameId << "  |  " << std::fixed << std::setprecision(2) << frame->fps
           << " FPS  |  zoom " << view_->zoom() * 100.0 << "%";
    frameStatus_->setText(QString::fromStdString(status.str()));
    QString focusText = frame->whiteBalance;
    if (focus_->isChecked()) {
        if (frame->focusRect.isValid() && !frame->focusRect.isEmpty()) {
            focusText += QString::asprintf("  |  Focus %.2f in %d,%d %dx%d", frame->focusScore,
                                           frame->focusRect.x(), frame->focusRect.y(),
                                           frame->focusRect.width(), frame->focusRect.height());
        } else {
            focusText += "  |  Drag a rectangle for focus score";
        }
    }
    focusStatus_->setText(focusText);
    if (worker_) QMetaObject::invokeMethod(worker_, "frameConsumed", Qt::QueuedConnection);
}

void MainWindow::showCameraError(const QString &message) {
    cameraErrorActive_ = true;
    messageStatus_->setStyleSheet("color: #b00020; font-weight: bold;");
    messageStatus_->setText(message);
    std::cerr << message.toStdString() << '\n';
}

void MainWindow::showError(const QString &message) {
    messageStatus_->setStyleSheet("color: #b00020; font-weight: bold;");
    messageStatus_->setText(message);
    std::cerr << message.toStdString() << '\n';
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (acquisitionProcess_ || acquisitionReleasePending_ || closeReleasePending_) {
        messageStatus_->setStyleSheet("color: #b00020; font-weight: bold;");
        messageStatus_->setText("Camera handoff or acquisition is still running; the window can close after it finishes");
        event->ignore();
        return;
    }
    if (worker_ && workerThread_ && workerThread_->isRunning()) {
        closeReleasePending_ = true;
        setAcquisitionControlsEnabled(false);
        messageStatus_->setText("Releasing camera before closing");
        event->ignore();
        releaseCameraAsync([this] {
            workerThread_->quit();
            if (!workerThread_->wait(15000)) {
                closeReleasePending_ = false;
                setAcquisitionControlsEnabled(true);
                showError("Camera worker did not stop within 15 seconds");
                return;
            }
            worker_ = nullptr;
            closeReleasePending_ = false;
            close();
        });
        return;
    }
    if (snapshotThread_ && snapshotThread_->isRunning()) {
        QMetaObject::invokeMethod(snapshotWorker_, "finish", Qt::QueuedConnection);
        if (!snapshotThread_->wait(30000)) {
            showError("Snapshot worker did not finish within 30 seconds");
            event->ignore();
            return;
        }
    }
    event->accept();
}

}  // namespace vnp
