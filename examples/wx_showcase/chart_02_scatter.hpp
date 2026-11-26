// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_02_scatter.hpp
// Purpose:     Showcase Chart #2: 2D/3D Scatter seismic depth-vs-magnitude plot
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-25
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_scatter.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/ui/wx/wx_chart_ctrl.hpp"
#include "live_api_client.hpp"
#include <wx/window.h>

#include <memory>

namespace chartplus::showcase {

/// @brief Manages Chart #2 (ScatterChart with 3D drop stems) in the showcase.
/// @details Visualizes 24-hour global earthquake focal depth (km) vs. magnitude (Mw)
///          partitioned across shallow crustal, intermediate mantle, and deep zones.
class ScatterShowcasePage {
public:
    /// @brief Constructs the ScatterChart kernel and embeds a WxChartCtrl inside parent.
    /// @param parent Parent wxNotebook or container window.
    explicit ScatterShowcasePage(wxWindow *parent);

    /// @brief Returns the embedded WxChartCtrl widget pointer for tab insertion.
    [[nodiscard]] ui::wx::WxChartCtrl *GetControl() const noexcept { return m_ctrl; }

    /// @brief Applies live or fallback seismic cluster data to the chart.
    /// @param dataset Partitioned earthquake depth-magnitude samples.
    void UpdateDataset(const SeismicClusterDataset &dataset);

    /// @brief Updates the active ThemePreset and 2D/3D RenderDimension.
    /// @param preset Selected visual theme preset.
    /// @param dimension Selected DIM_2D or DIM_3D mode.
    void ApplyAppearance(kernel::ThemePreset preset, kernel::RenderDimension dimension);

private:
    void RebuildSeries();

    std::shared_ptr<kernel::ChartScatter> m_chart{};
    ui::wx::WxChartCtrl *m_ctrl{
        nullptr,
    };
    SeismicClusterDataset m_dataset{};
    kernel::ThemePreset m_preset{
        kernel::ThemePreset::MIDNIGHT_PRO,
    };
    kernel::RenderDimension m_dimension{
        kernel::RenderDimension::DIM_2D,
    };
};

}  // namespace chartplus::showcase
