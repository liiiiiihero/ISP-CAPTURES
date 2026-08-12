#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace Isp {

enum class BayerPattern {
    GBRG,
    GRBG,
};

enum class CfaSite : std::size_t {
    R = 0,
    Gr = 1,
    Gb = 2,
    B = 3,
};

enum class ColorChannel {
    R,
    G,
    B,
};

struct RawFrame {
    std::size_t width = 0;
    std::size_t height = 0;
    std::uint16_t white_level = 1023;
    BayerPattern pattern = BayerPattern::GBRG;
    std::vector<std::uint16_t> pixels;

    std::uint16_t &at(std::size_t y, std::size_t x)
    {
        return pixels.at(y * width + x);
    }

    const std::uint16_t &at(std::size_t y, std::size_t x) const
    {
        return pixels.at(y * width + x);
    }
};

struct RgbPixel {
    float r = 0.0F;
    float g = 0.0F;
    float b = 0.0F;
};

struct RgbFrame {
    std::size_t width = 0;
    std::size_t height = 0;
    std::vector<RgbPixel> pixels;

    RgbPixel &at(std::size_t y, std::size_t x)
    {
        return pixels.at(y * width + x);
    }

    const RgbPixel &at(std::size_t y, std::size_t x) const
    {
        return pixels.at(y * width + x);
    }
};

inline CfaSite cfaSite(BayerPattern pattern, std::size_t y, std::size_t x)
{ 
    const bool odd_y = (y % 2U) != 0U;
    const bool odd_x = (x % 2U) != 0U;
    if (pattern == BayerPattern::GBRG ) 
    {
        
        if (!odd_y && !odd_x) 
        {
            return CfaSite::Gb;
        }
        if (!odd_y && odd_x) 
        {
            return CfaSite::B;
        }
        if (odd_y && !odd_x) 
        {
            return CfaSite::R;
        }
        return CfaSite::Gr;
    }
    else if (pattern == BayerPattern::GRBG)
    {
        if (!odd_y && !odd_x)
        {
            return CfaSite::Gr;
        }
        if (!odd_y && odd_x)
        {
            return CfaSite::R;
        }
        if (odd_y && !odd_x)
        {
            return CfaSite::B;
        }
        return CfaSite::Gb;

    }

  throw std::runtime_error("invalid Bayer pattern");
}

inline ColorChannel colorChannel(CfaSite site)
{
    if (site == CfaSite::R) 
    {
        return ColorChannel::R;
    }
    if (site == CfaSite::B) 
    {
        return ColorChannel::B;
    }
    return ColorChannel::G;
}

inline std::size_t siteIndex(CfaSite site)
{
    return static_cast<std::size_t>(site);
}

}  // namespace isp
