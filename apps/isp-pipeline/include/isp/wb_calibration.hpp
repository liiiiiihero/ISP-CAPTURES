#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "isp/types.hpp"

namespace Isp
{

struct Wb_Calibration
{
    std::uint64_t sample_count = 0U;
    double mean = 0.0;
    double frame_mean_min = 0.0;
    double frame_mean_max = 0.0;
    float gain = 1.0F;
};

struct Wb_Calibration_Result
{
    std::size_t frame_count = 0U;
    bool stable = false;
    std::array<Wb_Calibration, 4> Channels{};
};

struct WbRegion
{
    std::size_t x = 0U;
    std::size_t y = 0U;
    std::size_t width = 0U;
    std::size_t height = 0U;
};

std::vector<WbRegion> makeDefaultWbColorCheckerRegions(
    std::size_t width,
    std::size_t height
);

Wb_Calibration_Result Calibration_WB(
    const std::vector<RawFrame> &gray_frames
);

Wb_Calibration_Result Calibration_WB(
    const std::vector<RawFrame> &color_checker_frames,
    const std::vector<WbRegion> &neutral_regions
);

}  // namespace Isp
