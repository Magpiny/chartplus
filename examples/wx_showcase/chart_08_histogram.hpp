// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_08_histogram.hpp
// Purpose:     Showcase Chart #8: 2D/3D Statistical Histogram (Seismic Magnitudes)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_histogram.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/ui/wx/wx_chart_ctrl.hpp"
#include "live_api_client.hpp"
#include <wx/window.h>

#include <memory>

namespace chartplus::showcase {

/// @brief Manages Chart #8 (ChartHistogram) in the Material 3 showcase.
/// @details Partitions 24-hour global earthquake magnitudes (Mw) using the
///          Freedman-Diaconis bin width rule with title, subtitle, and legend.
class HistogramShowcasePage {
public:
    explicit HistogramShowcasePage(wxWindow *parent);

    [[nodiscard]] ui::wx::WxChartCtrl *GetControl() const noexcept { return m_ctrl; }

    void UpdateDataset(const SeismicMagnitudeHistogramDataset &dataset);
    void ApplyAppearance(kernel::ThemePreset preset, kernel::RenderDimension dimension);

private:
    std::shared_ptr<kernel::ChartHistogram> m_chart;
    ui::wx::WxChartCtrl *m_ctrl = nullptr;
    SeismicMagnitudeHistogramDataset m_dataset;
    kernel::ThemePreset m_preset = kernel::ThemePreset::MIDNIGHT_PRO;
    kernel::RenderDimension m_dimension = kernel::RenderDimension::DIM_2D;
};

}  // namespace chartplus::showcase
