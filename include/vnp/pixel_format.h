#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace vnp {

bool isMonoFormat(const std::string &format);
bool isBayerFormat(const std::string &format);
std::size_t bitsPerSample(const std::string &format);
std::size_t bytesPerSample(const std::string &format);
std::size_t imageBytes(const std::string &format, std::size_t width, std::size_t height);
std::string eightBitFormat(const std::string &format);
std::string bgrFormat(const std::string &bayerFormat);
std::vector<std::uint8_t> convertTo8Bit(const std::vector<std::uint8_t> &input, const std::string &format);

}  // namespace vnp
