// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/error_bar/error_bar_example.cpp
// Purpose:     Implementation and entry point for the Error-Bar Chart example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "error_bar_example.hpp"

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
    const auto CHART = BuildErrorBarExampleChart(kernel::ThemePreset::MIDNIGHT_PRO);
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

class ErrorBarExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame = make_wx_owned<ErrorBarExampleFrame>(
            wxS("ChartPlus wxWidgets Example — Scientific Error-Bar Chart"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildErrorBarExampleChart(kernel::ThemePreset preset)
    -> std::shared_ptr<kernel::ChartErrorBar> {
    kernel::ChartConfig config;
    config.m_title = "Photodiode Responsivity Calibration Curve (95% CI)";
    config.m_subtitle = "Asymmetric Uncertainty Whiskers & Shaded Confidence Band";
    config.m_x_axis_title = "Wavelength (nm)";
    config.m_y_axis_title = "Responsivity (A/W)";
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_theme_preset = preset;

    auto chart = std::make_shared<kernel::ChartErrorBar>(config);

    std::vector<kernel::ErrorBarPoint> silicon;
    std::vector<kernel::ErrorBarPoint> ingaas;
    silicon.reserve(10U);
    ingaas.reserve(10U);

    for (std::size_t idx = 0U; idx < 10U; ++idx) {
        const auto STEP = static_cast<double>(idx);
        const double WAVELENGTH = 450.0 + (STEP * 60.0);
        const double SI_VAL = 0.25 + (0.42 * std::sin((STEP + 1.0) * 0.28));
        const double IN_VAL = 0.18 + (0.055 * STEP);
        silicon.push_back(kernel::ErrorBarPoint{
            .m_x = WAVELENGTH,
            .m_y = SI_VAL,
            .m_y_err_low = 0.025 + (0.004 * STEP),
            .m_y_err_high = 0.032 + (0.005 * STEP),
            .m_x_err_low = 8.0,
            .m_x_err_high = 8.0,
        });
        ingaas.push_back(kernel::ErrorBarPoint{
            .m_x = WAVELENGTH,
            .m_y = IN_VAL,
            .m_y_err_low = 0.020,
            .m_y_err_high = 0.028,
            .m_x_err_low = 0.0,
            .m_x_err_high = 0.0,
        });
    }

    kernel::ErrorBarSeriesSpec si_spec;
    si_spec.m_name = "Silicon PIN (±95% CI)";
    si_spec.m_connect_line = true;
    si_spec.m_show_confidence_band = true;

    kernel::ErrorBarSeriesSpec in_spec;
    in_spec.m_name = "InGaAs Reference";
    in_spec.m_connect_line = true;
    in_spec.m_show_confidence_band = false;

    if (!chart->AddSeries(si_spec, std::span<const kernel::ErrorBarPoint>{silicon}) ||
        !chart->AddSeries(in_spec, std::span<const kernel::ErrorBarPoint>{ingaas})) {
        return chart;
    }
    return chart;
}

ErrorBarExampleFrame::ErrorBarExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1120, 720)),
      m_chart(BuildErrorBarExampleChart(m_theme_preset)) {
    CreateStatusBar(2);
    SetStatusText(wxS("Drag to zoom | Shift+Drag to pan | Right-click for menu"), 0);

    auto *root_panel = make_wx_owned<wxPanel>(this, wxID_ANY);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);
    BuildToolbar(root_panel, root_sizer);

    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);
    m_chart_ctrl->SetReadoutFormatter(
        [](double data_x, double data_y, double /*norm_x*/, double /*norm_y*/) -> std::string {
            return std::format("λ = {:.0f} nm  |  R = {:.3f} A/W", data_x, data_y);
        });

    root_sizer->Add(m_chart_ctrl, wxSizerFlags(1).Expand().Border(wxALL, 8));
    root_panel->SetSizer(root_sizer);
    Centre();
}

void ErrorBarExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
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
    m_theme_choice->Bind(wxEVT_CHOICE, &ErrorBarExampleFrame::OnThemeSelected, this);
    bar_sizer->Add(m_theme_choice, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    auto *reset_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Reset Zoom"));
    reset_btn->Bind(wxEVT_BUTTON, &ErrorBarExampleFrame::OnResetZoom, this);
    bar_sizer->Add(reset_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export SVG/PDF/PNG..."));
    export_btn->Bind(wxEVT_BUTTON, &ErrorBarExampleFrame::OnExportChart, this);
    bar_sizer->Add(export_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &ErrorBarExampleFrame::OnCopyClipboard, this);
    bar_sizer->Add(copy_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *print_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Print..."));
    print_btn->Bind(wxEVT_BUTTON, &ErrorBarExampleFrame::OnPrintChart, this);
    bar_sizer->Add(print_btn, wxSizerFlags(0).CenterVertical());

    root_sizer->Add(bar_sizer, wxSizerFlags(0).Expand().Border(wxALL, 8));
}

void ErrorBarExampleFrame::ApplyAppearance() {
    m_chart = BuildErrorBarExampleChart(m_theme_preset);
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->SetChart(m_chart);
    }
}

void ErrorBarExampleFrame::OnThemeSelected(wxCommandEvent & /*evt*/) {
    if (m_theme_choice != nullptr) {
        m_theme_preset = theme_from_selection(m_theme_choice->GetSelection());
        ApplyAppearance();
    }
}

void ErrorBarExampleFrame::OnResetZoom(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->ResetZoom();
    }
}

void ErrorBarExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void ErrorBarExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

void ErrorBarExampleFrame::OnPrintChart(wxCommandEvent & /*evt*/) {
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
                    std::cerr << "error_bar example smoke test failed with code " << STATUS << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(
        chartplus::examples::make_wx_owned<chartplus::examples::ErrorBarExampleApp>());
    return wxEntry(argc, argv);
}
