# examples/CMakeLists.txt
# Mega CMakeLists.txt for all standalone ChartPlus wxWidgets examples.
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.25)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(
        chartplus_examples
        VERSION 0.1.0
        LANGUAGES CXX
    )
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)

    find_package(wxChartPlus CONFIG QUIET)
    if(NOT TARGET chartplus::wx)
        get_filename_component(CHARTPLUS_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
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
    set(CHARTPLUS_BUILD_WX ON)
endif()

if(NOT CHARTPLUS_BUILD_WX)
    return()
endif()

set(CHARTPLUS_WX_EXAMPLES
    # Batch A: Core, Pie/Doughnut & Financial (14)
    line
    scatter
    column_graph
    bar_graph
    combo
    pie
    doughnut
    histogram
    heatmap
    candlestick
    heikin_ashi
    renko
    kagi
    volume_profile
    # Batch B: Statistical, Engineering & Live Telemetry (13)
    box_whisker
    violin
    bubble
    contour
    radar
    gantt
    error_bar
    horizon
    waterfall
    polar
    smith
    funnel
    wind_rose
    sunburst
    sankey
    treemap
    calendar_heatmap
    live_telemetry
    composite
)

foreach(example_name IN LISTS CHARTPLUS_WX_EXAMPLES)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${example_name}/CMakeLists.txt")
        add_subdirectory("${example_name}")
        if(CHARTPLUS_BUILD_TESTS AND TARGET "chartplus_example_${example_name}")
            add_test(
                NAME "chartplus_example_smoke_${example_name}"
                COMMAND "chartplus_example_${example_name}" --smoke-test
            )
        endif()
    endif()
endforeach()
