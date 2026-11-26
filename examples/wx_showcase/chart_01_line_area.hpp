// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_01_line_area.hpp
// Purpose:     Showcase Chart #1: 2D/3D Line & Area microclimate telemetry chart
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-25
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_line.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/ui/wx/wx_chart_ctrl.hpp"
#include "live_api_client.hpp"
#include <wx/window.h>

#include <memory>

namespace chartplus::showcase {

/// @brief Manages Chart #1 (LineChart with Area Fill & Dashed Line) in the showcase.
/// @details Displays 72-hour Kisumu air temperature (°C) and relative humidity (%)
///          with Material 3 tonal colors, LTTB decimation, and custom hover readouts.
class LineAreaShowcasePage {
public:
    /// @brief Constructs the LineChart kernel and embeds a WxChartCtrl inside parent.
    /// @param parent Parent wxNotebook or container window.
    explicit LineAreaShowcasePage(wxWindow *parent);

    /// @brief Returns the embedded WxChartCtrl widget pointer for tab insertion.
    [[nodiscard]] ui::wx::WxChartCtrl *GetControl() const noexcept { return m_ctrl; }

    /// @brief Applies live or fallback meteorological series data to the chart.
    /// @param dataset Temperature and humidity time-series points.
    void UpdateDataset(const WeatherForecastDataset &dataset);

    /// @brief Updates the active ThemePreset and 2D/3D RenderDimension.
    /// @param preset Selected visual theme preset.
    /// @param dimension Selected DIM_2D or DIM_3D mode.
    void ApplyAppearance(kernel::ThemePreset preset, kernel::RenderDimension dimension);

private:
    void RebuildSeries();

    std::shared_ptr<kernel::ChartLine> m_chart{};
    ui::wx::WxChartCtrl *m_ctrl{
        nullptr,
    };
    WeatherForecastDataset m_dataset{};
    kernel::ThemePreset m_preset{
        kernel::ThemePreset::MIDNIGHT_PRO,
    };
    kernel::RenderDimension m_dimension{
        kernel::RenderDimension::DIM_2D,
    };
};

}  // namespace chartplus::showcase
