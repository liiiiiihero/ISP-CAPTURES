#include "isp/blc_calibration_runner.hpp"
#include "isp/ccm_calibration_runner.hpp"
#include "isp/dpc_calibration_runner.hpp"
#include "isp/lsc_calibration_runner.hpp"
#include "isp/wb_calibration_runner.hpp"

#include "isp/calibration_capture.hpp"

#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <optional>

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
    enum class CalibrationPlan
    {
        Single,
        Through
    };

    struct CalibrationOptions
    {
        CalibrationPlan plan = CalibrationPlan::Single;
        std::optional<CalibrationStage> target_stage;
        std::filesystem::path relative_path;
        std::uint32_t frames = 16U;
    };
    struct StageSelection
    {
        CalibrationPlan plan = CalibrationPlan::Single;
        std::optional<CalibrationStage> target_stage;
    };

    std::string usage(const char *program)
    {
        return std::string("Usage: ") + program +
            " --stage <blc|dpc|lsc|wb|ccm|to_blc|to_dpc|to_lsc|to_wb|to_ccm|all> "
            "--path <session_root> [--frames <count>]";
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

    CalibrationStage parseCalibrationStageName(const std::string &value)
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

        throw std::invalid_argument(
            "Unknown calibration stage: " + value
        );
    }
    StageSelection parseStage(const std::string &value)
    {
        if (value == "all")
        {
            return StageSelection{
                CalibrationPlan::Through,
                CalibrationStage::Ccm
            };
        }

        const bool through = value.rfind("to_", 0) == 0U;
        const std::string stage_name = through ? value.substr(3U) : value;

        return StageSelection{
            through ? CalibrationPlan::Through
                    : CalibrationPlan::Single,
            parseCalibrationStageName(stage_name)
        };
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

                const StageSelection selection = parseStage(argv[++index]);
                options.plan = selection.plan;
                options.target_stage = selection.target_stage;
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
    const char *stageName(CalibrationStage stage)
    {
        switch (stage)
        {
            case CalibrationStage::Blc:
                return "BLC";
            case CalibrationStage::Dpc:
                return "DPC";
            case CalibrationStage::Lsc:
                return "LSC";
            case CalibrationStage::Wb:
                return "WB";
            case CalibrationStage::Ccm:
                return "CCM";
        }

        throw std::runtime_error("Invalid calibration stage");
    }
    void waitForStageReady(CalibrationStage stage)
    {
        std::cout
            << "\n[" << stageName(stage) << "] 请准备当前标定场景。\n";

        switch (stage)
        {
            case CalibrationStage::Blc:
                std::cout << "请遮挡镜头，准备暗场。\n";
                break;

            case CalibrationStage::Dpc:
                std::cout << "请准备 DPC 所需的测试场景。\n";
                break;

            case CalibrationStage::Lsc:
                std::cout << "请放置均匀平场板，并等待光源稳定。\n";
                break;

            case CalibrationStage::Wb:
                std::cout << "请准备灰卡和标准光源。\n";
                break;

            case CalibrationStage::Ccm:
                std::cout << "请准备色卡和标准光源。\n";
                break;
        }

        std::cout << "按 Enter 开始采集，输入 q 退出："
                << std::flush;

        std::string command;
        if (!std::getline(std::cin, command))
        {
            throw std::runtime_error(
                "Failed to read calibration command"
            );
        }

        if (command == "q" || command == "Q")
        {
            throw std::runtime_error(
                "Calibration cancelled by user"
            );
        }

        if (!command.empty())
        {
            throw std::invalid_argument(
                "Only Enter or q is accepted at this prompt"
            );
        }
    }
    std::filesystem::path stageRawDirectory(const std::filesystem::path &raw_directory,CalibrationStage stage)
    {
        return raw_directory / stageName(stage);
    }
    Isp::CalibrationCaptureResult captureContinuousStage(std::uint32_t frame_count,const std::filesystem::path &raw_directory,CalibrationStage stage)
    {
        const std::filesystem::path stage_directory =
            stageRawDirectory(raw_directory, stage);

        if (std::filesystem::exists(stage_directory))
        {
            if (!std::filesystem::is_directory(stage_directory))
            {
                throw std::runtime_error(
                    "Stage RAW path is not a directory: " +
                    stage_directory.string()
                );
            }

            if (!std::filesystem::is_empty(stage_directory))
            {
                throw std::runtime_error(
                    "Stage RAW directory is not empty: " +
                    stage_directory.string()
                );
            }
        }

        std::filesystem::create_directories(stage_directory);

        waitForStageReady(stage);

        std::cout
            << "[" << stageName(stage)
            << "] 开始采集 " << frame_count << " 帧。\n";

        Isp::CalibrationCaptureResult capture =
            Isp::captureCalibrationFrames(
                frame_count,
                stage_directory
            );

        std::cout
            << "[" << stageName(stage)
            << "] 采集完成，共 "
            << capture.frames.size()
            << " 帧。\n";

        return capture;
    }




    void prepareOutputDirectories(
        const std::filesystem::path &root ,
        std::filesystem::path &raw_directory,
        std::filesystem::path &iq_directory,
        std::filesystem::path &report_directory,
        std::filesystem::path &preview_directory)
    {
        raw_directory = root / "raw";
        iq_directory = root / "iq";
        report_directory = root / "report";
        preview_directory = root / "preview";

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
        std::filesystem::create_directories(preview_directory);
    }

}  // namespace
void runContinuousCalibration(
    const CalibrationOptions &options,
    const std::filesystem::path &raw_directory,
    const std::filesystem::path &iq_directory,
    const std::filesystem::path &report_directory,
    const std::filesystem::path &preview_directory
)
{
    if (!options.target_stage.has_value())
    {
        throw std::runtime_error(
            "A target stage is required for a through calibration"
        );
    }

    const std::filesystem::path blc_iq_file =
        iq_directory / "blc.conf";

    const std::filesystem::path dpc_iq_file =
        iq_directory / "dpc.conf";

    const std::filesystem::path lsc_iq_file =
        iq_directory / "lsc.conf";

    const std::filesystem::path wb_iq_file =
        iq_directory / "wb.conf";

    const Isp::CalibrationCaptureResult blc_capture =
        captureContinuousStage(
            options.frames,
            raw_directory,
            CalibrationStage::Blc
        );

    Isp::runBlcCalibrationFromFrames(
        blc_capture,
        iq_directory,
        report_directory
    );

    if (*options.target_stage == CalibrationStage::Blc)
    {
        return;
    }

    const Isp::CalibrationCaptureResult dpc_capture =
        captureContinuousStage(
            options.frames,
            raw_directory,
            CalibrationStage::Dpc
        );

    Isp::runDpcCalibrationFromFrames(
        dpc_capture,
        iq_directory,
        report_directory,
        preview_directory,
        blc_iq_file
    );

    if (*options.target_stage == CalibrationStage::Dpc)
    {
        return;
    }

    const Isp::CalibrationCaptureResult lsc_capture =
        captureContinuousStage(
            options.frames,
            raw_directory,
            CalibrationStage::Lsc
        );

    Isp::runLscCalibrationFromFrames(
        lsc_capture,
        iq_directory,
        report_directory,
        blc_iq_file,
        dpc_iq_file
    );

    if (*options.target_stage == CalibrationStage::Lsc)
    {
        return;
    }

    if (*options.target_stage == CalibrationStage::Wb)
    {
        const Isp::CalibrationCaptureResult wb_capture =
            captureContinuousStage(
                options.frames,
                raw_directory,
                CalibrationStage::Wb
            );

        Isp::runWbCalibrationFromFrames(
            wb_capture,
            iq_directory,
            report_directory,
            preview_directory,
            blc_iq_file,
            dpc_iq_file,
            lsc_iq_file
        );
        return;
    }

    const Isp::CalibrationCaptureResult ccm_capture =
        captureContinuousStage(
            options.frames,
            raw_directory,
            CalibrationStage::Ccm
        );

    Isp::runWbCalibrationFromColorCheckerFrames(
        ccm_capture,
        iq_directory,
        report_directory,
        preview_directory,
        blc_iq_file,
        dpc_iq_file,
        lsc_iq_file
    );

    Isp::runCcmCalibrationFromFrames(
        ccm_capture,
        iq_directory,
        report_directory,
        preview_directory,
        blc_iq_file,
        dpc_iq_file,
        lsc_iq_file,
        wb_iq_file
    );
}

