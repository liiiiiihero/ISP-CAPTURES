#include "isp/demosaic.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>

namespace Isp {
namespace {

    float normalizedValue(const RawFrame &input, std::size_t y, std::size_t x)
    {
        return static_cast<float>(input.at(y, x)) / static_cast<float>(input.white_level);
    }

    float interpolateChannel(const RawFrame &input, std::size_t centre_y, std::size_t centre_x, ColorChannel wanted)
    {
        const CfaSite centre_site = cfaSite(input.pattern, centre_y, centre_x);
        if (colorChannel(centre_site) == wanted) 
        {
            return normalizedValue(input, centre_y, centre_x);
        }
        float sum = 0.0F;
        std::size_t count = 0;
        for (int dy = -1; dy <= 1; ++dy) 
        {
            for (int dx = -1; dx <= 1; ++dx) 
            {
                if (dy == 0 && dx == 0) 
                {
                    continue;
                }
                const auto neighbour_y = static_cast<std::ptrdiff_t>(centre_y) + dy;
                const auto neighbour_x = static_cast<std::ptrdiff_t>(centre_x) + dx;
                if (neighbour_y < 0 || neighbour_x < 0 || neighbour_y >= static_cast<std::ptrdiff_t>(input.height) || neighbour_x >= static_cast<std::ptrdiff_t>(input.width)) 
                {
                    continue;
                }
                const auto y = static_cast<std::size_t>(neighbour_y);
                const auto x = static_cast<std::size_t>(neighbour_x);
                if (colorChannel(cfaSite(input.pattern, y, x)) == wanted) 
                {
                    sum += normalizedValue(input, y, x);
                    ++count;
                }
            }
        }
        if (count == 0U) 
        {
            throw std::runtime_error("Bilinear demosaic found no neighbour for a missing channel");
        }
        return sum / static_cast<float>(count);
    }

}  // namespace

RgbFrame demosaicBilinear(const RawFrame &input)
{
    if (input.width == 0U || input.height == 0U || input.pixels.empty()) 
    {
        throw std::runtime_error("Cannot demosaic an empty RAW frame");
    }
    RgbFrame output;
    output.width = input.width;
    output.height = input.height;
    output.pixels.resize(input.width * input.height);
    for (std::size_t y = 0; y < input.height; ++y) 
    {
        for (std::size_t x = 0; x < input.width; ++x) 
        {
            RgbPixel &pixel = output.at(y, x);
            pixel.r = interpolateChannel(input, y, x, ColorChannel::R);
            pixel.g = interpolateChannel(input, y, x, ColorChannel::G);
            pixel.b = interpolateChannel(input, y, x, ColorChannel::B);
        }
    }
    return output;
}

}  // namespace isp
