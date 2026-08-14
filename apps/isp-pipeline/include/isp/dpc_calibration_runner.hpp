#pragma once

#include <cstdint>
#include <filesystem>

#include "isp/calibration_capture.hpp"
namespace Isp
{

void runDpcCalibrationFromFrames(
    const CalibrationCaptureResult &capture,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory,
    const std::filesystem::path &preview_directory,
    const std::filesystem::path &blc_iq_file
);

void runDpcCalibration(std::uint32_t frame_out, 
        const std::filesystem::path &raw_directory,
        const std::filesystem::path &iq_directory,
        const std::filesystem::path &report_directory,
        const std::filesystem::path &preview_directory,
        const std::filesystem::path &blc__iq_file);

}
