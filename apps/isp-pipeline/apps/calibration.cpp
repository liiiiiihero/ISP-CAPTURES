#include "app_config.hpp"
#include "capture_session.hpp"
#include "isp/blc_calibration.hpp"
#include "isp/config.hpp"
#include "isp/raw10.hpp"
#include "isp/types.hpp"

#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#ifndef CAPTURE_ISP_CONFIG_DIR
#error "CAPTURE_ISP_CONFIG_DIR must be defined by CMake"
#endif
constexpr const char *kCalibrationBaseDirectory ="/home/radxa/userwork/calibration";

namespace
{

    enum class CalibrationStage
    {
        Blc,
        Dpc,
        Lsc,
        Wb,
        Ccm
    };

    struct CalibrationOptions
    {
        CalibrationStage stage = CalibrationStage::Blc;
        std::filesystem::path relative_path;
        std::uint32_t frames = 16U;
    };

    std::string usage(const char *program)
    {
        return std::string("Usage: ") + program +
            " --stage <blc|dpc|lsc|wb|ccm> "
            "--root <capture_root> [--frames <count>]";
    }

    std::uint32_t parseFrameCount(const std::string &value)
    {
        std::uint64_t parsed_value = 0U;

        const auto result = std::from_chars( value.data(), value.data() + value.size(), parsed_value);

        if (result.ec != std::errc{} ||
            result.ptr != value.data() + value.size() ||
            parsed_value == 0U ||
            parsed_value > std::numeric_limits<std::uint32_t>::max())
        {
            throw std::invalid_argument(
                "--frames must be an integer between 1 and 4294967295"
            );
        }

        return static_cast<std::uint32_t>(parsed_value);
    }

    CalibrationStage parseStage(const std::string &value)
    {
        if (value == "blc")
        {
            return CalibrationStage::Blc;
        }

        if (value == "dpc")
        {
            return CalibrationStage::Dpc;
        }

        if (value == "lsc")
        {
            return CalibrationStage::Lsc;
        }

        if (value == "wb")
        {
            return CalibrationStage::Wb;
        }

        if (value == "ccm")
        {
            return CalibrationStage::Ccm;
        }

        throw std::invalid_argument( "Unknown calibration stage: " + value );
    }

    CalibrationOptions parseArguments(int argc, char **argv)
    {
        CalibrationOptions options;
        bool stage_provided = false;
        bool path_provided = false;

        for (int index = 1; index < argc; ++index)
        {
            const std::string argument = argv[index];
            if (argument == "--stage")
            {
                if (index + 1 >= argc)
                {
                    throw std::invalid_argument(
                        "--stage requires a value"
                    );
                }

                options.stage = parseStage(argv[++index]);
                stage_provided = true;
            }
            else if (argument == "--path")
            {
                if (index + 1 >= argc)
                {
                    throw std::invalid_argument(
                        "--path requires a value"
                    );
                }

                options.relative_path = argv[++index];
                path_provided = true;
            }
            else if (argument == "--frames")
            {
                if (index + 1 >= argc)
                {
                    throw std::invalid_argument(
                        "--frames requires a value"
                    );
                }

                options.frames = parseFrameCount(argv[++index]);
            }
            else if (argument == "--help" || argument == "-h")
            {
                std::cout << usage(argv[0]) << '\n';
                std::exit(0);
            }
            else
            {
                throw std::invalid_argument(
                    "Unknown argument: " + argument
                );
            }
        }

        if (!stage_provided)
        {
            throw std::invalid_argument(
                "--stage is required"
            );
        }

        if (!path_provided || options.relative_path.empty())
        {
            throw std::invalid_argument(
                "--path is required and cannot be empty"
            );
        }
        if (options.relative_path.is_absolute())
        {
            throw std::invalid_argument(
                "--path must be a relative path"
            );
        }

        for (const std::filesystem::path &component : options.relative_path)
        {
            if (component == std::filesystem::path(".."))
            {
                throw std::invalid_argument(
                    "--path cannot contain '..'"
                );
            }
        }           

        return options;
    }

