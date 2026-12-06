// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/polar/polar_example.cpp
// Purpose:     Implementation and entry point for the Polar Chart example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "polar_example.hpp"

#include <wx/app.h>
#include <wx/button.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <memory>
#include <numbers>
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
    const auto CHART = BuildPolarExampleChart(kernel::ThemePreset::MIDNIGHT_PRO);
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

class PolarExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame = make_wx_owned<PolarExampleFrame>(
            wxS("ChartPlus wxWidgets Example — Engineering Polar Chart"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildPolarExampleChart(kernel::ThemePreset preset) -> std::shared_ptr<kernel::ChartPolar> {
    kernel::ChartConfig config;
    config.m_title = "2.4 GHz Phased-Array Antenna Radiation Pattern";
    config.m_subtitle = "Polar (r, θ) Gain Lobes  •  E-Plane vs. H-Plane Response";
    config.m_show_grid = false;
    config.m_show_legend = true;
    config.m_theme_preset = preset;

    kernel::PolarOptions opts;
    opts.m_angle_unit = kernel::PolarAngleUnit::DEGREES;
    opts.m_direction = kernel::PolarDirection::CLOCKWISE;
    opts.m_zero_angle_deg = -90.0;
    opts.m_radial_rings = 5U;
    opts.m_angular_sectors = 12U;

    auto chart = std::make_shared<kernel::ChartPolar>(config, opts);

    std::vector<kernel::PolarPoint> e_plane;
    std::vector<kernel::PolarPoint> h_plane;
    e_plane.reserve(72U);
    h_plane.reserve(72U);

    for (std::size_t idx = 0U; idx < 72U; ++idx) {
        const auto DEG = static_cast<double>(idx) * 5.0;
        const double RAD = DEG * (std::numbers::pi / 180.0);
        const double E_GAIN = std::abs(std::cos(RAD)) * (0.75 + (0.25 * std::cos(3.0 * RAD)));
        const double H_GAIN = 0.55 + (0.35 * std::cos(2.0 * RAD));
        e_plane.push_back(kernel::PolarPoint{
            .m_angle = DEG,
            .m_radius = E_GAIN,
        });
        h_plane.push_back(kernel::PolarPoint{
            .m_angle = DEG,
            .m_radius = H_GAIN,
        });
    }

    kernel::PolarSeriesSpec e_spec;
    e_spec.m_name = "E-Plane Pattern";
    e_spec.m_close_loop = true;
    e_spec.m_fill_area = true;

    kernel::PolarSeriesSpec h_spec;
    h_spec.m_name = "H-Plane Pattern";
    h_spec.m_close_loop = true;
    h_spec.m_fill_area = true;

    if (!chart->AddSeries(e_spec, std::span<const kernel::PolarPoint>{e_plane}) ||
        !chart->AddSeries(h_spec, std::span<const kernel::PolarPoint>{h_plane})) {
        return chart;
    }
    return chart;
}

PolarExampleFrame::PolarExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1120, 720)),
      m_chart(BuildPolarExampleChart(m_theme_preset)) {
    CreateStatusBar(2);
    SetStatusText(wxS("Polar coordinate chart | Right-click for export and print menu"), 0);

    auto *root_panel = make_wx_owned<wxPanel>(this, wxID_ANY);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);
    BuildToolbar(root_panel, root_sizer);

    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);

    root_sizer->Add(m_chart_ctrl, wxSizerFlags(1).Expand().Border(wxALL, 8));
    root_panel->SetSizer(root_sizer);
    Centre();
}

void PolarExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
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
    m_theme_choice->Bind(wxEVT_CHOICE, &PolarExampleFrame::OnThemeSelected, this);
    bar_sizer->Add(m_theme_choice, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export SVG/PDF/PNG..."));
    export_btn->Bind(wxEVT_BUTTON, &PolarExampleFrame::OnExportChart, this);
    bar_sizer->Add(export_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &PolarExampleFrame::OnCopyClipboard, this);
    bar_sizer->Add(copy_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *print_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Print..."));
    print_btn->Bind(wxEVT_BUTTON, &PolarExampleFrame::OnPrintChart, this);
    bar_sizer->Add(print_btn, wxSizerFlags(0).CenterVertical());

    root_sizer->Add(bar_sizer, wxSizerFlags(0).Expand().Border(wxALL, 8));
}

void PolarExampleFrame::ApplyAppearance() {
    m_chart = BuildPolarExampleChart(m_theme_preset);
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->SetChart(m_chart);
    }
}

void PolarExampleFrame::OnThemeSelected(wxCommandEvent & /*evt*/) {
    if (m_theme_choice != nullptr) {
        m_theme_preset = theme_from_selection(m_theme_choice->GetSelection());
        ApplyAppearance();
    }
}

void PolarExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void PolarExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

void PolarExampleFrame::OnPrintChart(wxCommandEvent & /*evt*/) {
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
                    std::cerr << "polar example smoke test failed with code " << STATUS << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(chartplus::examples::make_wx_owned<chartplus::examples::PolarExampleApp>());
    return wxEntry(argc, argv);
}
