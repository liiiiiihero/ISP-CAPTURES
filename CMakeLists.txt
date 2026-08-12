cmake_minimum_required(VERSION 3.16)

project(capture_isp_q6a LANGUAGES CXX)

include(GNUInstallDirs)

set(
    CAPTURE_ISP_CONFIG_INSTALL_DIR
    "/etc/capture-isp-q6a"
    CACHE PATH
    "Install directory for capture_isp_q6a configuration files"
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(apps/q6a-capture)
add_subdirectory(apps/isp-pipeline)