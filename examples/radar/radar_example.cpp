// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/radar/radar_example.cpp
// Purpose:     Implementation and entry point for the Radar Chart example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "radar_example.hpp"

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
    const auto CHART =
        BuildRadarExampleChart(kernel::ThemePreset::MIDNIGHT_PRO, kernel::RenderDimension::DIM_2D);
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

class RadarExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame = make_wx_owned<RadarExampleFrame>(
            wxS("ChartPlus wxWidgets Example — Multi-Axis Radar Chart"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildRadarExampleChart(kernel::ThemePreset preset, kernel::RenderDimension dimension)
    -> std::shared_ptr<kernel::ChartRadar> {
    kernel::ChartConfig config;
    config.m_title = "Embedded MCU Architecture Scorecard";
    config.m_subtitle = "6-Axis Multivariate Radar Comparison  •  Normalized 0–100 Scale";
    config.m_show_grid = false;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 18.0;
    config.m_projection_3d.m_angle_deg = 32.0;

    kernel::RadarOptions opts;
    opts.m_grid_shape = kernel::RadarGridShape::POLYGON;
    opts.m_ring_count = 5U;
    opts.m_show_axis_labels = true;
    opts.m_show_ring_values = true;

    auto chart = std::make_shared<kernel::ChartRadar>(config, opts);

    const std::vector<kernel::RadarAxisSpec> AXES{
        kernel::RadarAxisSpec{
            .m_label = "Compute",
            .m_min_value = 0.0,
            .m_max_value = 100.0,
        },
        kernel::RadarAxisSpec{
            .m_label = "Power Eff.",
            .m_min_value = 0.0,
            .m_max_value = 100.0,
        },
        kernel::RadarAxisSpec{
            .m_label = "DSP/SIMD",
            .m_min_value = 0.0,
            .m_max_value = 100.0,
        },
        kernel::RadarAxisSpec{
            .m_label = "Peripherals",
            .m_min_value = 0.0,
            .m_max_value = 100.0,
        },
        kernel::RadarAxisSpec{
            .m_label = "Security",
            .m_min_value = 0.0,
            .m_max_value = 100.0,
        },
        kernel::RadarAxisSpec{
            .m_label = "BOM Cost",
            .m_min_value = 0.0,
            .m_max_value = 100.0,
        },
    };
    if (!chart->SetAxes(std::span<const kernel::RadarAxisSpec>{AXES})) {
        return chart;
    }

    kernel::RadarSeriesSpec arm_spec;
    arm_spec.m_name = "Cortex-M85";
    arm_spec.m_values = {
        92.0,
        74.0,
        95.0,
        88.0,
        90.0,
        62.0,
    };
    kernel::RadarSeriesSpec riscv_spec;
    riscv_spec.m_name = "RISC-V RV32IMAC";
    riscv_spec.m_values = {
        78.0,
        91.0,
        72.0,
        76.0,
        82.0,
        94.0,
    };

    if (!chart->AddSeries(std::move(arm_spec)) || !chart->AddSeries(std::move(riscv_spec))) {
        return chart;
    }
    return chart;
}

RadarExampleFrame::RadarExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1120, 720)),
      m_chart(BuildRadarExampleChart(m_theme_preset, m_dimension)) {
    CreateStatusBar(2);
    SetStatusText(wxS("Radial chart | Right-click for export and print menu"), 0);

    auto *root_panel = make_wx_owned<wxPanel>(this, wxID_ANY);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);
    BuildToolbar(root_panel, root_sizer);

    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);

    root_sizer->Add(m_chart_ctrl, wxSizerFlags(1).Expand().Border(wxALL, 8));
    root_panel->SetSizer(root_sizer);
    Centre();
}

void RadarExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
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
    m_theme_choice->Bind(wxEVT_CHOICE, &RadarExampleFrame::OnThemeSelected, this);
    bar_sizer->Add(m_theme_choice, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    m_dim_toggle = make_wx_owned<wxToggleButton>(parent, wxID_ANY, wxS("3D Extrusion"));
    m_dim_toggle->Bind(wxEVT_TOGGLEBUTTON, &RadarExampleFrame::OnDimensionToggled, this);
    bar_sizer->Add(m_dim_toggle, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export SVG/PDF/PNG..."));
    export_btn->Bind(wxEVT_BUTTON, &RadarExampleFrame::OnExportChart, this);
    bar_sizer->Add(export_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &RadarExampleFrame::OnCopyClipboard, this);
    bar_sizer->Add(copy_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *print_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Print..."));
    print_btn->Bind(wxEVT_BUTTON, &RadarExampleFrame::OnPrintChart, this);
    bar_sizer->Add(print_btn, wxSizerFlags(0).CenterVertical());

    root_sizer->Add(bar_sizer, wxSizerFlags(0).Expand().Border(wxALL, 8));
}

void RadarExampleFrame::ApplyAppearance() {
    m_chart = BuildRadarExampleChart(m_theme_preset, m_dimension);
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->SetChart(m_chart);
    }
}

void RadarExampleFrame::OnThemeSelected(wxCommandEvent & /*evt*/) {
    if (m_theme_choice != nullptr) {
        m_theme_preset = theme_from_selection(m_theme_choice->GetSelection());
        ApplyAppearance();
    }
}

void RadarExampleFrame::OnDimensionToggled(wxCommandEvent & /*evt*/) {
    if (m_dim_toggle != nullptr) {
        m_dimension = m_dim_toggle->GetValue() ? kernel::RenderDimension::DIM_3D
                                               : kernel::RenderDimension::DIM_2D;
        ApplyAppearance();
    }
}

void RadarExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void RadarExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

void RadarExampleFrame::OnPrintChart(wxCommandEvent & /*evt*/) {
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
                    std::cerr << "radar example smoke test failed with code " << STATUS << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(chartplus::examples::make_wx_owned<chartplus::examples::RadarExampleApp>());
    return wxEntry(argc, argv);
}
