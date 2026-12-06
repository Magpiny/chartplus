// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/contour/contour_example.hpp
// Purpose:     Standalone wxChartPlusCtrl Scientific Contour Chart example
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

#include <memory>

namespace chartplus::examples {

/// @brief Builds the sample Marching-Squares Scientific Contour chart.
[[nodiscard]] auto BuildContourExampleChart(kernel::ThemePreset preset)
    -> std::shared_ptr<kernel::ChartContour>;

/// @brief Standalone wxFrame hosting a Scientific Contour wxChartPlusCtrl.
class ContourExampleFrame final : public wxFrame {
public:
    explicit ContourExampleFrame(const wxString &title);

private:
    void BuildToolbar(wxWindow *parent, wxSizer *root_sizer);
    void ApplyAppearance();

    void OnThemeSelected(wxCommandEvent &evt);
    void OnResetZoom(wxCommandEvent &evt);
    void OnExportChart(wxCommandEvent &evt);
    void OnCopyClipboard(wxCommandEvent &evt);
    void OnPrintChart(wxCommandEvent &evt);

    kernel::ThemePreset m_theme_preset{kernel::ThemePreset::MIDNIGHT_PRO};
    std::shared_ptr<kernel::ChartContour> m_chart;
    ui::wx::wxChartPlusCtrl *m_chart_ctrl{nullptr};
    wxChoice *m_theme_choice{nullptr};
};

}  // namespace chartplus::examples
