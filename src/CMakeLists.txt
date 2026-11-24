# src/CMakeLists.txt
# SPDX-License-Identifier: Apache-2.0

set(CHARTPLUS_UTILITIES_SOURCES
    utilities/logger.cpp
)

set(CHARTPLUS_DS_SOURCES
    ds/spsc_queue.cpp
)

set(CHARTPLUS_GEOMETRY_SOURCES
    geometry/transform.cpp
)

set(CHARTPLUS_KERNEL_SOURCES
    kernel/theme.cpp
    kernel/axis_scale.cpp
    kernel/projection_3d.cpp
    kernel/chart_base.cpp
    kernel/decimation.cpp
    kernel/chart_line.cpp
    kernel/chart_scatter.cpp
    kernel/chart_column_graph.cpp
    kernel/chart_bar_graph.cpp
    kernel/chart_combo.cpp
    kernel/chart_candlestick.cpp
    kernel/chart_pie.cpp
    kernel/chart_heatmap.cpp
    kernel/chart_histogram.cpp
)

set(CHARTPLUS_RENDER_SOURCES
    render/frame_list.cpp
)

add_library(chartplus_core STATIC
    ${CHARTPLUS_UTILITIES_SOURCES}
    ${CHARTPLUS_DS_SOURCES}
    ${CHARTPLUS_GEOMETRY_SOURCES}
    ${CHARTPLUS_KERNEL_SOURCES}
    ${CHARTPLUS_RENDER_SOURCES}
)

add_library(chartplus::core ALIAS chartplus_core)

# Required so chartplus_core can be embedded statically into chartplus_ffi (.so/.dll)
set_target_properties(chartplus_core PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    OUTPUT_NAME "chartplus_core"
)

target_compile_features(chartplus_core PUBLIC cxx_std_23)

target_include_directories(chartplus_core
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# Isolate Boost 1.92 inside src/ so public headers and C ABI remain dependency-free
target_link_libraries(chartplus_core PRIVATE Boost::headers)

chartplus_apply_compiler_flags(chartplus_core)
chartplus_apply_sanitizers(chartplus_core)
