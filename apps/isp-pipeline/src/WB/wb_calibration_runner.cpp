#include "isp/wb_calibration_runner.hpp"

#include "isp/calibration_preprocess.hpp"
#include "isp/config.hpp"
#include "isp/demosaic.hpp"
#include "isp/image_io.hpp"
#include "isp/wb_calibration.hpp"
#include "isp/white_balance.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace Isp
{
    namespace
    {

        void writeWbChannelReport(
            std::ofstream &report_file,
            const char *name,
            const Wb_Calibration &statistics
        )
        {
            report_file << name << ".sample_count="
                        << statistics.sample_count << '\n';
            report_file << name << ".mean="
                        << statistics.mean << '\n';
            report_file << name << ".frame_mean_min="
                        << statistics.frame_mean_min << '\n';
            report_file << name << ".frame_mean_max="
                        << statistics.frame_mean_max << '\n';
            report_file << name << ".gain="
                        << statistics.gain << '\n';
        }

        void writeWbOutputs(
            const std::filesystem::path &iq_directory,
            const std::filesystem::path &report_directory,
            const Wb_Calibration_Result &result,
            std::uint64_t nonzero_padding_bytes,
            const std::filesystem::path &preview_directory,
            const RawFrame &preview_frame,
            const RgbFrame &demosaic_preview,
            const std::filesystem::path &blc_iq_file,
            const std::filesystem::path &dpc_iq_file,
            const std::filesystem::path &lsc_iq_file,
            const char *sample_mode
        )
        {
            const auto &r = result.Channels[siteIndex(CfaSite::R)];
            const auto &gr = result.Channels[siteIndex(CfaSite::Gr)];
            const auto &gb = result.Channels[siteIndex(CfaSite::Gb)];
            const auto &b = result.Channels[siteIndex(CfaSite::B)];

            std::ofstream iq_file(iq_directory / "wb.conf");
            if (!iq_file)
            {
                throw std::runtime_error("Failed to create wb.conf");
            }

            iq_file << std::setprecision(8);
            iq_file << "wb.r=" << r.gain << '\n';
            iq_file << "wb.gr=" << gr.gain << '\n';
            iq_file << "wb.gb=" << gb.gain << '\n';
            iq_file << "wb.b=" << b.gain << '\n';

            std::ofstream report_file(report_directory / "wb_report.txt");
            if (!report_file)
            {
                throw std::runtime_error("Failed to create wb_report.txt");
            }

            report_file << std::fixed << std::setprecision(6);
            report_file << "stage=wb\n";
            report_file << "sample_mode=" << sample_mode << '\n';
            report_file << "frame_count=" << result.frame_count << '\n';
            report_file << "stable=" << std::boolalpha << result.stable << '\n';
            report_file << "blc_iq_file=" << blc_iq_file << '\n';
            report_file << "dpc_iq_file=" << dpc_iq_file << '\n';
            report_file << "lsc_iq_file=" << lsc_iq_file << '\n';
            report_file << "raw.nonzero_padding_bytes="
                        << nonzero_padding_bytes << '\n';

            writeWbChannelReport(report_file, "r", r);
            writeWbChannelReport(report_file, "gr", gr);
            writeWbChannelReport(report_file, "gb", gb);
            writeWbChannelReport(report_file, "b", b);

            const std::filesystem::path wb_preview_directory =
                preview_directory / "WB";
            std::filesystem::create_directories(wb_preview_directory);
            saveRaw16Png(
                wb_preview_directory / "wb_bayer16.png",
                preview_frame
            );
            saveRawPreviewPng(
                wb_preview_directory / "wb_preview8.png",
                preview_frame
            );
            saveRgb8Png(
                wb_preview_directory / "wb_demosaic.png",
                demosaic_preview
            );
            report_file << "preview.raw16="
                        << (wb_preview_directory / "wb_bayer16.png")
                        << '\n';
            report_file << "preview.visual8="
                        << (wb_preview_directory / "wb_preview8.png")
                        << '\n';
            report_file << "preview.demosaic_rgb8="
                        << (wb_preview_directory / "wb_demosaic.png")
                        << '\n';
        }

    }  // namespace

void runWbCalibrationFromFramesInternal(
    const CalibrationCaptureResult &capture,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory,
    const std::filesystem::path &preview_directory,
    const std::filesystem::path &blc_iq_file,
    const std::filesystem::path &dpc_iq_file,
    const std::filesystem::path &lsc_iq_file,
    const std::vector<WbRegion> *regions,
    const char *sample_mode
)
{
    const IspConfig blc_config = loadConfig(blc_iq_file);
    const IspConfig dpc_config = loadConfig(dpc_iq_file);
    const IspConfig lsc_config = loadConfig(lsc_iq_file);

    const std::vector<RawFrame> corrected_frames =
        applyCalibrationRawStages(
            capture,
            blc_config,
            dpc_config,
            lsc_config
        );

    const Wb_Calibration_Result result = regions == nullptr
        ? Calibration_WB(corrected_frames)
        : Calibration_WB(corrected_frames, *regions);

    WhiteBalanceConfig preview_config{};
    for (const CfaSite site : {
            CfaSite::R,
            CfaSite::Gr,
            CfaSite::Gb,
            CfaSite::B,
        })
    {
        const std::size_t channel = siteIndex(site);
        preview_config.gains[channel] = result.Channels[channel].gain;
    }
    const RawFrame preview_frame = applyWhiteBalance(
        corrected_frames.front(),
        preview_config
    );
    const RgbFrame demosaic_preview = demosaicBilinear(preview_frame);

    writeWbOutputs(
        iq_directory,
        report_directory,
        result,
        capture.nonzero_padding_bytes,
        preview_directory,
        preview_frame,
        demosaic_preview,
        blc_iq_file,
        dpc_iq_file,
        lsc_iq_file,
        sample_mode
    );
}

void runWbCalibrationFromFrames(
    const CalibrationCaptureResult &capture,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory,
    const std::filesystem::path &preview_directory,
    const std::filesystem::path &blc_iq_file,
    const std::filesystem::path &dpc_iq_file,
    const std::filesystem::path &lsc_iq_file
)
{
    runWbCalibrationFromFramesInternal(
        capture,
        iq_directory,
        report_directory,
        preview_directory,
        blc_iq_file,
        dpc_iq_file,
        lsc_iq_file,
        nullptr,
        "full_frame_gray_card"
    );
}

void runWbCalibrationFromColorCheckerFrames(
    const CalibrationCaptureResult &capture,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory,
    const std::filesystem::path &preview_directory,
    const std::filesystem::path &blc_iq_file,
    const std::filesystem::path &dpc_iq_file,
    const std::filesystem::path &lsc_iq_file
)
{
    if (capture.frames.empty())
    {
        throw std::invalid_argument(
            "No color-checker frames were provided for WB"
        );
    }

    const std::vector<WbRegion> regions =
        makeDefaultWbColorCheckerRegions(
            capture.frames.front().width,
            capture.frames.front().height
        );

    runWbCalibrationFromFramesInternal(
        capture,
        iq_directory,
        report_directory,
        preview_directory,
        blc_iq_file,
        dpc_iq_file,
        lsc_iq_file,
        &regions,
        "color_checker_neutral_row"
    );
}

void runWbCalibration(
    std::uint32_t frame_count,
    const std::filesystem::path &raw_directory,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory,
    const std::filesystem::path &preview_directory,
    const std::filesystem::path &blc_iq_file,
    const std::filesystem::path &dpc_iq_file,
    const std::filesystem::path &lsc_iq_file
)
{
    const CalibrationCaptureResult capture =
        captureCalibrationFrames(frame_count, raw_directory);

    runWbCalibrationFromFrames(
        capture,
        iq_directory,
        report_directory,
        preview_directory,
        blc_iq_file,
        dpc_iq_file,
        lsc_iq_file
    );
}

}  // namespace Isp
