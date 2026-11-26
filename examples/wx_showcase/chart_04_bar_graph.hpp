// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_04_bar_graph.hpp
// Purpose:     Showcase Chart #4: 2D/3D Horizontal Bar African demographics chart
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_bar_graph.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/ui/wx/wx_chart_ctrl.hpp"
#include "live_api_client.hpp"
#include <wx/window.h>

#include <memory>

namespace chartplus::showcase {

/// @brief Manages Chart #4 (ChartBarGraph) in the Material 3 showcase.
/// @details Ranks the Top 7 most populous African nations using grouped horizontal bars
///          comparing Population (Millions) against Land Area (100k km²).
class BarGraphShowcasePage {
public:
    /// @brief Constructs the ChartBarGraph kernel and embeds a WxChartCtrl inside parent.
    /// @param parent Parent wxNotebook or container window.
    explicit BarGraphShowcasePage(wxWindow *parent);

    /// @brief Returns the embedded WxChartCtrl widget pointer for tab insertion.
    [[nodiscard]] ui::wx::WxChartCtrl *GetControl() const noexcept { return m_ctrl; }

    /// @brief Applies live or fallback REST Countries demographic metrics to the chart.
    /// @param dataset Ranked country labels, population, and land area series.
    void UpdateDataset(const AfricaDemographicsDataset &dataset);

    /// @brief Updates the active ThemePreset and 2D/3D RenderDimension.
    /// @param preset Selected visual theme preset.
    /// @param dimension Selected DIM_2D or DIM_3D mode.
    void ApplyAppearance(kernel::ThemePreset preset, kernel::RenderDimension dimension);

private:
    void RebuildSeries();

    std::shared_ptr<kernel::ChartBarGraph> m_chart;
    ui::wx::WxChartCtrl *m_ctrl = nullptr;
    AfricaDemographicsDataset m_dataset;
    kernel::ThemePreset m_preset = kernel::ThemePreset::MIDNIGHT_PRO;
    kernel::RenderDimension m_dimension = kernel::RenderDimension::DIM_2D;
};

}  // namespace chartplus::showcase
