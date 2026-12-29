#pragma once

#include "vnp/config.h"

#include <QStringList>

namespace vnp {

QStringList acquisitionArguments(const Config &config, bool pixelShift);

}  // namespace vnp
