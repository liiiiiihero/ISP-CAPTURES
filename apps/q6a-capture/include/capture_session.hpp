#pragma once

#include "app_config.hpp"

#include "metadata.hpp"
#include "v4l2_device.hpp"
#include <vector>

namespace q6a {

struct CaptureResult
{
    CaptureFormat format;
    SensorTiming timing;
    std::vector<FrameMetadata> frames;
    
};



CaptureResult run_capture(const AppConfig& config);

}  // namespace q6a
