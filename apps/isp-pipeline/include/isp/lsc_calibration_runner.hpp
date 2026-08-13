#pragma once

#include <cstdint>
#include <filesystem>
#include "isp/calibration_capture.hpp"

namespace Isp
{
    
void runLscCalibrationFromFrames(
    const CalibrationCaptureResult &capture,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory,
    const std::filesystem::path &blc_iq_file,
    const std::filesystem::path &dpc_iq_file
);
void runLscCalibration(
    std::uint32_t frame_count,
    const std::filesystem::path &raw_directory,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory,
    const std::filesystem::path &blc_iq_file,
    const std::filesystem::path &dpc_iq_file
);

}  // namespace Isp