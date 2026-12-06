# src/ui/wx/CMakeLists.txt
# SPDX-License-Identifier: Apache-2.0

include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

find_package(wxWidgets REQUIRED COMPONENTS core base xrc xml)

set(WXCHARTPLUS_SOURCES
    wx_font_resolver.cpp
    wx_renderer.cpp
    wx_chart_event.cpp
    wx_chart_sync.cpp
    wx_chart_printout.cpp
    wx_chart_xrc.cpp
    wx_chart_ctrl.cpp
)

add_library(wxChartPlus
    ${WXCHARTPLUS_SOURCES}
)

add_library(chartplus::wx ALIAS wxChartPlus)

set_target_properties(wxChartPlus PROPERTIES
    EXPORT_NAME wx
    POSITION_INDEPENDENT_CODE ON
    OUTPUT_NAME "wxchartplus"
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
)

target_compile_features(wxChartPlus PUBLIC cxx_std_23)

target_include_directories(wxChartPlus
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(wxChartPlus
    PUBLIC
        chartplus::core
        wxWidgets::wxWidgets
)

chartplus_apply_compiler_flags(wxChartPlus)
chartplus_apply_sanitizers(wxChartPlus)

# Export CMake package configuration for downstream wxWidgets apps
install(TARGETS wxChartPlus
    EXPORT wxChartPlusTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY ${PROJECT_SOURCE_DIR}/include/chartplus/ui/wx
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/chartplus/ui
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/wxChartPlusConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/wxChartPlusConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/wxChartPlus"
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/wxChartPlusConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(EXPORT wxChartPlusTargets
    FILE wxChartPlusTargets.cmake
    NAMESPACE chartplus::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/wxChartPlus"
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/wxChartPlusConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/wxChartPlusConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/wxChartPlus"
)
