// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/bubble/bubble_example.cpp
// Purpose:     Implementation and entry point for the Bubble Chart example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "bubble_example.hpp"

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
    const auto CHART =
        BuildBubbleExampleChart(kernel::ThemePreset::MIDNIGHT_PRO, kernel::RenderDimension::DIM_2D);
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

class BubbleExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame = make_wx_owned<BubbleExampleFrame>(
            wxS("ChartPlus wxWidgets Example — 3-Variable Bubble Chart"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildBubbleExampleChart(kernel::ThemePreset preset, kernel::RenderDimension dimension)
    -> std::shared_ptr<kernel::ChartBubble> {
    kernel::ChartConfig config;
    config.m_title = "Portfolio Risk vs. Return vs. Allocation Size";
    config.m_subtitle = "Area-Proportional Bubbles  •  Toggle 3D for Glossy Spheres";
    config.m_x_axis_title = "Annualized Volatility (%)";
    config.m_y_axis_title = "Expected Return (%)";
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 18.0;
    config.m_projection_3d.m_angle_deg = 32.0;

    kernel::BubbleOptions opts;
    opts.m_min_radius_px = 7.0;
    opts.m_max_radius_px = 32.0;
    opts.m_show_labels = true;

    auto chart = std::make_shared<kernel::ChartBubble>(config, opts);

    const std::vector<kernel::BubblePoint> EQUITIES{
        kernel::BubblePoint{
            .m_x = 14.5,
            .m_y = 11.2,
            .m_size = 42.0,
            .m_color_value = std::nullopt,
            .m_label = "US Tech",
        },
        kernel::BubblePoint{
            .m_x = 11.2,
            .m_y = 8.4,
            .m_size = 30.0,
            .m_color_value = std::nullopt,
            .m_label = "Industrials",
        },
        kernel::BubblePoint{
            .m_x = 17.8,
            .m_y = 13.6,
            .m_size = 18.0,
            .m_color_value = std::nullopt,
            .m_label = "Semis",
        },
        kernel::BubblePoint{
            .m_x = 9.4,
            .m_y = 7.1,
            .m_size = 24.0,
            .m_color_value = std::nullopt,
            .m_label = "Healthcare",
        },
    };
    const std::vector<kernel::BubblePoint> FIXED_INCOME{
        kernel::BubblePoint{
            .m_x = 4.2,
            .m_y = 4.5,
            .m_size = 38.0,
            .m_color_value = std::nullopt,
            .m_label = "Treasuries",
        },
        kernel::BubblePoint{
            .m_x = 6.8,
            .m_y = 5.9,
            .m_size = 22.0,
            .m_color_value = std::nullopt,
            .m_label = "IG Credit",
        },
        kernel::BubblePoint{
            .m_x = 8.9,
            .m_y = 7.4,
            .m_size = 14.0,
            .m_color_value = std::nullopt,
            .m_label = "High Yield",
        },
    };

    kernel::BubbleSeriesSpec eq_spec;
    eq_spec.m_name = "Equities";
    kernel::BubbleSeriesSpec fi_spec;
    fi_spec.m_name = "Fixed Income";

    if (!chart->AddSeries(eq_spec, std::span<const kernel::BubblePoint>{EQUITIES}) ||
        !chart->AddSeries(fi_spec, std::span<const kernel::BubblePoint>{FIXED_INCOME})) {
        return chart;
    }
    return chart;
}

BubbleExampleFrame::BubbleExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1120, 720)),
      m_chart(BuildBubbleExampleChart(m_theme_preset, m_dimension)) {
    CreateStatusBar(2);
    SetStatusText(wxS("Drag to zoom | Shift+Drag to pan | Right-click for menu"), 0);

    auto *root_panel = make_wx_owned<wxPanel>(this, wxID_ANY);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);
    BuildToolbar(root_panel, root_sizer);

    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);
    m_chart_ctrl->SetReadoutFormatter(
        [](double data_x, double data_y, double /*norm_x*/, double /*norm_y*/) -> std::string {
            return std::format("Volatility = {:.1f}%  |  Return = {:.1f}%", data_x, data_y);
        });

    root_sizer->Add(m_chart_ctrl, wxSizerFlags(1).Expand().Border(wxALL, 8));
    root_panel->SetSizer(root_sizer);
    Centre();
}

void BubbleExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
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
    m_theme_choice->Bind(wxEVT_CHOICE, &BubbleExampleFrame::OnThemeSelected, this);
    bar_sizer->Add(m_theme_choice, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    m_dim_toggle = make_wx_owned<wxToggleButton>(parent, wxID_ANY, wxS("3D Spheres"));
    m_dim_toggle->Bind(wxEVT_TOGGLEBUTTON, &BubbleExampleFrame::OnDimensionToggled, this);
    bar_sizer->Add(m_dim_toggle, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    auto *reset_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Reset Zoom"));
    reset_btn->Bind(wxEVT_BUTTON, &BubbleExampleFrame::OnResetZoom, this);
    bar_sizer->Add(reset_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export SVG/PDF/PNG..."));
    export_btn->Bind(wxEVT_BUTTON, &BubbleExampleFrame::OnExportChart, this);
    bar_sizer->Add(export_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &BubbleExampleFrame::OnCopyClipboard, this);
    bar_sizer->Add(copy_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *print_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Print..."));
    print_btn->Bind(wxEVT_BUTTON, &BubbleExampleFrame::OnPrintChart, this);
    bar_sizer->Add(print_btn, wxSizerFlags(0).CenterVertical());

    root_sizer->Add(bar_sizer, wxSizerFlags(0).Expand().Border(wxALL, 8));
}

void BubbleExampleFrame::ApplyAppearance() {
    m_chart = BuildBubbleExampleChart(m_theme_preset, m_dimension);
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->SetChart(m_chart);
    }
}

void BubbleExampleFrame::OnThemeSelected(wxCommandEvent & /*evt*/) {
    if (m_theme_choice != nullptr) {
        m_theme_preset = theme_from_selection(m_theme_choice->GetSelection());
        ApplyAppearance();
    }
}

void BubbleExampleFrame::OnDimensionToggled(wxCommandEvent & /*evt*/) {
    if (m_dim_toggle != nullptr) {
        m_dimension = m_dim_toggle->GetValue() ? kernel::RenderDimension::DIM_3D
                                               : kernel::RenderDimension::DIM_2D;
        ApplyAppearance();
    }
}

void BubbleExampleFrame::OnResetZoom(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->ResetZoom();
    }
}

void BubbleExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void BubbleExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

void BubbleExampleFrame::OnPrintChart(wxCommandEvent & /*evt*/) {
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
                    std::cerr << "bubble example smoke test failed with code " << STATUS << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(chartplus::examples::make_wx_owned<chartplus::examples::BubbleExampleApp>());
    return wxEntry(argc, argv);
}
