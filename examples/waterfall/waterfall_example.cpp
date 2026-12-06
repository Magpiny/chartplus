// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/waterfall/waterfall_example.cpp
// Purpose:     Implementation and entry point for the Waterfall Chart example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "waterfall_example.hpp"

#include <wx/app.h>
#include <wx/button.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <array>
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
    const auto CHART = BuildWaterfallExampleChart(kernel::ThemePreset::MIDNIGHT_PRO,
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

class WaterfallExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame = make_wx_owned<WaterfallExampleFrame>(
            wxS("ChartPlus wxWidgets Example — Variance Bridge Waterfall"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildWaterfallExampleChart(kernel::ThemePreset preset, kernel::RenderDimension dimension)
    -> std::shared_ptr<kernel::ChartWaterfall> {
    kernel::ChartConfig config;
    config.m_title = "FY25 Operating EBITDA Bridge ($M USD)";
    config.m_subtitle = "Cumulative Variance Bridge with Subtotals & Connectors";
    config.m_x_axis_title = "Financial Component";
    config.m_y_axis_title = "Amount ($M)";
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 18.0;
    config.m_projection_3d.m_angle_deg = 32.0;

    kernel::WaterfallOptions opts;
    opts.m_show_connectors = true;
    opts.m_show_value_labels = true;
    opts.m_show_category_labels = true;

    auto chart = std::make_shared<kernel::ChartWaterfall>(config, opts);

    const std::vector<kernel::WaterfallStep> STEPS{
        kernel::WaterfallStep{
            .m_label = "FY24 Base",
            .m_value = 42.0,
            .m_kind = kernel::WaterfallStepKind::SUBTOTAL,
            .m_use_explicit_total = true,
            .m_custom_color = std::nullopt,
        },
        kernel::WaterfallStep{
            .m_label = "New ARR",
            .m_value = 18.5,
            .m_kind = kernel::WaterfallStepKind::DELTA,
            .m_use_explicit_total = false,
            .m_custom_color = std::nullopt,
        },
        kernel::WaterfallStep{
            .m_label = "Expansion",
            .m_value = 9.2,
            .m_kind = kernel::WaterfallStepKind::DELTA,
            .m_use_explicit_total = false,
            .m_custom_color = std::nullopt,
        },
        kernel::WaterfallStep{
            .m_label = "Cloud COGS",
            .m_value = -7.4,
            .m_kind = kernel::WaterfallStepKind::DELTA,
            .m_use_explicit_total = false,
            .m_custom_color = std::nullopt,
        },
        kernel::WaterfallStep{
            .m_label = "R&D Hire",
            .m_value = -6.8,
            .m_kind = kernel::WaterfallStepKind::DELTA,
            .m_use_explicit_total = false,
            .m_custom_color = std::nullopt,
        },
        kernel::WaterfallStep{
            .m_label = "FX Impact",
            .m_value = -1.9,
            .m_kind = kernel::WaterfallStepKind::DELTA,
            .m_use_explicit_total = false,
            .m_custom_color = std::nullopt,
        },
        kernel::WaterfallStep{
            .m_label = "FY25 EBITDA",
            .m_value = 0.0,
            .m_kind = kernel::WaterfallStepKind::TOTAL,
            .m_use_explicit_total = false,
            .m_custom_color = std::nullopt,
        },
    };

    if (!chart->SetSteps(std::span<const kernel::WaterfallStep>{STEPS})) {
        return chart;
    }
    return chart;
}

WaterfallExampleFrame::WaterfallExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1120, 720)),
      m_chart(BuildWaterfallExampleChart(m_theme_preset, m_dimension)) {
    CreateStatusBar(2);
    SetStatusText(wxS("Drag to zoom | Shift+Drag to pan | Right-click for menu"), 0);

    auto *root_panel = make_wx_owned<wxPanel>(this, wxID_ANY);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);
    BuildToolbar(root_panel, root_sizer);

    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);
    m_chart_ctrl->SetReadoutFormatter(
        [](double data_x, double data_y, double /*norm_x*/, double /*norm_y*/) -> std::string {
            return std::format("Step {:.0f}  |  Level = ${:.1f}M", data_x + 1.0, data_y);
        });

    root_sizer->Add(m_chart_ctrl, wxSizerFlags(1).Expand().Border(wxALL, 8));
    root_panel->SetSizer(root_sizer);
    Centre();
}

void WaterfallExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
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
    m_theme_choice->Bind(wxEVT_CHOICE, &WaterfallExampleFrame::OnThemeSelected, this);
    bar_sizer->Add(m_theme_choice, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    m_dim_toggle = make_wx_owned<wxToggleButton>(parent, wxID_ANY, wxS("3D Extrusion"));
    m_dim_toggle->Bind(wxEVT_TOGGLEBUTTON, &WaterfallExampleFrame::OnDimensionToggled, this);
    bar_sizer->Add(m_dim_toggle, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    auto *reset_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Reset Zoom"));
    reset_btn->Bind(wxEVT_BUTTON, &WaterfallExampleFrame::OnResetZoom, this);
    bar_sizer->Add(reset_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export SVG/PDF/PNG..."));
    export_btn->Bind(wxEVT_BUTTON, &WaterfallExampleFrame::OnExportChart, this);
    bar_sizer->Add(export_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &WaterfallExampleFrame::OnCopyClipboard, this);
    bar_sizer->Add(copy_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *print_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Print..."));
    print_btn->Bind(wxEVT_BUTTON, &WaterfallExampleFrame::OnPrintChart, this);
    bar_sizer->Add(print_btn, wxSizerFlags(0).CenterVertical());

    root_sizer->Add(bar_sizer, wxSizerFlags(0).Expand().Border(wxALL, 8));
}

void WaterfallExampleFrame::ApplyAppearance() {
    m_chart = BuildWaterfallExampleChart(m_theme_preset, m_dimension);
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->SetChart(m_chart);
    }
}

void WaterfallExampleFrame::OnThemeSelected(wxCommandEvent & /*evt*/) {
    if (m_theme_choice != nullptr) {
        m_theme_preset = theme_from_selection(m_theme_choice->GetSelection());
        ApplyAppearance();
    }
}

void WaterfallExampleFrame::OnDimensionToggled(wxCommandEvent & /*evt*/) {
    if (m_dim_toggle != nullptr) {
        m_dimension = m_dim_toggle->GetValue() ? kernel::RenderDimension::DIM_3D
                                               : kernel::RenderDimension::DIM_2D;
        ApplyAppearance();
    }
}

void WaterfallExampleFrame::OnResetZoom(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->ResetZoom();
    }
}

void WaterfallExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void WaterfallExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

void WaterfallExampleFrame::OnPrintChart(wxCommandEvent & /*evt*/) {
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
                    std::cerr << "waterfall example smoke test failed with code " << STATUS << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(
        chartplus::examples::make_wx_owned<chartplus::examples::WaterfallExampleApp>());
    return wxEntry(argc, argv);
}
