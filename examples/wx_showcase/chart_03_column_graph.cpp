// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_03_column_graph.cpp
// Purpose:     Implementation of Showcase Chart #3 (Vertical Column Graph)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chart_03_column_graph.hpp"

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

[[nodiscard]] kernel::ChartConfig BuildColumnChartConfig(bool is_live,
                                                         kernel::ThemePreset preset,
                                                         kernel::RenderDimension dimension) {
    kernel::ChartConfig config;
    config.m_title = "East Africa Real GDP Growth (2020 - 2024)";
    config.m_subtitle = is_live ? "Live World Bank Open Data API  •  Annual GDP Growth (%)"
                                : "World Bank Baseline Dataset  •  Annual GDP Growth (%)";
    config.m_x_axis_title = "Fiscal Calendar Year (2020 - 2024)";
    config.m_y_axis_title = "Real GDP Growth (%)";
    config.m_has_secondary_y_axis = false;
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 20.0;
    config.m_projection_3d.m_angle_deg = 32.0;
    return config;
}

[[nodiscard]] kernel::CategoricalSeriesSpec BuildCountryColumnSpec(std::string country_name,
                                                                   kernel::ThemePreset preset,
                                                                   std::size_t color_slot,
                                                                   std::vector<double> values) {
    kernel::CategoricalSeriesSpec spec;
    spec.m_name = std::move(country_name);
    spec.m_custom_color = Material3Tokens::AccentColor(preset, color_slot);
    spec.m_visible = true;
    spec.m_values = std::move(values);
    return spec;
}

}  // namespace

ColumnGraphShowcasePage::ColumnGraphShowcasePage(wxWindow *parent)
    : m_chart(std::make_shared<kernel::ChartColumnGraph>()),
      m_ctrl(new ui::wx::WxChartCtrl(parent, wxID_ANY)),
      m_dataset(LiveApiClient::BuildFallbackEastAfricaGdpDataset()) {
    m_ctrl->SetChart(m_chart);
    m_ctrl->SetReadoutFormatter(
        [this](double data_x, double data_y, double norm_x, double norm_y) -> std::string {
            static_cast<void>(norm_x);
            static_cast<void>(norm_y);
            if (m_dataset.m_years.empty()) {
                return std::format("GDP Growth: {:+.2f}%", data_y);
            }
            const long ROUNDED_IDX = std::lround(data_x);
            const long MAX_IDX = static_cast<long>(m_dataset.m_years.size()) - 1L;
            const std::size_t SAFE_IDX =
                static_cast<std::size_t>(std::clamp(ROUNDED_IDX, 0L, MAX_IDX));
            return std::format("Year: {}  |  Real GDP Growth: {:+.2f}%",
                               m_dataset.m_years.at(SAFE_IDX),
                               data_y);
        });
    ApplyAppearance(m_preset, m_dimension);
}

void ColumnGraphShowcasePage::UpdateDataset(const EastAfricaGdpDataset &dataset) {
    m_dataset = dataset;
    ApplyAppearance(m_preset, m_dimension);
}

void ColumnGraphShowcasePage::ApplyAppearance(kernel::ThemePreset preset,
                                              kernel::RenderDimension dimension) {
    m_preset = preset;
    m_dimension = dimension;

    m_chart->SetConfig(BuildColumnChartConfig(m_dataset.m_is_live, m_preset, m_dimension));
    m_chart->SetOptions(kernel::ColumnGraphOptions{
        .m_stack_mode = kernel::CategoricalStackMode::GROUPED,
        .m_category_fill_ratio = 0.76,
        .m_group_gap_ratio = 0.14,
        .m_show_category_labels = true,
        .m_show_value_labels = true,
    });
    RebuildSeries();

    const double CAT_COUNT =
        m_dataset.m_years.empty() ? 5.0 : static_cast<double>(m_dataset.m_years.size());
    m_ctrl->SetInitialDataBounds(ui::wx::ZoomDomainBounds{
        .m_min_x = -0.5,
        .m_max_x = CAT_COUNT - 0.5,
        .m_min_y = -4.0,
        .m_max_y = 12.0,
    });
    m_ctrl->RefreshChart();
}

void ColumnGraphShowcasePage::RebuildSeries() {
    m_chart->ClearAll();
    m_chart->SetCategories(std::span<const std::string>{m_dataset.m_years});

    static_cast<void>(m_chart->AddSeries(
        BuildCountryColumnSpec("Kenya (KEN)", m_preset, 0U, m_dataset.m_kenya_pct)));
    static_cast<void>(m_chart->AddSeries(
        BuildCountryColumnSpec("Uganda (UGA)", m_preset, 1U, m_dataset.m_uganda_pct)));
    static_cast<void>(m_chart->AddSeries(
        BuildCountryColumnSpec("Tanzania (TZA)", m_preset, 4U, m_dataset.m_tanzania_pct)));
    static_cast<void>(m_chart->AddSeries(
        BuildCountryColumnSpec("Rwanda (RWA)", m_preset, 3U, m_dataset.m_rwanda_pct)));
}

}  // namespace chartplus::showcase
