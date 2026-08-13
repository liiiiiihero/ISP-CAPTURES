#include "isp/calibration_capture.hpp"

#include "app_config.hpp"
#include "capture_session.hpp"
#include "isp/config.hpp"
#include "isp/raw10.hpp"

#include <stdexcept>

#ifndef CAPTURE_ISP_CONFIG_DIR
#error "CAPTURE_ISP_CONFIG_DIR must be defined by CMake"
#endif

namespace Isp
{

    CalibrationCaptureResult captureCalibrationFrames(
        std::uint32_t frame_count,
        const std::filesystem::path &raw_directory
    )
    {
        if (frame_count == 0U)
        {
            throw std::invalid_argument(
                "Calibration frame count must be greater than zero"
            );
        }

        const std::filesystem::path config_directory = CAPTURE_ISP_CONFIG_DIR;
        const std::filesystem::path capture_config_path =
            config_directory / "imx415-raw.conf";
        const std::filesystem::path isp_config_path =
            config_directory / "imx415_learning.conf";

        q6a::AppConfig capture_config =
            q6a::load_config(capture_config_path.string());
        const IspConfig isp_config = loadConfig(isp_config_path);

        capture_config.output_directory = raw_directory.string();
        capture_config.capture_count = frame_count;

        const q6a::CaptureResult capture_result =
            q6a::run_capture(capture_config);

        if (capture_result.frames.size() != frame_count)
        {
            throw std::runtime_error(
                "Captured frame count does not match requested frame count"
            );
        }

        const std::uint64_t expected_raw_bytes =
            static_cast<std::uint64_t>(isp_config.raw.height) *
            static_cast<std::uint64_t>(isp_config.raw.stride);

        if (capture_result.format.height != isp_config.raw.height ||
            capture_result.format.width != isp_config.raw.width ||
            capture_result.format.bytes_per_line != isp_config.raw.stride ||
            capture_result.format.size_image != expected_raw_bytes)
        {
            throw std::runtime_error(
                "Capture format does not match ISP RAW format"
            );
        }

        CalibrationCaptureResult output{};
        output.frames.reserve(capture_result.frames.size());

        for (const q6a::FrameMetadata &metadata : capture_result.frames)
        {
            if (metadata.bytes_used != expected_raw_bytes)
            {
                throw std::runtime_error(
                    "Captured RAW byte count does not match ISP format"
                );
            }

            Raw10UnpackReport unpack_report{};
            output.frames.push_back(
                unpackRaw10(metadata.file, isp_config.raw, unpack_report)
            );
            output.nonzero_padding_bytes +=
                unpack_report.nonzero_padding_bytes;
        }

        return output;
    }

}  // namespace Isp
