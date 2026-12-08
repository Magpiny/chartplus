// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/sunburst/sunburst_example.cpp
// Purpose:     Standalone wxChartPlusCtrl Hierarchical Sunburst Chart example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-08
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "sunburst_example.hpp"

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
    auto chart = BuildSunburstExampleChart(kernel::ThemePreset::MIDNIGHT_PRO);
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

class SunburstExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame = make_wx_owned<SunburstExampleFrame>(
            wxS("ChartPlus — Hierarchical Sunburst Chart Example"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildSunburstExampleChart(kernel::ThemePreset preset)
    -> std::shared_ptr<kernel::ChartSunburst> {
    kernel::ChartConfig config{};
    config.m_title = "Cloud Infrastructure Spend — Hierarchical Sunburst";
    config.m_subtitle = "3-level cost breakdown across Compute, Storage, and Networking";
    config.m_theme_preset = preset;
    config.m_show_grid = false;
    config.m_show_legend = true;

    kernel::SunburstOptions opts{};
    opts.m_inner_radius_ratio = 0.22;
    opts.m_ring_gap_px = 2.0;
    opts.m_pad_angle_deg = 0.8;
    opts.m_show_labels = true;

    auto chart = std::make_shared<kernel::ChartSunburst>(config, opts);

    // Ring 0: Top-level domains
    static_cast<void>(chart->AddNode({.m_id = "compute",
                                      .m_parent_id = "",
                                      .m_label = "Compute",
                                      .m_value = 0.0,
                                      .m_custom_color = render::ColorRgba::Rgb(14U, 165U, 233U)}));
    static_cast<void>(chart->AddNode({.m_id = "storage",
                                      .m_parent_id = "",
                                      .m_label = "Storage",
                                      .m_value = 0.0,
                                      .m_custom_color = render::ColorRgba::Rgb(16U, 185U, 129U)}));
    static_cast<void>(chart->AddNode({.m_id = "network",
                                      .m_parent_id = "",
                                      .m_label = "Network",
                                      .m_value = 0.0,
                                      .m_custom_color = render::ColorRgba::Rgb(245U, 158U, 11U)}));

    // Ring 1: Services
    static_cast<void>(chart->AddNode({.m_id = "k8s", .m_parent_id = "compute", .m_label = "K8s"}));
    static_cast<void>(chart->AddNode({.m_id = "gpu", .m_parent_id = "compute", .m_label = "GPU"}));
    static_cast<void>(
        chart->AddNode({.m_id = "obj", .m_parent_id = "storage", .m_label = "Object"}));
    static_cast<void>(
        chart->AddNode({.m_id = "db", .m_parent_id = "storage", .m_label = "SQL/KV"}));
    static_cast<void>(chart->AddNode(
        {.m_id = "cdn", .m_parent_id = "network", .m_label = "CDN", .m_value = 14.0}));
    static_cast<void>(chart->AddNode(
        {.m_id = "egress", .m_parent_id = "network", .m_label = "Egress", .m_value = 11.0}));

    // Ring 2: Workloads
    static_cast<void>(
        chart->AddNode({.m_id = "api", .m_parent_id = "k8s", .m_label = "API", .m_value = 24.0}));
    static_cast<void>(chart->AddNode(
        {.m_id = "batch", .m_parent_id = "k8s", .m_label = "Batch", .m_value = 14.0}));
    static_cast<void>(chart->AddNode(
        {.m_id = "train", .m_parent_id = "gpu", .m_label = "Train", .m_value = 22.0}));
    static_cast<void>(chart->AddNode(
        {.m_id = "infer", .m_parent_id = "gpu", .m_label = "Infer", .m_value = 12.0}));
    static_cast<void>(
        chart->AddNode({.m_id = "hot", .m_parent_id = "obj", .m_label = "Hot", .m_value = 12.0}));
    static_cast<void>(
        chart->AddNode({.m_id = "cold", .m_parent_id = "obj", .m_label = "Cold", .m_value = 7.0}));
    static_cast<void>(
        chart->AddNode({.m_id = "oltp", .m_parent_id = "db", .m_label = "OLTP", .m_value = 13.0}));
    static_cast<void>(
        chart->AddNode({.m_id = "cache", .m_parent_id = "db", .m_label = "Cache", .m_value = 8.0}));

    return chart;
}

SunburstExampleFrame::SunburstExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1080, 720)) {
    SetMinSize(wxSize(760, 520));
    auto *root_panel = make_wx_owned<wxPanel>(this);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);

    BuildToolbar(root_panel, root_sizer);

    m_chart = BuildSunburstExampleChart(m_theme_preset);
    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);

    root_sizer->Add(m_chart_ctrl, 1, wxEXPAND | wxALL, 8);
    root_panel->SetSizer(root_sizer);
    CreateStatusBar(2);
    SetStatusText(wxS("Hierarchical Sunburst partition | Click legend to toggle branches"), 0);
    Centre();
}

void SunburstExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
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
    m_theme_choice->Bind(wxEVT_CHOICE, &SunburstExampleFrame::OnThemeSelected, this);
    bar->Add(m_theme_choice, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 12);

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export SVG/PDF/PNG..."));
    export_btn->Bind(wxEVT_BUTTON, &SunburstExampleFrame::OnExportChart, this);
    bar->Add(export_btn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &SunburstExampleFrame::OnCopyClipboard, this);
    bar->Add(copy_btn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);

    auto *print_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Print..."));
    print_btn->Bind(wxEVT_BUTTON, &SunburstExampleFrame::OnPrintChart, this);
    bar->Add(print_btn, 0, wxALIGN_CENTER_VERTICAL);

    root_sizer->Add(bar, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 10);
}

void SunburstExampleFrame::ApplyAppearance() {
    if (!m_chart || m_chart_ctrl == nullptr) {
        return;
    }
    kernel::ChartConfig config = m_chart->GetConfig();
    config.m_theme_preset = m_theme_preset;
    m_chart->SetConfig(config);
    m_chart_ctrl->RefreshChart();
}

void SunburstExampleFrame::OnThemeSelected(wxCommandEvent &evt) {
    const int SEL = evt.GetSelection();
    if (SEL >= 0 && std::cmp_less(SEL, THEME_PRESETS.size())) {
        m_theme_preset = THEME_PRESETS.at(static_cast<std::size_t>(SEL));
        ApplyAppearance();
    }
}

void SunburstExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void SunburstExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

void SunburstExampleFrame::OnPrintChart(wxCommandEvent & /*evt*/) {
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
                    std::cerr << "sunburst example smoke test failed with code " << STATUS << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(
        chartplus::examples::make_wx_owned<chartplus::examples::SunburstExampleApp>());
    return wxEntry(argc, argv);
}
