// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_05_combo.cpp
// Purpose:     Implementation of Showcase Chart #5 (Dual-Axis Column + Line Combo)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chart_05_combo.hpp"

#include "material3_tokens.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace chartplus::showcase {

namespace {

[[nodiscard]] kernel::ChartConfig BuildComboChartConfig(bool is_live,
                                                        kernel::ThemePreset preset,
                                                        kernel::RenderDimension dimension) {
    kernel::ChartConfig config;
    config.m_title = "Nairobi 7-Day Rainfall & Peak Temperature Forecast";
    config.m_subtitle =
        is_live ? "Live Open-Meteo Daily API  •  Columns: Rainfall (mm) | Line: Max Temp (°C)"
                : "Open-Meteo Baseline Dataset  •  Columns: Rainfall (mm) | Line: Max Temp (°C)";
    config.m_x_axis_title = "Forecast Date (MM-DD, Africa/Nairobi)";
    config.m_y_axis_title = "Daily Precipitation (mm)";
    config.m_secondary_y_axis_title = "Max Temperature (°C)";
    config.m_has_secondary_y_axis = true;
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 20.0;
    config.m_projection_3d.m_angle_deg = 32.0;
    return config;
}

[[nodiscard]] kernel::CategoricalSeriesSpec BuildRainfallColumnSpec(kernel::ThemePreset preset,
                                                                    std::vector<double> values) {
    kernel::CategoricalSeriesSpec spec;
    spec.m_name = "Precipitation (mm, Left Axis)";
    spec.m_custom_color = Material3Tokens::AccentColor(preset, 1U);
    spec.m_visible = true;
    spec.m_values = std::move(values);
    return spec;
}

[[nodiscard]] kernel::ComboLineSeriesSpec BuildMaxTempLineSpec(kernel::ThemePreset preset,
                                                               std::vector<double> values) {
    kernel::ComboLineSeriesSpec spec;
    spec.m_name = "Max Temp (°C, Right Axis)";
    spec.m_custom_color = Material3Tokens::AccentColor(preset, 3U);
    spec.m_mode = kernel::LineSeriesMode::LINE_ONLY;
    spec.m_dash_style = render::LineDashStyle::SOLID;
    spec.m_line_width = 2.6;
    spec.m_show_markers = true;
    spec.m_use_secondary_y_axis = true;
    spec.m_visible = true;
    spec.m_values = std::move(values);
    return spec;
}

}  // namespace

ComboShowcasePage::ComboShowcasePage(wxWindow *parent)
    : m_chart(std::make_shared<kernel::ChartCombo>()),
      m_ctrl(new ui::wx::WxChartCtrl(parent, wxID_ANY)),
      m_dataset(LiveApiClient::BuildFallbackNairobiHydroComboDataset()) {
    m_ctrl->SetChart(m_chart);
    m_ctrl->SetReadoutFormatter(
        [this](double data_x, double data_y, double norm_x, double norm_y) -> std::string {
            static_cast<void>(norm_x);
            static_cast<void>(norm_y);
            if (m_dataset.m_dates.empty()) {
                return std::format("Rainfall: {:.1f} mm", data_y);
            }
            const long ROUNDED_IDX = std::lround(data_x);
            const long MAX_IDX = static_cast<long>(m_dataset.m_dates.size()) - 1L;
            const std::size_t SAFE_IDX =
                static_cast<std::size_t>(std::clamp(ROUNDED_IDX, 0L, MAX_IDX));
            return std::format("Date: {}  |  Rain: {:.1f} mm  |  Max Temp: {:.1f} °C",
                               m_dataset.m_dates.at(SAFE_IDX),
                               m_dataset.m_precipitation_mm.at(SAFE_IDX),
                               m_dataset.m_max_temp_c.at(SAFE_IDX));
        });
    ApplyAppearance(m_preset, m_dimension);
}

void ComboShowcasePage::UpdateDataset(const NairobiHydroComboDataset &dataset) {
    m_dataset = dataset;
    ApplyAppearance(m_preset, m_dimension);
}

void ComboShowcasePage::ApplyAppearance(kernel::ThemePreset preset,
                                        kernel::RenderDimension dimension) {
    m_preset = preset;
    m_dimension = dimension;

    m_chart->SetConfig(BuildComboChartConfig(m_dataset.m_is_live, m_preset, m_dimension));
    m_chart->SetColumnStackMode(kernel::CategoricalStackMode::GROUPED);
    RebuildSeries();

    const double CAT_COUNT =
        m_dataset.m_dates.empty() ? 7.0 : static_cast<double>(m_dataset.m_dates.size());
    double max_rain = 20.0;
    for (const double RAIN_MM : m_dataset.m_precipitation_mm) {
        max_rain = std::max(max_rain, RAIN_MM * 1.15);
    }

    m_ctrl->SetInitialDataBounds(ui::wx::ZoomDomainBounds{
        .m_min_x = -0.5,
        .m_max_x = CAT_COUNT - 0.5,
        .m_min_y = 0.0,
        .m_max_y = std::ceil(max_rain / 5.0) * 5.0,
    });
    m_ctrl->RefreshChart();
}

void ComboShowcasePage::RebuildSeries() {
    m_chart->ClearAll();
    m_chart->SetCategories(std::span<const std::string>{m_dataset.m_dates});

    static_cast<void>(
        m_chart->AddColumnSeries(BuildRainfallColumnSpec(m_preset, m_dataset.m_precipitation_mm)));
    static_cast<void>(
        m_chart->AddLineSeries(BuildMaxTempLineSpec(m_preset, m_dataset.m_max_temp_c)));
}

}  // namespace chartplus::showcase
