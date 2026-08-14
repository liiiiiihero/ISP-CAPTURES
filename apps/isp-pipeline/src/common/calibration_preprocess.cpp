#include "isp/calibration_preprocess.hpp"

#include "isp/black_level.hpp"
#include "isp/defective_pixel.hpp"
#include "isp/lens_shading.hpp"
#include "isp/white_balance.hpp"

#include <utility>

namespace Isp
{

std::vector<RawFrame> applyCalibrationRawStages(
    const CalibrationCaptureResult &capture,
    const IspConfig &blc_config,
    const IspConfig &dpc_config,
    const IspConfig &lsc_config,
    const IspConfig *wb_config
)
{
    std::vector<RawFrame> output;
    output.reserve(capture.frames.size());

    for (const RawFrame &raw_frame : capture.frames)
    {
        RawFrame frame = applyBlackLevel(
            raw_frame,
            blc_config.black_level
        );
        frame = correctDefectivePixels(
            frame,
            dpc_config.defective_pixel
        );
        frame = applyLensShading(
            frame,
            lsc_config.lens_shading
        );

        if (wb_config != nullptr)
        {
            frame = applyWhiteBalance(
                frame,
                wb_config->white_balance
            );
        }

        output.push_back(std::move(frame));
    }

    return output;
}

}  // namespace Isp
