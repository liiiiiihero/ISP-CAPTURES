#pragma once

#include "app_config.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace q6a {

    struct CaptureFormat {
        uint32_t width = 0;
        uint32_t height = 0;
        uint32_t bytes_per_line = 0;
        uint32_t size_image = 0;
        uint32_t pixel_format = 0;
        uint32_t num_planes = 0;
    };

    struct CapturedFrame {
        uint32_t buffer_index = 0;
        uint32_t sequence = 0;
        uint64_t timestamp_ns = 0;
        std::size_t bytes_used = 0;
        std::size_t data_offset = 0;
        const std::uint8_t* data = nullptr;
    };

    struct SensorTiming {
        uint64_t pixel_rate = 0;
        uint32_t horizontal_blanking = 0;
        uint32_t vertical_blanking = 0;
        uint32_t frame_length_lines = 0;
        uint32_t exposure_lines = 0;
        uint32_t analogue_gain = 0;
        bool vertical_flip = false;
        bool horizontal_flip = false;
        uint32_t test_pattern = 0;
        std::string bayer_pattern = "GBRG";
        double requested_frame_rate = 0.0;
        double actual_frame_rate = 0.0;
        double line_time_us = 0.0;
        double exposure_time_us = 0.0;
    };

    class V4L2Capture {
    public:
        explicit V4L2Capture(const AppConfig& config);
        V4L2Capture(const V4L2Capture&) = delete;
        V4L2Capture& operator=(const V4L2Capture&) = delete;
        ~V4L2Capture();

        void start();
        void stop();
        bool dequeue(CapturedFrame& frame, int timeout_ms = 2000);
        void requeue(uint32_t buffer_index);

        const CaptureFormat& format() const { return format_; }

    private:
        struct Buffer {
            void* address = nullptr;
            std::size_t length = 0;
        };

        int fd_ = -1;
        bool streaming_ = false;
        std::vector<Buffer> buffers_;
        CaptureFormat format_;
    };

    SensorTiming configure_sensor_timing(const AppConfig& config);
    void configure_subdev_formats(const AppConfig& config);



}  // namespace q6a
