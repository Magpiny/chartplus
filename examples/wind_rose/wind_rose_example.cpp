// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wind_rose/wind_rose_example.cpp
// Purpose:     Standalone wxChartPlusCtrl Meteorological Wind Rose example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-08
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "wind_rose_example.hpp"

#include <wx/app.h>
#include <wx/button.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <array>
#include <iostream>
#include <span>
#include <string_view>
#include <utility>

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
    auto chart = BuildWindRoseExampleChart(kernel::ThemePreset::MIDNIGHT_PRO);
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

class WindRoseExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame = make_wx_owned<WindRoseExampleFrame>(
            wxS("ChartPlus — Meteorological Wind Rose Example"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildWindRoseExampleChart(kernel::ThemePreset preset)
    -> std::shared_ptr<kernel::ChartWindRose> {
    kernel::ChartConfig config{};
    config.m_title = "Coastal Wind Rose — Annual Frequency (%)";
    config.m_subtitle = "16-sector compass distribution stacked by wind speed band";
    config.m_theme_preset = preset;
    config.m_show_grid = true;
    config.m_show_legend = true;

    kernel::WindRoseOptions opts{};
    opts.m_sector_count = 16U;
    opts.m_ring_count = 5U;
    opts.m_calm_radius_ratio = 0.08;
    opts.m_sector_gap_deg = 2.0;

    auto chart = std::make_shared<kernel::ChartWindRose>(config, opts);

    static_cast<void>(chart->AddBand(kernel::WindRoseBandSpec{
        .m_name = "0–5 kt",
        .m_sector_values =
            {3.2, 2.4, 2.0, 1.8, 2.5, 2.1, 1.7, 1.5, 2.2, 2.9, 3.8, 4.4, 4.1, 3.5, 3.9, 3.6},
        .m_custom_color = render::ColorRgba::Rgb(56U, 189U, 248U),
        .m_visible = true,
    }));
    static_cast<void>(chart->AddBand(kernel::WindRoseBandSpec{
        .m_name = "5–12 kt",
        .m_sector_values =
            {4.1, 3.0, 2.2, 1.6, 2.0, 1.8, 1.4, 1.2, 2.6, 4.2, 6.4, 7.5, 6.2, 4.8, 5.1, 4.5},
        .m_custom_color = render::ColorRgba::Rgb(16U, 185U, 129U),
        .m_visible = true,
    }));
    static_cast<void>(chart->AddBand(kernel::WindRoseBandSpec{
        .m_name = "12–20 kt",
        .m_sector_values =
            {2.5, 1.4, 0.9, 0.5, 0.7, 0.6, 0.4, 0.5, 1.1, 2.4, 4.6, 5.8, 4.2, 3.1, 3.3, 2.8},
        .m_custom_color = render::ColorRgba::Rgb(245U, 158U, 11U),
        .m_visible = true,
    }));
    static_cast<void>(chart->AddBand(kernel::WindRoseBandSpec{
        .m_name = "20+ kt",
        .m_sector_values =
            {0.9, 0.4, 0.2, 0.1, 0.1, 0.1, 0.0, 0.1, 0.3, 0.8, 2.1, 3.2, 1.9, 1.2, 1.4, 1.0},
        .m_custom_color = render::ColorRgba::Rgb(244U, 63U, 94U),
        .m_visible = true,
    }));

    return chart;
}

WindRoseExampleFrame::WindRoseExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1080, 720)) {
    SetMinSize(wxSize(760, 520));
    auto *root_panel = make_wx_owned<wxPanel>(this);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);

    BuildToolbar(root_panel, root_sizer);

    m_chart = BuildWindRoseExampleChart(m_theme_preset);
    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);

    root_sizer->Add(m_chart_ctrl, 1, wxEXPAND | wxALL, 8);
    root_panel->SetSizer(root_sizer);
    CreateStatusBar(2);
    SetStatusText(wxS("Click legend items to toggle wind speed bands | Right-click for menu"), 0);
    Centre();
}

void WindRoseExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
    auto *bar = make_wx_owned<wxBoxSizer>(wxHORIZONTAL);
    bar->Add(make_wx_owned<wxStaticText>(parent, wxID_ANY, wxS("Theme:")),
             0,
             wxALIGN_CENTER_VERTICAL | wxRIGHT,
             6);

    m_theme_choice = make_wx_owned<wxChoice>(parent, wxID_ANY);
    m_theme_choice->Append(wxS("Midnight Pro"));
    m_theme_choice->Append(wxS("Clinical Light"));
    m_theme_choice->Append(wxS("Nordic Slate"));
    m_theme_choice->Append(wxS("Terminal Amber"));
    m_theme_choice->SetSelection(0);
    m_theme_choice->Bind(wxEVT_CHOICE, &WindRoseExampleFrame::OnThemeSelected, this);
    bar->Add(m_theme_choice, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 12);

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export SVG/PDF/PNG..."));
    export_btn->Bind(wxEVT_BUTTON, &WindRoseExampleFrame::OnExportChart, this);
    bar->Add(export_btn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &WindRoseExampleFrame::OnCopyClipboard, this);
    bar->Add(copy_btn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);

    auto *print_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Print..."));
    print_btn->Bind(wxEVT_BUTTON, &WindRoseExampleFrame::OnPrintChart, this);
    bar->Add(print_btn, 0, wxALIGN_CENTER_VERTICAL);

    root_sizer->Add(bar, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 10);
}

void WindRoseExampleFrame::ApplyAppearance() {
    if (!m_chart || m_chart_ctrl == nullptr) {
        return;
    }
    kernel::ChartConfig config = m_chart->GetConfig();
    config.m_theme_preset = m_theme_preset;
    m_chart->SetConfig(config);
    m_chart_ctrl->RefreshChart();
}

void WindRoseExampleFrame::OnThemeSelected(wxCommandEvent &evt) {
    const int SEL = evt.GetSelection();
    if (SEL >= 0 && std::cmp_less(SEL, THEME_PRESETS.size())) {
        m_theme_preset = THEME_PRESETS.at(static_cast<std::size_t>(SEL));
        ApplyAppearance();
    }
}

void WindRoseExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void WindRoseExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

void WindRoseExampleFrame::OnPrintChart(wxCommandEvent & /*evt*/) {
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
                    std::cerr << "wind_rose example smoke test failed with code " << STATUS << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(
        chartplus::examples::make_wx_owned<chartplus::examples::WindRoseExampleApp>());
    return wxEntry(argc, argv);
}
