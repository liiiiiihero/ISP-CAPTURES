#include "metadata.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace q6a {
namespace {
std::string escape(const std::string& value)
{
    std::string result;
    for (const char c : value) {
        if (c == '\\' || c == '"') result.push_back('\\');
        result.push_back(c);
    }
    return result;
}
}  // namespace
void write_metadata_json(const std::string& directory, const AppConfig& c,
                         const CaptureFormat& f, const SensorTiming& timing,
                         const std::vector<FrameMetadata>& frames)
{
    const auto path = std::filesystem::path(directory) / "capture.json";
    std::ofstream output(path);
    if (!output) throw std::runtime_error("open metadata failed: " + path.string());
    output << "{\n  \"sensor\": \"" << escape(c.sensor) << "\",\n"
           << "  \"width\": " << f.width << ",\n  \"height\": " << f.height
           << ",\n  \"stride\": " << f.bytes_per_line << ",\n  \"sizeimage\": " << f.size_image
           << ",\n  \"pixel_format\": \"pGAA\",\n  \"sensor_code\": \""
           << escape(c.sensor_code) << "\",\n  \"exposure\": " << c.exposure
           << ",\n  \"analogue_gain\": " << c.analogue_gain
           << ",\n  \"frame_rate_requested_num\": " << c.frame_rate_num
           << ",\n  \"frame_rate_requested_den\": " << c.frame_rate_den
           << ",\n  \"frame_rate_actual\": " << timing.actual_frame_rate
           << ",\n  \"pixel_rate\": " << timing.pixel_rate
           << ",\n  \"horizontal_blanking\": " << timing.horizontal_blanking
           << ",\n  \"vertical_blanking\": " << timing.vertical_blanking
           << ",\n  \"frame_length_lines\": " << timing.frame_length_lines
           << ",\n  \"line_time_us\": " << timing.line_time_us
           << ",\n  \"exposure_time_us\": " << timing.exposure_time_us
           << ",\n  \"horizontal_flip\": "
           << (timing.horizontal_flip ? "true" : "false")
           << ",\n  \"vertical_flip\": "
           << (timing.vertical_flip ? "true" : "false")
           << ",\n  \"bayer_pattern\": \""
           << timing.bayer_pattern
           << "\""
           << ",\n  \"frames\": [\n";
    for (std::size_t i = 0; i < frames.size(); ++i) 
    {
        const auto& frame = frames[i];
        output << "    {\"frame\": " << frame.frame_number << ", \"sequence\": " << frame.sequence
               << ", \"timestamp_ns\": " << frame.timestamp_ns << ", \"bytes_used\": "
               << frame.bytes_used << ", \"file\": \"" << escape(frame.file) << "\"}"
               << (i + 1 == frames.size() ? "\n" : ",\n");
    }
    output << "  ]\n}\n";
    if (!output) throw std::runtime_error("write metadata failed: " + path.string());
}
}  // namespace q6a
