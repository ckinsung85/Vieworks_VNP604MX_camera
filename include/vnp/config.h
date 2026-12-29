#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

namespace vnp {

struct Config {
    std::string pixelFormat = "BayerRG8";
    std::string pixelShiftPixelFormat = "BayerRG8";
    double exposureTimeUs = 200000.0;
    double gain = 1.0;
    double blackLevel = 0.0;
    double acquisitionFrameRate = 0.0;
    std::string testPattern = "Off";
    bool reverseX = false;
    std::uint32_t width = 14192;
    std::uint32_t height = 10640;
    std::uint32_t offsetX = 0;
    std::uint32_t offsetY = 0;
    std::uint32_t acquisitionTimeoutMs = 60000;

    std::string triggerMode = "Off";
    std::string triggerSource = "Software";

    std::string balanceWhiteAuto = "Off";
    double balanceRatioRed = 1.257160;
    double balanceRatioGreen = 1.0;
    double balanceRatioBlue = 2.170229;
    std::uint32_t awbDataRoiOffsetX = 0;
    std::uint32_t awbDataRoiOffsetY = 0;
    std::uint32_t awbDataRoiWidth = 0;
    std::uint32_t awbDataRoiHeight = 0;

    bool hotPixelCorrection = true;
    bool dynamicDefectivePixelCorrection = false;
    std::uint32_t defectivePixelOffsetThreshold = 256;

    std::string flatFieldCorrection = "Off";
    std::string flatFieldDataSelector = "Space0";

    std::string fanOperationMode = "On";
    std::string peltierOperationMode = "On";
    double targetTemperature = 0.0;

    std::string stageMode = "Bayer16Frame";
    std::uint32_t frameCount = 16;
    bool multishotEnable = true;
    bool calibrationAuto = true;
    bool stageIndexDisplay = false;

    std::filesystem::path dataRoot = "data";
    std::filesystem::path resultFile;
    std::string requestId;
    bool writeRaw = true;
    bool writeBmp = true;
    bool writeIndividualEncodedFrames = false;
    bool writePreview = true;
    std::uint32_t previewScale = 8;
};

struct CommandLineResult {
    Config config;
    bool help = false;
};

Config loadConfig(const std::filesystem::path &path, bool pixelShift = false);
CommandLineResult parseCommandLine(int argc, char **argv, bool pixelShift = false);
std::string commandLineHelp(const std::string &programName);
std::uint32_t defectivePixelThresholdForFormat(std::uint32_t threshold, const std::string &pixelFormat);
void validateConfig(const Config &config, bool pixelShift);

}  // namespace vnp
