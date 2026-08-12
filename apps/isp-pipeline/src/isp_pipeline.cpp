#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

#include "isp/black_level.hpp"
#include "isp/color_matrix.hpp"
#include "isp/config.hpp"
#include "isp/defective_pixel.hpp"
#include "isp/demosaic.hpp"
#include "isp/gamma.hpp"
#include "isp/image_io.hpp"
#include "isp/lens_shading.hpp"
#include "isp/raw10.hpp"
#include "isp/statistics.hpp"
#include "isp/white_balance.hpp"
#include "isp/pipeline.hpp"

namespace {

    const char *siteName(Isp::CfaSite site)
    {
        switch (site) {
        case Isp::CfaSite::R:
            return "R";
        case Isp::CfaSite::Gr:
            return "Gr";
        case Isp::CfaSite::Gb:
            return "Gb";
        case Isp::CfaSite::B:
            return "B";
        }
        return "unknown";
    }

    void printStats(const std::string &stage, const Isp::RawStats &stats)
    {
        std::cout << '[' << stage << "] min=" << stats.minimum
                << " max=" << stats.maximum
                << " mean=" << std::fixed << std::setprecision(3) << stats.mean << '\n';

        for (const Isp::CfaSite site :{
                Isp::CfaSite::R,
                Isp::CfaSite::Gr,
                Isp::CfaSite::Gb,
                Isp::CfaSite::B,
            }) 
            {
            const Isp::ChannelStats &channel = stats.channels[Isp::siteIndex(site)];
            std::cout << "  " << siteName(site)
                    << ": min=" << channel.minimum
                    << " max=" << channel.maximum
                    << " mean=" << channel.mean
                    << " count=" << channel.count << '\n';
        }
    }

    void saveRawStage(
        const std::filesystem::path &output_file,
        const std::string &name,
        const Isp::RawFrame &frame
    )
    {
        const Isp::RawStats stats = Isp::analyzeRaw(frame);
        Isp::saveRawPreviewPng(output_file / (name + ".png"), frame);
        Isp::writeHistogramCsv(output_file / (name + "_histogram.csv"), stats);
        printStats(name, stats);
    }
  
}  // namespace

namespace  Isp
{
    IspResult RunIspPipeline(const std::filesystem::path &input_path,const IspConfig &config,const std::filesystem::path &output_path)
    {
        try
        {
        
            std::error_code directory_error;
            std::filesystem::create_directories(output_path, directory_error);
            if (directory_error) 
            {
            throw std::runtime_error( "Failed to create output directory: " + directory_error.message() );
            }
            std::ofstream effective_config(output_path / "effective_config.txt");
            if (!effective_config) 
            { 
                throw std::runtime_error("Failed to create effective_config.txt");
            }
            Isp::printEffectiveConfig(effective_config, config);
            Isp::printEffectiveConfig(std::cout, config);

            Isp::Raw10UnpackReport unpack_report;
            const Isp::RawFrame unpacked = Isp::unpackRaw10(
                input_path,
                config.raw,
                unpack_report
            );
            std::cout << "RAW file bytes=" << unpack_report.file_bytes << '\n';
            std::cout << "Valid packed bytes per row=" << unpack_report.valid_bytes_per_row << '\n';
            std::cout << "Padding bytes per row=" << unpack_report.padding_bytes_per_row << '\n';
            std::cout << "Non-zero padding bytes=" << unpack_report.nonzero_padding_bytes << '\n';

            Isp::saveRaw16Png(output_path / "00_unpacked_bayer16.png", unpacked);
            saveRawStage(output_path, "00_unpacked_linear8", unpacked);

            const Isp::RawFrame blc = Isp::applyBlackLevel(unpacked, config.black_level);
            saveRawStage(output_path, "01_blc", blc);

            const Isp::RawFrame dpc = Isp::correctDefectivePixels(blc, config.defective_pixel);
            saveRawStage(output_path, "02_dpc", dpc);
                
            //AE
            const Isp::RawFrame lsc = Isp::applyLensShading(dpc, config.lens_shading);
            saveRawStage(output_path, "03_lsc", lsc);

            const Isp::RawFrame wb = Isp::applyWhiteBalance(lsc, config.white_balance);
            saveRawStage(output_path, "04_white_balance_bayer", wb);

            const Isp::RgbFrame demosaic = Isp::demosaicBilinear(wb);
            Isp::saveRgb8Png(output_path / "05_demosaic.png", demosaic);

            const Isp::RgbFrame ccm = Isp::applyColorMatrix(demosaic, config.color_matrix);
            Isp::saveRgb8Png(output_path / "06_ccm.png", ccm);

            const Isp::RgbFrame gamma = Isp::applyGamma(ccm, config.gamma);
            Isp::saveRgb8Png(output_path / "07_gamma.png", gamma);

            std::cout << "Wrote Isp stages to: " << output_path << '\n';
        } 
        catch (const std::exception &error) 
        {
            std::cerr << "Error: " << error.what() << '\n';
            throw;
        }
        return IspResult{input_path,output_path};
    }

} // namespace  Isp

