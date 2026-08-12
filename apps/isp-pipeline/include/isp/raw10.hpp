#pragma once

#include <cstddef>
#include <filesystem>

#include "isp/config.hpp"
#include "isp/types.hpp"

namespace Isp {

struct Raw10UnpackReport {
    std::size_t file_bytes = 0;
    std::size_t valid_bytes_per_row = 0;
    std::size_t padding_bytes_per_row = 0;
    std::size_t nonzero_padding_bytes = 0;
};

RawFrame unpackRaw10(
    const std::filesystem::path &path,
    const RawFormatConfig &format,
    Raw10UnpackReport &report
);

}  // namespace isp
