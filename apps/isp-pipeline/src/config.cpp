#include "isp/config.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace Isp {
namespace {

std::string trim(std::string value)
{
    const auto is_space = [](unsigned char character) {
        return std::isspace(character) != 0;
    };

    value.erase(
        value.begin(),
        std::find_if(value.begin(), value.end(), [&](char character) {
            return !is_space(static_cast<unsigned char>(character));
        })
    );
    value.erase(
        std::find_if(value.rbegin(), value.rend(), [&](char character) {
            return !is_space(static_cast<unsigned char>(character));
        }).base(),
        value.end()
    );
    return value;
}

bool parseBool(const std::string &value)
{
    if (value == "true" || value == "1") {
        return true;
    }
    if (value == "false" || value == "0") {
        return false;
    }
    throw std::runtime_error("Expected boolean true/false, got: " + value);
}

std::array<float, 3> parseRow(const std::string &value)
{
    std::array<float, 3> row{};
    std::istringstream stream(value);
    char comma1 = '\0';
    char comma2 = '\0';

    if (!(stream >> row[0] >> comma1 >> row[1] >> comma2 >> row[2]) ||
        comma1 != ',' || comma2 != ',') {
        throw std::runtime_error("Expected three comma-separated numbers, got: " + value);
    }

    stream >> std::ws;
    if (!stream.eof()) {
        throw std::runtime_error("Unexpected trailing CCM data: " + value);
    }
    return row;
}

void validate(const IspConfig &config)
{
    if (config.raw.width == 0 || config.raw.height == 0) {
        throw std::runtime_error("RAW width and height must be positive");
    }
    if ((config.raw.width % 4U) != 0U) {
        throw std::runtime_error("Packed RAW10 width must be divisible by four");
    }
    const std::size_t packed_bytes = config.raw.width * 10U / 8U;
    if (config.raw.stride < packed_bytes) {
        throw std::runtime_error("RAW stride is smaller than the packed row payload");
    }
    if (config.raw.white_level == 0) {
        throw std::runtime_error("RAW white level must be positive");
    }
    for (const float level : config.black_level.levels) {
        if (level < 0.0F || level >= static_cast<float>(config.raw.white_level)) {
            throw std::runtime_error("Each black level must be in [0, white_level)");
        }
    }
    if (config.defective_pixel.threshold < 0.0F) {
        throw std::runtime_error("DPC threshold cannot be negative");
    }
    if (config.lens_shading.max_gain < 1.0F) {
        throw std::runtime_error("LSC maximum gain must be at least 1.0");
    }
    for (const float gain : config.white_balance.gains) {
        if (gain <= 0.0F) {
            throw std::runtime_error("White-balance gains must be positive");
        }
    }
    if (config.gamma.gamma <= 0.0F) {
        throw std::runtime_error("Gamma must be positive");
    }
}

}  // namespace

IspConfig defaultLearningConfig()
{
    return IspConfig{};
}

