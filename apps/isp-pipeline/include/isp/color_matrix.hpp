#pragma once

#include "isp/config.hpp"
#include "isp/types.hpp"

namespace Isp {

RgbFrame applyColorMatrix(const RgbFrame &input, const ColorMatrixConfig &config);

}  // namespace isp
