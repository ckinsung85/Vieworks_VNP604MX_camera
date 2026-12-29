#pragma once

#include "vnp/config.h"

#include <string>

namespace vnp {

enum class FlatFieldAction {
    Generate,
    Save,
    Load,
};

struct FlatFieldToolOptions {
    Config config;
    FlatFieldAction action = FlatFieldAction::Generate;
    std::string dataSelector = "Space0";
    bool help = false;
};

FlatFieldToolOptions parseFlatFieldToolCommandLine(int argc, char **argv);
std::string flatFieldToolHelp(const std::string &programName);

}  // namespace vnp