IspConfig loadConfig(const std::filesystem::path &path)
{
    IspConfig config = defaultLearningConfig();
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Failed to open config: " + path.string());
    }

    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) 
    {
        ++line_number;
        line = trim(line);
        if (line.empty() || line.front() == '#') 
        {
            continue;
        }

        const std::size_t equals = line.find('=');
        if (equals == std::string::npos) 
        {
            throw std::runtime_error(
                "Config line " + std::to_string(line_number) + " has no '='"
            );
        }

        const std::string key = trim(line.substr(0, equals));
        const std::string value = trim(line.substr(equals + 1));

        try 
        {
            if (key == "raw.width") 
            {
                config.raw.width = std::stoull(value);
            } 
            else if (key == "raw.height") 
            {
                config.raw.height = std::stoull(value);
            } 
            else if (key == "raw.stride") 
            {
                config.raw.stride = std::stoull(value);
            } 
            else if (key == "raw.white_level") 
            {
                config.raw.white_level = static_cast<std::uint16_t>(std::stoul(value));
            } 
            else if (key == "raw.pattern") 
            {
                if (value == "GBRG") 
                {
                    config.raw.pattern = BayerPattern::GBRG;
                }
                else if(value == "GRBG")
                {
                    config.raw.pattern = BayerPattern::GRBG;
                }
                else
                {
                    throw std::runtime_error("raw.pattern must be GBRG or GRBG");
                } 
            }
            else if (key == "black.r") 
            {
                config.black_level.levels[siteIndex(CfaSite::R)] = std::stof(value);
            } 
            else if (key == "black.gr") 
            {
                config.black_level.levels[siteIndex(CfaSite::Gr)] = std::stof(value);
            } 
            else if (key == "black.gb") 
            {
                config.black_level.levels[siteIndex(CfaSite::Gb)] = std::stof(value);
            } 
            else if (key == "black.b") 
            {
                config.black_level.levels[siteIndex(CfaSite::B)] = std::stof(value);
            } 
            else if (key == "dpc.enabled") 
            {
                config.defective_pixel.enabled = parseBool(value);
            } 
            else if (key == "dpc.threshold") 
            {
                config.defective_pixel.threshold = std::stof(value);
            } 
            else if (key == "lsc.enabled") 
            {
                config.lens_shading.enabled = parseBool(value);
            } 
            else if (key == "lsc.r_strength") 
            {
                config.lens_shading.strengths[siteIndex(CfaSite::R)] = std::stof(value);
            } 
            else if (key == "lsc.gr_strength") 
            {
                config.lens_shading.strengths[siteIndex(CfaSite::Gr)] = std::stof(value);
            } 
            else if (key == "lsc.gb_strength") 
            {
                config.lens_shading.strengths[siteIndex(CfaSite::Gb)] = std::stof(value);
            } 
            else if (key == "lsc.b_strength") 
            {
                config.lens_shading.strengths[siteIndex(CfaSite::B)] = std::stof(value);
            } 
            else if (key == "lsc.max_gain") 
            {
                config.lens_shading.max_gain = std::stof(value);
            } 
            else if (key == "wb.r") 
            {
                config.white_balance.gains[siteIndex(CfaSite::R)] = std::stof(value);
            } 
            else if (key == "wb.gr") 
            {
                config.white_balance.gains[siteIndex(CfaSite::Gr)] = std::stof(value);
            } 
            else if (key == "wb.gb") 
            {
                config.white_balance.gains[siteIndex(CfaSite::Gb)] = std::stof(value);
            } 
            else if (key == "wb.b") 
            {
                config.white_balance.gains[siteIndex(CfaSite::B)] = std::stof(value);
            }
            else if (key == "ccm.row0" || key == "ccm.row1" || key == "ccm.row2") 
            {
                const std::array<float, 3> row = parseRow(value);
                const std::size_t row_index = static_cast<std::size_t>(key.back() - '0');
                std::copy(row.begin(), row.end(), config.color_matrix.matrix.begin() + row_index * 3U);
            } 
            else if (key == "gamma.value") 
            {
                config.gamma.gamma = std::stof(value);
            } else 
            {
                throw std::runtime_error("Unknown config key: " + key);
            }
        } 
        catch (const std::exception &error) 
        {
            throw std::runtime_error(
                "Config line " + std::to_string(line_number) + ": " + error.what()
            );
        }
    }

    validate(config);
    return config;
}

void printEffectiveConfig(std::ostream &output, const IspConfig &config)
{
    output << "raw.width=" << config.raw.width << '\n';
    output << "raw.height=" << config.raw.height << '\n';
    output << "raw.stride=" << config.raw.stride << '\n';
    output << "raw.white_level=" << config.raw.white_level << '\n';
    output << "raw.pattern=" 
        << ( config.raw.pattern == BayerPattern ::GBRG ? "GBRG" : "GRBG")
        <<'\n';
    output << "black.r=" << config.black_level.levels[siteIndex(CfaSite::R)] << '\n';
    output << "black.gr=" << config.black_level.levels[siteIndex(CfaSite::Gr)] << '\n';
    output << "black.gb=" << config.black_level.levels[siteIndex(CfaSite::Gb)] << '\n';
    output << "black.b=" << config.black_level.levels[siteIndex(CfaSite::B)] << '\n';
    output << "dpc.enabled=" << std::boolalpha << config.defective_pixel.enabled << '\n';
    output << "dpc.threshold=" << config.defective_pixel.threshold << '\n';
    output << "lsc.enabled=" << std::boolalpha << config.lens_shading.enabled << '\n';
    output << "lsc.r_strength=" << config.lens_shading.strengths[siteIndex(CfaSite::R)] << '\n';
    output << "lsc.gr_strength=" << config.lens_shading.strengths[siteIndex(CfaSite::Gr)] << '\n';
    output << "lsc.gb_strength=" << config.lens_shading.strengths[siteIndex(CfaSite::Gb)] << '\n';
    output << "lsc.b_strength=" << config.lens_shading.strengths[siteIndex(CfaSite::B)] << '\n';
    output << "lsc.max_gain=" << config.lens_shading.max_gain << '\n';
    output << "wb.r=" << config.white_balance.gains[siteIndex(CfaSite::R)] << '\n';
    output << "wb.gr=" << config.white_balance.gains[siteIndex(CfaSite::Gr)] << '\n';
    output << "wb.gb=" << config.white_balance.gains[siteIndex(CfaSite::Gb)] << '\n';
    output << "wb.b=" << config.white_balance.gains[siteIndex(CfaSite::B)] << '\n';
    output << "ccm.row0=" << config.color_matrix.matrix[0] << ','
           << config.color_matrix.matrix[1] << ',' << config.color_matrix.matrix[2] << '\n';
    output << "ccm.row1=" << config.color_matrix.matrix[3] << ','
           << config.color_matrix.matrix[4] << ',' << config.color_matrix.matrix[5] << '\n';
    output << "ccm.row2=" << config.color_matrix.matrix[6] << ','
           << config.color_matrix.matrix[7] << ',' << config.color_matrix.matrix[8] << '\n';
    output << "gamma.value=" << config.gamma.gamma << '\n';
}

}  // namespace isp
