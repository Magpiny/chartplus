// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/live_telemetry/live_telemetry_example.hpp
// Purpose:     Standalone wxChartPlusCtrl Live Sliding-Window Telemetry example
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
#include <wx/timer.h>

#include <memory>

namespace chartplus::examples {

/// @brief Builds the pre-seeded dual-channel live sliding-window telemetry chart.
[[nodiscard]] auto BuildLiveTelemetryExampleChart(kernel::ThemePreset preset)
    -> std::shared_ptr<kernel::ChartLine>;

/// @brief Standalone wxFrame streaming 30 Hz live telemetry into wxChartPlusCtrl.
class LiveTelemetryExampleFrame final : public wxFrame {
public:
    explicit LiveTelemetryExampleFrame(const wxString &title);
    ~LiveTelemetryExampleFrame() override;

private:
    void BuildToolbar(wxWindow *parent, wxSizer *root_sizer);
    void ApplyTheme();

    void OnStreamTimer(wxTimerEvent &evt);
    void OnThemeSelected(wxCommandEvent &evt);
    void OnPauseToggled(wxCommandEvent &evt);
    void OnResetZoom(wxCommandEvent &evt);
    void OnExportChart(wxCommandEvent &evt);
    void OnCopyClipboard(wxCommandEvent &evt);

    kernel::ThemePreset m_theme_preset{kernel::ThemePreset::TERMINAL_AMBER};
    std::shared_ptr<kernel::ChartLine> m_chart;
    ui::wx::wxChartPlusCtrl *m_chart_ctrl{nullptr};
    wxChoice *m_theme_choice{nullptr};
    wxToggleButton *m_pause_toggle{nullptr};
    wxTimer m_stream_timer;
    double m_sample_time_sec{0.0};
    bool m_is_paused{false};
};

}  // namespace chartplus::examples
