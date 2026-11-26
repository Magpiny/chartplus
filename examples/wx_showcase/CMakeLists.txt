# examples/wx_showcase/CMakeLists.txt
# SPDX-License-Identifier: Apache-2.0

find_package(wxWidgets REQUIRED COMPONENTS core base net)

add_executable(wx_chartplus_showcase
    main.cpp
    live_api_client.cpp
    chart_01_line_area.cpp
    chart_02_scatter.cpp
    chart_03_column_graph.cpp
    chart_04_bar_graph.cpp
    chart_05_combo.cpp
    chart_06_candlestick.cpp
    chart_07_pie.cpp
    chart_08_histogram.cpp
    chart_09_heatmap.cpp
    chart_10_live_telemetry.cpp
)

target_include_directories(wx_chartplus_showcase
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(wx_chartplus_showcase
    PRIVATE
        chartplus::wx
        wxWidgets::wxWidgets
        $<BUILD_INTERFACE:Boost::headers>
)

chartplus_apply_compiler_flags(wx_chartplus_showcase)
chartplus_apply_sanitizers(wx_chartplus_showcase)
