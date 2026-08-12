#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace q6a {

std::string make_frame_path(const std::string& directory,
                            const std::string& sensor,
                            uint32_t frame_number);

void write_raw_file(const std::string& path,
                    const std::uint8_t* data,
                    std::size_t size);

}  // namespace q6a
