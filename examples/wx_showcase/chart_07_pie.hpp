// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_07_pie.hpp
// Purpose:     Showcase Chart #7: 2D/3D Radial Doughnut & Pie dominance chart
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_pie.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/ui/wx/wx_chart_ctrl.hpp"
#include "live_api_client.hpp"
#include <wx/window.h>

#include <memory>

namespace chartplus::showcase {

/// @brief Manages Chart #7 (ChartPie) in the Material 3 showcase.
/// @details Visualizes Global Crypto Market Cap Dominance (%) as an annular
///          doughnut chart with slice explosion, title, subtitle, and legend.
class PieShowcasePage {
public:
    explicit PieShowcasePage(wxWindow *parent);

    [[nodiscard]] ui::wx::WxChartCtrl *GetControl() const noexcept { return m_ctrl; }

    void UpdateDataset(const CryptoDominanceDataset &dataset);
    void ApplyAppearance(kernel::ThemePreset preset, kernel::RenderDimension dimension);

private:
    void RebuildSlices();

    std::shared_ptr<kernel::ChartPie> m_chart;
    ui::wx::WxChartCtrl *m_ctrl = nullptr;
    CryptoDominanceDataset m_dataset;
    kernel::ThemePreset m_preset = kernel::ThemePreset::MIDNIGHT_PRO;
    kernel::RenderDimension m_dimension = kernel::RenderDimension::DIM_2D;
};

}  // namespace chartplus::showcase
