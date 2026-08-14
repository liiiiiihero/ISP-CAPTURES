#include "isp/ccm_calibration.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace Isp
{
namespace
{

using Matrix3 = std::array<std::array<double, 3>, 3>;
using Vector3 = std::array<double, 3>;

constexpr std::array<std::array<std::uint8_t, 3>, 24> kColorCheckerSrgb{{
    {{115U, 82U, 68U}},
    {{194U, 150U, 130U}},
    {{98U, 122U, 157U}},
    {{87U, 108U, 67U}},
    {{133U, 128U, 177U}},
    {{103U, 189U, 170U}},
    {{214U, 126U, 44U}},
    {{80U, 91U, 166U}},
    {{193U, 90U, 99U}},
    {{94U, 60U, 108U}},
    {{157U, 188U, 64U}},
    {{224U, 163U, 46U}},
    {{56U, 61U, 150U}},
    {{70U, 148U, 73U}},
    {{175U, 54U, 60U}},
    {{231U, 199U, 31U}},
    {{187U, 86U, 149U}},
    {{0U, 137U, 166U}},
    {{243U, 243U, 242U}},
    {{200U, 202U, 202U}},
    {{160U, 160U, 160U}},
    {{122U, 122U, 121U}},
    {{85U, 85U, 85U}},
    {{52U, 52U, 52U}},
}};

double srgbToLinear(std::uint8_t value)
{
    const double normalized =
        static_cast<double>(value) / 255.0;
    if (normalized <= 0.04045)
    {
        return normalized / 12.92;
    }
    return std::pow(
        (normalized + 0.055) / 1.055,
        2.4
    );
}

Vector3 pixelToVector(const RgbPixel &pixel)
{
    return {pixel.r, pixel.g, pixel.b};
}

bool solve3x3(Matrix3 matrix, Vector3 rhs, Vector3 &solution)
{
    for (std::size_t column = 0U; column < 3U; ++column)
    {
        std::size_t pivot = column;
        for (std::size_t row = column + 1U; row < 3U; ++row)
        {
            if (std::fabs(matrix[row][column]) >
                std::fabs(matrix[pivot][column]))
            {
                pivot = row;
            }
        }

        if (std::fabs(matrix[pivot][column]) < 1.0e-12)
        {
            return false;
        }

        if (pivot != column)
        {
            std::swap(matrix[pivot], matrix[column]);
            std::swap(rhs[pivot], rhs[column]);
        }

        const double divisor = matrix[column][column];
        for (std::size_t index = column; index < 3U; ++index)
        {
            matrix[column][index] /= divisor;
        }
        rhs[column] /= divisor;

        for (std::size_t row = 0U; row < 3U; ++row)
        {
            if (row == column)
            {
                continue;
            }

            const double factor = matrix[row][column];
            for (std::size_t index = column; index < 3U; ++index)
            {
                matrix[row][index] -= factor * matrix[column][index];
            }
            rhs[row] -= factor * rhs[column];
        }
    }

    solution = rhs;
    return true;
}

RgbPixel averagePatch(
    const RgbFrame &frame,
    const CcmPatch &patch
)
{
    if (patch.width == 0U || patch.height == 0U ||
        patch.x + patch.width > frame.width ||
        patch.y + patch.height > frame.height)
    {
        throw std::invalid_argument(
            "CCM patch is outside the RGB frame"
        );
    }

    RgbPixel result{};
    std::uint64_t count = 0U;
    for (std::size_t y = patch.y; y < patch.y + patch.height; ++y)
    {
        for (std::size_t x = patch.x; x < patch.x + patch.width; ++x)
        {
            const RgbPixel &pixel = frame.at(y, x);
            result.r += pixel.r;
            result.g += pixel.g;
            result.b += pixel.b;
            ++count;
        }
    }

    if (count == 0U)
    {
        throw std::runtime_error("CCM patch contains no pixels");
    }

    const float inverse_count = 1.0F / static_cast<float>(count);
    result.r *= inverse_count;
    result.g *= inverse_count;
    result.b *= inverse_count;
    return result;
}

}  // namespace

std::vector<CcmPatch> makeDefaultCcmPatches(
    std::size_t width,
    std::size_t height
)
{
    if (width < 60U || height < 40U)
    {
        throw std::invalid_argument(
            "RGB frame is too small for the default CCM chart layout"
        );
    }

    const std::size_t chart_x = width / 10U;
    const std::size_t chart_y = height / 4U;
    const std::size_t chart_width = width * 8U / 10U;
    const std::size_t chart_height = height / 2U;
    const std::size_t cell_width = chart_width / 6U;
    const std::size_t cell_height = chart_height / 4U;
    const std::size_t roi_width = std::max<std::size_t>(1U, cell_width * 3U / 5U);
    const std::size_t roi_height = std::max<std::size_t>(1U, cell_height * 3U / 5U);

    std::vector<CcmPatch> patches;
    patches.reserve(kColorCheckerSrgb.size());

    for (std::size_t patch_index = 0U;
         patch_index < kColorCheckerSrgb.size();
         ++patch_index)
    {
        const std::size_t row = patch_index / 6U;
        const std::size_t column = patch_index % 6U;
        const auto &srgb = kColorCheckerSrgb[patch_index];

        CcmPatch patch{};
        patch.x = chart_x + column * cell_width + (cell_width - roi_width) / 2U;
        patch.y = chart_y + row * cell_height + (cell_height - roi_height) / 2U;
        patch.width = roi_width;
        patch.height = roi_height;
        patch.reference_linear = RgbPixel{
            static_cast<float>(srgbToLinear(srgb[0])),
            static_cast<float>(srgbToLinear(srgb[1])),
            static_cast<float>(srgbToLinear(srgb[2]))
        };
        patches.push_back(patch);
    }

    return patches;
}

Ccm_Calibration_Result Calibration_CCM(
    const std::vector<RgbFrame> &rgb_frames,
    const std::vector<CcmPatch> &patches
)
{
    if (rgb_frames.empty())
    {
        throw std::invalid_argument("No RGB frames were provided for CCM");
    }
    if (patches.size() < 3U)
    {
        throw std::invalid_argument(
            "At least three CCM patches are required"
        );
    }

    const RgbFrame &reference = rgb_frames.front();
    if (reference.width == 0U || reference.height == 0U ||
        reference.pixels.size() != reference.width * reference.height)
    {
        throw std::invalid_argument("The first CCM frame is invalid");
    }

    Matrix3 normal{};
    std::array<Vector3, 3> rhs{};
    std::size_t observation_count = 0U;

    for (const RgbFrame &frame : rgb_frames)
    {
        if (frame.width != reference.width ||
            frame.height != reference.height ||
            frame.pixels.size() != frame.width * frame.height)
        {
            throw std::invalid_argument(
                "CCM RGB frames have inconsistent metadata"
            );
        }

        for (const CcmPatch &patch : patches)
        {
            const RgbPixel measured_pixel = averagePatch(frame, patch);
            const Vector3 measured = pixelToVector(measured_pixel);
            const Vector3 target = pixelToVector(patch.reference_linear);

            for (std::size_t row = 0U; row < 3U; ++row)
            {
                for (std::size_t column = 0U; column < 3U; ++column)
                {
                    normal[row][column] +=
                        measured[row] * measured[column];
                }
                for (std::size_t channel = 0U; channel < 3U; ++channel)
                {
                    rhs[channel][row] +=
                        measured[row] * target[channel];
                }
            }
            ++observation_count;
        }
    }

    if (observation_count < 3U)
    {
        throw std::runtime_error("Not enough CCM observations");
    }

    Ccm_Calibration_Result result{};
    result.frame_count = rgb_frames.size();
    result.patch_count = patches.size();

    for (std::size_t output_channel = 0U;
         output_channel < 3U;
         ++output_channel)
    {
        Vector3 solution{};
        if (!solve3x3(normal, rhs[output_channel], solution))
        {
            throw std::runtime_error(
                "CCM normal matrix is singular"
            );
        }

        for (std::size_t input_channel = 0U;
             input_channel < 3U;
             ++input_channel)
        {
            result.matrix[output_channel * 3U + input_channel] =
                static_cast<float>(solution[input_channel]);
        }
    }

    long double squared_error = 0.0L;
    for (const RgbFrame &frame : rgb_frames)
    {
        for (const CcmPatch &patch : patches)
        {
            const RgbPixel measured = averagePatch(frame, patch);
            const float predicted_r =
                result.matrix[0] * measured.r +
                result.matrix[1] * measured.g +
                result.matrix[2] * measured.b;
            const float predicted_g =
                result.matrix[3] * measured.r +
                result.matrix[4] * measured.g +
                result.matrix[5] * measured.b;
            const float predicted_b =
                result.matrix[6] * measured.r +
                result.matrix[7] * measured.g +
                result.matrix[8] * measured.b;

            squared_error +=
                (predicted_r - patch.reference_linear.r) *
                (predicted_r - patch.reference_linear.r);
            squared_error +=
                (predicted_g - patch.reference_linear.g) *
                (predicted_g - patch.reference_linear.g);
            squared_error +=
                (predicted_b - patch.reference_linear.b) *
                (predicted_b - patch.reference_linear.b);
        }
    }

    result.rms_error = std::sqrt(
        static_cast<double>(
            squared_error /
            static_cast<long double>(observation_count * 3U)
        )
    );
    return result;
}

}  // namespace Isp
