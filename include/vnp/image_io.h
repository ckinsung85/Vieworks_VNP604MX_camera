#pragma once

#include "vnp/config.h"

#include <EGrabber.h>
#include <FormatConverter.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace vnp {

std::filesystem::path createCaptureDirectory(const std::filesystem::path &dataRoot);
void writeTextAtomic(const std::filesystem::path &path, const std::string &contents);
std::uintmax_t estimateNativeBytes(const Config &config);
std::uintmax_t estimatePixelShiftBytes(const Config &config);
void requireFreeSpace(const std::filesystem::path &path, std::uintmax_t requiredBytes);
void writeRaw(const std::filesystem::path &path, const std::vector<std::uint8_t> &bytes);
void writeRaw(const std::filesystem::path &path, const std::uint8_t *data, std::size_t size);
void saveBmp(Euresys::FormatConverter &converter, const std::filesystem::path &path, std::uint8_t *data,
                 const std::string &inputFormat, std::size_t width, std::size_t height);
std::vector<std::uint8_t> makePreview(const std::vector<std::uint8_t> &input, const std::string &format,
                                      std::size_t width, std::size_t height, std::size_t scale, std::size_t border);

}  // namespace vnp
