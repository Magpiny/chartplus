// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/live_telemetry/live_telemetry_example.cpp
// Purpose:     Implementation and entry point for the Live Telemetry example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "live_telemetry_example.hpp"

#include <wx/app.h>
#include <wx/button.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <format>
#include <iostream>
#include <memory>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace chartplus::examples {

namespace {

constexpr double SAMPLE_DT_SEC = 0.04;
constexpr double WINDOW_DURATION_SEC = 30.0;
constexpr std::size_t INITIAL_SAMPLES = 25U;
constexpr int TIMER_INTERVAL_MS = 40;

template<typename WidgetT, typename... Args>
[[nodiscard]] WidgetT *make_wx_owned(Args &&...args) {
    return std::make_unique<WidgetT>(std::forward<Args>(args)...).release();
}

[[nodiscard]] kernel::ThemePreset theme_from_selection(int selection) noexcept {
    switch (selection) {
        case 0:
            return kernel::ThemePreset::TERMINAL_AMBER;
        case 1:
            return kernel::ThemePreset::MIDNIGHT_PRO;
        case 2:
            return kernel::ThemePreset::CLINICAL_LIGHT;
        case 3:
            return kernel::ThemePreset::NORDIC_SLATE;
        default:
            return kernel::ThemePreset::TERMINAL_AMBER;
    }
}

[[nodiscard]] double eval_channel_a(double time_sec) noexcept {
    return (38.0 * std::sin(time_sec * 0.55)) + (10.0 * std::cos(time_sec * 1.45));
}

[[nodiscard]] double eval_channel_b(double time_sec) noexcept {
    return (26.0 * std::cos(time_sec * 0.38)) + (7.5 * std::sin(time_sec * 1.10));
}

[[nodiscard]] int run_headless_smoke_test() {
    const auto CHART = BuildLiveTelemetryExampleChart(kernel::ThemePreset::TERMINAL_AMBER);
    for (std::size_t tick = 0U; tick < 20U; ++tick) {
        const double TIME_SEC = static_cast<double>(INITIAL_SAMPLES + tick) * SAMPLE_DT_SEC;
        if (!CHART->PushLiveSample(0U,
                                   ds::DataPoint2D{
                                       .m_x = TIME_SEC,
                                       .m_y = eval_channel_a(TIME_SEC),
                                   }) ||
            !CHART->PushLiveSample(1U,
                                   ds::DataPoint2D{
                                       .m_x = TIME_SEC,
                                       .m_y = eval_channel_b(TIME_SEC),
                                   })) {
            return 1;
        }
    }

    const auto VIEWPORT = geometry::Viewport::Create(1280.0, 720.0);
    if (!VIEWPORT) {
        return 2;
    }
    render::FrameList frame_list(*VIEWPORT);
    if (!CHART->BuildFrame(*VIEWPORT, frame_list) || frame_list.IsEmpty()) {
        return 3;
    }
    exporter::ExportOptions opts;
    opts.m_title = CHART->GetConfig().m_title;
    opts.m_font = ui::wx::WxFontResolver::ResolveDefaultUnicodeFont();
    if (!exporter::ExportToSvg(frame_list, opts) || !exporter::ExportToPdf(frame_list, opts) ||
        !exporter::ExportToPng(frame_list, opts)) {
        return 4;
    }
    return 0;
}

class LiveTelemetryExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame = make_wx_owned<LiveTelemetryExampleFrame>(
            wxS("ChartPlus wxWidgets Example — Live Sliding-Window Telemetry"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildLiveTelemetryExampleChart(kernel::ThemePreset preset)
    -> std::shared_ptr<kernel::ChartLine> {
    kernel::ChartConfig config;
    config.m_title = "Live Dual-Channel Telemetry Monitor (Progressive 30s Sweep)";
    config.m_subtitle =
        "Stationary 30s Frame into Gentle Continuous Scroll  •  Drag to Pause & Zoom";
    config.m_x_axis_title = "Session Time (s)";
    config.m_y_axis_title = "Sensor Voltage (mV)";
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_scale_mode = kernel::ChartScaleMode::LIVE_SLIDING;
    config.m_live_stream_config.m_window_mode = kernel::LiveWindowMode::PAGED_SWEEP;
    config.m_live_stream_config.m_window_duration = WINDOW_DURATION_SEC;
    config.m_live_stream_config.m_page_advance_ratio = 0.5;
    config.m_live_stream_config.m_y_headroom_ratio = 0.12;
    config.m_live_stream_config.m_adaptive_grid_density = false;
    config.m_x_axis_config.m_target_tick_count = 6U;
    config.m_y_axis_config.m_target_tick_count = 6U;

    auto chart = std::make_shared<kernel::ChartLine>(config);

    std::vector<ds::DataPoint2D> ch_a;
    std::vector<ds::DataPoint2D> ch_b;
    ch_a.reserve(INITIAL_SAMPLES);
    ch_b.reserve(INITIAL_SAMPLES);
    for (std::size_t idx = 0U; idx < INITIAL_SAMPLES; ++idx) {
        const double TIME_SEC = static_cast<double>(idx) * SAMPLE_DT_SEC;
        ch_a.push_back(ds::DataPoint2D{
            .m_x = TIME_SEC,
            .m_y = eval_channel_a(TIME_SEC),
        });
        ch_b.push_back(ds::DataPoint2D{
            .m_x = TIME_SEC,
            .m_y = eval_channel_b(TIME_SEC),
        });
    }

    kernel::LineSeriesSpec spec_a;
    spec_a.m_name = "CH1 — Primary Bus (mV)";
    spec_a.m_mode = kernel::LineSeriesMode::LINE_ONLY;
    spec_a.m_line_width = 2.2;

    kernel::LineSeriesSpec spec_b;
    spec_b.m_name = "CH2 — Phase Reference (mV)";
    spec_b.m_mode = kernel::LineSeriesMode::LINE_ONLY;
    spec_b.m_line_width = 1.8;

    if (!chart->AddSeries(spec_a, std::span<const ds::DataPoint2D>{}) ||
        !chart->AddSeries(spec_b, std::span<const ds::DataPoint2D>{}) ||
        !chart->PushLiveSamples(0U, std::span<const ds::DataPoint2D>{ch_a}) ||
        !chart->PushLiveSamples(1U, std::span<const ds::DataPoint2D>{ch_b})) {
        return chart;
    }
    return chart;
}

LiveTelemetryExampleFrame::LiveTelemetryExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1120, 720)),
      m_chart(BuildLiveTelemetryExampleChart(m_theme_preset)),
      m_stream_timer(this),
      m_sample_time_sec(static_cast<double>(INITIAL_SAMPLES - 1U) * SAMPLE_DT_SEC) {
    CreateStatusBar(2);
    SetStatusText(wxS("Streaming 20 Hz | Drag to inspect (auto-pauses) | Home/Esc to resume"), 0);

    auto *root_panel = make_wx_owned<wxPanel>(this, wxID_ANY);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);
    BuildToolbar(root_panel, root_sizer);

    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);
    m_chart_ctrl->SetReadoutFormatter(
        [](double data_x, double data_y, double /*norm_x*/, double /*norm_y*/) -> std::string {
            return std::format("t = {:.2f} s  |  V = {:+.1f} mV", data_x, data_y);
        });

    root_sizer->Add(m_chart_ctrl, wxSizerFlags(1).Expand().Border(wxALL, 8));
    root_panel->SetSizer(root_sizer);
    Centre();

    Bind(wxEVT_TIMER, &LiveTelemetryExampleFrame::OnStreamTimer, this, m_stream_timer.GetId());
    m_stream_timer.Start(TIMER_INTERVAL_MS);
}

