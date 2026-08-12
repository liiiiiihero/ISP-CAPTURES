#pragma once

#include "isp/config.hpp"
#include "isp/types.hpp"

namespace Isp {

RawFrame correctDefectivePixels(
    const RawFrame &input,
    const DefectivePixelConfig &config
);

}  // namespace isp
