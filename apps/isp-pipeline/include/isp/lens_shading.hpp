#pragma once

#include "isp/config.hpp"
#include "isp/types.hpp"

namespace Isp {

RawFrame applyLensShading(const RawFrame &input, const LensShadingConfig &config);

}  // namespace isp
