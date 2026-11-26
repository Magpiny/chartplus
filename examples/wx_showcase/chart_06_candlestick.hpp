// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_06_candlestick.hpp
// Purpose:     Showcase Chart #6: 2D/3D Financial Candlestick & OHLC chart
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_candlestick.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/ui/wx/wx_chart_ctrl.hpp"
#include "live_api_client.hpp"
#include <wx/window.h>

#include <memory>

namespace chartplus::showcase {

/// @brief Manages Chart #6 (ChartCandlestick) in the Material 3 showcase.
/// @details Visualizes 24 daily BTC/USD OHLC sessions from Kraken Public Market API
///          with bullish/bearish wicks, bodies, and shaded 3D extruded prisms.
class CandlestickShowcasePage {
public:
    /// @brief Constructs the ChartCandlestick kernel and embeds a WxChartCtrl inside parent.
    /// @param parent Parent wxNotebook or container window.
    explicit CandlestickShowcasePage(wxWindow *parent);

    /// @brief Returns the embedded WxChartCtrl widget pointer for tab insertion.
    [[nodiscard]] ui::wx::WxChartCtrl *GetControl() const noexcept { return m_ctrl; }

    /// @brief Applies live or fallback Kraken BTC/USD OHLC candles to the chart.
    /// @param dataset Validated 24-day OHLC candlestick vector.
    void UpdateDataset(const BitcoinOhlcDataset &dataset);

    /// @brief Updates the active ThemePreset and 2D/3D RenderDimension.
    /// @param preset Selected visual theme preset.
    /// @param dimension Selected DIM_2D or DIM_3D mode.
    void ApplyAppearance(kernel::ThemePreset preset, kernel::RenderDimension dimension);

private:
    std::shared_ptr<kernel::ChartCandlestick> m_chart;
    ui::wx::WxChartCtrl *m_ctrl = nullptr;
    BitcoinOhlcDataset m_dataset;
    kernel::ThemePreset m_preset = kernel::ThemePreset::MIDNIGHT_PRO;
    kernel::RenderDimension m_dimension = kernel::RenderDimension::DIM_2D;
};

}  // namespace chartplus::showcase
