#include "diagnostics.hpp"

#include "media_graph.hpp"
#include "v4l2_device.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace q6a {
    void run_diagnostics(const AppConfig& c)
    {
        if (!std::filesystem::exists(c.media_device) ||
            !std::filesystem::exists(c.sensor_subdev) ||
            !std::filesystem::exists(c.csiphy_subdev) ||
            !std::filesystem::exists(c.csid_subdev) ||
            !std::filesystem::exists(c.vfe_subdev) ||
            !std::filesystem::exists(c.video_device))
        throw std::runtime_error("one or more configured device nodes do not exist");
        configure_media_links(c);
        configure_subdev_formats(c);
        const SensorTiming timing = configure_sensor_timing(c);
        V4L2Capture capture(c);
        const auto& f = capture.format();
        std::cout << "devices=ok format=" << f.width << 'x' << f.height
                  << " stride=" << f.bytes_per_line << " sizeimage=" << f.size_image
                  << " fps=" << timing.actual_frame_rate
                  << " exposure_us=" << timing.exposure_time_us << '\n';
    }
}  // namespace q6a