LiveTelemetryExampleFrame::~LiveTelemetryExampleFrame() {
    m_stream_timer.Stop();
}

void LiveTelemetryExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
    auto *bar_sizer = make_wx_owned<wxBoxSizer>(wxHORIZONTAL);
    bar_sizer->Add(make_wx_owned<wxStaticText>(parent, wxID_ANY, wxS("Theme:")),
                   wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 6));

    const std::array<wxString, 4U> THEMES{
        wxS("Terminal Amber"),
        wxS("Midnight Pro"),
        wxS("Clinical Light"),
        wxS("Nordic Slate"),
    };
    m_theme_choice = make_wx_owned<wxChoice>(parent,
                                             wxID_ANY,
                                             wxDefaultPosition,
                                             wxDefaultSize,
                                             static_cast<int>(THEMES.size()),
                                             THEMES.data());
    m_theme_choice->SetSelection(0);
    m_theme_choice->Bind(wxEVT_CHOICE, &LiveTelemetryExampleFrame::OnThemeSelected, this);
    bar_sizer->Add(m_theme_choice, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    m_pause_toggle = make_wx_owned<wxToggleButton>(parent, wxID_ANY, wxS("Pause Stream"));
    m_pause_toggle->Bind(wxEVT_TOGGLEBUTTON, &LiveTelemetryExampleFrame::OnPauseToggled, this);
    bar_sizer->Add(m_pause_toggle, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    auto *reset_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Reset Zoom / Follow Live"));
    reset_btn->Bind(wxEVT_BUTTON, &LiveTelemetryExampleFrame::OnResetZoom, this);
    bar_sizer->Add(reset_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export Snapshot..."));
    export_btn->Bind(wxEVT_BUTTON, &LiveTelemetryExampleFrame::OnExportChart, this);
    bar_sizer->Add(export_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &LiveTelemetryExampleFrame::OnCopyClipboard, this);
    bar_sizer->Add(copy_btn, wxSizerFlags(0).CenterVertical());

    root_sizer->Add(bar_sizer, wxSizerFlags(0).Expand().Border(wxALL, 8));
}

void LiveTelemetryExampleFrame::ApplyTheme() {
    if (m_chart == nullptr) {
        return;
    }
    kernel::ChartConfig updated = m_chart->GetConfig();
    updated.m_theme_preset = m_theme_preset;
    m_chart->SetConfig(std::move(updated));
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->RefreshChart();
    }
}

void LiveTelemetryExampleFrame::OnStreamTimer(wxTimerEvent & /*evt*/) {
    if (m_is_paused || (m_chart == nullptr) || (m_chart_ctrl == nullptr)) {
        return;
    }

    m_sample_time_sec += SAMPLE_DT_SEC;
    if (!m_chart->PushLiveSample(0U,
                                 ds::DataPoint2D{
                                     .m_x = m_sample_time_sec,
                                     .m_y = eval_channel_a(m_sample_time_sec),
                                 }) ||
        !m_chart->PushLiveSample(1U,
                                 ds::DataPoint2D{
                                     .m_x = m_sample_time_sec,
                                     .m_y = eval_channel_b(m_sample_time_sec),
                                 })) {
        return;
    }

    m_chart_ctrl->RefreshChart();
    SetStatusText(wxString::FromUTF8(std::format("Live t = {:.2f} s", m_sample_time_sec)), 1);
}

void LiveTelemetryExampleFrame::OnThemeSelected(wxCommandEvent & /*evt*/) {
    if (m_theme_choice != nullptr) {
        m_theme_preset = theme_from_selection(m_theme_choice->GetSelection());
        ApplyTheme();
    }
}

void LiveTelemetryExampleFrame::OnPauseToggled(wxCommandEvent & /*evt*/) {
    if (m_pause_toggle != nullptr) {
        m_is_paused = m_pause_toggle->GetValue();
        m_pause_toggle->SetLabel(m_is_paused ? wxS("Resume Stream") : wxS("Pause Stream"));
    }
}

void LiveTelemetryExampleFrame::OnResetZoom(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->ResetZoom();
    }
}

void LiveTelemetryExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void LiveTelemetryExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

}  // namespace chartplus::examples

int main(int argc, char **argv) {
    if (argc > 1) {
        const std::span<char *> ARGS{argv, static_cast<std::size_t>(argc)};
        for (const char *arg : ARGS.subspan(1U)) {
            if (std::string_view{arg} == "--smoke-test") {
                const int STATUS = chartplus::examples::run_headless_smoke_test();
                if (STATUS != 0) {
                    std::cerr << "live_telemetry example smoke test failed with code " << STATUS
                              << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(
        chartplus::examples::make_wx_owned<chartplus::examples::LiveTelemetryExampleApp>());
    return wxEntry(argc, argv);
}
