#pragma once

#include "isp/types.hpp"

namespace Isp {

RgbFrame demosaicBilinear(const RawFrame &input);

}  // namespace isp
