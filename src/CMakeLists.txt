# src/CMakeLists.txt
# SPDX-License-Identifier: Apache-2.0

include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

set(CHARTPLUS_UTILITIES_SOURCES
    utilities/logger.cpp
    utilities/color_ramp.cpp
    utilities/statistics.cpp
    utilities/marching_squares.cpp
    utilities/rf_math.cpp
    utilities/deflate.cpp
    utilities/png_encoder.cpp
    utilities/ttf_font.cpp
    utilities/ttf_subset.cpp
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
    kernel/live_stream_bounds.cpp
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
    kernel/chart_heikin_ashi.cpp
    kernel/chart_renko.cpp
    kernel/chart_kagi.cpp
    kernel/chart_volume_profile.cpp
    kernel/chart_box_whisker.cpp
    kernel/chart_violin.cpp
    kernel/chart_bubble.cpp
    kernel/chart_contour.cpp
    kernel/chart_radar.cpp
    kernel/chart_gantt.cpp
    kernel/chart_error_bar.cpp
    kernel/chart_horizon.cpp
    kernel/chart_waterfall.cpp
    kernel/chart_polar.cpp
    kernel/chart_smith.cpp
    kernel/chart_funnel.cpp
    kernel/chart_wind_rose.cpp
    kernel/chart_sunburst.cpp
    kernel/chart_sankey.cpp
    kernel/chart_treemap.cpp
    kernel/chart_calendar_heatmap.cpp
    kernel/chart_composite.cpp
)

set(CHARTPLUS_RENDER_SOURCES
    render/frame_list.cpp
)

set(CHARTPLUS_EXPORT_SOURCES
    export/svg_exporter.cpp
    export/pdf_exporter.cpp
    export/raster_renderer.cpp
    export/png_exporter.cpp
)

add_library(chartplus_core STATIC
    ${CHARTPLUS_UTILITIES_SOURCES}
    ${CHARTPLUS_DS_SOURCES}
    ${CHARTPLUS_GEOMETRY_SOURCES}
    ${CHARTPLUS_KERNEL_SOURCES}
    ${CHARTPLUS_RENDER_SOURCES}
    ${CHARTPLUS_EXPORT_SOURCES}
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
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# Isolate Boost headers to build-time only so installed targets remain self-contained
target_link_libraries(chartplus_core PRIVATE $<BUILD_INTERFACE:Boost::headers>)

chartplus_apply_compiler_flags(chartplus_core)
chartplus_apply_sanitizers(chartplus_core)

install(TARGETS chartplus_core
    EXPORT chartplusTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY ${PROJECT_SOURCE_DIR}/include/chartplus
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    PATTERN "ui" EXCLUDE
    PATTERN "ffi" EXCLUDE
)

if(CHARTPLUS_BUILD_FFI)
    set(CHARTPLUS_FFI_SOURCES
        ffi/cp_status.cpp
        ffi/cp_types.cpp
        ffi/cp_config.cpp
        ffi/cp_telemetry.cpp
        ffi/cp_render.cpp
        ffi/cp_charts.cpp
        ffi/cp_charts_ext.cpp
        ffi/cp_exporter.cpp
    )

    add_library(chartplus_ffi SHARED
        ${CHARTPLUS_FFI_SOURCES}
    )

    add_library(chartplus::ffi ALIAS chartplus_ffi)

    set_target_properties(chartplus_ffi PROPERTIES
        OUTPUT_NAME "chartplus"
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
    )

    target_compile_features(chartplus_ffi PUBLIC cxx_std_23)

    target_compile_definitions(chartplus_ffi
        PRIVATE
            CHARTPLUS_FFI_EXPORTS
    )

    target_include_directories(chartplus_ffi
        PUBLIC
            $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}
    )

    target_link_libraries(chartplus_ffi
        PRIVATE
            chartplus::core
            $<BUILD_INTERFACE:Boost::headers>
    )

    chartplus_apply_compiler_flags(chartplus_ffi)
    chartplus_apply_sanitizers(chartplus_ffi)

    install(TARGETS chartplus_ffi
        EXPORT chartplusTargets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    install(DIRECTORY ${PROJECT_SOURCE_DIR}/include/chartplus/ffi
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/chartplus
    )

    configure_file(
        "${PROJECT_SOURCE_DIR}/cmake/chartplus.pc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/chartplus.pc"
        @ONLY
    )

    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/chartplus.pc"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig"
    )
endif()

configure_package_config_file(
    "${PROJECT_SOURCE_DIR}/cmake/chartplusConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/chartplusConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/chartplus"
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/chartplusConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(EXPORT chartplusTargets
    FILE chartplusTargets.cmake
    NAMESPACE chartplus::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/chartplus"
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/chartplusConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/chartplusConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/chartplus"
)
