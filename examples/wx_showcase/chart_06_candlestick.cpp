// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_06_candlestick.cpp
// Purpose:     Implementation of Showcase Chart #6 (Financial Candlestick & OHLC)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chart_06_candlestick.hpp"

#include "material3_tokens.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <span>
#include <string>

namespace chartplus::showcase {

namespace {

[[nodiscard]] kernel::ChartConfig BuildCandlestickChartConfig(bool is_live,
                                                              kernel::ThemePreset preset,
                                                              kernel::RenderDimension dimension) {
    kernel::ChartConfig config;
    config.m_title = "Bitcoin (BTC/USD) 24-Day OHLC Price Action";
    config.m_subtitle = is_live
                            ? "Live Kraken Public Market API (XBTUSD)  •  Daily Candlesticks (USD)"
                            : "Kraken Baseline Dataset (XBTUSD)  •  Daily Candlesticks (USD)";
    config.m_x_axis_title = "Trading Session Date (UTC MM-DD)";
    config.m_y_axis_title = "BTC Spot Price (USD)";
    config.m_has_secondary_y_axis = false;
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 18.0;
    config.m_projection_3d.m_angle_deg = 32.0;
    return config;
}

[[nodiscard]] kernel::CandlestickOptions BuildCandlestickOptions(kernel::ThemePreset preset) {
    kernel::CandlestickOptions opts;
    opts.m_style = kernel::CandleStyle::CANDLESTICK;
    opts.m_body_width_ratio = 0.64;
    opts.m_wick_width_px = 1.6;
    opts.m_hollow_bullish = false;
    opts.m_show_category_labels = true;
    opts.m_bullish_color_override = Material3Tokens::AccentColor(preset, 4U);
    opts.m_bearish_color_override = Material3Tokens::AccentColor(preset, 2U);
    return opts;
}

}  // namespace

CandlestickShowcasePage::CandlestickShowcasePage(wxWindow *parent)
    : m_chart(std::make_shared<kernel::ChartCandlestick>()),
      m_ctrl(new ui::wx::WxChartCtrl(parent, wxID_ANY)),
      m_dataset(LiveApiClient::BuildFallbackBitcoinOhlcDataset()) {
    m_ctrl->SetChart(m_chart);
    m_ctrl->SetReadoutFormatter(
        [this](double data_x, double data_y, double norm_x, double norm_y) -> std::string {
            static_cast<void>(norm_x);
            static_cast<void>(norm_y);
            if (m_dataset.m_candles.empty()) {
                return std::format("BTC Price: ${:.2f}", data_y);
            }
            const long ROUNDED_IDX = std::lround(data_x);
            const long MAX_IDX = static_cast<long>(m_dataset.m_candles.size()) - 1L;
            const std::size_t SAFE_IDX =
                static_cast<std::size_t>(std::clamp(ROUNDED_IDX, 0L, MAX_IDX));
            const kernel::OhlcSample &bar = m_dataset.m_candles.at(SAFE_IDX);
            const double CHANGE_PCT =
                (bar.m_open > 0.0) ? (((bar.m_close - bar.m_open) / bar.m_open) * 100.0) : 0.0;
            return std::format("{}  |  O: ${:.0f}  H: ${:.0f}  L: ${:.0f}  C: ${:.0f} ({:+.2f}%)",
                               bar.m_label,
                               bar.m_open,
                               bar.m_high,
                               bar.m_low,
                               bar.m_close,
                               CHANGE_PCT);
        });
    ApplyAppearance(m_preset, m_dimension);
}

void CandlestickShowcasePage::UpdateDataset(const BitcoinOhlcDataset &dataset) {
    m_dataset = dataset;
    ApplyAppearance(m_preset, m_dimension);
}

void CandlestickShowcasePage::ApplyAppearance(kernel::ThemePreset preset,
                                              kernel::RenderDimension dimension) {
    m_preset = preset;
    m_dimension = dimension;

    m_chart->SetConfig(BuildCandlestickChartConfig(m_dataset.m_is_live, m_preset, m_dimension));
    m_chart->SetOptions(BuildCandlestickOptions(m_preset));
    static_cast<void>(
        m_chart->SetSamples(std::span<const kernel::OhlcSample>{m_dataset.m_candles}));

    const double BAR_COUNT =
        m_dataset.m_candles.empty() ? 24.0 : static_cast<double>(m_dataset.m_candles.size());
    double min_low = 80000.0;
    double max_high = 105000.0;
    if (!m_dataset.m_candles.empty()) {
        min_low = m_dataset.m_candles.front().m_low;
        max_high = m_dataset.m_candles.front().m_high;
        for (const kernel::OhlcSample &bar : m_dataset.m_candles) {
            min_low = std::min(min_low, bar.m_low);
            max_high = std::max(max_high, bar.m_high);
        }
    }
    const double PAD = std::max(100.0, (max_high - min_low) * 0.08);

    m_ctrl->SetInitialDataBounds(ui::wx::ZoomDomainBounds{
        .m_min_x = -0.6,
        .m_max_x = BAR_COUNT - 0.4,
        .m_min_y = min_low - PAD,
        .m_max_y = max_high + PAD,
    });
    m_ctrl->RefreshChart();
}

}  // namespace chartplus::showcase
