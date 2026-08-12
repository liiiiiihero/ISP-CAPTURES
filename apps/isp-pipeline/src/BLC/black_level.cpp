#include "isp/black_level.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Isp { 
    
    
                std::uint16_t correctBlackLevelSample(std::uint16_t value, float black_level,std::uint16_t white_level)
                {
                    const float white = static_cast<float>(white_level);

                    if (black_level >= white)
                    {
                        throw std::runtime_error("Black level must be below RAW white level");
                    }

                    const float corrected = std::clamp((static_cast<float>(value) - black_level) * white / (white - black_level),0.0F,white);

                    return static_cast<std::uint16_t>(std::lround(corrected));
                    
                }
                RawFrame applyBlackLevel(const RawFrame &input, const BlackLevelConfig &config)
                {
                    RawFrame output = input;
                    for (std::size_t y = 0; y < input.height; ++y) 
                    {
                        for (std::size_t x = 0; x < input.width; ++x) 
                        {
                            const CfaSite site = cfaSite(input.pattern, y, x);
                            const float black = config.levels[siteIndex(site)];
                            output.at(y, x) = correctBlackLevelSample(input.at(y,x),black,input.white_level);
                        }
                    }
                    return output;
                }

               

}  // namespace isp
