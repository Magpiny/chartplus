// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_02_scatter.cpp
// Purpose:     Implementation of Showcase Chart #2 (2D/3D Scatter Plot)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-25
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chart_02_scatter.hpp"

#include "material3_tokens.hpp"

#include <cstddef>
#include <cstdint>
#include <format>
#include <string>

namespace chartplus::showcase {

namespace {

[[nodiscard]] kernel::ChartConfig build_scatter_chart_config(bool is_live,
                                                             kernel::ThemePreset preset,
                                                             kernel::RenderDimension dimension) {
    kernel::ChartConfig config{};
    config.m_title = "Global Seismic Hypocenters (Depth vs. Magnitude)";
    config.m_subtitle = is_live ? "Live USGS 24-Hour GeoJSON Feed  •  Tectonic Depth Clusters"
                                : "Cached Seismic Baseline  •  Tectonic Depth Clusters";
    config.m_x_axis_title = "Focal Depth (km)";
    config.m_y_axis_title = "Moment Magnitude (Mw)";
    config.m_has_secondary_y_axis = false;
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 24.0;
    config.m_projection_3d.m_angle_deg = 32.0;
    return config;
}

[[nodiscard]] kernel::ScatterSeriesSpec build_cluster_spec(std::string label,
                                                           kernel::ThemePreset preset,
                                                           std::size_t color_slot,
                                                           double point_radius,
                                                           std::uint8_t fill_alpha) {
    kernel::ScatterSeriesSpec spec{};
    spec.m_name = std::move(label);
    spec.m_custom_color = Material3Tokens::AccentColor(preset, color_slot);
    spec.m_point_radius = point_radius;
    spec.m_fill_alpha = fill_alpha;
    spec.m_show_drop_stems_in_3d = true;
    spec.m_visible = true;
    return spec;
}

}  // namespace

ScatterShowcasePage::ScatterShowcasePage(wxWindow *parent)
    : m_chart(std::make_shared<kernel::ChartScatter>()),
      m_ctrl(new ui::wx::WxChartCtrl(parent, wxID_ANY)),
      m_dataset(LiveApiClient::BuildFallbackSeismicDataset()) {
    m_ctrl->SetChart(m_chart);
    m_ctrl->SetReadoutFormatter(
        [](double data_x, double data_y, double norm_x, double norm_y) -> std::string {
            static_cast<void>(norm_x);
            static_cast<void>(norm_y);
            return std::format("Depth: {:.1f} km  |  Magnitude: {:.2f} Mw", data_x, data_y);
        });
    ApplyAppearance(m_preset, m_dimension);
}

void ScatterShowcasePage::UpdateDataset(const SeismicClusterDataset &dataset) {
    m_dataset = dataset;
    ApplyAppearance(m_preset, m_dimension);
}

void ScatterShowcasePage::ApplyAppearance(kernel::ThemePreset preset,
                                          kernel::RenderDimension dimension) {
    m_preset = preset;
    m_dimension = dimension;

    m_chart->SetConfig(build_scatter_chart_config(m_dataset.m_is_live, m_preset, m_dimension));
    RebuildSeries();

    m_ctrl->SetInitialDataBounds(ui::wx::ZoomDomainBounds{
        .m_min_x = 0.0,
        .m_max_x = 650.0,
        .m_min_y = 0.0,
        .m_max_y = 7.0,
    });
    m_ctrl->RefreshChart();
}

void ScatterShowcasePage::RebuildSeries() {
    m_chart->ClearSeries();

    const kernel::ScatterSeriesSpec SHALLOW_SPEC =
        build_cluster_spec("Shallow Crustal (0-70 km)", m_preset, 2U, 4.6, 215U);
    static_cast<void>(m_chart->AddSeries(SHALLOW_SPEC, m_dataset.m_shallow_crustal));

    const kernel::ScatterSeriesSpec INTERMEDIATE_SPEC =
        build_cluster_spec("Intermediate Mantle (70-300 km)", m_preset, 3U, 5.2, 220U);
    static_cast<void>(m_chart->AddSeries(INTERMEDIATE_SPEC, m_dataset.m_intermediate_mantle));

    const kernel::ScatterSeriesSpec DEEP_SPEC =
        build_cluster_spec("Deep Subduction (> 300 km)", m_preset, 1U, 5.8, 225U);
    static_cast<void>(m_chart->AddSeries(DEEP_SPEC, m_dataset.m_deep_subduction));
}

}  // namespace chartplus::showcase
