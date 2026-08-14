#include "isp/white_balance.hpp"

#include <algorithm>
#include <cmath>

namespace Isp {

    RawFrame applyWhiteBalance(const RawFrame &input, const WhiteBalanceConfig &config)
    {
        RawFrame output = input;
        const float white = static_cast<float>(input.white_level);

        for (std::size_t y = 0; y < input.height; ++y) {
            for (std::size_t x = 0; x < input.width; ++x) {
                const CfaSite site = cfaSite(input.pattern, y, x);
                const float gain = config.gains[siteIndex(site)];
                const float corrected = std::clamp(
                    static_cast<float>(input.at(y, x)) * gain,
                    0.0F,
                    white
                );
                output.at(y, x) = static_cast<std::uint16_t>(std::lround(corrected));
            }
        }
        return output;
    }

}  // namespace isp
