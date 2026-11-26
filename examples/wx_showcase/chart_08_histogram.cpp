// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_08_histogram.cpp
// Purpose:     Implementation of Showcase Chart #8 (Statistical Histogram)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chart_08_histogram.hpp"

#include "material3_tokens.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <span>

namespace chartplus::showcase {

namespace {

[[nodiscard]] kernel::ChartConfig BuildHistogramChartConfig(bool is_live,
                                                            std::size_t sample_count,
                                                            kernel::ThemePreset preset,
                                                            kernel::RenderDimension dimension) {
    kernel::ChartConfig config;
    config.m_title = "Global 24-Hour Earthquake Magnitude Distribution (Mw)";
    config.m_subtitle =
        is_live
            ? std::format("Live USGS GeoJSON Feed (N = {} Events)  •  Freedman-Diaconis Binning",
                          sample_count)
            : std::format("USGS Baseline Catalog (N = {} Events)  •  Freedman-Diaconis Binning",
                          sample_count);
    config.m_x_axis_title = "Moment Magnitude Interval (Mw)";
    config.m_y_axis_title = "Event Frequency (Count)";
    config.m_has_secondary_y_axis = false;
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 20.0;
    config.m_projection_3d.m_angle_deg = 32.0;
    return config;
}

[[nodiscard]] kernel::HistogramOptions BuildHistogramOptions(kernel::ThemePreset preset) {
    kernel::HistogramOptions opts;
    opts.m_bin_method = kernel::HistogramBinMethod::FREEDMAN_DIACONIS;
    opts.m_fixed_bin_count = 14U;
    opts.m_normalize_density = false;
    opts.m_bar_gap_ratio = 0.06;
    opts.m_show_bin_labels = true;
    opts.m_custom_color = Material3Tokens::AccentColor(preset, 0U);
    opts.m_series_name = "Seismic Event Count (Freedman-Diaconis)";
    return opts;
}

}  // namespace

HistogramShowcasePage::HistogramShowcasePage(wxWindow *parent)
    : m_chart(std::make_shared<kernel::ChartHistogram>()),
      m_ctrl(new ui::wx::WxChartCtrl(parent, wxID_ANY)),
      m_dataset(LiveApiClient::BuildFallbackSeismicHistogramDataset()) {
    m_ctrl->SetChart(m_chart);
    m_ctrl->SetReadoutFormatter([this](double data_x, double data_y, double norm_x, double norm_y)
                                    -> std::string {
        static_cast<void>(norm_x);
        static_cast<void>(norm_y);
        for (const kernel::HistogramBin &bin : m_chart->GetBins()) {
            if ((data_x >= bin.m_lower_bound) && (data_x <= bin.m_upper_bound)) {
                return std::format("Bin [{:.2f}, {:.2f}) Mw  |  Events: {} ({:.1f}%)",
                                   bin.m_lower_bound,
                                   bin.m_upper_bound,
                                   bin.m_count,
                                   m_dataset.m_magnitudes_mw.empty()
                                       ? 0.0
                                       : (100.0 * static_cast<double>(bin.m_count) /
                                          static_cast<double>(m_dataset.m_magnitudes_mw.size())));
            }
        }
        return std::format("Magnitude: {:.2f} Mw  |  Frequency: {:.0f}", data_x, data_y);
    });
    ApplyAppearance(m_preset, m_dimension);
}

void HistogramShowcasePage::UpdateDataset(const SeismicMagnitudeHistogramDataset &dataset) {
    m_dataset = dataset;
    ApplyAppearance(m_preset, m_dimension);
}

void HistogramShowcasePage::ApplyAppearance(kernel::ThemePreset preset,
                                            kernel::RenderDimension dimension) {
    m_preset = preset;
    m_dimension = dimension;

    m_chart->SetConfig(BuildHistogramChartConfig(
        m_dataset.m_is_live, m_dataset.m_magnitudes_mw.size(), m_preset, m_dimension));
    m_chart->SetOptions(BuildHistogramOptions(m_preset));
    static_cast<void>(m_chart->SetSamples(std::span<const double>{m_dataset.m_magnitudes_mw}));

    double min_x = 0.0;
    double max_x = 6.0;
    double max_y = 12.0;
    const std::span<const kernel::HistogramBin> BINS = m_chart->GetBins();
    if (!BINS.empty()) {
        min_x = BINS.front().m_lower_bound;
        max_x = BINS.back().m_upper_bound;
        double peak = 1.0;
        for (const kernel::HistogramBin &bin : BINS) {
            peak = std::max(peak, static_cast<double>(bin.m_count));
        }
        max_y = std::ceil(peak * 1.15);
    }

    m_ctrl->SetInitialDataBounds(ui::wx::ZoomDomainBounds{
        .m_min_x = min_x,
        .m_max_x = max_x,
        .m_min_y = 0.0,
        .m_max_y = max_y,
    });
    m_ctrl->RefreshChart();
}

}  // namespace chartplus::showcase
