#include "vnp/snapshot_worker.h"

#include "vnp/image_io.h"

#include <QImage>
#include <QThread>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace vnp {

void SnapshotWorker::finish() {
    thread()->quit();
}

namespace {

void requireFrame(const LiveFramePtr &frame) {
    if (!frame || frame->raw.empty() || frame->image.isNull()) {
        throw std::invalid_argument("No complete frame is available");
    }
}

std::filesystem::path createSnapshotDirectory(const std::filesystem::path &root) {
    namespace fs = std::filesystem;
    for (int attempt = 0; attempt < 2000; ++attempt) {
        const auto now = std::chrono::system_clock::now();
        const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
        const std::time_t time = std::chrono::system_clock::to_time_t(now);
        std::tm local{};
        localtime_r(&time, &local);
        std::ostringstream name;
        name << std::put_time(&local, "%y%m%d_%H%M%S") << std::setfill('0') << std::setw(3)
             << milliseconds.count() << "_image";
        fs::create_directories(root);
        const fs::path capture = root / name.str();
        if (!fs::exists(capture) && fs::create_directory(capture)) return capture;
        QThread::msleep(2);
    }
    throw std::runtime_error("Could not allocate a unique snapshot timestamp");
}

void writeMetadata(const std::filesystem::path &capture, const LiveFramePtr &frame, const char *outputName) {
    std::ofstream metadata(capture / "metadata.ini");
    if (!metadata) throw std::runtime_error("Cannot write snapshot metadata");
    metadata << "[camera]\n"
             << "pixel_format = " << frame->pixelFormat << '\n'
             << "width = " << frame->width << '\n'
             << "height = " << frame->height << '\n'
             << "raw_bytes = " << frame->raw.size() << '\n'
             << "exposure_time_us = " << frame->exposureTimeUs << '\n'
             << "gain = " << frame->gain << '\n'
             << "[acquisition]\n"
             << "frame_id = " << frame->frameId << '\n'
             << "timestamp_ns = " << frame->timestampNs << '\n'
             << "fps = " << frame->fps << '\n'
             << "focus_score = " << frame->focusScore << '\n'
             << "[outputs]\n"
             << outputName << '\n';
    metadata.close();
    if (!metadata) throw std::runtime_error("Failed while writing snapshot metadata");
}

}  // namespace

void SnapshotWorker::saveRaw(const LiveFramePtr &frame, const QString &outputRoot) {
    try {
        requireFrame(frame);
        const auto capture = createSnapshotDirectory(std::filesystem::path(outputRoot.toStdString()));
        writeRaw(capture / "image.raw", frame->raw);
        writeMetadata(capture, frame, "raw = image.raw");
        emit snapshotSaved(QString::fromStdString(capture.string()));
    } catch (const std::exception &e) {
        emit snapshotFailed(QString("Raw snapshot failed: %1").arg(e.what()));
    }
}

void SnapshotWorker::saveBmp(const LiveFramePtr &frame, const QString &outputRoot) {
    try {
        requireFrame(frame);
        const auto capture = createSnapshotDirectory(std::filesystem::path(outputRoot.toStdString()));
        const QString path = QString::fromStdString((capture / "image.bmp").string());
        if (!frame->image.save(path, "BMP")) throw std::runtime_error("Qt could not write the full BMP image");
        writeMetadata(capture, frame, "bmp = image.bmp");
        emit snapshotSaved(QString::fromStdString(capture.string()));
    } catch (const std::exception &e) {
        emit snapshotFailed(QString("BMP snapshot failed: %1").arg(e.what()));
    }
}

}  // namespace vnp
