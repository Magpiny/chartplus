// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_09_heatmap.hpp
// Purpose:     Showcase Chart #9: 2D/3D Matrix Heatmap (Nairobi Thermal Grid)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_heatmap.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/ui/wx/wx_chart_ctrl.hpp"
#include "live_api_client.hpp"
#include <wx/window.h>

#include <memory>

namespace chartplus::showcase {

/// @brief Manages Chart #9 (ChartHeatmap) in the Material 3 showcase.
/// @details Visualizes a 7-day x 24-hour Nairobi temperature matrix (168 cells)
///          using the Plasma scientific color ramp in 2D tiles or 3D prisms.
class HeatmapShowcasePage {
public:
    explicit HeatmapShowcasePage(wxWindow *parent);

    [[nodiscard]] ui::wx::WxChartCtrl *GetControl() const noexcept { return m_ctrl; }

    void UpdateDataset(const NairobiThermalMatrixDataset &dataset);
    void ApplyAppearance(kernel::ThemePreset preset, kernel::RenderDimension dimension);

private:
    std::shared_ptr<kernel::ChartHeatmap> m_chart;
    ui::wx::WxChartCtrl *m_ctrl = nullptr;
    NairobiThermalMatrixDataset m_dataset;
    kernel::ThemePreset m_preset = kernel::ThemePreset::MIDNIGHT_PRO;
    kernel::RenderDimension m_dimension = kernel::RenderDimension::DIM_2D;
};

}  // namespace chartplus::showcase
