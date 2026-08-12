#include "isp/lens_shading.hpp"

#include <algorithm>
#include <cmath>

namespace Isp {

RawFrame applyLensShading(const RawFrame &input, const LensShadingConfig &config)
{
    if (!config.enabled) 
    {
        return input;
    }

    RawFrame output = input;
    const float centre_x = static_cast<float>(input.width - 1U) * 0.5F;
    const float centre_y = static_cast<float>(input.height - 1U) * 0.5F;
    const float inverse_x = centre_x > 0.0F ? 1.0F / centre_x : 0.0F;
    const float inverse_y = centre_y > 0.0F ? 1.0F / centre_y : 0.0F;
    const float white = static_cast<float>(input.white_level);

    for (std::size_t y = 0; y < input.height; ++y) 
    {
        for (std::size_t x = 0; x < input.width; ++x) 
        {
            const float dx = (static_cast<float>(x) - centre_x) * inverse_x;
            const float dy = (static_cast<float>(y) - centre_y) * inverse_y;
            const float radius_squared = (dx * dx + dy * dy) * 0.5F;
            const CfaSite site = cfaSite(input.pattern, y, x);
            const float strength = config.strengths[siteIndex(site)];
            const float gain = std::clamp(
                1.0F + strength * radius_squared,
                1.0F,
                config.max_gain
            );
            const float corrected = std::min(
                static_cast<float>(input.at(y, x)) * gain,
                white
            );
            output.at(y, x) = static_cast<std::uint16_t>(std::lround(corrected));
        }
    }
    return output;
}

}  // namespace isp
