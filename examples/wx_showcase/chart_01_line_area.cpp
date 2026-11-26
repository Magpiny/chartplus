// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_01_line_area.cpp
// Purpose:     Implementation of Showcase Chart #1 (Line & Area Chart)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-25
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chart_01_line_area.hpp"

#include "material3_tokens.hpp"

#include <format>

namespace chartplus::showcase {

namespace {

[[nodiscard]] kernel::ChartConfig build_line_chart_config(bool is_live,
                                                          kernel::ThemePreset preset,
                                                          kernel::RenderDimension dimension) {
    kernel::ChartConfig config{};
    config.m_title = "Kisumu Lakefront Microclimate (72-Hour Forecast)";
    config.m_subtitle = is_live ? "Live Open-Meteo REST Telemetry  •  Area Fill + Dashed Line"
                                : "Cached Kisumu Baseline  •  Area Fill + Dashed Line";
    config.m_x_axis_title = "Forecast Horizon (Hours from Now)";
    config.m_y_axis_title = "Temperature (°C)  /  Humidity (%)";
    config.m_has_secondary_y_axis = false;
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 22.0;
    config.m_projection_3d.m_angle_deg = 32.0;
    return config;
}

[[nodiscard]] kernel::LineSeriesSpec build_temperature_spec(kernel::ThemePreset preset) {
    kernel::LineSeriesSpec spec{};
    spec.m_name = "Air Temperature (°C)";
    spec.m_custom_color = Material3Tokens::AccentColor(preset, 0U);
    spec.m_mode = kernel::LineSeriesMode::AREA_FILLED;
    spec.m_dash_style = render::LineDashStyle::SOLID;
    spec.m_line_width = 2.4;
    spec.m_show_markers = true;
    spec.m_visible = true;
    return spec;
}

[[nodiscard]] kernel::LineSeriesSpec build_humidity_spec(kernel::ThemePreset preset) {
    kernel::LineSeriesSpec spec{};
    spec.m_name = "Relative Humidity (%)";
    spec.m_custom_color = Material3Tokens::AccentColor(preset, 1U);
    spec.m_mode = kernel::LineSeriesMode::LINE_ONLY;
    spec.m_dash_style = render::LineDashStyle::DASHED;
    spec.m_line_width = 2.2;
    spec.m_show_markers = false;
    spec.m_visible = true;
    return spec;
}

}  // namespace

LineAreaShowcasePage::LineAreaShowcasePage(wxWindow *parent)
    : m_chart(std::make_shared<kernel::ChartLine>()),
      m_ctrl(new ui::wx::WxChartCtrl(parent, wxID_ANY)),
      m_dataset(LiveApiClient::BuildFallbackWeatherDataset()) {
    m_ctrl->SetChart(m_chart);
    m_ctrl->SetReadoutFormatter(
        [](double data_x, double data_y, double norm_x, double norm_y) -> std::string {
            static_cast<void>(norm_x);
            static_cast<void>(norm_y);
            return std::format("Hour +{:.1f}h  |  Reading: {:.2f}", data_x, data_y);
        });
    ApplyAppearance(m_preset, m_dimension);
}

void LineAreaShowcasePage::UpdateDataset(const WeatherForecastDataset &dataset) {
    m_dataset = dataset;
    ApplyAppearance(m_preset, m_dimension);
}

void LineAreaShowcasePage::ApplyAppearance(kernel::ThemePreset preset,
                                           kernel::RenderDimension dimension) {
    m_preset = preset;
    m_dimension = dimension;

    m_chart->SetConfig(build_line_chart_config(m_dataset.m_is_live, m_preset, m_dimension));
    RebuildSeries();

    const double MAX_HOUR =
        m_dataset.m_temperature_c.empty() ? 72.0 : m_dataset.m_temperature_c.back().m_x;
    m_ctrl->SetInitialDataBounds(ui::wx::ZoomDomainBounds{
        .m_min_x = 0.0,
        .m_max_x = MAX_HOUR,
        .m_min_y = 0.0,
        .m_max_y = 100.0,
    });
    m_ctrl->RefreshChart();
}

void LineAreaShowcasePage::RebuildSeries() {
    m_chart->ClearSeries();

    const kernel::LineSeriesSpec TEMP_SPEC = build_temperature_spec(m_preset);
    static_cast<void>(m_chart->AddSeries(TEMP_SPEC, m_dataset.m_temperature_c));

    const kernel::LineSeriesSpec HUMID_SPEC = build_humidity_spec(m_preset);
    static_cast<void>(m_chart->AddSeries(HUMID_SPEC, m_dataset.m_humidity_pct));
}

}  // namespace chartplus::showcase
