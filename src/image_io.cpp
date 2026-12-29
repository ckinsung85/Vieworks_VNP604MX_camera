#include "vnp/image_io.h"

#include "vnp/checked_math.h"
#include "vnp/pixel_format.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace vnp {

std::filesystem::path createCaptureDirectory(const std::filesystem::path &dataRoot) {
    namespace fs = std::filesystem;
    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::tm local{};
    localtime_r(&time, &local);
    std::ostringstream name;
    name << std::put_time(&local, "%y%m%d_%H%M%S_images");
    fs::create_directories(dataRoot);
    for (unsigned int attempt = 1; attempt <= 10000; ++attempt) {
        std::ostringstream candidateName;
        candidateName << name.str();
        if (attempt > 1) candidateName << '_' << std::setw(2) << std::setfill('0') << attempt;
        const fs::path capture = dataRoot / candidateName.str();
        if (!fs::exists(capture) && fs::create_directory(capture)) return capture;
    }
    throw std::runtime_error("Cannot allocate a unique capture directory under: " + dataRoot.string());
}

void writeTextAtomic(const std::filesystem::path &path, const std::string &contents) {
    namespace fs = std::filesystem;
    if (path.has_parent_path()) fs::create_directories(path.parent_path());
    const fs::path temporary = path.string() + ".tmp";
    try {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) throw std::runtime_error("Cannot create temporary file: " + temporary.string());
        output << contents;
        output.close();
        if (!output) throw std::runtime_error("Failed while writing temporary file: " + temporary.string());
        fs::rename(temporary, path);
    } catch (...) {
        std::error_code ignored;
        fs::remove(temporary, ignored);
        throw;
    }
}

std::uintmax_t estimateNativeBytes(const Config &config) {
    constexpr std::uintmax_t metadataReserve = 16ULL * 1024ULL * 1024ULL;
    const std::uintmax_t raw = imageBytes(config.pixelFormat, config.width, config.height);
    const std::uintmax_t encoded = checkedImageBytes(config.width, config.height, isMonoFormat(config.pixelFormat) ? 1 : 3);
    std::uintmax_t total = metadataReserve;
    if (config.writeRaw) total = checkedAdd(total, raw);
    if (config.writeBmp) total = checkedAdd(total, encoded);
    if (config.writePreview) {
        const auto w = checkedPreviewDimension(config.width, config.previewScale);
        const auto h = checkedPreviewDimension(config.height, config.previewScale);
        total = checkedAdd(total, checkedImageBytes(w, h, isMonoFormat(config.pixelFormat) ? 1 : 3));
    }
    return total;
}

std::uintmax_t estimatePixelShiftBytes(const Config &config) {
    constexpr std::uintmax_t metadataReserve = 16ULL * 1024ULL * 1024ULL;
    const std::uintmax_t frame = imageBytes(config.pixelFormat, config.width, config.height);
    const std::uintmax_t nativeEncoded = checkedImageBytes(config.width, config.height, 3);
    const std::uintmax_t combined = checkedImageBytes(checkedMultiply(config.width, 2), checkedMultiply(config.height, 2),
                                                       3 * bytesPerSample(config.pixelFormat));
    const std::uintmax_t combinedBmp = checkedImageBytes(checkedMultiply(config.width, 2), checkedMultiply(config.height, 2), 3);
    std::uintmax_t total = checkedAdd(metadataReserve, checkedMultiply(frame, config.frameCount));
    total = checkedAdd(total, combined);
    if (config.writeIndividualEncodedFrames) {
        total = checkedAdd(total, checkedMultiply(nativeEncoded, config.frameCount));
    }
    if (config.writeBmp) total = checkedAdd(total, combinedBmp);
    if (config.writePreview) {
        const auto w = checkedPreviewDimension(checkedMultiply(config.width, 2) - 2, config.previewScale);
        const auto h = checkedPreviewDimension(checkedMultiply(config.height, 2) - 2, config.previewScale);
        total = checkedAdd(total, checkedImageBytes(w, h, 3));
    }
    return total;
}

void requireFreeSpace(const std::filesystem::path &path, std::uintmax_t requiredBytes) {
    const auto available = std::filesystem::space(path).available;
    if (available < requiredBytes) {
        throw std::runtime_error("Insufficient disk space at " + path.string() + ": need " +
                                 std::to_string(requiredBytes) + " bytes, available " + std::to_string(available));
    }
}

void writeRaw(const std::filesystem::path &path, const std::vector<std::uint8_t> &bytes) {
    writeRaw(path, bytes.data(), bytes.size());
}

void writeRaw(const std::filesystem::path &path, const std::uint8_t *data, std::size_t size) {
    if (data == nullptr && size != 0) throw std::invalid_argument("Raw data pointer is null");
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) throw std::runtime_error("Cannot create raw file: " + path.string());
    output.write(reinterpret_cast<const char *>(data), static_cast<std::streamsize>(size));
    output.close();
    if (!output) throw std::runtime_error("Failed while writing raw file: " + path.string());
}

void saveBmp(Euresys::FormatConverter &converter, const std::filesystem::path &path, std::uint8_t *data,
                 const std::string &inputFormat, std::size_t width, std::size_t height) {
    std::vector<std::uint8_t> converted;
    if (bitsPerSample(inputFormat) > 8) {
        const std::size_t channels = isMonoFormat(inputFormat) || isBayerFormat(inputFormat) ? 1 : 3;
        const auto inputBytes = checkedImageBytes(width, height, channels * bytesPerSample(inputFormat));
        converted = convertTo8Bit(std::vector<std::uint8_t>(data, data + inputBytes), inputFormat);
        data = converted.data();
    }
    const std::string viewFormat = eightBitFormat(inputFormat);
    const std::string outputFormat = isBayerFormat(inputFormat) ? "RGB8" : viewFormat;
    Euresys::FormatConverter::Auto output(converter, Euresys::FormatConverter::OutputFormat(outputFormat),
                                         data, viewFormat, width, height);
    output.saveToDisk(path.string());
}

std::vector<std::uint8_t> makePreview(const std::vector<std::uint8_t> &input, const std::string &format,
                                      std::size_t width, std::size_t height, std::size_t scale, std::size_t border) {
    std::size_t channels = 0;
    if (format == "Mono8") channels = 1;
    else if (format == "RGB8" || format == "BGR8") channels = 3;
    else throw std::invalid_argument("Preview format must be Mono8, RGB8, or BGR8");
    if (scale == 0) throw std::invalid_argument("Preview scale must be positive");
    if (border >= width || border >= height) throw std::invalid_argument("Preview border exceeds input dimensions");
    if (input.size() != checkedImageBytes(width, height, channels)) throw std::invalid_argument("Preview input size mismatch");

    const std::size_t outputWidth = checkedPreviewDimension(width - border, scale);
    const std::size_t outputHeight = checkedPreviewDimension(height - border, scale);
    const std::size_t outputBytes = checkedImageBytes(outputWidth, outputHeight, channels);
    std::vector<std::uint8_t> output;
    if (outputBytes > output.max_size()) throw std::overflow_error("Preview exceeds vector capacity");
    output.resize(outputBytes);
    for (std::size_t y = 0; y < outputHeight; ++y) {
        for (std::size_t x = 0; x < outputWidth; ++x) {
            const std::size_t source = ((border + y * scale) * width + border + x * scale) * channels;
            const std::size_t destination = (y * outputWidth + x) * channels;
            std::copy_n(input.begin() + static_cast<std::ptrdiff_t>(source), channels,
                        output.begin() + static_cast<std::ptrdiff_t>(destination));
        }
    }
    return output;
}

}  // namespace vnp
