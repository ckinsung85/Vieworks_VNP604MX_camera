#include "vnp/focus_metric.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace vnp {
namespace {

int boundedCoordinate(long long value) {
    return static_cast<int>(std::max(0LL, std::min(value, static_cast<long long>(std::numeric_limits<int>::max()))));
}

}  // namespace

ImageRect clampRect(ImageRect rect, std::size_t imageWidth, std::size_t imageHeight) {
    const long long left = std::max(0LL, static_cast<long long>(rect.x));
    const long long top = std::max(0LL, static_cast<long long>(rect.y));
    const long long right = std::min(static_cast<long long>(imageWidth),
                                     static_cast<long long>(rect.x) + std::max(0, rect.width));
    const long long bottom = std::min(static_cast<long long>(imageHeight),
                                      static_cast<long long>(rect.y) + std::max(0, rect.height));
    if (right <= left || bottom <= top) return {boundedCoordinate(left), boundedCoordinate(top), 0, 0};
    return {boundedCoordinate(left), boundedCoordinate(top), boundedCoordinate(right - left),
            boundedCoordinate(bottom - top)};
}

double focusScore(const std::uint8_t *data, std::size_t width, std::size_t height, std::size_t channels,
                  std::size_t rowStride, ImageRect rect) {
    if (data == nullptr) throw std::invalid_argument("Focus input cannot be null");
    if (channels != 1 && channels != 3) throw std::invalid_argument("Focus input must have one or three channels");
    if (width > std::numeric_limits<std::size_t>::max() / channels || rowStride < width * channels) {
        throw std::invalid_argument("Focus row stride is shorter than one image row");
    }
    rect = clampRect(rect, width, height);
    if (rect.width < 2 || rect.height < 2) return 0.0;

    const auto luminance = [&](int x, int y) {
        const std::uint8_t *pixel = data + static_cast<std::size_t>(y) * rowStride +
                                    static_cast<std::size_t>(x) * channels;
        if (channels == 1) return static_cast<int>(pixel[0]);
        return (77 * pixel[0] + 150 * pixel[1] + 29 * pixel[2] + 128) >> 8;
    };

    long double sum = 0.0;
    std::size_t count = 0;
    for (int y = rect.y; y < rect.y + rect.height - 1; ++y) {
        for (int x = rect.x; x < rect.x + rect.width - 1; ++x) {
            const int center = luminance(x, y);
            const long double horizontal = luminance(x + 1, y) - center;
            const long double vertical = luminance(x, y + 1) - center;
            sum += horizontal * horizontal + vertical * vertical;
            ++count;
        }
    }
    return static_cast<double>(sum / static_cast<long double>(2 * count));
}

}  // namespace vnp
