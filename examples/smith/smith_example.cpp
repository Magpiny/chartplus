// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/smith/smith_example.cpp
// Purpose:     Implementation and entry point for the RF Smith Chart example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "smith_example.hpp"

#include <wx/app.h>
#include <wx/button.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <memory>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace chartplus::examples {

namespace {

template<typename WidgetT, typename... Args>
[[nodiscard]] WidgetT *make_wx_owned(Args &&...args) {
    return std::make_unique<WidgetT>(std::forward<Args>(args)...).release();
}

[[nodiscard]] kernel::ThemePreset theme_from_selection(int selection) noexcept {
    switch (selection) {
        case 0:
            return kernel::ThemePreset::MIDNIGHT_PRO;
        case 1:
            return kernel::ThemePreset::CLINICAL_LIGHT;
        case 2:
            return kernel::ThemePreset::NORDIC_SLATE;
        case 3:
            return kernel::ThemePreset::TERMINAL_AMBER;
        default:
            return kernel::ThemePreset::MIDNIGHT_PRO;
    }
}

[[nodiscard]] int run_headless_smoke_test() {
    const auto CHART = BuildSmithExampleChart(kernel::ThemePreset::MIDNIGHT_PRO);
    const auto VIEWPORT = geometry::Viewport::Create(1280.0, 720.0);
    if (!VIEWPORT) {
        return 1;
    }
    render::FrameList frame_list(*VIEWPORT);
    if (!CHART->BuildFrame(*VIEWPORT, frame_list) || frame_list.IsEmpty()) {
        return 2;
    }
    exporter::ExportOptions opts;
    opts.m_title = CHART->GetConfig().m_title;
    opts.m_font = ui::wx::WxFontResolver::ResolveDefaultUnicodeFont();
    if (!exporter::ExportToSvg(frame_list, opts) || !exporter::ExportToPdf(frame_list, opts) ||
        !exporter::ExportToPng(frame_list, opts)) {
        return 3;
    }
    return 0;
}

class SmithExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame = make_wx_owned<SmithExampleFrame>(
            wxS("ChartPlus wxWidgets Example — RF / Microwave Smith Chart"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildSmithExampleChart(kernel::ThemePreset preset) -> std::shared_ptr<kernel::ChartSmith> {
    kernel::ChartConfig config;
    config.m_title = "50 Ω LNA Input Match S11 Sweep (1.0–6.0 GHz)";
    config.m_subtitle = "Normalized Impedance z = r + jx  •  VSWR 1.5 & 2.0 Reference Circles";
    config.m_show_grid = false;
    config.m_show_legend = true;
    config.m_theme_preset = preset;

    kernel::SmithOptions opts;
    opts.m_show_admittance_grid = true;
    opts.m_show_grid_labels = true;
    opts.m_vswr_circles = {
        1.5,
        2.0,
    };
    opts.m_trace_width_px = 2.4;

    auto chart = std::make_shared<kernel::ChartSmith>(config, opts);

    const std::vector<kernel::SmithPoint> S11_SWEEP{
        kernel::SmithPoint{
            .m_real_part = 0.35,
            .m_imag_part = -1.10,
            .m_freq_label = "1.0 GHz",
        },
        kernel::SmithPoint{
            .m_real_part = 0.62,
            .m_imag_part = -0.58,
            .m_freq_label = "2.0 GHz",
        },
        kernel::SmithPoint{
            .m_real_part = 0.96,
            .m_imag_part = -0.08,
            .m_freq_label = "2.4 GHz",
        },
        kernel::SmithPoint{
            .m_real_part = 1.18,
            .m_imag_part = 0.32,
            .m_freq_label = "3.5 GHz",
        },
        kernel::SmithPoint{
            .m_real_part = 1.65,
            .m_imag_part = 0.85,
            .m_freq_label = "5.0 GHz",
        },
        kernel::SmithPoint{
            .m_real_part = 2.10,
            .m_imag_part = 1.25,
            .m_freq_label = "6.0 GHz",
        },
    };

    kernel::SmithTraceSpec trace_spec;
    trace_spec.m_name = "S11 Matched LNA";
    trace_spec.m_input_mode = kernel::SmithInputMode::NORMALIZED_IMPEDANCE;
    trace_spec.m_show_markers = true;

    if (!chart->AddTrace(trace_spec, std::span<const kernel::SmithPoint>{S11_SWEEP})) {
        return chart;
    }
    return chart;
}

SmithExampleFrame::SmithExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1120, 720)),
      m_chart(BuildSmithExampleChart(m_theme_preset)) {
    CreateStatusBar(2);
    SetStatusText(wxS("RF Smith Chart | Right-click for SVG/PDF/PNG export and print"), 0);

    auto *root_panel = make_wx_owned<wxPanel>(this, wxID_ANY);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);
    BuildToolbar(root_panel, root_sizer);

    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);

    root_sizer->Add(m_chart_ctrl, wxSizerFlags(1).Expand().Border(wxALL, 8));
    root_panel->SetSizer(root_sizer);
    Centre();
}

void SmithExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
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
    m_theme_choice->Bind(wxEVT_CHOICE, &SmithExampleFrame::OnThemeSelected, this);
    bar_sizer->Add(m_theme_choice, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export SVG/PDF/PNG..."));
    export_btn->Bind(wxEVT_BUTTON, &SmithExampleFrame::OnExportChart, this);
    bar_sizer->Add(export_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &SmithExampleFrame::OnCopyClipboard, this);
    bar_sizer->Add(copy_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *print_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Print..."));
    print_btn->Bind(wxEVT_BUTTON, &SmithExampleFrame::OnPrintChart, this);
    bar_sizer->Add(print_btn, wxSizerFlags(0).CenterVertical());

    root_sizer->Add(bar_sizer, wxSizerFlags(0).Expand().Border(wxALL, 8));
}

void SmithExampleFrame::ApplyAppearance() {
    m_chart = BuildSmithExampleChart(m_theme_preset);
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->SetChart(m_chart);
    }
}

void SmithExampleFrame::OnThemeSelected(wxCommandEvent & /*evt*/) {
    if (m_theme_choice != nullptr) {
        m_theme_preset = theme_from_selection(m_theme_choice->GetSelection());
        ApplyAppearance();
    }
}

void SmithExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void SmithExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

void SmithExampleFrame::OnPrintChart(wxCommandEvent & /*evt*/) {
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
                    std::cerr << "smith example smoke test failed with code " << STATUS << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(chartplus::examples::make_wx_owned<chartplus::examples::SmithExampleApp>());
    return wxEntry(argc, argv);
}
