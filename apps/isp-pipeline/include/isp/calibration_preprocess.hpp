#pragma once

#include <vector>

#include "isp/calibration_capture.hpp"
#include "isp/config.hpp"

namespace Isp
{

// Apply the calibration stages that must precede a color calibration stage.
// The WB configuration is optional because WB itself is calibrated in Bayer
// space, before white balance can be applied.
std::vector<RawFrame> applyCalibrationRawStages(
    const CalibrationCaptureResult &capture,
    const IspConfig &blc_config,
    const IspConfig &dpc_config,
    const IspConfig &lsc_config,
    const IspConfig *wb_config = nullptr
);

}  // namespace Isp
