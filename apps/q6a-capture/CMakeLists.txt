cmake_minimum_required(VERSION 3.16)

project(q6a_v4l2_raw VERSION 1.0.1 LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -Wpedantic)

add_library(q6a_v4l2_raw_core
    src/config.cpp
    src/media_graph.cpp
    src/v4l2_device.cpp
    src/raw_writer.cpp
    src/metadata.cpp
    src/capture_session.cpp
    src/diagnostics.cpp
)

target_include_directories(q6a_v4l2_raw_core PUBLIC include)

add_executable(q6a-v4l2-raw src/main.cpp)
target_link_libraries(q6a-v4l2-raw PRIVATE q6a_v4l2_raw_core)

add_executable(q6a-v4l2-diag tools/q6a_v4l2_diag.cpp)
target_link_libraries(q6a-v4l2-diag PRIVATE q6a_v4l2_raw_core)

add_executable(q6a-v4l2-raw-config tools/q6a_v4l2_config.cpp)
target_link_libraries(q6a-v4l2-raw-config PRIVATE q6a_v4l2_raw_core)

install(TARGETS q6a-v4l2-raw q6a-v4l2-diag q6a-v4l2-raw-config
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES config/imx415-raw.conf
        DESTINATION ${CAPTURE_ISP_CONFIG_INSTALL_DIR})
