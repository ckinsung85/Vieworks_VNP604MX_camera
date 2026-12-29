#pragma once

#include "vnp/camera_worker.h"

#include <QObject>
#include <QString>

namespace vnp {

class SnapshotWorker : public QObject {
    Q_OBJECT

public:
    explicit SnapshotWorker(QObject *parent = nullptr) : QObject(parent) {}

public slots:
    void saveRaw(const vnp::LiveFramePtr &frame, const QString &outputRoot);
    void saveBmp(const vnp::LiveFramePtr &frame, const QString &outputRoot);
    void finish();

signals:
    void snapshotSaved(const QString &captureDirectory);
    void snapshotFailed(const QString &message);
};

}  // namespace vnp
