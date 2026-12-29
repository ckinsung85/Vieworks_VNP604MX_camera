#include "vnp/config.h"

#include "vnp/pixel_format.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace vnp {
namespace {

std::string trim(const std::string &value) {
    const auto first = std::find_if_not(value.begin(), value.end(), [](unsigned char c) { return std::isspace(c); });
    const auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char c) { return std::isspace(c); }).base();
    return first < last ? std::string(first, last) : std::string();
}

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

double parseDouble(const std::string &text) {
    std::size_t used = 0;
    const double value = std::stod(text, &used);
    if (used != text.size() || !std::isfinite(value)) throw std::invalid_argument("expected a finite number");
    return value;
}

std::uint32_t parseU32(const std::string &text) {
    if (!text.empty() && text.front() == '-') throw std::invalid_argument("expected a nonnegative integer");
    std::size_t used = 0;
    const unsigned long long value = std::stoull(text, &used);
    if (used != text.size() || value > std::numeric_limits<std::uint32_t>::max()) {
        throw std::invalid_argument("expected a 32-bit nonnegative integer");
    }
    return static_cast<std::uint32_t>(value);
}

bool parseBool(const std::string &text) {
    const std::string value = lower(text);
    if (value == "true" || value == "on" || value == "yes" || value == "1") return true;
    if (value == "false" || value == "off" || value == "no" || value == "0") return false;
    throw std::invalid_argument("expected true/false, on/off, yes/no, or 1/0");
}

void require(bool condition, const std::string &message) {
    if (!condition) throw std::invalid_argument(message);
}

}  // namespace

