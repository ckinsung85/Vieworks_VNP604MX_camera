#pragma once

#include <cstddef>

namespace vnp {

std::size_t checkedAdd(std::size_t a, std::size_t b);
std::size_t checkedMultiply(std::size_t a, std::size_t b);
std::size_t checkedImageBytes(std::size_t width, std::size_t height, std::size_t channels);
std::size_t checkedPreviewDimension(std::size_t size, std::size_t scale);

}  // namespace vnp
