#include "isp/defective_pixel.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace Isp {

RawFrame correctDefectivePixels(const RawFrame &input,const DefectivePixelConfig &config)
{
    if (!config.enabled || input.width < 5U || input.height < 5U) 
    {
        return input;
    }

    RawFrame output = input;
    for (std::size_t y = 2; y + 2U < input.height; ++y) 
    {
        for (std::size_t x = 2; x + 2U < input.width; ++x) 
        {
            std::array<std::uint16_t, 8> neighbours
            {
                input.at(y - 2U, x - 2U), input.at(y - 2U, x), input.at(y - 2U, x + 2U),
                input.at(y, x - 2U),                                input.at(y, x + 2U),
                input.at(y + 2U, x - 2U), input.at(y + 2U, x), input.at(y + 2U, x + 2U),
            };
            std::sort(neighbours.begin(), neighbours.end());
            const float median = (static_cast<float>(neighbours[3]) + static_cast<float>(neighbours[4])) * 0.5F;
            const float centre = static_cast<float>(input.at(y, x));
            if (std::fabs(centre - median) > config.threshold) 
            {
                output.at(y, x) = static_cast<std::uint16_t>(std::lround(median));
            }
        }
    }
    return output;
}

}  // namespace isp
