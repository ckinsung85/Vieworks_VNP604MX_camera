#include "vnp/acquisition_process.h"

#include <QString>

namespace vnp {
namespace {

void addOption(QStringList &arguments, const QString &name, const QString &value) {
    arguments << name << value;
}

void addBool(QStringList &arguments, const QString &name, bool value) {
    addOption(arguments, name, value ? "true" : "false");
}

QString number(double value) {
    return QString::number(value, 'g', 12);
}

}  // namespace

QStringList acquisitionArguments(const Config &config, bool pixelShift) {
    QStringList arguments;
    addOption(arguments, "--pixel-format", QString::fromStdString(config.pixelFormat));
    addOption(arguments, "--exposure-time-ms", number(config.exposureTimeUs / 1000.0));
    addOption(arguments, "--gain", number(config.gain));
    addOption(arguments, "--black-level", number(config.blackLevel));
    addOption(arguments, "--frame-rate", number(config.acquisitionFrameRate));
    addOption(arguments, "--test-pattern", QString::fromStdString(config.testPattern));
    addBool(arguments, "--reverse-x", config.reverseX);
    addBool(arguments, "--hot-pixel-correction", config.hotPixelCorrection);
    addBool(arguments, "--dynamic-defective-pixel-correction", config.dynamicDefectivePixelCorrection);
    addOption(arguments, "--defective-pixel-offset-threshold", QString::number(config.defectivePixelOffsetThreshold));
    addOption(arguments, "--flat-field", QString::fromStdString(config.flatFieldCorrection));
    addOption(arguments, "--flat-field-data-selector", QString::fromStdString(config.flatFieldDataSelector));
    addOption(arguments, "--fan-operation-mode", QString::fromStdString(config.fanOperationMode));
    addOption(arguments, "--peltier-operation-mode", QString::fromStdString(config.peltierOperationMode));
    addOption(arguments, "--target-temperature", number(config.targetTemperature));
    addOption(arguments, "--width", QString::number(config.width));
    addOption(arguments, "--height", QString::number(config.height));
    addOption(arguments, "--offset-x", QString::number(config.offsetX));
    addOption(arguments, "--offset-y", QString::number(config.offsetY));
    addOption(arguments, "--acquisition-timeout-ms", QString::number(config.acquisitionTimeoutMs));
    addOption(arguments, "--trigger-mode", pixelShift ? "On" : QString::fromStdString(config.triggerMode));
    addOption(arguments, "--trigger-source", pixelShift ? "Software" : QString::fromStdString(config.triggerSource));
    addOption(arguments, "--awb", !pixelShift && config.balanceWhiteAuto == "Once" ? "once" : "off");
    addOption(arguments, "--red-ratio", number(config.balanceRatioRed));
    addOption(arguments, "--green-ratio", number(config.balanceRatioGreen));
    addOption(arguments, "--blue-ratio", number(config.balanceRatioBlue));
    addOption(arguments, "--awb-roi-x", QString::number(config.awbDataRoiOffsetX));
    addOption(arguments, "--awb-roi-y", QString::number(config.awbDataRoiOffsetY));
    addOption(arguments, "--awb-roi-width", QString::number(config.awbDataRoiWidth));
    addOption(arguments, "--awb-roi-height", QString::number(config.awbDataRoiHeight));
    addOption(arguments, "--output-root", QString::fromStdString(config.dataRoot.string()));
    if (!config.resultFile.empty()) addOption(arguments, "--result-file", QString::fromStdString(config.resultFile.string()));
    if (!config.requestId.empty()) addOption(arguments, "--request-id", QString::fromStdString(config.requestId));
    addBool(arguments, "--write-raw", pixelShift ? true : config.writeRaw);
    addBool(arguments, "--write-bmp", config.writeBmp);
    addBool(arguments, "--write-preview", config.writePreview);
    addOption(arguments, "--preview-scale", QString::number(config.previewScale));
    if (pixelShift) {
        addOption(arguments, "--stage-mode", QString::fromStdString(config.stageMode));
        addOption(arguments, "--frame-count", QString::number(config.frameCount));
        addBool(arguments, "--multishot-enable", config.multishotEnable);
        addBool(arguments, "--calibration-auto", config.calibrationAuto);
        addBool(arguments, "--stage-index-display", config.stageIndexDisplay);
        addBool(arguments, "--write-individual-frames", config.writeIndividualEncodedFrames);
    }
    return arguments;
}

}  // namespace vnp
