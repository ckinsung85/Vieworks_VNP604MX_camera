#include "vnp/flat_field.h"

#include <optional>
#include <sstream>
#include <stdexcept>

namespace vnp {
namespace {

bool validSelector(const std::string &selector) {
    for (int i = 0; i < 16; ++i) {
        if (selector == "Space" + std::to_string(i)) return true;
    }
    return false;
}

}  // namespace

FlatFieldToolOptions parseFlatFieldToolCommandLine(int argc, char **argv) {
    if (argc < 1 || argv == nullptr) throw std::invalid_argument("Invalid command line");
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--help") {
            FlatFieldToolOptions result;
            result.help = true;
            return result;
        }
    }

    FlatFieldToolOptions options;
    options.help = false;
    std::optional<std::filesystem::path> configPath;
    std::optional<std::string> action;
    bool dataSelectorExplicit = false;
    for (int i = 1; i < argc; ++i) {
        const std::string option = argv[i];
        if (i + 1 >= argc) throw std::invalid_argument("Missing value for " + option);
        const std::string value = argv[++i];
        if (option == "--config") {
            if (configPath) throw std::invalid_argument("--config may only be supplied once");
            configPath = value;
        } else if (option == "--action") {
            if (action) throw std::invalid_argument("--action may only be supplied once");
            action = value;
        } else if (option == "--data-selector") {
            options.dataSelector = value;
            dataSelectorExplicit = true;
        } else {
            throw std::invalid_argument("Unknown option: " + option);
        }
    }
    if (!action) throw std::invalid_argument("Missing required --action generate|save|load");
    if (*action == "generate") {
        options.action = FlatFieldAction::Generate;
    } else if (*action == "save") {
        options.action = FlatFieldAction::Save;
    } else if (*action == "load") {
        options.action = FlatFieldAction::Load;
    } else {
        throw std::invalid_argument("Unknown flat-field action: " + *action);
    }
    if (!validSelector(options.dataSelector)) throw std::invalid_argument("Flat-field selector must be Space0..Space15");
    if (options.action == FlatFieldAction::Save && !dataSelectorExplicit) {
        throw std::invalid_argument("Flat-field save requires an explicit --data-selector");
    }
    if (configPath) {
        options.config = loadConfig(*configPath);
        if (!dataSelectorExplicit) options.dataSelector = options.config.flatFieldDataSelector;
    }
    options.config.flatFieldDataSelector = options.dataSelector;
    validateConfig(options.config, false);
    return options;
}

std::string flatFieldToolHelp(const std::string &programName) {
    std::ostringstream out;
    out << "Usage:\n"
        << "  " << programName << " --action generate [--config <path>] [--data-selector <Space0..Space15>]\n"
        << "  " << programName << " --action save [--config <path>] [--data-selector <Space0..Space15>]\n"
        << "  " << programName << " --action load [--config <path>] [--data-selector <Space0..Space15>]\n\n"
        << "  --help                         Show this help without opening the camera\n"
        << "  --config <path>                Load an optional INI preset\n"
        << "  --action generate|save|load    Required calibration operation\n"
        << "  --data-selector <space>        Calibration slot; required for save\n"
        << "                                 Generate/load: CLI, INI, then Space0\n\n"
        << "Generate uses full-sensor ROI and one conditioning frame; it does not write flash.\n"
        << "Save explicitly writes generated data to camera flash. Load reads saved data from flash.\n";
    return out.str();
}

}  // namespace vnp