namespace {

Config readConfig(const std::filesystem::path &path, bool pixelShift) {
    Config config;
    bool pixelShiftFormatSet = false;
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot open config file: " + path.string());

    using Setter = std::function<void(const std::string &)>;
    std::map<std::string, Setter> setters;
    setters["camera.pixel_format"] = [&](const std::string &v) { config.pixelFormat = v; };
    setters["camera.exposure_time_ms"] = [&](const std::string &v) { config.exposureTimeUs = parseDouble(v) * 1000.0; };
    setters["camera.gain"] = [&](const std::string &v) { config.gain = parseDouble(v); };
    setters["camera.black_level"] = [&](const std::string &v) { config.blackLevel = parseDouble(v); };
    setters["camera.acquisition_frame_rate"] = [&](const std::string &v) { config.acquisitionFrameRate = parseDouble(v); };
    setters["camera.test_pattern"] = [&](const std::string &v) { config.testPattern = v; };
    setters["camera.reverse_x"] = [&](const std::string &v) { config.reverseX = parseBool(v); };
    setters["camera.width"] = [&](const std::string &v) { config.width = parseU32(v); };
    setters["camera.height"] = [&](const std::string &v) { config.height = parseU32(v); };
    setters["camera.offset_x"] = [&](const std::string &v) { config.offsetX = parseU32(v); };
    setters["camera.offset_y"] = [&](const std::string &v) { config.offsetY = parseU32(v); };
    setters["camera.acquisition_timeout_ms"] = [&](const std::string &v) { config.acquisitionTimeoutMs = parseU32(v); };
    setters["trigger.mode"] = [&](const std::string &v) { config.triggerMode = v; };
    setters["trigger.source"] = [&](const std::string &v) { config.triggerSource = v; };
    setters["white_balance.auto"] = [&](const std::string &v) { config.balanceWhiteAuto = v; };
    setters["white_balance.red_ratio"] = [&](const std::string &v) { config.balanceRatioRed = parseDouble(v); };
    setters["white_balance.green_ratio"] = [&](const std::string &v) { config.balanceRatioGreen = parseDouble(v); };
    setters["white_balance.blue_ratio"] = [&](const std::string &v) { config.balanceRatioBlue = parseDouble(v); };
    setters["white_balance.data_roi_offset_x"] = [&](const std::string &v) { config.awbDataRoiOffsetX = parseU32(v); };
    setters["white_balance.data_roi_offset_y"] = [&](const std::string &v) { config.awbDataRoiOffsetY = parseU32(v); };
    setters["white_balance.data_roi_width"] = [&](const std::string &v) { config.awbDataRoiWidth = parseU32(v); };
    setters["white_balance.data_roi_height"] = [&](const std::string &v) { config.awbDataRoiHeight = parseU32(v); };
    setters["correction.hot_pixel_correction"] = [&](const std::string &v) { config.hotPixelCorrection = parseBool(v); };
    setters["correction.dynamic_defective_pixel_correction"] = [&](const std::string &v) {
        config.dynamicDefectivePixelCorrection = parseBool(v);
    };
    setters["correction.defective_pixel_offset_threshold"] = [&](const std::string &v) {
        config.defectivePixelOffsetThreshold = parseU32(v);
    };
    setters["flat_field.enabled"] = [&](const std::string &v) { config.flatFieldCorrection = v; };
    setters["flat_field.data_selector"] = [&](const std::string &v) { config.flatFieldDataSelector = v; };
    setters["cooling.fan_operation_mode"] = [&](const std::string &v) { config.fanOperationMode = v; };
    setters["cooling.peltier_operation_mode"] = [&](const std::string &v) { config.peltierOperationMode = v; };
    setters["cooling.target_temperature"] = [&](const std::string &v) { config.targetTemperature = parseDouble(v); };
    setters["pixel_shift.pixel_format"] = [&](const std::string &v) {
        config.pixelShiftPixelFormat = v;
        pixelShiftFormatSet = true;
    };
    setters["pixel_shift.stage_mode"] = [&](const std::string &v) { config.stageMode = v; };
    setters["pixel_shift.frame_count"] = [&](const std::string &v) { config.frameCount = parseU32(v); };
    setters["pixel_shift.multishot_enable"] = [&](const std::string &v) { config.multishotEnable = parseBool(v); };
    setters["pixel_shift.calibration_auto"] = [&](const std::string &v) { config.calibrationAuto = parseBool(v); };
    setters["pixel_shift.stage_index_display"] = [&](const std::string &v) { config.stageIndexDisplay = parseBool(v); };
    setters["output.data_root"] = [&](const std::string &v) { config.dataRoot = v; };
    setters["output.result_file"] = [&](const std::string &v) { config.resultFile = v; };
    setters["output.request_id"] = [&](const std::string &v) { config.requestId = v; };
    setters["output.write_raw"] = [&](const std::string &v) { config.writeRaw = parseBool(v); };
    setters["output.write_bmp"] = [&](const std::string &v) { config.writeBmp = parseBool(v); };
    setters["output.write_individual_encoded_frames"] = [&](const std::string &v) { config.writeIndividualEncodedFrames = parseBool(v); };
    setters["output.write_preview"] = [&](const std::string &v) { config.writePreview = parseBool(v); };
    setters["output.preview_scale"] = [&](const std::string &v) { config.previewScale = parseU32(v); };

    std::string section;
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        const auto comment = line.find_first_of("#;");
        if (comment != std::string::npos) line.erase(comment);
        line = trim(line);
        if (line.empty()) continue;
        const auto fail = [&](const std::string &message) -> std::runtime_error {
            return std::runtime_error(path.string() + ":" + std::to_string(lineNumber) + ": " + message);
        };
        if (line.front() == '[') {
            if (line.back() != ']') throw fail("unterminated section");
            section = trim(line.substr(1, line.size() - 2));
            if (section.empty()) throw fail("empty section");
            continue;
        }
        const auto equals = line.find('=');
        if (equals == std::string::npos) throw fail("expected key=value");
        const std::string key = section + "." + trim(line.substr(0, equals));
        const std::string value = trim(line.substr(equals + 1));
        const auto setter = setters.find(key);
        if (setter == setters.end()) throw fail("unknown configuration key: " + key);
        try {
            setter->second(value);
        } catch (const std::exception &e) {
            throw fail(key + ": " + e.what());
        }
    }
    if (pixelShift && pixelShiftFormatSet) config.pixelFormat = config.pixelShiftPixelFormat;
    return config;
}

}  // namespace

Config loadConfig(const std::filesystem::path &path, bool pixelShift) {
    auto config = readConfig(path, pixelShift);
    validateConfig(config, pixelShift);
    return config;
}

