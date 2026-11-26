// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_07_pie.cpp
// Purpose:     Implementation of Showcase Chart #7 (Radial Doughnut & Pie)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chart_07_pie.hpp"

#include "material3_tokens.hpp"

#include <cstddef>
#include <format>
#include <span>
#include <vector>

namespace chartplus::showcase {

namespace {

[[nodiscard]] kernel::ChartConfig BuildPieChartConfig(bool is_live,
                                                      kernel::ThemePreset preset,
                                                      kernel::RenderDimension dimension) {
    kernel::ChartConfig config;
    config.m_title = "Global Digital Asset Market Cap Dominance (%)";
    config.m_subtitle = is_live ? "Live CoinGecko Global API  •  Annular Doughnut Breakdown"
                                : "CoinGecko Baseline Dataset  •  Annular Doughnut Breakdown";
    config.m_has_secondary_y_axis = false;
    config.m_show_grid = false;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 22.0;
    config.m_projection_3d.m_angle_deg = 32.0;
    return config;
}

[[nodiscard]] kernel::PieChartOptions BuildPieOptions() noexcept {
    kernel::PieChartOptions opts;
    opts.m_inner_radius_ratio = 0.44;
    opts.m_start_angle_deg = -90.0;
    opts.m_explode_offset_px = 12.0;
    opts.m_extrude_depth_px = 20.0;
    opts.m_show_slice_labels = true;
    opts.m_show_percentages = true;
    return opts;
}

}  // namespace

PieShowcasePage::PieShowcasePage(wxWindow *parent)
    : m_chart(std::make_shared<kernel::ChartPie>()),
      m_ctrl(new ui::wx::WxChartCtrl(parent, wxID_ANY)),
      m_dataset(LiveApiClient::BuildFallbackCryptoDominanceDataset()) {
    m_ctrl->SetChart(m_chart);
    m_ctrl->SetReadoutFormatter([](double data_x, double data_y, double norm_x, double norm_y)
                                    -> std::string {
        static_cast<void>(data_x);
        static_cast<void>(data_y);
        return std::format("Radial Position: ({:+.2f}, {:+.2f})  •  Click Legend to Toggle Slice",
                           (norm_x * 2.0) - 1.0,
                           (norm_y * 2.0) - 1.0);
    });
    ApplyAppearance(m_preset, m_dimension);
}

void PieShowcasePage::UpdateDataset(const CryptoDominanceDataset &dataset) {
    m_dataset = dataset;
    ApplyAppearance(m_preset, m_dimension);
}

void PieShowcasePage::ApplyAppearance(kernel::ThemePreset preset,
                                      kernel::RenderDimension dimension) {
    m_preset = preset;
    m_dimension = dimension;

    m_chart->SetConfig(BuildPieChartConfig(m_dataset.m_is_live, m_preset, m_dimension));
    m_chart->SetOptions(BuildPieOptions());
    RebuildSlices();
    m_ctrl->RefreshChart();
}

void PieShowcasePage::RebuildSlices() {
    std::vector<kernel::PieSliceSpec> specs;
    specs.reserve(m_dataset.m_slices.size());

    for (std::size_t idx = 0U; idx < m_dataset.m_slices.size(); ++idx) {
        const MarketShareSliceRow &row = m_dataset.m_slices.at(idx);
        specs.push_back(kernel::PieSliceSpec{
            .m_label = row.m_asset_label,
            .m_value = row.m_dominance_pct,
            .m_custom_color = Material3Tokens::AccentColor(m_preset, idx),
            .m_exploded = row.m_exploded,
            .m_visible = true,
        });
    }

    static_cast<void>(m_chart->SetSlices(std::span<const kernel::PieSliceSpec>{specs}));
}

}  // namespace chartplus::showcase
