#pragma once

#include <cstddef>
#include <cstdint>

namespace vnp {

struct ImageRect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

ImageRect clampRect(ImageRect rect, std::size_t imageWidth, std::size_t imageHeight);
double focusScore(const std::uint8_t *data, std::size_t width, std::size_t height, std::size_t channels,
                  std::size_t rowStride, ImageRect rect);

}  // namespace vnp
