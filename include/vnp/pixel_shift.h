#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vnp {

struct StagePosition {
    double x;
    double y;
};

class Bayer16ReconstructorBase {
public:
    virtual ~Bayer16ReconstructorBase() = default;
    virtual void addFrame(const std::uint8_t *data, std::size_t size, std::size_t index) = 0;
    virtual const std::uint8_t *bgrData() const = 0;
    virtual std::size_t bgrBytes() const = 0;
    virtual std::size_t outputWidth() const = 0;
    virtual std::size_t outputHeight() const = 0;
};

template <typename Sample>
class BasicBayer16Reconstructor final : public Bayer16ReconstructorBase {
public:
    BasicBayer16Reconstructor(std::size_t width, std::size_t height);
    void addFrame(const std::uint8_t *data, std::size_t size, std::size_t index) override;
    const std::uint8_t *bgrData() const override;
    std::size_t bgrBytes() const override;
    std::size_t outputWidth() const override;
    std::size_t outputHeight() const override;
    const std::vector<Sample> &bgr() const;

private:
    std::size_t width_;
    std::size_t height_;
    std::size_t outputWidth_;
    std::size_t outputHeight_;
    std::vector<Sample> bgr_;
};

using Bayer16Reconstructor = BasicBayer16Reconstructor<std::uint8_t>;
using Bayer16Reconstructor16 = BasicBayer16Reconstructor<std::uint16_t>;

const std::array<StagePosition, 16> &bayer16StagePositions();

}  // namespace vnp
