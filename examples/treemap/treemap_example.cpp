// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/treemap/treemap_example.cpp
// Purpose:     Standalone wxChartPlusCtrl Squarified Treemap Chart example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-13
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "treemap_example.hpp"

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
    auto chart = BuildTreemapExampleChart(kernel::ThemePreset::MIDNIGHT_PRO);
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

class TreemapExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame =
            make_wx_owned<TreemapExampleFrame>(wxS("ChartPlus — Squarified Treemap Chart Example"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildTreemapExampleChart(kernel::ThemePreset preset) -> std::shared_ptr<kernel::ChartTreemap> {
    kernel::ChartConfig config{};
    config.m_title = "Cloud Infrastructure Spend — Squarified Treemap ($K / mo)";
    config.m_subtitle =
        "Hierarchical space-filling partition across Compute, Storage, Network, and Observability";
    config.m_theme_preset = preset;
    config.m_show_grid = false;
    config.m_show_legend = true;

    kernel::TreemapOptions opts{};
    opts.m_outer_padding_px = 4.0;
    opts.m_inner_padding_px = 2.5;
    opts.m_header_height_px = 20.0;
    opts.m_show_group_headers = true;
    opts.m_show_labels = true;
    opts.m_show_values = true;

    auto chart = std::make_shared<kernel::ChartTreemap>(config, opts);

    const std::array<kernel::TreemapNodeSpec, 17U> NODES{
        // Top-level domains
        kernel::TreemapNodeSpec{
            .m_id = "compute",
            .m_label = "Compute",
            .m_custom_color = render::ColorRgba::Rgb(14U, 165U, 233U),
        },
        kernel::TreemapNodeSpec{
            .m_id = "storage",
            .m_label = "Storage",
            .m_custom_color = render::ColorRgba::Rgb(16U, 185U, 129U),
        },
        kernel::TreemapNodeSpec{
            .m_id = "network",
            .m_label = "Networking",
            .m_custom_color = render::ColorRgba::Rgb(245U, 158U, 11U),
        },
        kernel::TreemapNodeSpec{
            .m_id = "obs",
            .m_label = "Observability",
            .m_custom_color = render::ColorRgba::Rgb(168U, 85U, 247U),
        },
        // Compute leaves
        kernel::TreemapNodeSpec{
            .m_id = "k8s", .m_parent_id = "compute", .m_label = "K8s Prod", .m_value = 68.0},
        kernel::TreemapNodeSpec{
            .m_id = "gpu", .m_parent_id = "compute", .m_label = "GPU Train", .m_value = 54.0},
        kernel::TreemapNodeSpec{
            .m_id = "batch", .m_parent_id = "compute", .m_label = "Batch Jobs", .m_value = 26.0},
        kernel::TreemapNodeSpec{
            .m_id = "faas", .m_parent_id = "compute", .m_label = "Serverless", .m_value = 16.0},
        // Storage leaves
        kernel::TreemapNodeSpec{
            .m_id = "obj", .m_parent_id = "storage", .m_label = "Object Store", .m_value = 42.0},
        kernel::TreemapNodeSpec{
            .m_id = "pg", .m_parent_id = "storage", .m_label = "PostgreSQL", .m_value = 34.0},
        kernel::TreemapNodeSpec{
            .m_id = "nvme", .m_parent_id = "storage", .m_label = "NVMe Block", .m_value = 22.0},
        kernel::TreemapNodeSpec{
            .m_id = "redis", .m_parent_id = "storage", .m_label = "Redis Cache", .m_value = 14.0},
        // Networking leaves
        kernel::TreemapNodeSpec{
            .m_id = "cdn", .m_parent_id = "network", .m_label = "Global CDN", .m_value = 28.0},
        kernel::TreemapNodeSpec{
            .m_id = "egress", .m_parent_id = "network", .m_label = "Egress", .m_value = 19.0},
        kernel::TreemapNodeSpec{
            .m_id = "lb", .m_parent_id = "network", .m_label = "Load Bal.", .m_value = 11.0},
        // Observability leaves
        kernel::TreemapNodeSpec{
            .m_id = "logs", .m_parent_id = "obs", .m_label = "Log Ingest", .m_value = 18.0},
        kernel::TreemapNodeSpec{
            .m_id = "metrics", .m_parent_id = "obs", .m_label = "Metrics/APM", .m_value = 14.0},
    };

    static_cast<void>(chart->SetNodes(NODES));
    return chart;
}

TreemapExampleFrame::TreemapExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1080, 680)),
      m_chart(BuildTreemapExampleChart(m_theme_preset)) {
    CreateStatusBar(2);
    SetStatusText(wxS("Click legend items to toggle domains | Right-click for export menu"), 0);

    auto *root_panel = make_wx_owned<wxPanel>(this, wxID_ANY);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);
    BuildToolbar(root_panel, root_sizer);

    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);
    root_sizer->Add(m_chart_ctrl, wxSizerFlags(1).Expand().Border(wxALL, 8));

    root_panel->SetSizer(root_sizer);
    Centre();
}

void TreemapExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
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
    m_theme_choice->Bind(wxEVT_CHOICE, &TreemapExampleFrame::OnThemeSelected, this);
    bar_sizer->Add(m_theme_choice, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export SVG/PDF/PNG..."));
    export_btn->Bind(wxEVT_BUTTON, &TreemapExampleFrame::OnExportChart, this);
    bar_sizer->Add(export_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &TreemapExampleFrame::OnCopyClipboard, this);
    bar_sizer->Add(copy_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *print_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Print..."));
    print_btn->Bind(wxEVT_BUTTON, &TreemapExampleFrame::OnPrintChart, this);
    bar_sizer->Add(print_btn, wxSizerFlags(0).CenterVertical());

    root_sizer->Add(bar_sizer, wxSizerFlags(0).Expand().Border(wxALL, 8));
}

void TreemapExampleFrame::ApplyAppearance() {
    m_chart = BuildTreemapExampleChart(m_theme_preset);
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->SetChart(m_chart);
    }
}

void TreemapExampleFrame::OnThemeSelected(wxCommandEvent & /*evt*/) {
    if (m_theme_choice != nullptr) {
        const auto SEL = static_cast<std::size_t>(std::max(0, m_theme_choice->GetSelection()));
        m_theme_preset = THEME_PRESETS.at(std::min(SEL, THEME_PRESETS.size() - 1U));
        ApplyAppearance();
    }
}

void TreemapExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void TreemapExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

void TreemapExampleFrame::OnPrintChart(wxCommandEvent & /*evt*/) {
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
                    std::cerr << "treemap example smoke test failed with code " << STATUS << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(
        chartplus::examples::make_wx_owned<chartplus::examples::TreemapExampleApp>());
    return wxEntry(argc, argv);
}
