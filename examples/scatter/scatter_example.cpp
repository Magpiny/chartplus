// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/scatter/scatter_example.cpp
// Purpose:     Implementation and entry point for the Scatter Chart example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "scatter_example.hpp"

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
    const auto CHART = BuildScatterExampleChart(kernel::ThemePreset::MIDNIGHT_PRO,
                                                kernel::RenderDimension::DIM_2D);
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

class ScatterExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame =
            make_wx_owned<ScatterExampleFrame>(wxS("ChartPlus wxWidgets Example — Scatter Chart"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildScatterExampleChart(kernel::ThemePreset preset, kernel::RenderDimension dimension)
    -> std::shared_ptr<kernel::ChartScatter> {
    kernel::ChartConfig config;
    config.m_title = "Wafer Die Yield vs. Thermal Resistance";
    config.m_subtitle = "Multi-Cluster Scatter Correlation  •  Drag to Zoom, Shift+Drag to Pan";
    config.m_x_axis_title = "Thermal Resistance (°C/W)";
    config.m_y_axis_title = "Measured Efficiency (%)";
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 18.0;
    config.m_projection_3d.m_angle_deg = 32.0;

    auto chart = std::make_shared<kernel::ChartScatter>(config);

    std::vector<ds::DataPoint2D> lot_alpha;
    std::vector<ds::DataPoint2D> lot_beta;
    lot_alpha.reserve(48U);
    lot_beta.reserve(48U);

    for (std::size_t idx = 0U; idx < 48U; ++idx) {
        const auto FACTOR = static_cast<double>(idx);
        const double JITTER_X = 0.35 * std::sin(FACTOR * 1.7);
        const double JITTER_Y = 1.8 * std::cos(FACTOR * 2.3);
        lot_alpha.push_back(ds::DataPoint2D{
            .m_x = 1.4 + (0.045 * FACTOR) + JITTER_X,
            .m_y = 94.0 - (0.32 * FACTOR) + JITTER_Y,
        });
        lot_beta.push_back(ds::DataPoint2D{
            .m_x = 2.1 + (0.055 * FACTOR) - JITTER_X,
            .m_y = 89.5 - (0.28 * FACTOR) - JITTER_Y,
        });
    }

    kernel::ScatterSeriesSpec alpha_spec;
    alpha_spec.m_name = "Fab Lot Alpha (3nm)";
    alpha_spec.m_point_radius = 5.0;
    if (!chart->AddSeries(alpha_spec, std::span<const ds::DataPoint2D>{lot_alpha})) {
        return chart;
    }

    kernel::ScatterSeriesSpec beta_spec;
    beta_spec.m_name = "Fab Lot Beta (5nm)";
    beta_spec.m_point_radius = 4.5;
    if (!chart->AddSeries(beta_spec, std::span<const ds::DataPoint2D>{lot_beta})) {
        return chart;
    }

    return chart;
}

ScatterExampleFrame::ScatterExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1120, 720)),
      m_chart(BuildScatterExampleChart(m_theme_preset, m_dimension)) {
    CreateStatusBar(2);
    SetStatusText(wxS("Drag to zoom | Shift+Drag to pan | Right-click for menu"), 0);

    auto *root_panel = make_wx_owned<wxPanel>(this, wxID_ANY);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);
    BuildToolbar(root_panel, root_sizer);

    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);
    m_chart_ctrl->SetReadoutFormatter(
        [](double data_x, double data_y, double /*norm_x*/, double /*norm_y*/) -> std::string {
            return std::format("R_th = {:.2f} °C/W  |  Efficiency = {:.1f}%", data_x, data_y);
        });
    m_chart_ctrl->Bind(ui::wx::wxEVT_CHARTPLUS_POINT_HOVERED,
                       &ScatterExampleFrame::OnPointHovered,
                       this);
    m_chart_ctrl->Bind(ui::wx::wxEVT_CHARTPLUS_LEGEND_CLICKED,
                       &ScatterExampleFrame::OnLegendClicked,
                       this);
    m_chart_ctrl->Bind(ui::wx::wxEVT_CHARTPLUS_ZOOM_CHANGED,
                       &ScatterExampleFrame::OnZoomChanged,
                       this);

    root_sizer->Add(m_chart_ctrl, wxSizerFlags(1).Expand().Border(wxALL, 8));
    root_panel->SetSizer(root_sizer);
    Centre();
}

void ScatterExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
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
    m_theme_choice->Bind(wxEVT_CHOICE, &ScatterExampleFrame::OnThemeSelected, this);
    bar_sizer->Add(m_theme_choice, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    m_dim_toggle = make_wx_owned<wxToggleButton>(parent, wxID_ANY, wxS("3D Extrusion"));
    m_dim_toggle->Bind(wxEVT_TOGGLEBUTTON, &ScatterExampleFrame::OnDimensionToggled, this);
    bar_sizer->Add(m_dim_toggle, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    auto *reset_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Reset Zoom"));
    reset_btn->Bind(wxEVT_BUTTON, &ScatterExampleFrame::OnResetZoom, this);
    bar_sizer->Add(reset_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export SVG/PDF/PNG..."));
    export_btn->Bind(wxEVT_BUTTON, &ScatterExampleFrame::OnExportChart, this);
    bar_sizer->Add(export_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &ScatterExampleFrame::OnCopyClipboard, this);
    bar_sizer->Add(copy_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *print_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Print..."));
    print_btn->Bind(wxEVT_BUTTON, &ScatterExampleFrame::OnPrintChart, this);
    bar_sizer->Add(print_btn, wxSizerFlags(0).CenterVertical());

    root_sizer->Add(bar_sizer, wxSizerFlags(0).Expand().Border(wxALL, 8));
}

void ScatterExampleFrame::ApplyAppearance() {
    m_chart = BuildScatterExampleChart(m_theme_preset, m_dimension);
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->SetChart(m_chart);
    }
}

void ScatterExampleFrame::OnThemeSelected(wxCommandEvent & /*evt*/) {
    if (m_theme_choice != nullptr) {
        m_theme_preset = theme_from_selection(m_theme_choice->GetSelection());
        ApplyAppearance();
    }
}

void ScatterExampleFrame::OnDimensionToggled(wxCommandEvent & /*evt*/) {
    if (m_dim_toggle != nullptr) {
        m_dimension = m_dim_toggle->GetValue() ? kernel::RenderDimension::DIM_3D
                                               : kernel::RenderDimension::DIM_2D;
        ApplyAppearance();
    }
}

void ScatterExampleFrame::OnResetZoom(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->ResetZoom();
    }
}

void ScatterExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void ScatterExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

void ScatterExampleFrame::OnPrintChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->PrintChart(true));
    }
}

void ScatterExampleFrame::OnPointHovered(ui::wx::wxChartPlusEvent &evt) {
    SetStatusText(wxString::FromUTF8(
                      std::format("Hover: x = {:.2f}, y = {:.2f}", evt.GetDataX(), evt.GetDataY())),
                  1);
}

void ScatterExampleFrame::OnLegendClicked(ui::wx::wxChartPlusEvent &evt) {
    SetStatusText(wxString::FromUTF8(
                      std::format("Legend series #{} clicked", evt.GetSeriesIndex())),
                  1);
}

void ScatterExampleFrame::OnZoomChanged(ui::wx::wxChartPlusEvent &evt) {
    if (const auto &bounds = evt.GetZoomBounds(); bounds.has_value()) {
        SetStatusText(wxString::FromUTF8(std::format("Zoom: X [{:.2f}, {:.2f}] Y [{:.1f}, {:.1f}]",
                                                     bounds->m_min_x,
                                                     bounds->m_max_x,
                                                     bounds->m_min_y,
                                                     bounds->m_max_y)),
                      1);
    } else {
        SetStatusText(wxS("Zoom reset to full domain."), 1);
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
                    std::cerr << "scatter example smoke test failed with code " << STATUS << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(
        chartplus::examples::make_wx_owned<chartplus::examples::ScatterExampleApp>());
    return wxEntry(argc, argv);
}
