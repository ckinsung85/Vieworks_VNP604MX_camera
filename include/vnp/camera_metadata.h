#pragma once

#include "vnp/camera.h"

#include <ostream>

namespace vnp {

void writeCommonCameraMetadata(std::ostream &out, Camera &camera, const Config &config);

}  // namespace vnp
