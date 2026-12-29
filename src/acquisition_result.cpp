#include "vnp/acquisition_result.h"

#include "vnp/image_io.h"

#include <chrono>
#include <iomanip>
#include <random>
#include <sstream>

namespace vnp {
namespace {

std::string quoted(const std::string &value) {
    std::string output = "\"";
    for (const char c : value) {
        if (c == '\\' || c == '"') output += '\\';
        if (c == '\n') output += "\\n";
        else if (c == '\r') output += "\\r";
        else output += c;
    }
    return output + '"';
}

}  // namespace

std::string makeRequestId() {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    const auto ticks = std::chrono::duration_cast<std::chrono::microseconds>(now).count();
    std::random_device random;
    std::ostringstream id;
    id << "capture-" << ticks << '-' << std::hex << random();
    return id.str();
}

void writeAcquisitionResult(const std::filesystem::path &path, const AcquisitionResult &result) {
    std::ostringstream out;
    out << "[result]\n"
        << "version = 1\n"
        << "request_id = " << quoted(result.requestId) << '\n'
        << "mode = " << quoted(result.mode) << '\n'
        << "outcome = " << quoted(result.success ? "success" : "failure") << '\n'
        << "capture_directory = " << quoted(result.captureDirectory.string()) << '\n'
        << "metadata_path = " << quoted(result.metadataPath.string()) << '\n'
        << "error = " << quoted(result.error) << '\n';
    writeTextAtomic(path, out.str());
}

}  // namespace vnp
