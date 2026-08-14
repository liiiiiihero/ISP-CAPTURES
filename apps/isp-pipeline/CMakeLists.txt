cmake_minimum_required(VERSION 3.16)

project(isp_learning_reference LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenCV 4 REQUIRED COMPONENTS core imgcodecs)

add_library(isp_reference
    src/raw10.cpp  
    src/BLC/black_level.cpp 
    src/BLC/blc_calibration.cpp
    src/LSC/lens_shading.cpp
    src/LSC/lsc_calibration.cpp
    src/DPC/defective_pixel.cpp
    src/DPC/dpc_calibration.cpp
    src/WB/white_balance.cpp
    src/WB/wb_calibration.cpp
    src/DEMOSAIC/demosaic.cpp
    src/CCM/color_matrix.cpp
    src/CCM/ccm_calibration.cpp
    src/GAMMA/gamma.cpp
    src/image_io.cpp
    src/statistics.cpp
    src/config.cpp
    src/isp_pipeline.cpp
)

target_include_directories(isp_reference
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(isp_reference PRIVATE ${OpenCV_LIBS})
target_compile_options(isp_reference PRIVATE -Wall -Wextra -Wpedantic)

add_executable(capture_isp_q6a apps/pipeline.cpp)
target_link_libraries(capture_isp_q6a PRIVATE isp_reference q6a_v4l2_raw_core)
target_compile_options(capture_isp_q6a PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions( capture_isp_q6a PRIVATE CAPTURE_ISP_CONFIG_DIR="${CAPTURE_ISP_CONFIG_INSTALL_DIR}")

add_executable(isp_calibrate
    apps/calibration.cpp
    src/common/calibration_capture.cpp
    src/common/calibration_preprocess.cpp
    src/BLC/blc_calibration_runner.cpp
    src/DPC/dpc_calibration_runner.cpp
    src/LSC/lsc_calibration_runner.cpp
    src/WB/wb_calibration_runner.cpp
    src/CCM/ccm_calibration_runner.cpp
)
target_link_libraries( isp_calibrate PRIVATE isp_reference q6a_v4l2_raw_core)
target_compile_options( isp_calibrate PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(isp_calibrate PRIVATE CAPTURE_ISP_CONFIG_DIR="${CAPTURE_ISP_CONFIG_INSTALL_DIR}")

install(
    TARGETS capture_isp_q6a isp_calibrate
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(
    FILES 
        configs/imx415_learning.conf
    DESTINATION ${CAPTURE_ISP_CONFIG_INSTALL_DIR}

)
