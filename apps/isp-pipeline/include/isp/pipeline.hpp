#pragma once

#include "isp/config.hpp"

#include <filesystem>

namespace Isp
{
    struct IspResult
    {
        std::filesystem::path input;
        std::filesystem::path output;
        /* data */
    };

    IspResult RunIspPipeline(const std::filesystem::path &input,const IspConfig &config,const std::filesystem::path &output_file);
    
    
} // namespace isp




