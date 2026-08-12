#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "isp/types.hpp"

namespace Isp
{
    struct Blc_Calibration
    {
        std::uint64_t sample_count = 0;
        float candidate_leevel = 0.0F;
        double mean = 0.0;
        double standard_deviation = 0.0;
        std::uint16_t median = 0;
        std::uint16_t frame_median_min = 0;
        std::uint16_t frame_median_max = 0; 

    };
    struct Blc_Calibration_Result
    {
        std::size_t frame_count = 0;
        std::array<Blc_Calibration,4> Channels{};
        bool stable = false;
    };

    Blc_Calibration_Result Calibration_BLC(const std::vector<RawFrame>& dark_frames);
    
    

}