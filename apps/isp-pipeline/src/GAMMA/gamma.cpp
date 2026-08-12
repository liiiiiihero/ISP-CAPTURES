#include "isp/gamma.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Isp {
    namespace {

    float encode(float linear, float gamma)
    {
        return std::pow(std::clamp(linear, 0.0F, 1.0F), 1.0F / gamma);
    }

    }  // namespace

    RgbFrame applyGamma(const RgbFrame &input, const GammaConfig &config)
    {
        if (config.gamma <= 0.0F) 
        {
            throw std::runtime_error("Gamma must be positive");
        }

        RgbFrame output = input;
        for (RgbPixel &pixel : output.pixels) 
        {
            pixel.r = encode(pixel.r, config.gamma);
            pixel.g = encode(pixel.g, config.gamma);
            pixel.b = encode(pixel.b, config.gamma);
        }
        return output;
    }

}  // namespace isp
