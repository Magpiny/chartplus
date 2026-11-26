// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_04_bar_graph.cpp
// Purpose:     Implementation of Showcase Chart #4 (Horizontal Bar Graph)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chart_04_bar_graph.hpp"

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

[[nodiscard]] kernel::ChartConfig BuildBarChartConfig(bool is_live,
                                                      kernel::ThemePreset preset,
                                                      kernel::RenderDimension dimension) {
    kernel::ChartConfig config;
    config.m_title = "Top 7 Most Populous African Nations (Population vs. Land Area)";
    config.m_subtitle = is_live ? "Live REST Countries v3.1 API  •  Ranked #1 Top-to-Bottom"
                                : "REST Countries Baseline Dataset  •  Ranked #1 Top-to-Bottom";
    config.m_x_axis_title = "Population (Millions)  /  Land Area (x10,000 km²)";
    config.m_y_axis_title = "African Nation (Ranked by Population)";
    config.m_has_secondary_y_axis = false;
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 20.0;
    config.m_projection_3d.m_angle_deg = 32.0;
    return config;
}

[[nodiscard]] kernel::CategoricalSeriesSpec BuildDemographicBarSpec(std::string series_label,
                                                                    kernel::ThemePreset preset,
                                                                    std::size_t color_slot,
                                                                    std::vector<double> values) {
    kernel::CategoricalSeriesSpec spec;
    spec.m_name = std::move(series_label);
    spec.m_custom_color = Material3Tokens::AccentColor(preset, color_slot);
    spec.m_visible = true;
    spec.m_values = std::move(values);
    return spec;
}

}  // namespace

BarGraphShowcasePage::BarGraphShowcasePage(wxWindow *parent)
    : m_chart(std::make_shared<kernel::ChartBarGraph>()),
      m_ctrl(new ui::wx::WxChartCtrl(parent, wxID_ANY)),
      m_dataset(LiveApiClient::BuildFallbackAfricaDemographicsDataset()) {
    m_ctrl->SetChart(m_chart);
    m_ctrl->SetReadoutFormatter(
        [this](double data_x, double data_y, double norm_x, double norm_y) -> std::string {
            static_cast<void>(norm_x);
            static_cast<void>(norm_y);
            if (m_dataset.m_countries.empty()) {
                return std::format("Reading: {:.1f}", data_x);
            }
            const long ROUNDED_IDX = std::lround(data_y);
            const long MAX_IDX = static_cast<long>(m_dataset.m_countries.size()) - 1L;
            const std::size_t SAFE_IDX =
                static_cast<std::size_t>(std::clamp(ROUNDED_IDX, 0L, MAX_IDX));
            return std::format("{}  |  Pop: {:.1f}M  |  Area: {:.1f} (x10k km²)",
                               m_dataset.m_countries.at(SAFE_IDX),
                               m_dataset.m_population_millions.at(SAFE_IDX),
                               m_dataset.m_area_100k_sq_km.at(SAFE_IDX));
        });
    ApplyAppearance(m_preset, m_dimension);
}

void BarGraphShowcasePage::UpdateDataset(const AfricaDemographicsDataset &dataset) {
    m_dataset = dataset;
    ApplyAppearance(m_preset, m_dimension);
}

void BarGraphShowcasePage::ApplyAppearance(kernel::ThemePreset preset,
                                           kernel::RenderDimension dimension) {
    m_preset = preset;
    m_dimension = dimension;

    m_chart->SetConfig(BuildBarChartConfig(m_dataset.m_is_live, m_preset, m_dimension));
    m_chart->SetOptions(kernel::BarGraphOptions{
        .m_stack_mode = kernel::CategoricalStackMode::GROUPED,
        .m_category_fill_ratio = 0.76,
        .m_group_gap_ratio = 0.14,
        .m_show_category_labels = true,
        .m_show_value_labels = true,
    });
    RebuildSeries();

    const double CAT_COUNT =
        m_dataset.m_countries.empty() ? 7.0 : static_cast<double>(m_dataset.m_countries.size());
    m_ctrl->SetInitialDataBounds(ui::wx::ZoomDomainBounds{
        .m_min_x = 0.0,
        .m_max_x = 260.0,
        .m_min_y = -0.5,
        .m_max_y = CAT_COUNT - 0.5,
    });
    m_ctrl->RefreshChart();
}

void BarGraphShowcasePage::RebuildSeries() {
    m_chart->ClearAll();
    m_chart->SetCategories(std::span<const std::string>{m_dataset.m_countries});

    static_cast<void>(m_chart->AddSeries(BuildDemographicBarSpec(
        "Population (Millions)", m_preset, 0U, m_dataset.m_population_millions)));
    static_cast<void>(m_chart->AddSeries(BuildDemographicBarSpec(
        "Land Area (x10,000 km²)", m_preset, 4U, m_dataset.m_area_100k_sq_km)));
}

}  // namespace chartplus::showcase
