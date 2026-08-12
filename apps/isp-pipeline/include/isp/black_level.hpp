#pragma once

#include "isp/config.hpp"
#include "isp/types.hpp"

namespace Isp {

RawFrame applyBlackLevel(const RawFrame &input, const BlackLevelConfig &config);
std::uint16_t correctBlackLevelSample(std::uint16_t value, float black_level,std::uint16_t white_level);

}  // namespace isp
