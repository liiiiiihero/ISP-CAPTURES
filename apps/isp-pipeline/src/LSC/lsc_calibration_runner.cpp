#include "isp/lsc_calibration_runner.hpp"

#include "isp/black_level.hpp"
#include "isp/calibration_capture.hpp"
#include "isp/config.hpp"
#include "isp/defective_pixel.hpp"
#include "isp/lsc_calibration.hpp"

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

        void writeLscChannelReport(
            std::ofstream &report_file,
            const char *name,
            const Lsc_Calibration &statistics
        )
        {
            report_file << name << ".sample_count="
                        << statistics.sample_count << '\n';

            report_file << name << ".center_sample_count="
                        << statistics.center_sample_count << '\n';

            report_file << name << ".center_mean="
                        << statistics.center_mean << '\n';

            report_file << name << ".mean_signal="
                        << statistics.mean_signal << '\n';

            report_file << name << ".standard_deviation="
                        << statistics.standard_deviation << '\n';

            report_file << name << ".candidate_strength="
                        << statistics.candidate_strength << '\n';
        }

        void writeLscOutputs(
            const std::filesystem::path &iq_directory,
            const std::filesystem::path &report_directory,
            const Lsc_Calibration_Result &result,
            std::uint64_t nonzero_padding_bytes,
            const std::filesystem::path &blc_iq_file,
            const std::filesystem::path &dpc_iq_file,
            float max_gain
        )
        {
            const auto &r =
                result.Channels[siteIndex(CfaSite::R)];

            const auto &gr =
                result.Channels[siteIndex(CfaSite::Gr)];

            const auto &gb =
                result.Channels[siteIndex(CfaSite::Gb)];

            const auto &b =
                result.Channels[siteIndex(CfaSite::B)];

            std::ofstream iq_file(iq_directory / "lsc.conf");
            if (!iq_file)
            {
                throw std::runtime_error(
                    "Failed to create lsc.conf"
                );
            }

            iq_file << "lsc.enabled=true\n";
            iq_file << "lsc.r_strength="
                    << r.candidate_strength << '\n';
            iq_file << "lsc.gr_strength="
                    << gr.candidate_strength << '\n';
            iq_file << "lsc.gb_strength="
                    << gb.candidate_strength << '\n';
            iq_file << "lsc.b_strength="
                    << b.candidate_strength << '\n';
            iq_file << "lsc.max_gain="
                    << max_gain << '\n';

            std::ofstream report_file(
                report_directory / "lsc_report.txt"
            );

            if (!report_file)
            {
                throw std::runtime_error(
                    "Failed to create lsc_report.txt"
                );
            }

            report_file << std::fixed << std::setprecision(3);

            report_file << "stage=lsc\n";
            report_file << "frame_count="
                        << result.frame_count << '\n';

            report_file << "blc_iq_file="
                        << blc_iq_file << '\n';

            report_file << "dpc_iq_file="
                        << dpc_iq_file << '\n';

            report_file << "raw.nonzero_padding_bytes="
                        << nonzero_padding_bytes << '\n';

            report_file << "lsc.max_gain="
                        << max_gain << '\n';

            writeLscChannelReport(report_file, "r", r);
            writeLscChannelReport(report_file, "gr", gr);
            writeLscChannelReport(report_file, "gb", gb);
            writeLscChannelReport(report_file, "b", b);
        }

    }  // namespace

    void runLscCalibrationFromFrames(
    const CalibrationCaptureResult &capture,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory,
    const std::filesystem::path &blc_iq_file,
    const std::filesystem::path &dpc_iq_file
    )
    {
        const std::filesystem::path config_directory = CAPTURE_ISP_CONFIG_DIR;
        const std::filesystem::path isp_config_path = config_directory / "imx415_learning.conf";
        const IspConfig base_config = loadConfig(isp_config_path);
        const IspConfig blc_config = loadConfig(blc_iq_file);
        const IspConfig dpc_config = loadConfig(dpc_iq_file);

        std::vector<RawFrame> corrected_frames;
        corrected_frames.reserve(capture.frames.size());

        for (const RawFrame &raw_frame : capture.frames)
        {
            const RawFrame blc_frame = applyBlackLevel( raw_frame, blc_config.black_level);
            const RawFrame dpc_frame = correctDefectivePixels( blc_frame, dpc_config.defective_pixel);

            corrected_frames.push_back(dpc_frame);
        }
        const Lsc_Calibration_Result result = Calibration_LSC(corrected_frames);

        writeLscOutputs(
            iq_directory,
            report_directory,
            result,
            capture.nonzero_padding_bytes,
            blc_iq_file,
            dpc_iq_file,
            base_config.lens_shading.max_gain
        );
    }
    void runLscCalibration(
        std::uint32_t frame_count,
        const std::filesystem::path &raw_directory,
        const std::filesystem::path &iq_directory,
        const std::filesystem::path &report_directory,
        const std::filesystem::path &blc_iq_file,
        const std::filesystem::path &dpc_iq_file
    )
    {
        const CalibrationCaptureResult capture = captureCalibrationFrames(frame_count, raw_directory);
        runLscCalibrationFromFrames(
            capture,
            iq_directory,
            report_directory,
            blc_iq_file,
            dpc_iq_file
        );
    }

}  // namespace Isp