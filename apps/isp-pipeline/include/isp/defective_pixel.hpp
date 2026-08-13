#pragma once

#include "isp/config.hpp"
#include "isp/types.hpp"

namespace Isp {

    float defectivePixelNeighbourMedian(
        const RawFrame &input,
        std::size_t y,
        std::size_t x
    );

    float defectivePixelResidual(
        const RawFrame &input,
        std::size_t y,
        std::size_t x
    );

    RawFrame correctDefectivePixels(
        const RawFrame &input,
        const DefectivePixelConfig &config
    );

}  // namespace isp
