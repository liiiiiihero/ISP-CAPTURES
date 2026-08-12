#include "isp/color_matrix.hpp"

#include <algorithm>

namespace Isp {

    RgbFrame applyColorMatrix(const RgbFrame &input, const ColorMatrixConfig &config)
    {
        RgbFrame output = input;
        const auto &m = config.matrix;

        for (std::size_t index = 0; index < input.pixels.size(); ++index) {
            const RgbPixel &source = input.pixels[index];
            RgbPixel &destination = output.pixels[index];

            destination.r = std::clamp(
                m[0] * source.r + m[1] * source.g + m[2] * source.b,
                0.0F,
                1.0F
            );
            destination.g = std::clamp(
                m[3] * source.r + m[4] * source.g + m[5] * source.b,
                0.0F,
                1.0F
            );
            destination.b = std::clamp(
                m[6] * source.r + m[7] * source.g + m[8] * source.b,
                0.0F,
                1.0F
            );
        }
        return output;
    }

}  // namespace isp
