#pragma once

#include "isp/config.hpp"
#include "isp/types.hpp"

namespace Isp {

RawFrame applyWhiteBalance(const RawFrame &input, const WhiteBalanceConfig &config);

}  // namespace isp
