#include "isp/statistics.hpp"

#include <algorithm>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace Isp {

RawStats analyzeRaw(const RawFrame &frame)
{
    if (frame.pixels.empty()) {
        throw std::runtime_error("Cannot analyse an empty RAW frame");
    }

    RawStats stats;
    stats.minimum = std::numeric_limits<std::uint16_t>::max();
    stats.histogram.assign(static_cast<std::size_t>(frame.white_level) + 1U, 0U);

    std::uint64_t total = 0;
    std::array<std::uint64_t, 4> channel_totals{};
    for (ChannelStats &channel : stats.channels) {
        channel.minimum = std::numeric_limits<std::uint16_t>::max();
    }

    for (std::size_t y = 0; y < frame.height; ++y) {
        for (std::size_t x = 0; x < frame.width; ++x) {
            const std::uint16_t value = frame.at(y, x);
            stats.minimum = std::min(stats.minimum, value);
            stats.maximum = std::max(stats.maximum, value);
            total += value;
            if (value < stats.histogram.size()) {
                ++stats.histogram[value];
            }

            const std::size_t index = siteIndex(cfaSite(frame.pattern, y, x));
            ChannelStats &channel = stats.channels[index];
            channel.minimum = std::min(channel.minimum, value);
            channel.maximum = std::max(channel.maximum, value);
            ++channel.count;
            channel_totals[index] += value;
        }
    }

    stats.mean = static_cast<double>(total) / static_cast<double>(frame.pixels.size());
    for (std::size_t index = 0; index < stats.channels.size(); ++index) {
        ChannelStats &channel = stats.channels[index];
        channel.mean = static_cast<double>(channel_totals[index]) /
                       static_cast<double>(channel.count);
    }
    return stats;
}

void writeHistogramCsv(const std::filesystem::path &path, const RawStats &stats)
{
    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("Failed to create histogram: " + path.string());
    }

    output << "value,count\n";
    for (std::size_t value = 0; value < stats.histogram.size(); ++value) {
        output << value << ',' << stats.histogram[value] << '\n';
    }
}

}  // namespace isp
