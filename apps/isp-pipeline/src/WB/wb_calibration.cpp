#include "isp/wb_calibration.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace Isp
{
namespace
{

constexpr double kStableMeanRange = 4.0;

}  // namespace

std::vector<WbRegion> makeDefaultWbColorCheckerRegions(
    std::size_t width,
    std::size_t height
)
{
    if (width < 60U || height < 40U)
    {
        throw std::invalid_argument(
            "RAW frame is too small for the default WB color-chart layout"
        );
    }

    const std::size_t chart_x = width / 10U;
    const std::size_t chart_y = height / 4U;
    const std::size_t chart_width = width * 8U / 10U;
    const std::size_t chart_height = height / 2U;
    const std::size_t cell_width = chart_width / 6U;
    const std::size_t cell_height = chart_height / 4U;
    const std::size_t roi_width =
        std::max<std::size_t>(1U, cell_width * 3U / 5U);
    const std::size_t roi_height =
        std::max<std::size_t>(1U, cell_height * 3U / 5U);

    std::vector<WbRegion> regions;
    regions.reserve(6U);

    // The last row of the default 6x4 chart layout is the neutral gray row.
    const std::size_t neutral_row = 3U;
    for (std::size_t column = 0U; column < 6U; ++column)
    {
        regions.push_back(WbRegion{
            chart_x + column * cell_width + (cell_width - roi_width) / 2U,
            chart_y + neutral_row * cell_height +
                (cell_height - roi_height) / 2U,
            roi_width,
            roi_height
        });
    }

    return regions;
}

Wb_Calibration_Result Calibration_WB(
    const std::vector<RawFrame> &gray_frames,
    const std::vector<WbRegion> &regions
)
{
    if (gray_frames.empty())
    {
        throw std::invalid_argument(
            "No gray-card frames were provided"
        );
    }

    const RawFrame &reference = gray_frames.front();
    if (reference.width == 0U ||
        reference.height == 0U ||
        reference.white_level == 0U ||
        reference.pixels.size() != reference.width * reference.height)
    {
        throw std::invalid_argument(
            "The first WB frame is invalid"
        );
    }

    for (const WbRegion &region : regions)
    {
        if (region.width == 0U || region.height == 0U ||
            region.x + region.width > reference.width ||
            region.y + region.height > reference.height)
        {
            throw std::invalid_argument(
                "WB neutral region is outside the RAW frame"
            );
        }
    }

    std::array<long double, 4> total_sums{};
    std::array<std::uint64_t, 4> total_counts{};
    std::array<double, 4> frame_mean_min{};
    std::array<double, 4> frame_mean_max{};
    frame_mean_min.fill(std::numeric_limits<double>::max());
    frame_mean_max.fill(std::numeric_limits<double>::lowest());

    for (const RawFrame &frame : gray_frames)
    {
        if (frame.width != reference.width ||
            frame.height != reference.height ||
            frame.white_level != reference.white_level ||
            frame.pattern != reference.pattern ||
            frame.pixels.size() != frame.width * frame.height)
        {
            throw std::invalid_argument(
                "WB frames have inconsistent metadata"
            );
        }

        std::array<long double, 4> frame_sums{};
        std::array<std::uint64_t, 4> frame_counts{};

        const auto accumulate_sample = [&](std::size_t y, std::size_t x) {
            const std::size_t channel = siteIndex(
                cfaSite(frame.pattern, y, x)
            );
            const std::uint16_t value = frame.at(y, x);
            if (value > frame.white_level)
            {
                throw std::invalid_argument(
                    "WB RAW value exceeds white level"
                );
            }

            frame_sums[channel] += value;
            ++frame_counts[channel];
            total_sums[channel] += value;
            ++total_counts[channel];
        };

        if (regions.empty())
        {
            for (std::size_t y = 0U; y < frame.height; ++y)
            {
                for (std::size_t x = 0U; x < frame.width; ++x)
                {
                    accumulate_sample(y, x);
                }
            }
        }
        else
        {
            for (const WbRegion &region : regions)
            {
                for (std::size_t y = region.y;
                     y < region.y + region.height;
                     ++y)
                {
                    for (std::size_t x = region.x;
                         x < region.x + region.width;
                         ++x)
                    {
                        accumulate_sample(y, x);
                    }
                }
            }
        }

        for (std::size_t channel = 0U; channel < 4U; ++channel)
        {
            if (frame_counts[channel] == 0U)
            {
                throw std::runtime_error(
                    "A CFA channel contains no WB samples"
                );
            }

            const double frame_mean = static_cast<double>(
                frame_sums[channel] /
                static_cast<long double>(frame_counts[channel])
            );
            frame_mean_min[channel] = std::min(
                frame_mean_min[channel],
                frame_mean
            );
            frame_mean_max[channel] = std::max(
                frame_mean_max[channel],
                frame_mean
            );
        }
    }

    Wb_Calibration_Result result{};
    result.frame_count = gray_frames.size();
    result.stable = true;

    std::array<double, 4> means{};
    for (std::size_t channel = 0U; channel < 4U; ++channel)
    {
        if (total_counts[channel] == 0U)
        {
            throw std::runtime_error(
                "A CFA channel contains no WB samples"
            );
        }

        means[channel] = static_cast<double>(
            total_sums[channel] /
            static_cast<long double>(total_counts[channel])
        );

        Wb_Calibration &statistics = result.Channels[channel];
        statistics.sample_count = total_counts[channel];
        statistics.mean = means[channel];
        statistics.frame_mean_min = frame_mean_min[channel];
        statistics.frame_mean_max = frame_mean_max[channel];

        if (frame_mean_max[channel] - frame_mean_min[channel] >
            kStableMeanRange)
        {
            result.stable = false;
        }
    }

    const double green_reference =
        (means[siteIndex(CfaSite::Gr)] +
         means[siteIndex(CfaSite::Gb)]) * 0.5;

    if (green_reference <= 0.0)
    {
        throw std::runtime_error(
            "WB green reference is not positive"
        );
    }

    for (const CfaSite site : {
            CfaSite::R,
            CfaSite::Gr,
            CfaSite::Gb,
            CfaSite::B,
        })
    {
        const std::size_t channel = siteIndex(site);
        if (means[channel] <= 0.0)
        {
            throw std::runtime_error(
                "WB channel mean is not positive"
            );
        }

        const double gain = green_reference / means[channel];
        if (!std::isfinite(gain) || gain <= 0.0)
        {
            throw std::runtime_error(
                "WB gain is not finite and positive"
            );
        }
        result.Channels[channel].gain = static_cast<float>(gain);
    }

    return result;
}

Wb_Calibration_Result Calibration_WB(
    const std::vector<RawFrame> &gray_frames
)
{
    return Calibration_WB(gray_frames, {});
}

}  // namespace Isp
