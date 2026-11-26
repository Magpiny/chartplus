// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_03_column_graph.hpp
// Purpose:     Showcase Chart #3: 2D/3D Grouped Vertical Column GDP growth chart
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_column_graph.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/ui/wx/wx_chart_ctrl.hpp"
#include "live_api_client.hpp"
#include <wx/window.h>

#include <memory>

namespace chartplus::showcase {

/// @brief Manages Chart #3 (ChartColumnGraph) in the Material 3 showcase.
/// @details Visualizes 2020-2024 Real GDP Annual Growth (%) across Kenya, Uganda,
///          Tanzania, and Rwanda using grouped vertical columns in 2D or 3D.
class ColumnGraphShowcasePage {
public:
    /// @brief Constructs the ChartColumnGraph kernel and embeds a WxChartCtrl inside parent.
    /// @param parent Parent wxNotebook or container window.
    explicit ColumnGraphShowcasePage(wxWindow *parent);

    /// @brief Returns the embedded WxChartCtrl widget pointer for tab insertion.
    [[nodiscard]] ui::wx::WxChartCtrl *GetControl() const noexcept { return m_ctrl; }

    /// @brief Applies live or fallback World Bank East Africa GDP data to the chart.
    /// @param dataset Yearly GDP growth percentages across four East African economies.
    void UpdateDataset(const EastAfricaGdpDataset &dataset);

    /// @brief Updates the active ThemePreset and 2D/3D RenderDimension.
    /// @param preset Selected visual theme preset.
    /// @param dimension Selected DIM_2D or DIM_3D mode.
    void ApplyAppearance(kernel::ThemePreset preset, kernel::RenderDimension dimension);

private:
    void RebuildSeries();

    std::shared_ptr<kernel::ChartColumnGraph> m_chart;
    ui::wx::WxChartCtrl *m_ctrl = nullptr;
    EastAfricaGdpDataset m_dataset;
    kernel::ThemePreset m_preset = kernel::ThemePreset::MIDNIGHT_PRO;
    kernel::RenderDimension m_dimension = kernel::RenderDimension::DIM_2D;
};

}  // namespace chartplus::showcase
