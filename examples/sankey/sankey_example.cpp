// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/sankey/sankey_example.cpp
// Purpose:     Standalone wxChartPlusCtrl Directed Flow Sankey Chart example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-13
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "sankey_example.hpp"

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
    auto chart = BuildSankeyExampleChart(kernel::ThemePreset::MIDNIGHT_PRO);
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

class SankeyExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame = make_wx_owned<SankeyExampleFrame>(
            wxS("ChartPlus — Directed Flow Sankey Chart Example"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildSankeyExampleChart(kernel::ThemePreset preset) -> std::shared_ptr<kernel::ChartSankey> {
    kernel::ChartConfig config{};
    config.m_title = "Regional Clean Energy Flow (TWh)";
    config.m_subtitle = "3-stage generation, storage, and end-use distribution";
    config.m_theme_preset = preset;
    config.m_show_grid = false;
    config.m_show_legend = true;

    kernel::SankeyOptions opts{};
    opts.m_node_width_px = 18.0;
    opts.m_node_padding_px = 14.0;
    opts.m_link_opacity = 0.45;
    opts.m_curvature = 0.50;
    opts.m_color_mode = kernel::SankeyLinkColorMode::GRADIENT_MIDPOINT;
    opts.m_show_labels = true;
    opts.m_show_values = true;

    auto chart = std::make_shared<kernel::ChartSankey>(config, opts);

    const std::array<kernel::SankeyNodeSpec, 9U> NODES{
        kernel::SankeyNodeSpec{
            .m_id = "solar",
            .m_label = "Solar PV",
            .m_custom_color = render::ColorRgba::Rgb(250U, 204U, 21U),
        },
        kernel::SankeyNodeSpec{
            .m_id = "wind",
            .m_label = "Offshore Wind",
            .m_custom_color = render::ColorRgba::Rgb(56U, 189U, 248U),
        },
        kernel::SankeyNodeSpec{
            .m_id = "hydro",
            .m_label = "Hydro",
            .m_custom_color = render::ColorRgba::Rgb(16U, 185U, 129U),
        },
        kernel::SankeyNodeSpec{
            .m_id = "grid",
            .m_label = "Utility Grid",
            .m_custom_color = render::ColorRgba::Rgb(99U, 102U, 241U),
        },
        kernel::SankeyNodeSpec{
            .m_id = "battery",
            .m_label = "Battery Storage",
            .m_custom_color = render::ColorRgba::Rgb(168U, 85U, 247U),
        },
        kernel::SankeyNodeSpec{
            .m_id = "industry",
            .m_label = "Industry",
            .m_custom_color = render::ColorRgba::Rgb(249U, 115U, 22U),
        },
        kernel::SankeyNodeSpec{
            .m_id = "residential",
            .m_label = "Residential",
            .m_custom_color = render::ColorRgba::Rgb(34U, 197U, 94U),
        },
        kernel::SankeyNodeSpec{
            .m_id = "transport",
            .m_label = "EV Transport",
            .m_custom_color = render::ColorRgba::Rgb(236U, 72U, 153U),
        },
        kernel::SankeyNodeSpec{
            .m_id = "export",
            .m_label = "Grid Export",
            .m_custom_color = render::ColorRgba::Rgb(148U, 163U, 184U),
        },
    };

    const std::array<kernel::SankeyLinkSpec, 11U> LINKS{
        kernel::SankeyLinkSpec{.m_source_id = "solar", .m_target_id = "grid", .m_value = 52.0},
        kernel::SankeyLinkSpec{.m_source_id = "solar", .m_target_id = "battery", .m_value = 24.0},
        kernel::SankeyLinkSpec{.m_source_id = "wind", .m_target_id = "grid", .m_value = 64.0},
        kernel::SankeyLinkSpec{.m_source_id = "wind", .m_target_id = "battery", .m_value = 18.0},
        kernel::SankeyLinkSpec{.m_source_id = "hydro", .m_target_id = "grid", .m_value = 42.0},
        kernel::SankeyLinkSpec{.m_source_id = "battery",
                               .m_target_id = "residential",
                               .m_value = 26.0},
        kernel::SankeyLinkSpec{.m_source_id = "battery",
                               .m_target_id = "transport",
                               .m_value = 16.0},
        kernel::SankeyLinkSpec{.m_source_id = "grid", .m_target_id = "industry", .m_value = 68.0},
        kernel::SankeyLinkSpec{.m_source_id = "grid",
                               .m_target_id = "residential",
                               .m_value = 46.0},
        kernel::SankeyLinkSpec{.m_source_id = "grid", .m_target_id = "transport", .m_value = 24.0},
        kernel::SankeyLinkSpec{.m_source_id = "grid", .m_target_id = "export", .m_value = 20.0},
    };

    static_cast<void>(chart->SetGraph(NODES, LINKS));
    return chart;
}

SankeyExampleFrame::SankeyExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1080, 680)),
      m_chart(BuildSankeyExampleChart(m_theme_preset)) {
    CreateStatusBar(2);
    SetStatusText(wxS("Click legend items to toggle sources | Right-click for export menu"), 0);

    auto *root_panel = make_wx_owned<wxPanel>(this, wxID_ANY);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);
    BuildToolbar(root_panel, root_sizer);

    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);
    root_sizer->Add(m_chart_ctrl, wxSizerFlags(1).Expand().Border(wxALL, 8));

    root_panel->SetSizer(root_sizer);
    Centre();
}

void SankeyExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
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
    m_theme_choice->Bind(wxEVT_CHOICE, &SankeyExampleFrame::OnThemeSelected, this);
    bar_sizer->Add(m_theme_choice, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export SVG/PDF/PNG..."));
    export_btn->Bind(wxEVT_BUTTON, &SankeyExampleFrame::OnExportChart, this);
    bar_sizer->Add(export_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &SankeyExampleFrame::OnCopyClipboard, this);
    bar_sizer->Add(copy_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *print_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Print..."));
    print_btn->Bind(wxEVT_BUTTON, &SankeyExampleFrame::OnPrintChart, this);
    bar_sizer->Add(print_btn, wxSizerFlags(0).CenterVertical());

    root_sizer->Add(bar_sizer, wxSizerFlags(0).Expand().Border(wxALL, 8));
}

void SankeyExampleFrame::ApplyAppearance() {
    m_chart = BuildSankeyExampleChart(m_theme_preset);
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->SetChart(m_chart);
    }
}

void SankeyExampleFrame::OnThemeSelected(wxCommandEvent & /*evt*/) {
    if (m_theme_choice != nullptr) {
        const auto SEL = static_cast<std::size_t>(std::max(0, m_theme_choice->GetSelection()));
        m_theme_preset = THEME_PRESETS.at(std::min(SEL, THEME_PRESETS.size() - 1U));
        ApplyAppearance();
    }
}

void SankeyExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void SankeyExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

void SankeyExampleFrame::OnPrintChart(wxCommandEvent & /*evt*/) {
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
                    std::cerr << "sankey example smoke test failed with code " << STATUS << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(chartplus::examples::make_wx_owned<chartplus::examples::SankeyExampleApp>());
    return wxEntry(argc, argv);
}
