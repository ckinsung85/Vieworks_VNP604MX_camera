#include "vnp/pixel_shift.h"

#include "vnp/checked_math.h"

#include <limits>
#include <stdexcept>

namespace vnp {
namespace {

template <typename Sample>
Sample readSample(const std::uint8_t *data, std::size_t index) {
    if constexpr (sizeof(Sample) == 1) {
        return data[index];
    } else {
        return static_cast<Sample>(static_cast<std::uint16_t>(data[index * 2]) |
                                   (static_cast<std::uint16_t>(data[index * 2 + 1]) << 8));
    }
}

}  // namespace

template <typename Sample>
BasicBayer16Reconstructor<Sample>::BasicBayer16Reconstructor(std::size_t width, std::size_t height)
    : width_(width), height_(height), outputWidth_(checkedMultiply(width, 2)), outputHeight_(checkedMultiply(height, 2)) {
    if (width == 0 || height == 0 || width % 2 != 0 || height % 2 != 0) {
        throw std::invalid_argument("Bayer16Frame input dimensions must be positive and even");
    }
    const std::size_t outputBytes = checkedImageBytes(outputWidth_, outputHeight_, 3 * sizeof(Sample));
    if (outputBytes > bgr_.max_size()) throw std::overflow_error("Bayer16Frame output exceeds vector capacity");
    bgr_.assign(outputBytes / sizeof(Sample), 0);
}

template <typename Sample>
void BasicBayer16Reconstructor<Sample>::addFrame(const std::uint8_t *data, std::size_t size, std::size_t index) {
    if (data == nullptr) throw std::invalid_argument("Bayer16Frame input pointer is null");
    if (size != checkedMultiply(checkedMultiply(width_, height_), sizeof(Sample))) {
        throw std::invalid_argument("Bayer16Frame input byte count mismatch");
    }
    if (index >= 16) throw std::out_of_range("Bayer16Frame index must be 0..15");

    const std::size_t color = index % 4;
    const std::size_t group = index / 4;
    const std::size_t hOffset = 1 - group % 2;
    const std::size_t vOffset = group / 2;
    const std::size_t hBufLen = width_ * 2;

    for (std::size_t j = color / 2; j < height_; j += 2) {
        const std::size_t vPos = j * hBufLen * 2 + hBufLen * vOffset;
        for (std::size_t i = (color + 1) % 2 + 1; i < width_; i += 2) {
            const std::size_t source = (i - (color + 1) % 2) + (j - color / 2) * width_;
            bgr_[(i * 2 + vPos + hOffset) * 3 + 1] = readSample<Sample>(data, source);
        }
    }
    for (std::size_t j = color / 2; j < height_; j += 2) {
        const std::size_t vPos = j * hBufLen * 2 + hBufLen * vOffset;
        for (std::size_t i = (color + 1) % 2; i < width_; i += 2) {
            const std::size_t source = (i - (color + 1) % 2) + (j - color / 2) * width_;
            bgr_[(i * 2 + vPos + hOffset) * 3 + 2] = readSample<Sample>(data, source);
        }
    }
    for (std::size_t j = color / 2 + 1; j < height_; j += 2) {
        const std::size_t vPos = j * hBufLen * 2 + hBufLen * vOffset;
        for (std::size_t i = (color + 1) % 2 + 1; i < width_; i += 2) {
            const std::size_t source = (i - (color + 1) % 2) + (j - color / 2) * width_;
            bgr_[(i * 2 + vPos + hOffset) * 3] = readSample<Sample>(data, source);
        }
    }
}

template <typename Sample>
const std::uint8_t *BasicBayer16Reconstructor<Sample>::bgrData() const {
    return reinterpret_cast<const std::uint8_t *>(bgr_.data());
}

template <typename Sample>
std::size_t BasicBayer16Reconstructor<Sample>::bgrBytes() const {
    return bgr_.size() * sizeof(Sample);
}

template <typename Sample>
std::size_t BasicBayer16Reconstructor<Sample>::outputWidth() const {
    return outputWidth_;
}

template <typename Sample>
std::size_t BasicBayer16Reconstructor<Sample>::outputHeight() const {
    return outputHeight_;
}

template <typename Sample>
const std::vector<Sample> &BasicBayer16Reconstructor<Sample>::bgr() const {
    return bgr_;
}

template class BasicBayer16Reconstructor<std::uint8_t>;
template class BasicBayer16Reconstructor<std::uint16_t>;

const std::array<StagePosition, 16> &bayer16StagePositions() {
    static const std::array<StagePosition, 16> positions = {{
        {0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}, {1.0, 1.0},
        {0.5, 0.0}, {1.5, 0.0}, {0.5, 1.0}, {1.5, 1.0},
        {0.0, 0.5}, {1.0, 0.5}, {0.0, 1.5}, {1.0, 1.5},
        {0.5, 0.5}, {1.5, 0.5}, {0.5, 1.5}, {1.5, 1.5},
    }};
    return positions;
}

}  // namespace vnp
