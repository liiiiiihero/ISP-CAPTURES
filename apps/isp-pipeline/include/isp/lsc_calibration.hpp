#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "isp/types.hpp"

namespace Isp
{

struct Lsc_Calibration
{
    std::uint64_t sample_count = 0;
    std::uint64_t center_sample_count = 0;
    double center_mean = 0.0;
    double mean_signal = 0.0;
    double standard_deviation = 0.0;
    float candidate_strength = 0.0F;
};

struct Lsc_Calibration_Result
{
    std::size_t frame_count = 0;
    std::array<Lsc_Calibration, 4> Channels{};
};

Lsc_Calibration_Result Calibration_LSC( const std::vector<RawFrame> &flat_frames);

}  // namespace Isp