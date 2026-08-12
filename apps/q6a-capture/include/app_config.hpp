#pragma once

#include <cstdint>
#include <string>

namespace q6a {

    struct AppConfig 
    {
        std::string sensor;
        std::string sensor_entity;
        std::string sensor_subdev;
        std::string csiphy_subdev;
        std::string csid_subdev;
        std::string vfe_subdev;

        std::string media_device;  
        std::string video_device;
        std::string csiphy_entity;
        std::string csid_entity;
        std::string vfe_entity;

        uint32_t sensor_source_pad = 0;
        uint32_t csiphy_sink_pad = 0;
        uint32_t csiphy_source_pad = 1;
        uint32_t csid_sink_pad = 0;
        uint32_t csid_source_pad = 1;
        uint32_t vfe_sink_pad = 0;

        uint32_t width = 0;
        uint32_t height = 0;
        std::string sensor_code;
        std::string raw_format;
        std::string video_format;

        std::string timing_mode = "frame_rate";
        uint32_t frame_rate_num = 0;
        uint32_t frame_rate_den = 0;
        uint32_t horizontal_blanking = 0;
        uint32_t vertical_blanking = 0;

        uint32_t exposure = 0;
        uint32_t analogue_gain = 0;
        bool horizontal_flip = false;
        bool vertical_flip = false;
        uint32_t test_pattern = 0;

        uint32_t buffer_count = 4;
        uint32_t skip_frames = 0;
        uint32_t capture_count = 1;
        std::string output_directory;

    };

    AppConfig load_config(const std::string& path);
    void validate_config(const AppConfig& config);

}  // namespace q6a