void runSelectedCalibration(
        const CalibrationOptions &options,
        const std::filesystem::path &raw_directory,
        const std::filesystem::path &iq_directory,
        const std::filesystem::path &report_directory,
        const std::filesystem::path &preview_directory)
{
    if (options.plan == CalibrationPlan::Through)
    {
        runContinuousCalibration(
            options,
            raw_directory,
            iq_directory,
            report_directory,
            preview_directory
        );
        return;
    }
    if (!options.target_stage.has_value())
    {
            throw std::runtime_error(
                "A target stage is required for a selected calibration"
            );
        }

        switch (*options.target_stage)
        {
            case CalibrationStage::Blc:
                Isp::runBlcCalibration(
                    options.frames,
                    raw_directory,
                    iq_directory,
                    report_directory
                );
                return;

            case CalibrationStage::Dpc:
            {
                const std::filesystem::path blc_iq_file = iq_directory / "blc.conf";
                if (!std::filesystem::exists(blc_iq_file))
                {
                    throw std::runtime_error(
                        "DPC requires BLC parameters: " +
                        blc_iq_file.string()
                    );
                }
                Isp::runDpcCalibration(
                    options.frames,
                    raw_directory,
                    iq_directory,
                    report_directory,
                    preview_directory,
                    blc_iq_file
                );
                return;
            }
            case CalibrationStage::Lsc:
            {
                const std::filesystem::path blc_iq_file = iq_directory / "blc.conf";
                const std::filesystem::path dpc_iq_file = iq_directory / "dpc.conf";
                if (!std::filesystem::exists(blc_iq_file))
                {
                    throw std::runtime_error(
                        "LSC requires BLC parameters: " +
                        blc_iq_file.string()
                    );
                }
                if (!std::filesystem::exists(dpc_iq_file))
                {
                    throw std::runtime_error(
                        "LSC requires DPC parameters: " +
                        dpc_iq_file.string()
                    );
                }
                Isp::runLscCalibration(
                    options.frames,
                    raw_directory,
                    iq_directory,
                    report_directory,
                    blc_iq_file,
                    dpc_iq_file
                );
                return;
            }

            case CalibrationStage::Wb:
            {
                const std::filesystem::path blc_iq_file = iq_directory / "blc.conf";
                const std::filesystem::path dpc_iq_file = iq_directory / "dpc.conf";
                const std::filesystem::path lsc_iq_file = iq_directory / "lsc.conf";
                if (!std::filesystem::exists(blc_iq_file))
                {
                    throw std::runtime_error(
                        "WB requires BLC parameters: " +
                        blc_iq_file.string()
                    );
                }
                if (!std::filesystem::exists(dpc_iq_file))
                {
                    throw std::runtime_error(
                        "WB requires DPC parameters: " +
                        dpc_iq_file.string()
                    );
                }
                if (!std::filesystem::exists(lsc_iq_file))
                {
                    throw std::runtime_error(
                        "WB requires LSC parameters: " +
                        lsc_iq_file.string()
                    );
                }
                Isp::runWbCalibration(
                    options.frames,
                    raw_directory,
                    iq_directory,
                    report_directory,
                    preview_directory,
                    blc_iq_file,
                    dpc_iq_file,
                    lsc_iq_file
                );
                return;
            }
               

            case CalibrationStage::Ccm:
            {
                const std::filesystem::path blc_iq_file = iq_directory / "blc.conf";
                const std::filesystem::path dpc_iq_file = iq_directory / "dpc.conf";
                const std::filesystem::path lsc_iq_file = iq_directory / "lsc.conf";
                const std::filesystem::path wb_iq_file = iq_directory / "wb.conf";
                if (!std::filesystem::exists(blc_iq_file))
                {
                    throw std::runtime_error(
                        "CCM requires BLC parameters: " +
                        blc_iq_file.string()
                    );
                }
                if (!std::filesystem::exists(dpc_iq_file))
                {
                    throw std::runtime_error(
                        "CCM requires DPC parameters: " +
                        dpc_iq_file.string()
                    );
                }
                if (!std::filesystem::exists(lsc_iq_file))
                {
                    throw std::runtime_error(
                        "CCM requires LSC parameters: " +
                        lsc_iq_file.string()
                    );
                }
                if (!std::filesystem::exists(wb_iq_file))
                {
                    throw std::runtime_error(
                        "CCM requires WB parameters: " +
                        wb_iq_file.string()
                    );
                }
                Isp::runCcmCalibration(
                    options.frames,
                    raw_directory,
                    iq_directory,
                    report_directory,
                    preview_directory,
                    blc_iq_file,
                    dpc_iq_file,
                    lsc_iq_file,
                    wb_iq_file
                );
                return;
            }
        
               
    }
    throw std::runtime_error("Invalid calibration stage");
}


    int main(int argc, char **argv)
    {
        try
        {
            const CalibrationOptions options = parseArguments(argc, argv);
            const std::filesystem::path calibration_root = std::filesystem::path(kCalibrationBaseDirectory) / options.relative_path;
            std::filesystem::path raw_directory;
            std::filesystem::path iq_directory;
            std::filesystem::path report_directory;
            std::filesystem::path preview_directory;

            prepareOutputDirectories(
                calibration_root,
                raw_directory,
                iq_directory,
                report_directory,
                preview_directory
            );
           
            runSelectedCalibration(
                options,
                raw_directory,
                iq_directory,
                report_directory,
                preview_directory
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
