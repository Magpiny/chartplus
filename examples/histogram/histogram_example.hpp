// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/histogram/histogram_example.hpp
// Purpose:     Standalone wxChartPlusCtrl Statistical Histogram example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include <chartplus/ui/wx/chartplus_wx.hpp>
#include <wx/choice.h>
#include <wx/frame.h>
#include <wx/tglbtn.h>

#include <memory>

namespace chartplus::examples {

/// @brief Builds the sample Statistical Histogram with Freedman-Diaconis binning.
[[nodiscard]] auto BuildHistogramExampleChart(kernel::ThemePreset preset,
                                              kernel::RenderDimension dimension)
    -> std::shared_ptr<kernel::ChartHistogram>;

/// @brief Standalone wxFrame hosting a Statistical Histogram wxChartPlusCtrl.
class HistogramExampleFrame final : public wxFrame {
public:
    explicit HistogramExampleFrame(const wxString &title);

private:
    void BuildToolbar(wxWindow *parent, wxSizer *root_sizer);
    void ApplyAppearance();

    void OnThemeSelected(wxCommandEvent &evt);
    void OnDimensionToggled(wxCommandEvent &evt);
    void OnResetZoom(wxCommandEvent &evt);
    void OnExportChart(wxCommandEvent &evt);
    void OnCopyClipboard(wxCommandEvent &evt);
    void OnPrintChart(wxCommandEvent &evt);

    kernel::ThemePreset m_theme_preset{kernel::ThemePreset::MIDNIGHT_PRO};
    kernel::RenderDimension m_dimension{kernel::RenderDimension::DIM_2D};
    std::shared_ptr<kernel::ChartHistogram> m_chart;
    ui::wx::wxChartPlusCtrl *m_chart_ctrl{nullptr};
    wxChoice *m_theme_choice{nullptr};
    wxToggleButton *m_dim_toggle{nullptr};
};

}  // namespace chartplus::examples
