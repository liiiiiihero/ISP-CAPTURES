#include "capture_session.hpp"

#include "media_graph.hpp"
#include "metadata.hpp"
#include "raw_writer.hpp"
#include "v4l2_device.hpp"

#include <filesystem>
#include <iostream>
#include <linux/videodev2.h>
#include <vector>

#include <utility>

namespace q6a {
    CaptureResult run_capture(const AppConfig& c)
    {
        std::filesystem::create_directories(c.output_directory);
        configure_media_links(c);
        configure_subdev_formats(c);
        const SensorTiming timing = configure_sensor_timing(c);
        V4L2Capture capture(c);
        capture.start();
        std::vector<FrameMetadata> records;
        records.reserve(c.capture_count);
        const uint32_t total = c.skip_frames + c.capture_count;
        for (uint32_t n = 0; n < total; ++n) 
        {
            CapturedFrame frame;
            capture.dequeue(frame);
            if (n >= c.skip_frames) 
            {
                const uint32_t number = n - c.skip_frames;
                const auto path = make_frame_path(c.output_directory, c.sensor, number);
                write_raw_file(path, frame.data, frame.bytes_used);
                records.push_back({number, frame.sequence, frame.timestamp_ns, frame.bytes_used, path});
            }
            capture.requeue(frame.buffer_index);
        }
        capture.stop();

        const CaptureFormat format = capture.format();

        write_metadata_json(c.output_directory, c, capture.format(), timing, records);
        std::cout << "captured=" << records.size() << " frame_bytes=" << capture.format().size_image
                << " fps=" << timing.actual_frame_rate
                << " exposure_us=" << timing.exposure_time_us
                << " output=" << c.output_directory << '\n';
                
        return CaptureResult{format,timing,std::move(records)};
        
    }
}  // namespace q6a