CommandLineResult parseCommandLine(int argc, char **argv, bool pixelShift) {
    if (argc < 1 || argv == nullptr) throw std::invalid_argument("Invalid command line");
    Config config;
    std::optional<std::filesystem::path> configPath;
    std::vector<std::pair<std::string, std::string>> overrides;
    for (int i = 1; i < argc; ++i) {
        const std::string option = argv[i];
        const auto value = [&]() {
            if (i + 1 >= argc || std::string(argv[i + 1]).rfind("--", 0) == 0) {
                throw std::invalid_argument("Missing value for " + option);
            }
            return std::string(argv[++i]);
        };
        if (option == "--help") {
            return CommandLineResult{Config{}, true};
        } else if (option == "--config") {
            if (configPath) throw std::invalid_argument("--config may only be supplied once");
            configPath = value();
        } else {
            if (option.rfind("--", 0) != 0) throw std::invalid_argument("Unknown option: " + option);
            overrides.emplace_back(option, value());
        }
    }

    if (configPath) config = readConfig(*configPath, pixelShift);

    using Setter = std::function<void(const std::string &)>;
    std::map<std::string, Setter> setters;
    setters["--pixel-format"] = [&](const std::string &v) { config.pixelFormat = v; };
    setters["--exposure-time-ms"] = [&](const std::string &v) { config.exposureTimeUs = parseDouble(v) * 1000.0; };
    setters["--gain"] = [&](const std::string &v) { config.gain = parseDouble(v); };
    setters["--black-level"] = [&](const std::string &v) { config.blackLevel = parseDouble(v); };
    setters["--frame-rate"] = [&](const std::string &v) { config.acquisitionFrameRate = parseDouble(v); };
    setters["--test-pattern"] = [&](const std::string &v) { config.testPattern = v; };
    setters["--reverse-x"] = [&](const std::string &v) { config.reverseX = parseBool(v); };
    setters["--width"] = [&](const std::string &v) { config.width = parseU32(v); };
    setters["--height"] = [&](const std::string &v) { config.height = parseU32(v); };
    setters["--offset-x"] = [&](const std::string &v) { config.offsetX = parseU32(v); };
    setters["--offset-y"] = [&](const std::string &v) { config.offsetY = parseU32(v); };
    setters["--acquisition-timeout-ms"] = [&](const std::string &v) { config.acquisitionTimeoutMs = parseU32(v); };
    setters["--trigger-mode"] = [&](const std::string &v) { config.triggerMode = v; };
    setters["--trigger-source"] = [&](const std::string &v) { config.triggerSource = v; };
    setters["--awb"] = [&](const std::string &v) {
        const std::string mode = lower(v);
        if (mode != "off" && mode != "once") throw std::invalid_argument("expected off or once");
        config.balanceWhiteAuto = mode == "once" ? "Once" : "Off";
    };
    setters["--red-ratio"] = [&](const std::string &v) { config.balanceRatioRed = parseDouble(v); };
    setters["--green-ratio"] = [&](const std::string &v) { config.balanceRatioGreen = parseDouble(v); };
    setters["--blue-ratio"] = [&](const std::string &v) { config.balanceRatioBlue = parseDouble(v); };
    setters["--awb-roi-x"] = [&](const std::string &v) { config.awbDataRoiOffsetX = parseU32(v); };
    setters["--awb-roi-y"] = [&](const std::string &v) { config.awbDataRoiOffsetY = parseU32(v); };
    setters["--awb-roi-width"] = [&](const std::string &v) { config.awbDataRoiWidth = parseU32(v); };
    setters["--awb-roi-height"] = [&](const std::string &v) { config.awbDataRoiHeight = parseU32(v); };
    setters["--hot-pixel-correction"] = [&](const std::string &v) { config.hotPixelCorrection = parseBool(v); };
    setters["--dynamic-defective-pixel-correction"] = [&](const std::string &v) {
        config.dynamicDefectivePixelCorrection = parseBool(v);
    };
    setters["--defective-pixel-offset-threshold"] = [&](const std::string &v) {
        config.defectivePixelOffsetThreshold = parseU32(v);
    };
    setters["--flat-field"] = [&](const std::string &v) { config.flatFieldCorrection = v; };
    setters["--flat-field-data-selector"] = [&](const std::string &v) { config.flatFieldDataSelector = v; };
    setters["--fan-operation-mode"] = [&](const std::string &v) { config.fanOperationMode = v; };
    setters["--peltier-operation-mode"] = [&](const std::string &v) { config.peltierOperationMode = v; };
    setters["--target-temperature"] = [&](const std::string &v) { config.targetTemperature = parseDouble(v); };
    setters["--stage-mode"] = [&](const std::string &v) { config.stageMode = v; };
    setters["--frame-count"] = [&](const std::string &v) { config.frameCount = parseU32(v); };
    setters["--multishot-enable"] = [&](const std::string &v) { config.multishotEnable = parseBool(v); };
    setters["--calibration-auto"] = [&](const std::string &v) { config.calibrationAuto = parseBool(v); };
    setters["--stage-index-display"] = [&](const std::string &v) { config.stageIndexDisplay = parseBool(v); };
    setters["--output-root"] = [&](const std::string &v) { config.dataRoot = v; };
    setters["--result-file"] = [&](const std::string &v) { config.resultFile = v; };
    setters["--request-id"] = [&](const std::string &v) { config.requestId = v; };
    setters["--write-raw"] = [&](const std::string &v) { config.writeRaw = parseBool(v); };
    setters["--write-bmp"] = [&](const std::string &v) { config.writeBmp = parseBool(v); };
    setters["--write-individual-frames"] = [&](const std::string &v) { config.writeIndividualEncodedFrames = parseBool(v); };
    setters["--write-preview"] = [&](const std::string &v) { config.writePreview = parseBool(v); };
    setters["--preview-scale"] = [&](const std::string &v) { config.previewScale = parseU32(v); };

    for (const auto &entry : overrides) {
        const auto setter = setters.find(entry.first);
        if (setter == setters.end()) throw std::invalid_argument("Unknown option: " + entry.first);
        try {
            setter->second(entry.second);
        } catch (const std::exception &e) {
            throw std::invalid_argument(entry.first + ": " + e.what());
        }
    }
    validateConfig(config, pixelShift);
    return {config, false};
}

