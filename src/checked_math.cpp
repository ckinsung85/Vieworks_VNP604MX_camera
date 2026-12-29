#include "vnp/checked_math.h"

#include <limits>
#include <stdexcept>

namespace vnp {

std::size_t checkedAdd(std::size_t a, std::size_t b) {
    if (b > std::numeric_limits<std::size_t>::max() - a) throw std::overflow_error("size_t addition overflow");
    return a + b;
}

std::size_t checkedMultiply(std::size_t a, std::size_t b) {
    if (a != 0 && b > std::numeric_limits<std::size_t>::max() / a) throw std::overflow_error("size_t multiplication overflow");
    return a * b;
}

std::size_t checkedImageBytes(std::size_t width, std::size_t height, std::size_t channels) {
    return checkedMultiply(checkedMultiply(width, height), channels);
}

std::size_t checkedPreviewDimension(std::size_t size, std::size_t scale) {
    if (scale == 0) throw std::invalid_argument("Preview scale must be positive");
    return checkedAdd(size, scale - 1) / scale;
}

}  // namespace vnp
