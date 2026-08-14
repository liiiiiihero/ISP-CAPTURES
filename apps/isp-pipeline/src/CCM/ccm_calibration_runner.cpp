#include "isp/ccm_calibration_runner.hpp"

#include "isp/calibration_preprocess.hpp"
#include "isp/ccm_calibration.hpp"
#include "isp/color_matrix.hpp"
#include "isp/config.hpp"
#include "isp/demosaic.hpp"
#include "isp/gamma.hpp"
#include "isp/image_io.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <vector>

#ifndef CAPTURE_ISP_CONFIG_DIR
#error "CAPTURE_ISP_CONFIG_DIR must be defined by CMake"
#endif

namespace Isp
{
namespace
{

void writeCcmOutputs(
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory,
    const Ccm_Calibration_Result &result,
    std::uint64_t nonzero_padding_bytes,
    const std::filesystem::path &preview_directory,
    const RgbFrame &linear_preview,
    const RgbFrame &gamma_preview,
    const std::filesystem::path &blc_iq_file,
    const std::filesystem::path &dpc_iq_file,
    const std::filesystem::path &lsc_iq_file,
    const std::filesystem::path &wb_iq_file
)
{
    std::ofstream iq_file(iq_directory / "ccm.conf");
    if (!iq_file)
    {
        throw std::runtime_error("Failed to create ccm.conf");
    }

    iq_file << std::setprecision(8);
    iq_file << "ccm.row0="
            << result.matrix[0] << ','
            << result.matrix[1] << ','
            << result.matrix[2] << '\n';
    iq_file << "ccm.row1="
            << result.matrix[3] << ','
            << result.matrix[4] << ','
            << result.matrix[5] << '\n';
    iq_file << "ccm.row2="
            << result.matrix[6] << ','
            << result.matrix[7] << ','
            << result.matrix[8] << '\n';

    std::ofstream report_file(report_directory / "ccm_report.txt");
    if (!report_file)
    {
        throw std::runtime_error("Failed to create ccm_report.txt");
    }

    report_file << std::fixed << std::setprecision(8);
    report_file << "stage=ccm\n";
    report_file << "frame_count=" << result.frame_count << '\n';
    report_file << "patch_count=" << result.patch_count << '\n';
    report_file << "rms_error=" << result.rms_error << '\n';
    report_file << "blc_iq_file=" << blc_iq_file << '\n';
    report_file << "dpc_iq_file=" << dpc_iq_file << '\n';
    report_file << "lsc_iq_file=" << lsc_iq_file << '\n';
    report_file << "wb_iq_file=" << wb_iq_file << '\n';
    report_file << "raw.nonzero_padding_bytes="
                << nonzero_padding_bytes << '\n';

    const std::filesystem::path ccm_preview_directory =
        preview_directory / "CCM";
    std::filesystem::create_directories(ccm_preview_directory);
    saveRgb16Png(
        ccm_preview_directory / "ccm_linear.png",
        linear_preview
    );
    saveRgb8Png(
        ccm_preview_directory / "ccm_gamma.png",
        gamma_preview
    );
    report_file << "preview.linear_rgb16="
                << (ccm_preview_directory / "ccm_linear.png")
                << '\n';
    report_file << "preview.gamma_rgb8="
                << (ccm_preview_directory / "ccm_gamma.png")
                << '\n';
}

}  // namespace

void runCcmCalibrationFromFrames(
    const CalibrationCaptureResult &capture,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory,
    const std::filesystem::path &preview_directory,
    const std::filesystem::path &blc_iq_file,
    const std::filesystem::path &dpc_iq_file,
    const std::filesystem::path &lsc_iq_file,
    const std::filesystem::path &wb_iq_file
)
{
    const IspConfig blc_config = loadConfig(blc_iq_file);
    const IspConfig dpc_config = loadConfig(dpc_iq_file);
    const IspConfig lsc_config = loadConfig(lsc_iq_file);
    const IspConfig wb_config = loadConfig(wb_iq_file);

    const std::vector<RawFrame> corrected_frames =
        applyCalibrationRawStages(
            capture,
            blc_config,
            dpc_config,
            lsc_config,
            &wb_config
        );

    if (corrected_frames.empty())
    {
        throw std::invalid_argument(
            "No corrected RAW frames were provided for CCM"
        );
    }

    std::vector<RgbFrame> rgb_frames;
    rgb_frames.reserve(corrected_frames.size());
    for (const RawFrame &frame : corrected_frames)
    {
        rgb_frames.push_back(demosaicBilinear(frame));
    }

    const RgbFrame &reference = rgb_frames.front();
    const std::vector<CcmPatch> patches =
        makeDefaultCcmPatches(reference.width, reference.height);
    const Ccm_Calibration_Result result =
        Calibration_CCM(rgb_frames, patches);

    ColorMatrixConfig preview_ccm_config{};
    preview_ccm_config.matrix = result.matrix;
    const RgbFrame linear_preview = applyColorMatrix(
        rgb_frames.front(),
        preview_ccm_config
    );

    const std::filesystem::path config_directory = CAPTURE_ISP_CONFIG_DIR;
    const IspConfig base_config = loadConfig(
        config_directory / "imx415_learning.conf"
    );
    const RgbFrame gamma_preview = applyGamma(
        linear_preview,
        base_config.gamma
    );

    writeCcmOutputs(
        iq_directory,
        report_directory,
        result,
        capture.nonzero_padding_bytes,
        preview_directory,
        linear_preview,
        gamma_preview,
        blc_iq_file,
        dpc_iq_file,
        lsc_iq_file,
        wb_iq_file
    );
}

void runCcmCalibration(
    std::uint32_t frame_count,
    const std::filesystem::path &raw_directory,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory,
    const std::filesystem::path &preview_directory,
    const std::filesystem::path &blc_iq_file,
    const std::filesystem::path &dpc_iq_file,
    const std::filesystem::path &lsc_iq_file,
    const std::filesystem::path &wb_iq_file
)
{
    const CalibrationCaptureResult capture =
        captureCalibrationFrames(frame_count, raw_directory);

    runCcmCalibrationFromFrames(
        capture,
        iq_directory,
        report_directory,
        preview_directory,
        blc_iq_file,
        dpc_iq_file,
        lsc_iq_file,
        wb_iq_file
    );
}

}  // namespace Isp
