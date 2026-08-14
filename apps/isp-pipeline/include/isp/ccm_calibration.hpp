#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "isp/types.hpp"

namespace Isp
{

struct CcmPatch
{
    std::size_t x = 0U;
    std::size_t y = 0U;
    std::size_t width = 0U;
    std::size_t height = 0U;
    RgbPixel reference_linear{};
};

struct Ccm_Calibration_Result
{
    std::size_t frame_count = 0U;
    std::size_t patch_count = 0U;
    std::array<float, 9> matrix{
        1.0F, 0.0F, 0.0F,
        0.0F, 1.0F, 0.0F,
        0.0F, 0.0F, 1.0F,
    };
    double rms_error = 0.0;
};

std::vector<CcmPatch> makeDefaultCcmPatches(
    std::size_t width,
    std::size_t height
);

Ccm_Calibration_Result Calibration_CCM(
    const std::vector<RgbFrame> &rgb_frames,
    const std::vector<CcmPatch> &patches
);

}  // namespace Isp
