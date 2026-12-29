#include "vnp/pixel_format.h"

#include "vnp/checked_math.h"

#include <stdexcept>

namespace vnp {
namespace {

std::size_t suffixBits(const std::string &format) {
    if (format == "Mono8" || format == "BayerRG8" || format == "BGR8" || format == "RGB8") return 8;
    if (format == "Mono10" || format == "BayerRG10" || format == "BGR10" || format == "RGB10") return 10;
    if (format == "Mono12" || format == "BayerRG12" || format == "BGR12" || format == "RGB12") return 12;
    throw std::invalid_argument("Unsupported pixel format: " + format);
}

}  // namespace

bool isMonoFormat(const std::string &format) {
    return format.rfind("Mono", 0) == 0 && (bitsPerSample(format) == 8 || bitsPerSample(format) == 10 ||
                                            bitsPerSample(format) == 12);
}

bool isBayerFormat(const std::string &format) {
    return format.rfind("BayerRG", 0) == 0 && (bitsPerSample(format) == 8 || bitsPerSample(format) == 10 ||
                                                bitsPerSample(format) == 12);
}

std::size_t bitsPerSample(const std::string &format) {
    const bool knownFamily = format.rfind("Mono", 0) == 0 || format.rfind("BayerRG", 0) == 0 ||
                             format.rfind("BGR", 0) == 0 || format.rfind("RGB", 0) == 0;
    if (!knownFamily) throw std::invalid_argument("Unsupported pixel format: " + format);
    return suffixBits(format);
}

std::size_t bytesPerSample(const std::string &format) {
    return bitsPerSample(format) == 8 ? 1 : 2;
}

std::size_t imageBytes(const std::string &format, std::size_t width, std::size_t height) {
    const std::size_t channels = format.rfind("BGR", 0) == 0 || format.rfind("RGB", 0) == 0 ? 3 : 1;
    return checkedImageBytes(width, height, channels * bytesPerSample(format));
}

std::string eightBitFormat(const std::string &format) {
    if (isMonoFormat(format)) return "Mono8";
    if (isBayerFormat(format)) return "BayerRG8";
    if (format.rfind("BGR", 0) == 0) {
        (void)bitsPerSample(format);
        return "BGR8";
    }
    if (format.rfind("RGB", 0) == 0) {
        (void)bitsPerSample(format);
        return "RGB8";
    }
    throw std::invalid_argument("Unsupported pixel format: " + format);
}

std::string bgrFormat(const std::string &bayerFormat) {
    if (!isBayerFormat(bayerFormat)) throw std::invalid_argument("Combined BGR output requires a Bayer input format");
    return "BGR" + std::to_string(bitsPerSample(bayerFormat));
}

std::vector<std::uint8_t> convertTo8Bit(const std::vector<std::uint8_t> &input, const std::string &format) {
    const auto bits = bitsPerSample(format);
    const auto bytes = bytesPerSample(format);
    if (input.size() % bytes != 0) throw std::invalid_argument("Pixel buffer is not sample-aligned");
    if (bits == 8) return input;
    std::vector<std::uint8_t> output(input.size() / 2);
    const auto shift = bits - 8;
    for (std::size_t index = 0; index < output.size(); ++index) {
        const std::uint16_t sample = static_cast<std::uint16_t>(input[index * 2]) |
                                     (static_cast<std::uint16_t>(input[index * 2 + 1]) << 8);
        output[index] = static_cast<std::uint8_t>(sample >> shift);
    }
    return output;
}

}  // namespace vnp
