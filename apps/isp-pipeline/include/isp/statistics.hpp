#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

#include "isp/types.hpp"

namespace Isp {

struct ChannelStats {
    std::uint16_t minimum = 0;
    std::uint16_t maximum = 0;
    double mean = 0.0;
    std::size_t count = 0;
};

struct RawStats {
    std::uint16_t minimum = 0;
    std::uint16_t maximum = 0;
    double mean = 0.0;
    std::array<ChannelStats, 4> channels{};
    std::vector<std::uint64_t> histogram;
};

struct TemporalChannelStats {
    std::size_t pixel_count = 0;
    double mean_signal = 0.0;
    double variance = 0.0;
    double standard_deviation = 0.0;
};

struct TemporalNoiseStats {
    std::size_t frame_count = 0;
    std::array<TemporalChannelStats, 4> channels{};
};

RawStats analyzeRaw(const RawFrame &frame);
TemporalNoiseStats analyzeTemporalNoise(const std::vector<RawFrame> &frames);
void writeHistogramCsv(const std::filesystem::path &path, const RawStats &stats);

}  // namespace isp
