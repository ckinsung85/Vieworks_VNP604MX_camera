#include "vnp/acquisition_settings_dialog.h"

#include <QAbstractSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>

#include <exception>
#include <limits>

namespace vnp {
namespace {

QGroupBox *group(const QString &title, QVBoxLayout *parent) {
    auto *box = new QGroupBox(title);
    auto *layout = new QFormLayout(box);
    layout->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    parent->addWidget(box);
    return box;
}

QFormLayout *form(QGroupBox *box) {
    return qobject_cast<QFormLayout *>(box->layout());
}

QDialogButtonBox *dialogButtons(QDialog *dialog, QVBoxLayout *layout) {
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, dialog);
    QObject::connect(buttons, &QDialogButtonBox::accepted, dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    layout->addWidget(buttons);
    return buttons;
}

class UnfocusedWheelFilter : public QObject {
public:
    explicit UnfocusedWheelFilter(QWidget *viewport, QObject *parent) : QObject(parent), viewport_(viewport) {}

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        auto *widget = qobject_cast<QWidget *>(watched);
        if (event->type() == QEvent::Wheel && widget && !widget->hasFocus()) {
            QCoreApplication::sendEvent(viewport_, event);
            return true;
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QWidget *viewport_;
};

}  // namespace

SharedAcquisitionSettingsDialog::SharedAcquisitionSettingsDialog(Config &config, QWidget *parent)
    : QDialog(parent), config_(config) {
    setWindowTitle("Shared Acquisition Settings");
    auto *content = new QWidget(this);
    auto *layout = new QVBoxLayout(content);

    auto *camera = group("Camera", layout);
    pixelFormat_ = new QComboBox(camera);
    pixelFormat_->setObjectName("acquisitionPixelFormatComboBox");
    pixelFormat_->addItems({"Mono8", "Mono10", "Mono12", "BayerRG8", "BayerRG10", "BayerRG12"});
    pixelFormat_->setCurrentText(QString::fromStdString(config_.pixelFormat));
    form(camera)->addRow("Native pixel format", pixelFormat_);

    exposure_ = new QDoubleSpinBox(camera);
    exposure_->setObjectName("acquisitionExposureSpinBox");
    exposure_->setRange(0.001, 60000.0);
    exposure_->setDecimals(3);
    exposure_->setSuffix(" ms");
    exposure_->setValue(config_.exposureTimeUs / 1000.0);
    form(camera)->addRow("Exposure", exposure_);

    gain_ = new QDoubleSpinBox(camera);
    gain_->setObjectName("acquisitionGainSpinBox");
    gain_->setRange(1.0, 32.0);
    gain_->setDecimals(2);
    gain_->setSingleStep(0.1);
    gain_->setValue(config_.gain);
    form(camera)->addRow("Gain", gain_);

    blackLevel_ = new QDoubleSpinBox(camera);
    blackLevel_->setObjectName("acquisitionBlackLevelSpinBox");
    blackLevel_->setRange(0.0, 255.0);
    blackLevel_->setDecimals(3);
    blackLevel_->setValue(config_.blackLevel);
    blackLevel_->setToolTip("Digital black offset applied to all channels; keep fixed during a pixel-shift sequence.");
    form(camera)->addRow("Black level (12-bit LSB)", blackLevel_);

    frameRate_ = new QDoubleSpinBox(camera);
    frameRate_->setObjectName("acquisitionFrameRateSpinBox");
    frameRate_->setRange(0.0, 1000.0);
    frameRate_->setDecimals(3);
    frameRate_->setSuffix(" fps");
    frameRate_->setSpecialValueText("Unmanaged");
    frameRate_->setValue(config_.acquisitionFrameRate);
    frameRate_->setToolTip("Native free-run rate. Zero leaves the camera unmanaged; requires Trigger mode Off.");
    form(camera)->addRow("Native acquisition frame rate", frameRate_);

    testPattern_ = new QComboBox(camera);
    testPattern_->setObjectName("acquisitionTestPatternComboBox");
    testPattern_->addItems({"Off", "GreyHorizontalRamp", "GreyDiagonalRamp", "GreyDiagonalRampMoving", "SensorSpecific"});
    testPattern_->setCurrentText(config_.testPattern == "Off" ? "Off" : QString::fromStdString(config_.testPattern));
    testPattern_->setToolTip("Diagnostic patterns replace sensor image data. Keep Off for normal inspection.");
    form(camera)->addRow("Test pattern (diagnostic)", testPattern_);

    reverseX_ = new QCheckBox("Flip image horizontally (ReverseX)", camera);
    reverseX_->setObjectName("acquisitionReverseXCheckBox");
    reverseX_->setChecked(config_.reverseX);
    form(camera)->addRow(reverseX_);

    width_ = new QSpinBox(camera);
    width_->setObjectName("acquisitionWidthSpinBox");
    width_->setRange(16, 14192);
    width_->setSingleStep(16);
    width_->setValue(static_cast<int>(config_.width));
    form(camera)->addRow("ROI width (multiple of 16)", width_);

    height_ = new QSpinBox(camera);
    height_->setObjectName("acquisitionHeightSpinBox");
    height_->setRange(2, 10640);
    height_->setSingleStep(2);
    height_->setValue(static_cast<int>(config_.height));
    form(camera)->addRow("ROI height (even)", height_);

    offsetX_ = new QSpinBox(camera);
    offsetX_->setObjectName("acquisitionOffsetXSpinBox");
    offsetX_->setRange(0, 14190);
    offsetX_->setSingleStep(2);
    offsetX_->setValue(static_cast<int>(config_.offsetX));
    form(camera)->addRow("ROI offset X (even)", offsetX_);

    offsetY_ = new QSpinBox(camera);
    offsetY_->setObjectName("acquisitionOffsetYSpinBox");
    offsetY_->setRange(0, 10638);
    offsetY_->setSingleStep(2);
    offsetY_->setValue(static_cast<int>(config_.offsetY));
    form(camera)->addRow("ROI offset Y (even)", offsetY_);

    timeout_ = new QSpinBox(camera);
    timeout_->setObjectName("acquisitionTimeoutSpinBox");
    timeout_->setRange(1, std::numeric_limits<int>::max());
    timeout_->setSuffix(" ms");
    timeout_->setValue(static_cast<int>(config_.acquisitionTimeoutMs));
    form(camera)->addRow("Buffer timeout", timeout_);

    auto *trigger = group("Native triggering", layout);
    triggerMode_ = new QComboBox(trigger);
    triggerMode_->setObjectName("acquisitionTriggerModeComboBox");
    triggerMode_->addItems({"Off", "On"});
    triggerMode_->setCurrentText(QString::fromStdString(config_.triggerMode));
    form(trigger)->addRow("Trigger mode", triggerMode_);

    triggerSource_ = new QComboBox(trigger);
    triggerSource_->setObjectName("acquisitionTriggerSourceComboBox");
    triggerSource_->addItems({"Software", "Line0", "CXPin", "UserOutput0", "Timer0Active"});
    triggerSource_->setCurrentText(QString::fromStdString(config_.triggerSource));
    form(trigger)->addRow("Trigger source", triggerSource_);

    auto *correction = group("Image correction", layout);
    hotPixelCorrection_ = new QCheckBox("Enable linear hot-pixel correction", correction);
    hotPixelCorrection_->setObjectName("acquisitionHotPixelCheckBox");
    hotPixelCorrection_->setChecked(config_.hotPixelCorrection);
    form(correction)->addRow(hotPixelCorrection_);

    dynamicDefectivePixelCorrection_ = new QCheckBox("Enable dynamic defective-pixel correction (3x3 median)", correction);
    dynamicDefectivePixelCorrection_->setObjectName("acquisitionDynamicDefectCheckBox");
    dynamicDefectivePixelCorrection_->setChecked(config_.dynamicDefectivePixelCorrection);
    dynamicDefectivePixelCorrection_->setToolTip("May suppress real small defects; Off is the validated inspection default.");
    form(correction)->addRow(dynamicDefectivePixelCorrection_);

    defectivePixelOffsetThreshold_ = new QSpinBox(correction);
    defectivePixelOffsetThreshold_->setObjectName("acquisitionDefectThresholdSpinBox");
    defectivePixelOffsetThreshold_->setRange(0, 2048);
    defectivePixelOffsetThreshold_->setValue(static_cast<int>(config_.defectivePixelOffsetThreshold));
    form(correction)->addRow("Dynamic defect threshold (12-bit)", defectivePixelOffsetThreshold_);

    auto *whiteBalance = group("White balance", layout);
    awb_ = new QComboBox(whiteBalance);
    awb_->setObjectName("acquisitionAwbComboBox");
    awb_->addItems({"Off", "Once"});
    awb_->setCurrentText(QString::fromStdString(config_.balanceWhiteAuto));
    form(whiteBalance)->addRow("Native automatic mode", awb_);

    redRatio_ = new QDoubleSpinBox(whiteBalance);
    redRatio_->setObjectName("acquisitionRedRatioSpinBox");
    redRatio_->setRange(1.0, 4.0);
    redRatio_->setDecimals(6);
    redRatio_->setValue(config_.balanceRatioRed);
    form(whiteBalance)->addRow("Red ratio", redRatio_);

    greenRatio_ = new QDoubleSpinBox(whiteBalance);
    greenRatio_->setObjectName("acquisitionGreenRatioSpinBox");
    greenRatio_->setRange(1.0, 4.0);
    greenRatio_->setDecimals(6);
    greenRatio_->setValue(config_.balanceRatioGreen);
    form(whiteBalance)->addRow("Green ratio", greenRatio_);

    blueRatio_ = new QDoubleSpinBox(whiteBalance);
    blueRatio_->setObjectName("acquisitionBlueRatioSpinBox");
    blueRatio_->setRange(1.0, 4.0);
    blueRatio_->setDecimals(6);
    blueRatio_->setValue(config_.balanceRatioBlue);
    form(whiteBalance)->addRow("Blue ratio", blueRatio_);

    awbRoiX_ = new QSpinBox(whiteBalance);
    awbRoiX_->setObjectName("acquisitionAwbRoiXSpinBox");
    awbRoiX_->setRange(0, 14191);
    awbRoiX_->setValue(static_cast<int>(config_.awbDataRoiOffsetX));
    form(whiteBalance)->addRow("AWB Data ROI offset X", awbRoiX_);

    awbRoiY_ = new QSpinBox(whiteBalance);
    awbRoiY_->setObjectName("acquisitionAwbRoiYSpinBox");
    awbRoiY_->setRange(0, 10639);
    awbRoiY_->setValue(static_cast<int>(config_.awbDataRoiOffsetY));
    form(whiteBalance)->addRow("AWB Data ROI offset Y", awbRoiY_);

    awbRoiWidth_ = new QSpinBox(whiteBalance);
    awbRoiWidth_->setObjectName("acquisitionAwbRoiWidthSpinBox");
    awbRoiWidth_->setRange(0, 14192);
    awbRoiWidth_->setValue(static_cast<int>(config_.awbDataRoiWidth));
    form(whiteBalance)->addRow("AWB Data ROI width (0 = Image ROI)", awbRoiWidth_);

    awbRoiHeight_ = new QSpinBox(whiteBalance);
    awbRoiHeight_->setObjectName("acquisitionAwbRoiHeightSpinBox");
    awbRoiHeight_->setRange(0, 10640);
    awbRoiHeight_->setValue(static_cast<int>(config_.awbDataRoiHeight));
    form(whiteBalance)->addRow("AWB Data ROI height (0 = Image ROI)", awbRoiHeight_);

    auto *flatField = group("Flat field", layout);
    flatField_ = new QComboBox(flatField);
    flatField_->setObjectName("acquisitionFlatFieldComboBox");
    flatField_->addItems({"Off", "On"});
    flatField_->setCurrentText(QString::fromStdString(config_.flatFieldCorrection));
    form(flatField)->addRow("Correction", flatField_);

    flatFieldSelector_ = new QComboBox(flatField);
    flatFieldSelector_->setObjectName("acquisitionFlatFieldSelectorComboBox");
    for (int i = 0; i < 16; ++i) flatFieldSelector_->addItem(QString("Space%1").arg(i));
    flatFieldSelector_->setCurrentText(QString::fromStdString(config_.flatFieldDataSelector));
    form(flatField)->addRow("Calibration data slot", flatFieldSelector_);

    auto *cooling = group("Cooling", layout);
    fanMode_ = new QComboBox(cooling);
    fanMode_->setObjectName("acquisitionFanModeComboBox");
    fanMode_->addItems({"Off", "On"});
    fanMode_->setCurrentText(QString::fromStdString(config_.fanOperationMode));
    form(cooling)->addRow("Fan", fanMode_);

    peltierMode_ = new QComboBox(cooling);
    peltierMode_->setObjectName("acquisitionPeltierModeComboBox");
    peltierMode_->addItems({"Off", "On"});
    peltierMode_->setCurrentText(QString::fromStdString(config_.peltierOperationMode));
    form(cooling)->addRow("Peltier", peltierMode_);

    targetTemperature_ = new QDoubleSpinBox(cooling);
    targetTemperature_->setObjectName("acquisitionTargetTemperatureSpinBox");
    targetTemperature_->setRange(-10.0, 80.0);
    targetTemperature_->setDecimals(1);
    targetTemperature_->setSuffix(" °C");
    targetTemperature_->setValue(config_.targetTemperature);
    form(cooling)->addRow("Peltier target temperature", targetTemperature_);

    auto *output = group("Output", layout);
    outputRoot_ = new QLineEdit(output);
    outputRoot_->setObjectName("acquisitionOutputRootLineEdit");
    outputRoot_->setText(QString::fromStdString(config_.dataRoot.string()));
    form(output)->addRow("Capture parent directory", outputRoot_);

    writeRaw_ = new QCheckBox("Write native raw output", output);
    writeRaw_->setObjectName("acquisitionWriteRawCheckBox");
    writeRaw_->setChecked(config_.writeRaw);
    form(output)->addRow(writeRaw_);

    writeBmp_ = new QCheckBox("Write full lossless BMP output", output);
    writeBmp_->setObjectName("acquisitionWriteBmpCheckBox");
    writeBmp_->setChecked(config_.writeBmp);
    form(output)->addRow(writeBmp_);

    writePreview_ = new QCheckBox("Write downsampled BMP preview", output);
    writePreview_->setObjectName("acquisitionWritePreviewCheckBox");
    writePreview_->setChecked(config_.writePreview);
    form(output)->addRow(writePreview_);

    previewScale_ = new QSpinBox(output);
    previewScale_->setObjectName("acquisitionPreviewScaleSpinBox");
    previewScale_->setRange(1, 64);
    previewScale_->setValue(static_cast<int>(config_.previewScale));
    form(output)->addRow("Preview subsampling factor", previewScale_);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setWidget(content);
    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->addWidget(scroll);
    validationError_ = new QLabel(this);
    validationError_->setObjectName("acquisitionSettingsErrorLabel");
    validationError_->setWordWrap(true);
    validationError_->setStyleSheet("color: #b00020;");
    outerLayout->addWidget(validationError_);
    auto *note = new QLabel("Pixel shifting uses the Bayer format selected in Pixel-shift settings, software triggering, fixed ratios, and raw source frames.", this);
    note->setWordWrap(true);
    outerLayout->addWidget(note);
    dialogButtons(this, outerLayout);
    auto *wheelFilter = new UnfocusedWheelFilter(scroll->viewport(), scroll);
    for (auto *combo : content->findChildren<QComboBox *>()) combo->installEventFilter(wheelFilter);
    for (auto *spin : content->findChildren<QAbstractSpinBox *>()) spin->installEventFilter(wheelFilter);
    resize(760, 850);
}

void SharedAcquisitionSettingsDialog::accept() {
    Config candidate = config_;
    candidate.pixelFormat = pixelFormat_->currentText().toStdString();
    candidate.exposureTimeUs = exposure_->value() * 1000.0;
    candidate.gain = gain_->value();
    candidate.blackLevel = blackLevel_->value();
    candidate.acquisitionFrameRate = frameRate_->value();
    candidate.testPattern = testPattern_->currentText().toStdString();
    candidate.reverseX = reverseX_->isChecked();
    candidate.hotPixelCorrection = hotPixelCorrection_->isChecked();
    candidate.dynamicDefectivePixelCorrection = dynamicDefectivePixelCorrection_->isChecked();
    candidate.defectivePixelOffsetThreshold = static_cast<std::uint32_t>(defectivePixelOffsetThreshold_->value());
    candidate.width = static_cast<std::uint32_t>(width_->value());
    candidate.height = static_cast<std::uint32_t>(height_->value());
    candidate.offsetX = static_cast<std::uint32_t>(offsetX_->value());
    candidate.offsetY = static_cast<std::uint32_t>(offsetY_->value());
    candidate.acquisitionTimeoutMs = static_cast<std::uint32_t>(timeout_->value());
    candidate.triggerMode = triggerMode_->currentText().toStdString();
    candidate.triggerSource = triggerSource_->currentText().toStdString();
    candidate.balanceWhiteAuto = awb_->currentText().toStdString();
    candidate.balanceRatioRed = redRatio_->value();
    candidate.balanceRatioGreen = greenRatio_->value();
    candidate.balanceRatioBlue = blueRatio_->value();
    candidate.awbDataRoiOffsetX = static_cast<std::uint32_t>(awbRoiX_->value());
    candidate.awbDataRoiOffsetY = static_cast<std::uint32_t>(awbRoiY_->value());
    candidate.awbDataRoiWidth = static_cast<std::uint32_t>(awbRoiWidth_->value());
    candidate.awbDataRoiHeight = static_cast<std::uint32_t>(awbRoiHeight_->value());
    candidate.flatFieldCorrection = flatField_->currentText().toStdString();
    candidate.flatFieldDataSelector = flatFieldSelector_->currentText().toStdString();
    candidate.fanOperationMode = fanMode_->currentText().toStdString();
    candidate.peltierOperationMode = peltierMode_->currentText().toStdString();
    candidate.targetTemperature = targetTemperature_->value();
    candidate.dataRoot = outputRoot_->text().toStdString();
    candidate.writeRaw = writeRaw_->isChecked();
    candidate.writeBmp = writeBmp_->isChecked();
    candidate.writePreview = writePreview_->isChecked();
    candidate.previewScale = static_cast<std::uint32_t>(previewScale_->value());
    try {
        validateConfig(candidate, false);
    } catch (const std::exception &e) {
        validationError_->setText(QString::fromStdString(e.what()));
        return;
    }
    validationError_->clear();
    config_ = candidate;
    QDialog::accept();
}

PixelShiftSettingsDialog::PixelShiftSettingsDialog(Config &config, QWidget *parent)
    : QDialog(parent), config_(config) {
    setWindowTitle("Pixel-shift Settings");
    auto *layout = new QVBoxLayout(this);
    auto *fixed = new QLabel("Fixed sequence: Bayer16Frame, 16 positions, multishot enabled\n"
                             "Output size: twice the native width and height", this);
    fixed->setWordWrap(true);
    layout->addWidget(fixed);

    auto *formatLayout = new QFormLayout;
    pixelFormat_ = new QComboBox(this);
    pixelFormat_->setObjectName("pixelShiftPixelFormatComboBox");
    pixelFormat_->addItems({"BayerRG8", "BayerRG10", "BayerRG12"});
    pixelFormat_->setCurrentText(QString::fromStdString(config_.pixelShiftPixelFormat));
    formatLayout->addRow("Pixel-shift pixel format", pixelFormat_);
    layout->addLayout(formatLayout);

    calibrationAuto_ = new QCheckBox("Recalibrate automatically after each sequence", this);
    calibrationAuto_->setObjectName("calibrationAutoCheckBox");
    calibrationAuto_->setChecked(config_.calibrationAuto);
    layout->addWidget(calibrationAuto_);

    stageIndexDisplay_ = new QCheckBox("Enable camera stage-index marker", this);
    stageIndexDisplay_->setObjectName("stageIndexDisplayCheckBox");
    stageIndexDisplay_->setChecked(config_.stageIndexDisplay);
    layout->addWidget(stageIndexDisplay_);

    individualFrames_ = new QCheckBox("Also write all 16 source frames as BMP (about 7.25 GB at full ROI)", this);
    individualFrames_->setObjectName("individualFramesCheckBox");
    individualFrames_->setChecked(config_.writeIndividualEncodedFrames);
    individualFrames_->setToolTip("Raw source frames and the combined raw output are always preserved.");
    layout->addWidget(individualFrames_);
    dialogButtons(this, layout);
}

void PixelShiftSettingsDialog::accept() {
    config_.pixelShiftPixelFormat = pixelFormat_->currentText().toStdString();
    config_.calibrationAuto = calibrationAuto_->isChecked();
    config_.stageIndexDisplay = stageIndexDisplay_->isChecked();
    config_.writeIndividualEncodedFrames = individualFrames_->isChecked();
    QDialog::accept();
}

}  // namespace vnp
