#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "isp/types.hpp"

namespace Isp {

struct Dpc_Calibration_Result
{
    std::size_t frame_count = 0;
    std::uint64_t sample_count = 0;
    double mean_residual = 0.0;
    double standard_deviation = 0.0;
    std::uint16_t median_residual = 0;
    std::uint16_t maximum_residual = 0;
    float candidate_threshold = 1.0F;
    std::uint64_t candidate_count = 0;
};

Dpc_Calibration_Result Calibration_DPC(
    const std::vector<RawFrame> &blc_frames
);

}  // namespace Isp
