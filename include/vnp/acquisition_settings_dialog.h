#pragma once

#include "vnp/config.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QSpinBox;

namespace vnp {

class SharedAcquisitionSettingsDialog : public QDialog {
public:
    explicit SharedAcquisitionSettingsDialog(Config &config, QWidget *parent = nullptr);
    void accept() override;

private:
    Config &config_;
    QComboBox *pixelFormat_;
    QDoubleSpinBox *exposure_;
    QDoubleSpinBox *gain_;
    QDoubleSpinBox *blackLevel_;
    QDoubleSpinBox *frameRate_;
    QComboBox *testPattern_;
    QCheckBox *reverseX_;
    QCheckBox *hotPixelCorrection_;
    QCheckBox *dynamicDefectivePixelCorrection_;
    QSpinBox *defectivePixelOffsetThreshold_;
    QSpinBox *width_;
    QSpinBox *height_;
    QSpinBox *offsetX_;
    QSpinBox *offsetY_;
    QSpinBox *timeout_;
    QComboBox *triggerMode_;
    QComboBox *triggerSource_;
    QComboBox *awb_;
    QDoubleSpinBox *redRatio_;
    QDoubleSpinBox *greenRatio_;
    QDoubleSpinBox *blueRatio_;
    QSpinBox *awbRoiX_;
    QSpinBox *awbRoiY_;
    QSpinBox *awbRoiWidth_;
    QSpinBox *awbRoiHeight_;
    QComboBox *flatField_;
    QComboBox *flatFieldSelector_;
    QComboBox *fanMode_;
    QComboBox *peltierMode_;
    QDoubleSpinBox *targetTemperature_;
    QLineEdit *outputRoot_;
    QCheckBox *writeRaw_;
    QCheckBox *writeBmp_;
    QCheckBox *writePreview_;
    QSpinBox *previewScale_;
    QLabel *validationError_;
};

class PixelShiftSettingsDialog : public QDialog {
public:
    explicit PixelShiftSettingsDialog(Config &config, QWidget *parent = nullptr);
    void accept() override;

private:
    Config &config_;
    QComboBox *pixelFormat_;
    QCheckBox *calibrationAuto_;
    QCheckBox *stageIndexDisplay_;
    QCheckBox *individualFrames_;
};

}  // namespace vnp
