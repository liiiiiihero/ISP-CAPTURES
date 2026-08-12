#include "raw_writer.hpp"

#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <filesystem>

namespace q6a {
std::string make_frame_path(const std::string& directory, const std::string& sensor, uint32_t number)
{
    char name[128];
    std::snprintf(name, sizeof(name), "%s-%06u.raw", sensor.c_str(), number);
    return (std::filesystem::path(directory) / name).string();
}
void write_raw_file(const std::string& path, const std::uint8_t* data, std::size_t size)
{
    std::ofstream output(path, std::ios::binary);
    if (!output) throw std::runtime_error("open output failed: " + path);
    output.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(size));
    if (!output) throw std::runtime_error("write output failed: " + path);
}
}  // namespace q6a
