#include "isp/defective_pixel.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace Isp {

    namespace {

        void validateNeighbourPosition(const RawFrame &input, std::size_t y, std::size_t x)
        {
            if (y < 2U || x < 2U || y + 2U >= input.height || x + 2U >= input.width)
            {
                throw std::out_of_range("DPC neighbour position is outside the valid image interior");
            }
        }

        }  // namespace

        float defectivePixelNeighbourMedian(
            const RawFrame &input,
            std::size_t y,
            std::size_t x
        )
        {
            validateNeighbourPosition(input, y, x);

            std::array<std::uint16_t, 8> neighbours
            {
                input.at(y - 2U, x - 2U), input.at(y - 2U, x), input.at(y - 2U, x + 2U),
                input.at(y, x - 2U),                                input.at(y, x + 2U),
                input.at(y + 2U, x - 2U), input.at(y + 2U, x), input.at(y + 2U, x + 2U),
            };
            std::sort(neighbours.begin(), neighbours.end());
            return (static_cast<float>(neighbours[3]) + static_cast<float>(neighbours[4])) * 0.5F;
        }

        float defectivePixelResidual(
            const RawFrame &input,
            std::size_t y,
            std::size_t x
        )
        {
            const float median = defectivePixelNeighbourMedian(input, y, x);
            const float centre = static_cast<float>(input.at(y, x));
            return std::fabs(centre - median);
        }

        RawFrame correctDefectivePixels(const RawFrame &input, const DefectivePixelConfig &config)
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
                    const float median = defectivePixelNeighbourMedian(input, y, x);
                    if (defectivePixelResidual(input, y, x) > config.threshold)
                    {
                        output.at(y, x) = static_cast<std::uint16_t>(std::lround(median));
                    }
                }
            }
            return output;
    }

}  // namespace isp
