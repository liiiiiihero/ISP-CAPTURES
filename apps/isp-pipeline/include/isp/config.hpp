#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iosfwd>

#include "isp/types.hpp"

namespace Isp {

struct RawFormatConfig {
    std::size_t width = 3864;
    std::size_t height = 2192;
    std::size_t stride = 4832;
    std::uint16_t white_level = 1023;
    BayerPattern pattern = BayerPattern::GBRG;
};

struct BlackLevelConfig {
    std::array<float, 4> levels{64.0F, 64.0F, 64.0F, 64.0F};
};

struct DefectivePixelConfig {
    bool enabled = false;
    float threshold = 96.0F;
};

struct LensShadingConfig {
    bool enabled = false;
    std::array<float, 4> strengths{0.0F, 0.0F, 0.0F, 0.0F};
    float max_gain = 2.0F;
};

struct WhiteBalanceConfig {
    std::array<float, 4> gains{1.0F, 1.0F, 1.0F, 1.0F};
};

struct ColorMatrixConfig {
    std::array<float, 9> matrix{
        1.0F, 0.0F, 0.0F,
        0.0F, 1.0F, 0.0F,
        0.0F, 0.0F, 1.0F,
    };
};

struct GammaConfig {
    float gamma = 2.2F;
};

struct IspConfig {
    RawFormatConfig raw;
    BlackLevelConfig black_level;
    DefectivePixelConfig defective_pixel;
    LensShadingConfig lens_shading;
    WhiteBalanceConfig white_balance;
    ColorMatrixConfig color_matrix;
    GammaConfig gamma;
};

IspConfig defaultLearningConfig();
IspConfig loadConfig(const std::filesystem::path &path);
void printEffectiveConfig(std::ostream &output, const IspConfig &config);

}  // namespace isp