std::string commandLineHelp(const std::string &programName) {
    std::ostringstream out;
    out << "Usage: " << programName << " [--config <path>] [--option <value> ...]\n\n"
        << "Settings use built-in defaults, then --config, then command-line overrides.\n\n"
        << "General:\n"
        << "  --help                         Show this help\n"
        << "  --config <path>                Load an optional INI preset\n\n"
        << "Camera:\n"
        << "  --pixel-format <format>        Native: Mono8/10/12 or BayerRG8/10/12;\n"
        << "                                 pixel shift: BayerRG8/10/12 [default: BayerRG8]\n"
        << "  --exposure-time-ms <number>    Exposure, 0.001..60000 ms [default: 200]\n"
        << "  --gain <number>                Gain, 1..32 [default: 1.0]\n"
        << "  --black-level <number>         Digital black offset, 0..255 [default: 0]\n"
        << "  --frame-rate <number>          Native free-run rate; 0 leaves unmanaged [default: 0]\n"
        << "  --test-pattern <mode>          Off, GreyHorizontalRamp, GreyDiagonalRamp,\n"
        << "                                 GreyDiagonalRampMoving, or SensorSpecific [default: Off]\n"
        << "  --reverse-x <bool>             Flip image horizontally [default: false]\n"
        << "  --width <pixels>               ROI width [default: 14192]\n"
        << "  --height <pixels>              ROI height [default: 10640]\n"
        << "  --offset-x <pixels>            Horizontal ROI offset [default: 0]\n"
        << "  --offset-y <pixels>            Vertical ROI offset [default: 0]\n"
        << "  --acquisition-timeout-ms <ms>  Buffer wait timeout [default: 60000]\n\n"
        << "Trigger:\n"
        << "  --trigger-mode <mode>          Off or On [default: Off]\n"
        << "  --trigger-source <source>      Software, Line0, CXPin, UserOutput0, or Timer0Active\n"
        << "                                 [default: Software]\n\n"
        << "White balance:\n"
        << "  --awb <mode>                   off or once [default: off]\n"
        << "  --red-ratio <number>           Red multiplier, 1..4 [default: 1.257160]\n"
        << "  --green-ratio <number>         Green multiplier, 1..4 [default: 1.0]\n"
        << "  --blue-ratio <number>          Blue multiplier, 1..4 [default: 2.170229]\n"
        << "  --awb-roi-x <pixels>           AWB Data ROI X [default: 0]\n"
        << "  --awb-roi-y <pixels>           AWB Data ROI Y [default: 0]\n"
        << "  --awb-roi-width <pixels>       AWB ROI width; 0 with height 0 uses Image ROI [default: 0]\n"
        << "  --awb-roi-height <pixels>      AWB ROI height; 0 with width 0 uses Image ROI [default: 0]\n\n"
        << "Correction:\n"
        << "  --hot-pixel-correction <bool>  Linear hot-pixel correction [default: true]\n"
        << "  --dynamic-defective-pixel-correction <bool>\n"
        << "                                 3x3 median correction [default: false]\n"
        << "  --defective-pixel-offset-threshold <number>\n"
        << "                                 Dynamic correction threshold, 0..2048 [default: 256]\n\n"
        << "Flat field:\n"
        << "  --flat-field <mode>            Off or On [default: Off]\n"
        << "  --flat-field-data-selector <space>\n"
        << "                                 Calibration slot Space0..Space15 [default: Space0]\n\n"
        << "Cooling:\n"
        << "  --fan-operation-mode <mode>    Off or On [default: On]\n"
        << "  --peltier-operation-mode <mode>\n"
        << "                                 Off or On [default: On]\n"
        << "  --target-temperature <number>  Peltier target, -10..80 C [default: 0]\n\n"
        << "Pixel shifting:\n"
        << "  --stage-mode <mode>            Validated mode [default: Bayer16Frame]\n"
        << "  --frame-count <count>          Sequence length; must be 16 [default: 16]\n"
        << "  --multishot-enable <bool>      One trigger for the sequence [default: true]\n"
        << "  --calibration-auto <bool>      Recalibrate after sequence [default: true]\n"
        << "  --stage-index-display <bool>   Camera stage marker [default: false]\n\n"
        << "Output:\n"
        << "  --output-root <directory>      Capture parent directory [default: data]\n"
        << "  --result-file <path>           Optional atomic result INI [default: disabled]\n"
        << "  --request-id <text>            Result request ID [default: generated]\n"
        << "  --write-raw <bool>             Write raw data [default: true]\n"
        << "  --write-bmp <bool>             Write lossless BMP [default: true]\n"
        << "  --write-individual-frames <bool>\n"
        << "                                 Encode individual pixel-shift frames [default: false]\n"
        << "  --write-preview <bool>         Write downsampled preview [default: true]\n"
        << "  --preview-scale <factor>       Preview subsampling, 1..64 [default: 8]\n\n"
        << "Boolean values: true/false, on/off, yes/no, or 1/0.\n";
    return out.str();
}

