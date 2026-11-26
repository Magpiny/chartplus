// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_05_combo.hpp
// Purpose:     Showcase Chart #5: 2D/3D Mixed Column + Line Combo (Dual Y-Axes)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_combo.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/ui/wx/wx_chart_ctrl.hpp"
#include "live_api_client.hpp"
#include <wx/window.h>

#include <memory>

namespace chartplus::showcase {

/// @brief Manages Chart #5 (ChartCombo) in the Material 3 showcase.
/// @details Visualizes 7-day Nairobi Precipitation (mm) as vertical columns on the
///          primary (left) Y-axis overlaid with Daily Max Temperature (°C) as a line
///          series on the secondary (right) Y-axis in both 2D and 3D modes.
class ComboShowcasePage {
public:
    /// @brief Constructs the ChartCombo kernel and embeds a WxChartCtrl inside parent.
    /// @param parent Parent wxNotebook or container window.
    explicit ComboShowcasePage(wxWindow *parent);

    /// @brief Returns the embedded WxChartCtrl widget pointer for tab insertion.
    [[nodiscard]] ui::wx::WxChartCtrl *GetControl() const noexcept { return m_ctrl; }

    /// @brief Applies live or fallback Open-Meteo Nairobi daily forecast data.
    /// @param dataset 7-day dates, precipitation totals (mm), and peak temperatures (°C).
    void UpdateDataset(const NairobiHydroComboDataset &dataset);

    /// @brief Updates the active ThemePreset and 2D/3D RenderDimension.
    /// @param preset Selected visual theme preset.
    /// @param dimension Selected DIM_2D or DIM_3D mode.
    void ApplyAppearance(kernel::ThemePreset preset, kernel::RenderDimension dimension);

private:
    void RebuildSeries();

    std::shared_ptr<kernel::ChartCombo> m_chart;
    ui::wx::WxChartCtrl *m_ctrl = nullptr;
    NairobiHydroComboDataset m_dataset;
    kernel::ThemePreset m_preset = kernel::ThemePreset::MIDNIGHT_PRO;
    kernel::RenderDimension m_dimension = kernel::RenderDimension::DIM_2D;
};

}  // namespace chartplus::showcase
