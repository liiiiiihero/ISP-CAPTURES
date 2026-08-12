#include "isp/raw10.hpp"

#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace Isp {

RawFrame unpackRaw10(
    const std::filesystem::path &path,
    const RawFormatConfig &format,
    Raw10UnpackReport &report
)
{
    const std::size_t valid_bytes_per_row = format.width * 10U / 8U;
    const std::size_t expected_bytes = format.height * format.stride;

    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input)
    {
        throw std::runtime_error("Failed to open RAW file: " + path.string());
    }

    const std::streamoff file_size = input.tellg();
    if (file_size < 0 || static_cast<std::size_t>(file_size) != expected_bytes) 
    {
        throw std::runtime_error(
            "Unexpected RAW size: got " + std::to_string(file_size) +
            ", expected " + std::to_string(expected_bytes)
        );
    }
    input.seekg(0, std::ios::beg);

    std::vector<std::uint8_t> packed(expected_bytes);
    input.read(
        reinterpret_cast<char *>(packed.data()),
        static_cast<std::streamsize>(packed.size())
    );
    if (input.gcount() != static_cast<std::streamsize>(packed.size())) {
        throw std::runtime_error("Failed to read the complete RAW frame");
    }

    RawFrame output;
    output.width = format.width;
    output.height = format.height;
    output.white_level = format.white_level;
    output.pattern = format.pattern;
    output.pixels.resize(format.width * format.height);

    std::size_t nonzero_padding = 0;
    for (std::size_t y = 0; y < format.height; ++y) {
        const std::uint8_t *row = packed.data() + y * format.stride;
        std::uint16_t *destination = output.pixels.data() + y * format.width;

        for (std::size_t x = 0; x < format.width; x += 4U) {
            const std::size_t source_offset = (x / 4U) * 5U;
            const std::uint16_t b0 = row[source_offset + 0U];
            const std::uint16_t b1 = row[source_offset + 1U];
            const std::uint16_t b2 = row[source_offset + 2U];
            const std::uint16_t b3 = row[source_offset + 3U];
            const std::uint16_t b4 = row[source_offset + 4U];

            destination[x + 0U] = static_cast<std::uint16_t>((b0 << 2U) | ((b4 >> 0U) & 0x03U));
            destination[x + 1U] = static_cast<std::uint16_t>((b1 << 2U) | ((b4 >> 2U) & 0x03U));
            destination[x + 2U] = static_cast<std::uint16_t>((b2 << 2U) | ((b4 >> 4U) & 0x03U));
            destination[x + 3U] = static_cast<std::uint16_t>((b3 << 2U) | ((b4 >> 6U) & 0x03U));
        }

        for (std::size_t offset = valid_bytes_per_row; offset < format.stride; ++offset) {
            if (row[offset] != 0U) {
                ++nonzero_padding;
            }
        }
    }

    report.file_bytes = expected_bytes;
    report.valid_bytes_per_row = valid_bytes_per_row;
    report.padding_bytes_per_row = format.stride - valid_bytes_per_row;
    report.nonzero_padding_bytes = nonzero_padding;
    return output;
}

}  // namespace isp
