#pragma once

#include <filesystem>
#include <string>

namespace vnp {

struct AcquisitionResult {
    std::string requestId;
    std::string mode;
    bool success = false;
    std::filesystem::path captureDirectory;
    std::filesystem::path metadataPath;
    std::string error;
};

std::string makeRequestId();
void writeAcquisitionResult(const std::filesystem::path &path, const AcquisitionResult &result);

}  // namespace vnp
