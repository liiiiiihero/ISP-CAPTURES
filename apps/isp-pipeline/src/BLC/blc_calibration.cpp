#include "isp/blc_calibration.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>



namespace Isp
{
    namespace
    {
        using Histogram = std::vector<std::uint64_t>;
        using Histograms = std::array<Histogram, 4>;
        constexpr std::uint16_t kStableMedianRange = 2U;
        Histograms makeHistograms(std::size_t bin_count)
        {
            Histograms histograms{};

            for (Histogram& histogram : histograms)
            {
                histogram.assign(bin_count, 0U);
            }

            return histograms;
        }
        std::uint16_t medianFromHistogram(const Histogram& histogram, std::uint64_t sample_count)
        {
            if (sample_count == 0U)
            {
                throw std::runtime_error("Cannot calculate median without samples");
            }
            const std::uint64_t target = (sample_count - 1U) / 2U;
            std::uint64_t accumulated = 0U;
            for (std::size_t value = 0U; value < histogram.size(); ++value)
            {
                accumulated += histogram[value];
                if (accumulated > target)
                {
                    return static_cast<std::uint16_t>(value);
                }
            }
            throw std::runtime_error("Histogram count does not match sample count");
        }
    }
    Blc_Calibration_Result Calibration_BLC( const std::vector<RawFrame>& dark_frames)
    {
        if (dark_frames.empty())
        {
            throw std::invalid_argument("No dark frames were provided");
        }

        const RawFrame& reference = dark_frames.front();
        const std::size_t reference_pixel_count = reference.width * reference.height;

        if (reference.width == 0U ||
            reference.height == 0U ||
            reference.white_level == 0U ||
            reference.pixels.size() !=
                reference_pixel_count)
        {
            throw std::invalid_argument("The first dark frame is invalid");
        }
        const std::size_t bin_count = static_cast<std::size_t>(reference.white_level) + 1U;
        Histograms total_histograms = makeHistograms(bin_count);
        std::array<std::uint64_t, 4> sample_counts{};
        std::array<long double, 4> sums{};
        std::array<long double, 4> squared_sums{};
        std::array<std::uint16_t, 4>
            frame_median_min{};
        std::array<std::uint16_t, 4>
            frame_median_max{};
        frame_median_min.fill(std::numeric_limits<std::uint16_t>::max());

        for (const RawFrame& frame : dark_frames)
        {
            const std::size_t pixel_count = frame.width * frame.height;
            if (frame.width != reference.width ||
                frame.height != reference.height ||
                frame.white_level !=
                    reference.white_level ||
                frame.pattern != reference.pattern ||
                frame.pixels.size() != pixel_count)
            {
                throw std::invalid_argument("Dark frames have inconsistent metadata");
            }
            Histograms frame_histograms = makeHistograms(bin_count);
            std::array<std::uint64_t, 4>
                frame_sample_counts{};

            for (std::size_t y = 0U; y < frame.height; ++y)
            {
                for (std::size_t x = 0U; x < frame.width; ++x)
                {
                    const std::uint16_t value = frame.at(y, x);
                    if (value > frame.white_level)
                    {
                        throw std::invalid_argument("RAW value exceeds white level");
                    }
                    const CfaSite site = cfaSite(frame.pattern, y, x);
                    const std::size_t channel = siteIndex(site);

                    ++total_histograms[channel][value];
                    ++frame_histograms[channel][value];
                    ++sample_counts[channel];
                    ++frame_sample_counts[channel];

                    const long double numeric_value = static_cast<long double>(value);
                    sums[channel] += numeric_value;
                    squared_sums[channel] += numeric_value * numeric_value;
                }
            }
            for (std::size_t channel = 0U; channel < 4U; ++channel)
            {
                const std::uint16_t frame_median =
                    medianFromHistogram( frame_histograms[channel], frame_sample_counts[channel]);

                frame_median_min[channel] = std::min( frame_median_min[channel], frame_median);

                frame_median_max[channel] = std::max( frame_median_max[channel], frame_median);
            }
        }
        Blc_Calibration_Result result{};
        result.frame_count = dark_frames.size();
        result.stable = true;
        for (std::size_t channel = 0U; channel < 4U; ++channel)
        {
            if (sample_counts[channel] == 0U)
            {
                throw std::runtime_error("A CFA channel contains no samples");
            }
            Blc_Calibration& statistics = result.Channels[channel];
            statistics.sample_count = sample_counts[channel];
            const long double mean = sums[channel] / static_cast<long double>(sample_counts[channel]);
            statistics.mean = static_cast<double>(mean);
            const long double mean_of_squares =squared_sums[channel] / static_cast<long double>(sample_counts[channel]);
            const long double variance =std::max(0.0L, mean_of_squares - mean * mean);
            statistics.standard_deviation = std::sqrt(static_cast<double>(variance));
            statistics.median = medianFromHistogram(total_histograms[channel],sample_counts[channel]);
            statistics.candidate_leevel = static_cast<float>(statistics.median);
            statistics.frame_median_min = frame_median_min[channel];
            statistics.frame_median_max = frame_median_max[channel];
            const std::uint16_t frame_range = statistics.frame_median_max - statistics.frame_median_min;

            if (frame_range > kStableMedianRange)
            {
                result.stable = false;
            }
        }

        return result;
    }

}

