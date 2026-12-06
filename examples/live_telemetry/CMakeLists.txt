# examples/live_telemetry/CMakeLists.txt
# Standalone or mega-build CMake project for the live_telemetry example.
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.25)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(chartplus_example_live_telemetry VERSION 0.1.0 LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)

    find_package(wxChartPlus CONFIG QUIET)
    if(NOT TARGET chartplus::wx)
        get_filename_component(CHARTPLUS_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
        if(EXISTS "${CHARTPLUS_REPO_ROOT}/CMakeLists.txt" AND
           EXISTS "${CHARTPLUS_REPO_ROOT}/src/ui/wx/CMakeLists.txt")
            set(CHARTPLUS_BUILD_WX ON CACHE BOOL "" FORCE)
            set(CHARTPLUS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
            set(CHARTPLUS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
            add_subdirectory(
                "${CHARTPLUS_REPO_ROOT}"
                "${CMAKE_CURRENT_BINARY_DIR}/_chartplus_deps"
                EXCLUDE_FROM_ALL
            )
        else()
            find_package(wxChartPlus REQUIRED)
        endif()
    endif()
endif()

add_executable(chartplus_example_live_telemetry WIN32 MACOSX_BUNDLE
    live_telemetry_example.hpp
    live_telemetry_example.cpp
)

target_link_libraries(chartplus_example_live_telemetry
    PRIVATE
        chartplus::wx
)

if(COMMAND chartplus_apply_compiler_flags)
    chartplus_apply_compiler_flags(chartplus_example_live_telemetry)
endif()
if(COMMAND chartplus_apply_sanitizers)
    chartplus_apply_sanitizers(chartplus_example_live_telemetry)
endif()
