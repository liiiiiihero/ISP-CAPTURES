#include "isp/dpc_calibration.hpp"

#include "isp/defective_pixel.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace Isp {
namespace {

using Histogram = std::vector<std::uint64_t>;

std::uint16_t percentileFromHistogram(
    const Histogram &histogram,
    std::uint64_t sample_count,
    std::uint32_t percentile_numerator,
    std::uint32_t percentile_denominator
)
{
    if (sample_count == 0U)
    {
        throw std::runtime_error("Cannot calculate a percentile without samples");
    }

    const std::uint64_t target =
        (sample_count - 1U) * percentile_numerator / percentile_denominator;
    std::uint64_t accumulated = 0U;
    for (std::size_t value = 0U; value < histogram.size(); ++value)
    {
        accumulated += histogram[value];
        if (accumulated > target)
        {
            return static_cast<std::uint16_t>(value);
        }
    }

    throw std::runtime_error("DPC residual histogram count is invalid");
}

}  // namespace

Dpc_Calibration_Result Calibration_DPC(
    const std::vector<RawFrame> &blc_frames
)
{
    if (blc_frames.empty())
    {
        throw std::invalid_argument("No BLC-processed frames were provided");
    }

    const RawFrame &reference = blc_frames.front();
    if (reference.width < 5U || reference.height < 5U ||
        reference.white_level == 0U ||
        reference.pixels.size() != reference.width * reference.height)
    {
        throw std::invalid_argument("The first DPC frame is invalid");
    }

    Histogram histogram(static_cast<std::size_t>(reference.white_level) + 1U, 0U);
    long double sum = 0.0L;
    long double squared_sum = 0.0L;
    std::uint16_t maximum_residual = 0U;

    for (const RawFrame &frame : blc_frames)
    {
        if (frame.width != reference.width ||
            frame.height != reference.height ||
            frame.white_level != reference.white_level ||
            frame.pattern != reference.pattern ||
            frame.pixels.size() != frame.width * frame.height)
        {
            throw std::invalid_argument("DPC frames have inconsistent metadata");
        }

        for (std::size_t y = 2U; y + 2U < frame.height; ++y)
        {
            for (std::size_t x = 2U; x + 2U < frame.width; ++x)
            {
                const std::uint16_t residual = static_cast<std::uint16_t>(
                    std::lround(defectivePixelResidual(frame, y, x))
                );
                const std::size_t bin = std::min<std::size_t>(
                    residual,
                    static_cast<std::size_t>(frame.white_level)
                );
                ++histogram[bin];
                sum += static_cast<long double>(residual);
                squared_sum += static_cast<long double>(residual) * residual;
                maximum_residual = std::max(maximum_residual, residual);
            }
        }
    }

    Dpc_Calibration_Result result{};
    result.frame_count = blc_frames.size();
    for (const std::uint64_t count : histogram)
    {
        result.sample_count += count;
    }
    if (result.sample_count == 0U)
    {
        throw std::runtime_error("No valid DPC residual samples were collected");
    }

    const long double mean = sum / static_cast<long double>(result.sample_count);
    const long double mean_of_squares = squared_sum / static_cast<long double>(result.sample_count);
    const long double variance = std::max(0.0L, mean_of_squares - mean * mean);

    result.mean_residual = static_cast<double>(mean);
    result.standard_deviation = std::sqrt(static_cast<double>(variance));
    result.median_residual = percentileFromHistogram(histogram, result.sample_count, 500U, 1000U);
    const std::uint16_t percentile_residual =
        percentileFromHistogram(histogram, result.sample_count, 999U, 1000U);
    result.candidate_threshold = static_cast<float>(std::max<std::uint16_t>(1U, percentile_residual));
    result.maximum_residual = maximum_residual;

    for (std::size_t value = static_cast<std::size_t>(result.candidate_threshold) + 1U;
         value < histogram.size(); ++value)
    {
        result.candidate_count += histogram[value];
    }

    return result;
}

}  // namespace Isp
