#include "isp/blc_calibration_runner.hpp"

#include "isp/blc_calibration.hpp"
#include "isp/calibration_capture.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <vector>

namespace Isp
{
namespace
{

    void writeBlcOutputs(
        const std::filesystem::path &iq_directory,
        const std::filesystem::path &report_directory,
        const Blc_Calibration_Result &result,
        std::uint64_t nonzero_padding_bytes
    )
    {
        const auto &r = result.Channels[siteIndex(CfaSite::R)];
        const auto &gr = result.Channels[siteIndex(CfaSite::Gr)];
        const auto &gb = result.Channels[siteIndex(CfaSite::Gb)];
        const auto &b = result.Channels[siteIndex(CfaSite::B)];

        std::ofstream iq_file(iq_directory / "blc.conf");
        if (!iq_file)
        {
            throw std::runtime_error("Failed to create blc.conf");
        }

        iq_file << "black.r=" << r.candidate_leevel << '\n';
        iq_file << "black.gr=" << gr.candidate_leevel << '\n';
        iq_file << "black.gb=" << gb.candidate_leevel << '\n';
        iq_file << "black.b=" << b.candidate_leevel << '\n';

        std::ofstream report_file(report_directory / "blc_report.txt");
        if (!report_file)
        {
            throw std::runtime_error("Failed to create blc_report.txt");
        }

        report_file << std::fixed << std::setprecision(3);
        report_file << "stage=blc\n";
        report_file << "frame_count=" << result.frame_count << '\n';
        report_file << "stable=" << std::boolalpha << result.stable << '\n';
        report_file << "raw.nonzero_padding_bytes="
                    << nonzero_padding_bytes << '\n';

        report_file << "r.sample_count=" << r.sample_count << '\n';
        report_file << "r.mean=" << r.mean << '\n';
        report_file << "r.median=" << r.median << '\n';
        report_file << "r.standard_deviation=" << r.standard_deviation << '\n';
        report_file << "r.frame_median_min=" << r.frame_median_min << '\n';
        report_file << "r.frame_median_max=" << r.frame_median_max << '\n';

        report_file << "gr.sample_count=" << gr.sample_count << '\n';
        report_file << "gr.mean=" << gr.mean << '\n';
        report_file << "gr.median=" << gr.median << '\n';
        report_file << "gr.standard_deviation=" << gr.standard_deviation << '\n';
        report_file << "gr.frame_median_min=" << gr.frame_median_min << '\n';
        report_file << "gr.frame_median_max=" << gr.frame_median_max << '\n';

        report_file << "gb.sample_count=" << gb.sample_count << '\n';
        report_file << "gb.mean=" << gb.mean << '\n';
        report_file << "gb.median=" << gb.median << '\n';
        report_file << "gb.standard_deviation=" << gb.standard_deviation << '\n';
        report_file << "gb.frame_median_min=" << gb.frame_median_min << '\n';
        report_file << "gb.frame_median_max=" << gb.frame_median_max << '\n';

        report_file << "b.sample_count=" << b.sample_count << '\n';
        report_file << "b.mean=" << b.mean << '\n';
        report_file << "b.median=" << b.median << '\n';
        report_file << "b.standard_deviation=" << b.standard_deviation << '\n';
        report_file << "b.frame_median_min=" << b.frame_median_min << '\n';
        report_file << "b.frame_median_max=" << b.frame_median_max << '\n';
    }

}  // namespace

void runBlcCalibrationFromFrames(
    const CalibrationCaptureResult &capture,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory
)
{
    const Blc_Calibration_Result result = Calibration_BLC(capture.frames);

    writeBlcOutputs(
        iq_directory,
        report_directory,
        result,
        capture.nonzero_padding_bytes
    );
}

void runBlcCalibration(
    std::uint32_t frame_count,
    const std::filesystem::path &raw_directory,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory
)
{
    const CalibrationCaptureResult capture = captureCalibrationFrames( frame_count, raw_directory);

    runBlcCalibrationFromFrames(
        capture,
        iq_directory,
        report_directory
    );
}
}  // namespace Isp
