// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/calendar_heatmap/calendar_heatmap_example.cpp
// Purpose:     Standalone wxChartPlusCtrl Calendar Contribution Heatmap example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-13
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "calendar_heatmap_example.hpp"

#include <wx/app.h>
#include <wx/button.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <array>
#include <cmath>
#include <iostream>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace chartplus::examples {

namespace {

template<typename WxType, typename... Args>
[[nodiscard]] WxType *make_wx_owned(Args &&...args) {
    auto owned = std::make_unique<WxType>(std::forward<Args>(args)...);
    return owned.release();
}

constexpr std::array<kernel::ThemePreset, 4U> THEME_PRESETS{
    kernel::ThemePreset::MIDNIGHT_PRO,
    kernel::ThemePreset::CLINICAL_LIGHT,
    kernel::ThemePreset::NORDIC_SLATE,
    kernel::ThemePreset::TERMINAL_AMBER,
};

[[nodiscard]] int run_headless_smoke_test() {
    auto chart = BuildCalendarHeatmapExampleChart(kernel::ThemePreset::MIDNIGHT_PRO);
    const auto VIEWPORT = geometry::Viewport::Create(960.0, 540.0);
    if (!VIEWPORT) {
        return 1;
    }
    render::FrameList frame(*VIEWPORT);
    if (!chart->BuildFrame(*VIEWPORT, frame)) {
        return 2;
    }
    if (frame.Commands().empty()) {
        return 3;
    }
    const auto SVG = exporter::ExportToSvg(frame);
    if (!SVG || SVG->empty()) {
        return 4;
    }
    return 0;
}

class CalendarHeatmapExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame = make_wx_owned<CalendarHeatmapExampleFrame>(
            wxS("ChartPlus — Calendar Contribution Heatmap Example"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildCalendarHeatmapExampleChart(kernel::ThemePreset preset)
    -> std::shared_ptr<kernel::ChartCalendarHeatmap> {
    kernel::ChartConfig config{};
    config.m_title = "2026 Engineering Commit Activity — Calendar Heatmap";
    config.m_subtitle = "Full-year daily contribution intensity across 53 Gregorian weeks";
    config.m_theme_preset = preset;
    config.m_show_grid = false;
    config.m_show_legend = true;

    kernel::CalendarHeatmapOptions opts{};
    opts.m_color_ramp = kernel::CalendarColorRamp::GITHUB_GREEN;
    opts.m_cell_gap_px = 3.0;
    opts.m_week_starts_monday = false;
    opts.m_show_month_labels = true;
    opts.m_show_weekday_labels = true;
    opts.m_show_empty_days = true;

    auto chart = std::make_shared<kernel::ChartCalendarHeatmap>(config, opts);

    constexpr std::array<std::uint8_t, 12U> DAYS_IN_MONTH{
        31U,
        28U,
        31U,
        30U,
        31U,
        30U,
        31U,
        31U,
        30U,
        31U,
        30U,
        31U,
    };

    std::vector<kernel::CalendarDaySample> samples;
    samples.reserve(365U);
    int day_of_year = 0;
    for (std::uint8_t month = 1U; month <= 12U; ++month) {
        const std::uint8_t MAX_DAY = DAYS_IN_MONTH.at(static_cast<std::size_t>(month - 1U));
        for (std::uint8_t day = 1U; day <= MAX_DAY; ++day) {
            const int DOW = (day_of_year + 4) % 7;  // 2026-01-01 is Thursday (4)
            const bool IS_WEEKEND = (DOW == 0) || (DOW == 6);
            const double SPRINT_WAVE =
                0.5 + (0.5 * std::sin(static_cast<double>(day_of_year) * 0.14));
            const double RELEASE_SPIKE =
                0.5 + (0.5 * std::cos(static_cast<double>(day_of_year) * 0.045));
            const int HASH = ((day_of_year * 37) + (static_cast<int>(month) * 13)) % 11;
            const double RAW =
                IS_WEEKEND
                    ? (static_cast<double>(HASH % 3))
                    : (1.0 + (8.0 * SPRINT_WAVE * RELEASE_SPIKE) + static_cast<double>(HASH % 5));
            if ((HASH != 0) || !IS_WEEKEND) {
                samples.push_back(kernel::CalendarDaySample{
                    .m_year = 2026,
                    .m_month = month,
                    .m_day = day,
                    .m_value = std::round(RAW),
                });
            }
            ++day_of_year;
        }
    }

    static_cast<void>(chart->SetSamples(samples));
    return chart;
}

CalendarHeatmapExampleFrame::CalendarHeatmapExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1080, 620)),
      m_chart(BuildCalendarHeatmapExampleChart(m_theme_preset)) {
    CreateStatusBar(2);
    SetStatusText(wxS("Right-click chart for SVG/PDF/PNG export, clipboard copy, or print"), 0);

    auto *root_panel = make_wx_owned<wxPanel>(this, wxID_ANY);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);
    BuildToolbar(root_panel, root_sizer);

    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);
    root_sizer->Add(m_chart_ctrl, wxSizerFlags(1).Expand().Border(wxALL, 8));

    root_panel->SetSizer(root_sizer);
    Centre();
}

void CalendarHeatmapExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
    auto *bar_sizer = make_wx_owned<wxBoxSizer>(wxHORIZONTAL);
    bar_sizer->Add(make_wx_owned<wxStaticText>(parent, wxID_ANY, wxS("Theme:")),
                   wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 6));

    const std::array<wxString, 4U> THEMES{
        wxS("Midnight Pro"),
        wxS("Clinical Light"),
        wxS("Nordic Slate"),
        wxS("Terminal Amber"),
    };
    m_theme_choice = make_wx_owned<wxChoice>(parent,
                                             wxID_ANY,
                                             wxDefaultPosition,
                                             wxDefaultSize,
                                             static_cast<int>(THEMES.size()),
                                             THEMES.data());
    m_theme_choice->SetSelection(0);
    m_theme_choice->Bind(wxEVT_CHOICE, &CalendarHeatmapExampleFrame::OnThemeSelected, this);
    bar_sizer->Add(m_theme_choice, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export SVG/PDF/PNG..."));
    export_btn->Bind(wxEVT_BUTTON, &CalendarHeatmapExampleFrame::OnExportChart, this);
    bar_sizer->Add(export_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &CalendarHeatmapExampleFrame::OnCopyClipboard, this);
    bar_sizer->Add(copy_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *print_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Print..."));
    print_btn->Bind(wxEVT_BUTTON, &CalendarHeatmapExampleFrame::OnPrintChart, this);
    bar_sizer->Add(print_btn, wxSizerFlags(0).CenterVertical());

    root_sizer->Add(bar_sizer, wxSizerFlags(0).Expand().Border(wxALL, 8));
}

void CalendarHeatmapExampleFrame::ApplyAppearance() {
    m_chart = BuildCalendarHeatmapExampleChart(m_theme_preset);
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->SetChart(m_chart);
    }
}

void CalendarHeatmapExampleFrame::OnThemeSelected(wxCommandEvent & /*evt*/) {
    if (m_theme_choice != nullptr) {
        const auto SEL = static_cast<std::size_t>(std::max(0, m_theme_choice->GetSelection()));
        m_theme_preset = THEME_PRESETS.at(std::min(SEL, THEME_PRESETS.size() - 1U));
        ApplyAppearance();
    }
}

void CalendarHeatmapExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void CalendarHeatmapExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

void CalendarHeatmapExampleFrame::OnPrintChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->PrintChart(true));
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
                    std::cerr << "calendar_heatmap example smoke test failed with code " << STATUS
                              << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(
        chartplus::examples::make_wx_owned<chartplus::examples::CalendarHeatmapExampleApp>());
    return wxEntry(argc, argv);
}
