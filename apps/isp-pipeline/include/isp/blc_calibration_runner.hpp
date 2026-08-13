#pragma once

#include <cstdint>
#include <filesystem>
#include "isp/calibration_capture.hpp"

namespace Isp
{
void runBlcCalibrationFromFrames(
    const CalibrationCaptureResult &capture,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory
);

void runBlcCalibration(
    std::uint32_t frame_count,
    const std::filesystem::path &raw_directory,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory
);

}  // namespace Isp