    void prepareOutputDirectories(
        const std::filesystem::path &root ,
        std::filesystem::path &raw_directory,
        std::filesystem::path &iq_directory,
        std::filesystem::path &report_directory)
    {
        raw_directory = root / "raw";
        iq_directory = root / "iq";
        report_directory = root / "report";

        if (std::filesystem::exists(raw_directory))
        {
            if (!std::filesystem::is_directory(raw_directory))
            {
                throw std::runtime_error(
                    "RAW path exists but is not a directory: " +
                    raw_directory.string()
                );
            }

            if (!std::filesystem::is_empty(raw_directory))
            {
                throw std::runtime_error(
                    "RAW directory is not empty; use a new calibration root: " +
                    raw_directory.string()
                );
            }
        }

        std::filesystem::create_directories(raw_directory);
        std::filesystem::create_directories(iq_directory);
        std::filesystem::create_directories(report_directory);
    }

    void writeBlcOutputs(
        const std::filesystem::path &iq_directory,
        const std::filesystem::path &report_directory,
        const Isp::Blc_Calibration_Result &result,
        std::uint64_t nonzero_padding_bytes)
    {
        const auto &r = result.Channels[Isp::siteIndex(Isp::CfaSite::R)];
        const auto &gr = result.Channels[Isp::siteIndex(Isp::CfaSite::Gr)];
        const auto &gb = result.Channels[Isp::siteIndex(Isp::CfaSite::Gb)];
        const auto &b = result.Channels[Isp::siteIndex(Isp::CfaSite::B)];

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

    void runBlcCalibration(
        const CalibrationOptions &options,
        const std::filesystem::path &raw_directory,
        const std::filesystem::path &iq_directory,
        const std::filesystem::path &report_directory)
    {
        const std::filesystem::path config_directory = CAPTURE_ISP_CONFIG_DIR;
        const std::filesystem::path capture_config_path = config_directory / "imx415-raw.conf";
        const std::filesystem::path isp_config_path = config_directory / "imx415_learning.conf";
        q6a::AppConfig capture_config = q6a::load_config(capture_config_path.string());
        Isp::IspConfig isp_config = Isp::loadConfig(isp_config_path);

        capture_config.output_directory = raw_directory.string();
        capture_config.capture_count = options.frames;

        const q6a::CaptureResult capture_result = q6a::run_capture(capture_config);

        if (capture_result.frames.size() != options.frames)
        {
            throw std::runtime_error(
                "Captured frame count does not match requested frame count"
            );
        }

        const std::uint64_t expected_raw_bytes = static_cast<std::uint64_t>(isp_config.raw.height) * static_cast<std::uint64_t>(isp_config.raw.stride);

        if (capture_result.format.height != isp_config.raw.height ||
            capture_result.format.width != isp_config.raw.width ||
            capture_result.format.bytes_per_line != isp_config.raw.stride ||
            capture_result.format.size_image != expected_raw_bytes)
        {
            throw std::runtime_error(
                "Capture format does not match ISP RAW format"
            );
        }

        std::vector<Isp::RawFrame> dark_frames;
        dark_frames.reserve(capture_result.frames.size());
        std::uint64_t nonzero_padding_bytes = 0U;

        for (const q6a::FrameMetadata &metadata : capture_result.frames)
        {
            if (metadata.bytes_used != expected_raw_bytes)
            {
                throw std::runtime_error(
                    "Captured RAW byte count does not match ISP format"
                );
            }

            Isp::Raw10UnpackReport unpack_report{};
            dark_frames.push_back(
                Isp::unpackRaw10(
                    metadata.file,
                    isp_config.raw,
                    unpack_report
                )
            );

            nonzero_padding_bytes += unpack_report.nonzero_padding_bytes;
        }

        const Isp::Blc_Calibration_Result result = Isp::Calibration_BLC(dark_frames);

        writeBlcOutputs(
            iq_directory,
            report_directory,
            result,
            nonzero_padding_bytes
        );
    }

    }  // namespace

    int main(int argc, char **argv)
    {
        try
        {
            const CalibrationOptions options = parseArguments(argc, argv);
            const std::filesystem::path calibration_root = std::filesystem::path(kCalibrationBaseDirectory) / options.relative_path;
            std::filesystem::path raw_directory;
            std::filesystem::path iq_directory;
            std::filesystem::path report_directory;

            prepareOutputDirectories(
                calibration_root,
                raw_directory,
                iq_directory,
                report_directory
            );
           

            runBlcCalibration(
                options,
                raw_directory,
                iq_directory,
                report_directory
            );

            std::cout << "Calibration completed: "
                    << calibration_root << '\n';

            return 0;
        }
        catch (const std::exception &error)
        {
            std::cerr << "Error: " << error.what() << '\n';
            return 1;
        }
}