std::uint32_t defectivePixelThresholdForFormat(std::uint32_t threshold, const std::string &pixelFormat) {
    return threshold >> (12 - bitsPerSample(pixelFormat));
}

void validateConfig(const Config &config, bool pixelShift) {
    require(isMonoFormat(config.pixelFormat) || isBayerFormat(config.pixelFormat),
            "camera.pixel_format must be Mono8/10/12 or BayerRG8/10/12");
    require(config.exposureTimeUs >= 1.0 && config.exposureTimeUs <= 60000000.0,
            "camera.exposure_time_ms must be 0.001..60000");
    require(config.gain >= 1.0 && config.gain <= 32.0, "camera.gain must be 1..32");
    require(config.blackLevel >= 0.0 && config.blackLevel <= 255.0, "camera.black_level must be 0..255");
    require(config.acquisitionFrameRate >= 0.0, "camera.acquisition_frame_rate must be nonnegative");
    require(config.testPattern == "Off" || config.testPattern == "GreyHorizontalRamp" ||
            config.testPattern == "GreyDiagonalRamp" || config.testPattern == "GreyDiagonalRampMoving" ||
            config.testPattern == "SensorSpecific", "unsupported camera.test_pattern");
    require(config.defectivePixelOffsetThreshold <= 2048,
            "correction.defective_pixel_offset_threshold must be 0..2048");
    require(config.flatFieldCorrection == "Off" || config.flatFieldCorrection == "On",
            "flat_field.enabled must be Off or On");
    bool validFlatFieldSelector = false;
    for (int i = 0; i < 16; ++i) validFlatFieldSelector |= config.flatFieldDataSelector == "Space" + std::to_string(i);
    require(validFlatFieldSelector, "flat_field.data_selector must be Space0..Space15");
    require(config.fanOperationMode == "Off" || config.fanOperationMode == "On",
            "cooling.fan_operation_mode must be Off or On");
    require(config.peltierOperationMode == "Off" || config.peltierOperationMode == "On",
            "cooling.peltier_operation_mode must be Off or On");
    require(config.targetTemperature >= -10.0 && config.targetTemperature <= 80.0,
            "cooling.target_temperature must be -10..80");
    require(config.width > 0 && config.width % 16 == 0, "camera.width must be positive and divisible by 16");
    require(config.height > 0 && config.height % 2 == 0, "camera.height must be positive and even");
    require(config.offsetX % 2 == 0 && config.offsetY % 2 == 0, "camera offsets must be even");
    require(static_cast<std::uint64_t>(config.offsetX) + config.width <= 14192,
            "camera ROI exceeds sensor width 14192");
    require(static_cast<std::uint64_t>(config.offsetY) + config.height <= 10640,
            "camera ROI exceeds sensor height 10640");
    require(config.acquisitionTimeoutMs > 0, "camera.acquisition_timeout_ms must be positive");
    require(config.triggerMode == "Off" || config.triggerMode == "On", "trigger.mode must be Off or On");
    require(config.triggerSource == "Software" || config.triggerSource == "Line0" || config.triggerSource == "CXPin" ||
            config.triggerSource == "UserOutput0" || config.triggerSource == "Timer0Active", "unsupported trigger.source");
    require(pixelShift || config.acquisitionFrameRate == 0.0 || config.triggerMode == "Off",
            "camera.acquisition_frame_rate requires native trigger.mode=Off");
    require(config.balanceWhiteAuto == "Off" || config.balanceWhiteAuto == "Once", "white_balance.auto must be Off or Once");
    require(config.balanceRatioRed >= 1.0 && config.balanceRatioRed <= 4.0, "red balance ratio must be 1..4");
    require(config.balanceRatioGreen >= 1.0 && config.balanceRatioGreen <= 4.0, "green balance ratio must be 1..4");
    require(config.balanceRatioBlue >= 1.0 && config.balanceRatioBlue <= 4.0, "blue balance ratio must be 1..4");
    const bool zeroAwbWidth = config.awbDataRoiWidth == 0;
    const bool zeroAwbHeight = config.awbDataRoiHeight == 0;
    require(zeroAwbWidth == zeroAwbHeight,
            "white_balance.data_roi_width and data_roi_height must both be zero or both be positive");
    if (!zeroAwbWidth) {
        require(static_cast<std::uint64_t>(config.awbDataRoiOffsetX) + config.awbDataRoiWidth <= 14192 &&
                static_cast<std::uint64_t>(config.awbDataRoiOffsetY) + config.awbDataRoiHeight <= 10640,
                "white_balance Data ROI exceeds the sensor");
    }
    require(!config.dataRoot.empty(), "output.data_root cannot be empty");
    require(config.previewScale >= 1 && config.previewScale <= 64, "output.preview_scale must be 1..64");
    require(config.writeRaw || config.writeBmp || config.writePreview, "at least one output must be enabled");

    if (pixelShift) {
        require(isBayerFormat(config.pixelFormat), "Bayer16Frame requires camera.pixel_format=BayerRG8/10/12");
        require(config.stageMode == "Bayer16Frame", "only pixel_shift.stage_mode=Bayer16Frame is supported");
        require(config.frameCount == 16, "Bayer16Frame requires pixel_shift.frame_count=16");
        require(config.multishotEnable, "Bayer16Frame requires pixel_shift.multishot_enable=true");
        require(config.writeRaw, "Bayer16Frame requires output.write_raw=true so every source frame is preserved");
    }
}

}  // namespace vnp
