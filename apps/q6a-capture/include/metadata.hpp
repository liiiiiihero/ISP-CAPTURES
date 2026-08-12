#pragma once

#include "app_config.hpp"
#include "v4l2_device.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace q6a {

struct FrameMetadata {
    uint32_t frame_number = 0;
    uint32_t sequence = 0;
    uint64_t timestamp_ns = 0;
    uint64_t bytes_used = 0;
    std::string file;
};

void write_metadata_json(const std::string& directory,
                         const AppConfig& config,
                         const CaptureFormat& format,
                         const SensorTiming& timing,
                         const std::vector<FrameMetadata>& frames);

}  // namespace q6a
