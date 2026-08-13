#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

#include "isp/types.hpp"

namespace Isp
{

struct CalibrationCaptureResult
{
    std::vector<RawFrame> frames;
    std::uint64_t nonzero_padding_bytes = 0U;
};

CalibrationCaptureResult captureCalibrationFrames(
    std::uint32_t frame_count,
    const std::filesystem::path &raw_directory
);

}  // namespace Isp
