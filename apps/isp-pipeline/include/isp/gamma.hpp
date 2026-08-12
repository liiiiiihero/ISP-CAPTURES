#pragma once

#include "isp/config.hpp"
#include "isp/types.hpp"

namespace Isp {

RgbFrame applyGamma(const RgbFrame &input, const GammaConfig &config);

}  // namespace isp
