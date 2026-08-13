#include "isp/lsc_calibration.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace Isp
{
    namespace
    {

        constexpr float kCenterRadiusSquared = 0.1F;
        constexpr float kMaximumCandidateStrength = 1.0F;

        float radiusSquared(
            const RawFrame &frame,
            std::size_t y,
            std::size_t x
        )
        {
            const float center_x =  static_cast<float>(frame.width - 1U) * 0.5F;

            const float center_y = static_cast<float>(frame.height - 1U) * 0.5F;

            const float dx = center_x > 0.0F
                    ? (static_cast<float>(x) - center_x) / center_x
                    : 0.0F;

            const float dy =  center_y > 0.0F
                    ? (static_cast<float>(y) - center_y) / center_y
                    : 0.0F;
            return (dx * dx + dy * dy) * 0.5F;
        }
    }
    Lsc_Calibration_Result Calibration_LSC(const std::vector<RawFrame> &flat_frames)
    {
        if (flat_frames.empty())
        {
            throw std::invalid_argument(
                "No flat-field frames were provided"
            );
        }

        const RawFrame &reference = flat_frames.front();

        if (reference.width == 0U ||
            reference.height == 0U ||
            reference.white_level == 0U ||
            reference.pixels.size() !=
                reference.width * reference.height)
        {
            throw std::invalid_argument(
                "The first LSC frame is invalid"
            );
        }

        std::array<long double, 4> center_sums{};
        std::array<std::uint64_t, 4> center_counts{};

        for (const RawFrame &frame : flat_frames)
        {
            if (frame.width != reference.width ||
                frame.height != reference.height ||
                frame.white_level != reference.white_level ||
                frame.pattern != reference.pattern ||
                frame.pixels.size() !=
                    frame.width * frame.height)
            {
                throw std::invalid_argument(
                    "LSC frames have inconsistent metadata"
                );
            }

            for (std::size_t y = 0U; y < frame.height; ++y)
            {
                for (std::size_t x = 0U; x < frame.width; ++x)
                {
                    const float radius =
                        radiusSquared(frame, y, x);

                    if (radius > kCenterRadiusSquared)
                    {
                        continue;
                    }

                    const CfaSite site =
                        cfaSite(frame.pattern, y, x);

                    const std::size_t channel =
                        siteIndex(site);

                    center_sums[channel] +=
                        static_cast<long double>(frame.at(y, x));

                    ++center_counts[channel];
                }
            }
        }

        std::array<double, 4> center_means{};

        for (std::size_t channel = 0U;
            channel < center_means.size();
            ++channel)
        {
            if (center_counts[channel] == 0U)
            {
                throw std::runtime_error(
                    "An LSC channel contains no center samples"
                );
            }

            center_means[channel] =
                static_cast<double>(
                    center_sums[channel] /
                    static_cast<long double>(
                        center_counts[channel]
                    )
                );
        }

        std::array<long double, 4> numerators{};
        std::array<long double, 4> denominators{};
        std::array<long double, 4> signal_sums{};
        std::array<long double, 4> squared_sums{};
        std::array<std::uint64_t, 4> sample_counts{};

        for (const RawFrame &frame : flat_frames)
        {
            for (std::size_t y = 0U; y < frame.height; ++y)
            {
                for (std::size_t x = 0U; x < frame.width; ++x)
                {
                    const CfaSite site =
                        cfaSite(frame.pattern, y, x);

                    const std::size_t channel =
                        siteIndex(site);

                    const long double value =
                        static_cast<long double>(
                            frame.at(y, x)
                        );

                    const long double radius =
                        static_cast<long double>(
                            radiusSquared(frame, y, x)
                        );

                    const long double weighted_value =
                        value * radius;

                    const long double target =
                        static_cast<long double>(
                            center_means[channel]
                        );

                    numerators[channel] +=
                        weighted_value * (target - value);

                    denominators[channel] +=
                        weighted_value * weighted_value;

                    signal_sums[channel] += value;
                    squared_sums[channel] += value * value;
                    ++sample_counts[channel];
                }
            }
        }

        Lsc_Calibration_Result result{};
        result.frame_count = flat_frames.size();

        for (std::size_t channel = 0U;
            channel < result.Channels.size();
            ++channel)
        {
            if (sample_counts[channel] == 0U ||
                denominators[channel] <= 0.0L)
            {
                throw std::runtime_error(
                    "An LSC channel contains no valid samples"
                );
            }

            Lsc_Calibration &statistics =
                result.Channels[channel];

            statistics.sample_count =
                sample_counts[channel];

            statistics.center_sample_count =
                center_counts[channel];

            statistics.center_mean =
                center_means[channel];

            const long double mean =
                signal_sums[channel] /
                static_cast<long double>(
                    sample_counts[channel]
                );

            const long double mean_of_squares =
                squared_sums[channel] /
                static_cast<long double>(
                    sample_counts[channel]
                );

            const long double variance =
                std::max(
                    0.0L,
                    mean_of_squares - mean * mean
                );

            statistics.mean_signal =
                static_cast<double>(mean);

            statistics.standard_deviation =
                std::sqrt(
                    static_cast<double>(variance)
                );

            const long double fitted_strength =
                numerators[channel] /
                denominators[channel];

            statistics.candidate_strength =
                std::clamp(
                    static_cast<float>(
                        fitted_strength
                    ),
                    0.0F,
                    kMaximumCandidateStrength
                );
        }

        return result;
    }

}  // namespace

