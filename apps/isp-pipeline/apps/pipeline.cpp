#include "isp/config.hpp"
#include "app_config.hpp"
#include "capture_session.hpp"
#include "isp/pipeline.hpp"

#include <exception>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <cstdint>

#ifndef CAPTURE_ISP_CONFIG_DIR
#error "CAPTURE_ISP_CONFIG_DIR must be defined by CMake"
#endif

int main(int argc,char *argv[])
{ 
    if(argc!=2)
    {
        std::cerr<< "Usage: "<<argv[0]<< " <storage_path>\n";
        return 2;
    }
    try
    {
        const std::filesystem::path config_direction = CAPTURE_ISP_CONFIG_DIR;
        const std::filesystem::path capture_config_path  = config_direction / "imx415-raw.conf";
        const std::filesystem::path isp_config_path = config_direction / "imx415_learning.conf";
        const std::filesystem::path storage_path = argv[1];
        const std::filesystem::path raw_output_path = storage_path / "raw";
        const std::filesystem::path isp_output_path = storage_path / "isp";
        q6a::AppConfig capture_config = q6a::load_config(capture_config_path.string());
        capture_config.output_directory = raw_output_path.string();
        Isp::IspConfig isp_config = Isp::loadConfig(isp_config_path.string());
        if (capture_config.horizontal_flip != capture_config.vertical_flip)
        {
            throw std::runtime_error(
                "horizontal_flip and vertical_flip "
                "must both be 0 or both be 1"
            );
        }
        const q6a::CaptureResult capture_result = q6a::run_capture(capture_config);
        if (capture_result.timing.horizontal_flip != capture_result.timing.vertical_flip)
        {
            throw std::runtime_error(
                "Driver returned an unsupported one-axis flip state"
            );
        }
        const std::uint64_t expected_raw_bytes = static_cast<std::uint64_t>(isp_config.raw.height) * static_cast<std::uint64_t>(isp_config.raw.stride);
        if(capture_result.format.height != isp_config.raw.height ||
            capture_result.format.width != isp_config.raw.width ||
            capture_result.format.bytes_per_line != isp_config.raw.stride ||
            capture_result.format.size_image != expected_raw_bytes)
        {
            throw std::runtime_error("capture format does not match the isp format");
        }
        for(const q6a::FrameMetadata &frame : capture_result.frames )
        {
            if (frame.bytes_used != expected_raw_bytes)
            {
                throw std::runtime_error(
                    "Captured RAW byte count " +
                    std::to_string(frame.bytes_used) +
                    " does not match ISP expected byte count " +
                    std::to_string(expected_raw_bytes)
                );
            }
            const std::filesystem::path raw_path = frame.file;
            const std::filesystem::path frame_output_path = isp_output_path / raw_path.stem();

            Isp::RunIspPipeline(raw_path,isp_config,frame_output_path);
        }
        std::cout
            << "Capture and ISP completed: "
            << storage_path
            << '\n';

        return 0;
    }
    catch(const std::exception &error)
    {
        std::cerr<< "Error: " << error.what() << '\n';
        return 1;

    }
}
