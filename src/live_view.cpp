#include "vnp/camera_worker.h"
#include "vnp/config.h"
#include "vnp/main_window.h"
#include "vnp/snapshot_worker.h"

#include <QApplication>
#include <QMetaObject>
#include <QThread>

#include <iostream>

int main(int argc, char **argv) {
    try {
        const auto arguments = vnp::parseCommandLine(argc, argv);
        if (arguments.help) {
            std::cout << vnp::commandLineHelp(argv[0]);
            return 0;
        }
        vnp::validateConfig(arguments.config, false);
        QApplication app(argc, argv);
        qRegisterMetaType<vnp::LiveFramePtr>("vnp::LiveFramePtr");
        QThread workerThread;
        QThread snapshotThread;
        auto *worker = new vnp::CameraWorker(arguments.config);
        auto *snapshotWorker = new vnp::SnapshotWorker;
        worker->moveToThread(&workerThread);
        snapshotWorker->moveToThread(&snapshotThread);
        QObject::connect(&workerThread, &QThread::finished, worker, &QObject::deleteLater);
        QObject::connect(&snapshotThread, &QThread::finished, snapshotWorker, &QObject::deleteLater);
        vnp::MainWindow window(worker, &workerThread, snapshotWorker, &snapshotThread, arguments.config);
        workerThread.start();
        snapshotThread.start();
        QMetaObject::invokeMethod(worker, "start", Qt::QueuedConnection);
        window.show();
        return app.exec();
    } catch (const std::exception &e) {
        std::cerr << "live_view: " << e.what() << '\n';
        return 1;
    }
}
