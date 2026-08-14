#include "isp/dpc_calibration_runner.hpp"

#include "isp/black_level.hpp"
#include "isp/calibration_capture.hpp"
#include "isp/config.hpp"
#include "isp/dpc_calibration.hpp"
#include "isp/defective_pixel.hpp"
#include "isp/image_io.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <vector>

namespace Isp
{
    namespace
    {

        void writeDpcOutputs(
            const std::filesystem::path &iq_directory,
            const std::filesystem::path &report_directory,
            const Dpc_Calibration_Result &result,
            std::uint64_t nonzero_padding_bytes,
            const std::filesystem::path &preview_directory,
            const RawFrame &preview_frame,
            const std::filesystem::path &blc_iq_file
        )
        {
            std::ofstream iq_file(iq_directory / "dpc.conf");
            if (!iq_file)
            {
                throw std::runtime_error("Failed to create dpc.conf");
            }

            iq_file << "dpc.enabled=true\n";
            iq_file << "dpc.threshold=" << result.candidate_threshold << '\n';

            std::ofstream report_file(report_directory / "dpc_report.txt");
            if (!report_file)
            {
                throw std::runtime_error("Failed to create dpc_report.txt");
            }

            report_file << std::fixed << std::setprecision(3);
            report_file << "stage=dpc\n";
            report_file << "frame_count=" << result.frame_count << '\n';
            report_file << "blc_iq_file=" << blc_iq_file << '\n';
            report_file << "raw.nonzero_padding_bytes="
                        << nonzero_padding_bytes << '\n';
            report_file << "sample_count=" << result.sample_count << '\n';
            report_file << "mean_residual=" << result.mean_residual << '\n';
            report_file << "standard_deviation="
                        << result.standard_deviation << '\n';
            report_file << "median_residual="
                        << result.median_residual << '\n';
            report_file << "maximum_residual="
                        << result.maximum_residual << '\n';
            report_file << "candidate_threshold="
                        << result.candidate_threshold << '\n';
            report_file << "candidate_count="
                        << result.candidate_count << '\n';

            const std::filesystem::path dpc_preview_directory =
                preview_directory / "DPC";
            std::filesystem::create_directories(dpc_preview_directory);
            saveRaw16Png(
                dpc_preview_directory / "dpc_bayer16.png",
                preview_frame
            );
            saveRawPreviewPng(
                dpc_preview_directory / "dpc_preview8.png",
                preview_frame
            );
            report_file << "preview.raw16="
                        << (dpc_preview_directory / "dpc_bayer16.png")
                        << '\n';
            report_file << "preview.visual8="
                        << (dpc_preview_directory / "dpc_preview8.png")
                        << '\n';
        }

    }  // namespace
    void runDpcCalibrationFromFrames(
    const CalibrationCaptureResult &capture,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory,
    const std::filesystem::path &preview_directory,
    const std::filesystem::path &blc_iq_file
    )
    {
        const IspConfig blc_config = loadConfig(blc_iq_file);
        std::vector<RawFrame> blc_frames;
        blc_frames.reserve(capture.frames.size());
        for (const RawFrame &raw_frame : capture.frames)
        {
            blc_frames.push_back(
                applyBlackLevel(
                    raw_frame,
                    blc_config.black_level
                )
            );
        }

        const Dpc_Calibration_Result result = Calibration_DPC(blc_frames);

        const DefectivePixelConfig preview_config{
            true,
            result.candidate_threshold
        };
        const RawFrame preview_frame = correctDefectivePixels(
            blc_frames.front(),
            preview_config
        );

        writeDpcOutputs(
            iq_directory,
            report_directory,
            result,
            capture.nonzero_padding_bytes,
            preview_directory,
            preview_frame,
            blc_iq_file
        );
    }

    void runDpcCalibration(
        std::uint32_t frame_count,
        const std::filesystem::path &raw_directory,
        const std::filesystem::path &iq_directory,
        const std::filesystem::path &report_directory,
        const std::filesystem::path &preview_directory,
        const std::filesystem::path &blc_iq_file
    )
    {
        const CalibrationCaptureResult capture =captureCalibrationFrames(
            frame_count,
            raw_directory
        );
        runDpcCalibrationFromFrames(
            capture,
            iq_directory,
            report_directory,
            preview_directory,
            blc_iq_file
        );
    }

}  // namespace Isp
