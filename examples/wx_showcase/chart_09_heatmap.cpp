// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_09_heatmap.cpp
// Purpose:     Implementation of Showcase Chart #9 (2D/3D Matrix Heatmap)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chart_09_heatmap.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <span>

namespace chartplus::showcase {

namespace {

[[nodiscard]] kernel::ChartConfig BuildHeatmapChartConfig(bool is_live,
                                                          kernel::ThemePreset preset,
                                                          kernel::RenderDimension dimension) {
    kernel::ChartConfig config;
    config.m_title = "Nairobi 7-Day Diurnal Thermal Matrix (24h × 7d)";
    config.m_subtitle =
        is_live ? "Live Open-Meteo Hourly Forecast (°C)  •  Plasma Scientific Color Ramp"
                : "Nairobi Highlands Baseline (°C)  •  Plasma Scientific Color Ramp";
    config.m_x_axis_title = "Local Hour of Day (EAT / UTC+3)";
    config.m_y_axis_title = "Forecast Date";
    config.m_has_secondary_y_axis = false;
    config.m_show_grid = false;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 26.0;
    config.m_projection_3d.m_angle_deg = 32.0;
    return config;
}

[[nodiscard]] kernel::HeatmapOptions BuildHeatmapOptions() noexcept {
    kernel::HeatmapOptions opts;
    opts.m_color_ramp = kernel::HeatmapColorRamp::PLASMA;
    opts.m_cell_gap_px = 1.5;
    opts.m_max_extrude_depth_px = 26.0;
    opts.m_show_axis_labels = true;
    opts.m_show_cell_values = false;
    return opts;
}

}  // namespace

HeatmapShowcasePage::HeatmapShowcasePage(wxWindow *parent)
    : m_chart(std::make_shared<kernel::ChartHeatmap>()),
      m_ctrl(new ui::wx::WxChartCtrl(parent, wxID_ANY)),
      m_dataset(LiveApiClient::BuildFallbackNairobiThermalMatrixDataset()) {
    m_ctrl->SetChart(m_chart);
    m_ctrl->SetReadoutFormatter(
        [this](double data_x, double data_y, double norm_x, double norm_y) -> std::string {
            static_cast<void>(norm_x);
            static_cast<void>(norm_y);
            if ((m_dataset.m_rows == 0U) || (m_dataset.m_cols == 0U) ||
                m_dataset.m_temperatures_c.empty()) {
                return "Thermal Matrix";
            }

            const long MAX_COL = static_cast<long>(m_dataset.m_cols) - 1L;
            const long MAX_ROW = static_cast<long>(m_dataset.m_rows) - 1L;
            const auto COL_IDX = static_cast<std::size_t>(
                std::clamp(static_cast<long>(std::floor(data_x)), 0L, MAX_COL));
            const long INV_ROW = MAX_ROW - static_cast<long>(std::floor(data_y));
            const auto ROW_IDX = static_cast<std::size_t>(std::clamp(INV_ROW, 0L, MAX_ROW));

            const std::size_t FLAT_IDX = (ROW_IDX * m_dataset.m_cols) + COL_IDX;
            const double TEMP_C = m_dataset.m_temperatures_c.at(FLAT_IDX);
            const std::string &day_lbl = (ROW_IDX < m_dataset.m_day_labels.size())
                                             ? m_dataset.m_day_labels.at(ROW_IDX)
                                             : std::format("Day {}", ROW_IDX + 1U);
            return std::format("Date: {}  |  Time: {:02d}:00 EAT  |  Temp: {:.1f} °C",
                               day_lbl,
                               COL_IDX,
                               TEMP_C);
        });
    ApplyAppearance(m_preset, m_dimension);
}

void HeatmapShowcasePage::UpdateDataset(const NairobiThermalMatrixDataset &dataset) {
    m_dataset = dataset;
    ApplyAppearance(m_preset, m_dimension);
}

void HeatmapShowcasePage::ApplyAppearance(kernel::ThemePreset preset,
                                          kernel::RenderDimension dimension) {
    m_preset = preset;
    m_dimension = dimension;

    m_chart->SetConfig(BuildHeatmapChartConfig(m_dataset.m_is_live, m_preset, m_dimension));
    m_chart->SetOptions(BuildHeatmapOptions());
    m_chart->SetXLabels(std::span<const std::string>{m_dataset.m_hour_labels});
    m_chart->SetYLabels(std::span<const std::string>{m_dataset.m_day_labels});
    static_cast<void>(m_chart->SetMatrix(m_dataset.m_rows,
                                         m_dataset.m_cols,
                                         std::span<const double>{m_dataset.m_temperatures_c}));

    m_ctrl->SetInitialDataBounds(ui::wx::ZoomDomainBounds{
        .m_min_x = 0.0,
        .m_max_x = static_cast<double>(m_dataset.m_cols),
        .m_min_y = 0.0,
        .m_max_y = static_cast<double>(m_dataset.m_rows),
    });
    m_ctrl->RefreshChart();
}

}  // namespace chartplus::showcase
