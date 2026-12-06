// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/composite/composite_example.cpp
// Purpose:     Implementation and entry point for the Composite Chart example
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "composite_example.hpp"

#include <wx/app.h>
#include <wx/button.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <format>
#include <iostream>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace chartplus::examples {

namespace {

constexpr std::size_t SESSION_COUNT = 36U;
constexpr std::size_t SMA_PERIOD = 5U;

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
    const auto CHART = BuildCompositeExampleChart(kernel::ThemePreset::MIDNIGHT_PRO,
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

class CompositeExampleApp final : public wxApp {
public:
    bool OnInit() override {
        auto *frame = make_wx_owned<CompositeExampleFrame>(
            wxS("ChartPlus wxWidgets Example — Composite (Candlestick + SMA/EMA Line)"));
        frame->Show(true);
        return true;
    }
};

}  // namespace

auto BuildCompositeExampleChart(kernel::ThemePreset preset, kernel::RenderDimension dimension)
    -> std::shared_ptr<kernel::ChartComposite> {
    kernel::ChartConfig config;
    config.m_title = "BTC/USD OHLC Candlesticks + SMA(5) & EMA(10) Overlays";
    config.m_subtitle = "ChartComposite Multi-Layer Overlay  •  Candlestick + Dual Moving Averages";
    config.m_x_axis_title = "Trading Session";
    config.m_y_axis_title = "Spot Price (USD)";
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 18.0;
    config.m_projection_3d.m_angle_deg = 32.0;

    auto composite = std::make_shared<kernel::ChartComposite>(config);

    // Layer 0: OHLC Candlesticks
    kernel::CandlestickOptions candle_opts;
    candle_opts.m_style = kernel::CandleStyle::CANDLESTICK;
    candle_opts.m_body_width_ratio = 0.62;
    candle_opts.m_wick_width_px = 1.5;
    candle_opts.m_show_category_labels = true;
    auto candles = std::make_shared<kernel::ChartCandlestick>(config, candle_opts);

    std::vector<kernel::OhlcSample> bars;
    bars.reserve(SESSION_COUNT);
    double prev_close = 90500.0;
    for (std::size_t idx = 0U; idx < SESSION_COUNT; ++idx) {
        const auto STEP = static_cast<double>(idx);
        const double DELTA = (780.0 * std::sin(STEP * 0.48)) + (320.0 * std::cos(STEP * 1.25));
        const double OPEN_PX = prev_close;
        const double CLOSE_PX = OPEN_PX + DELTA;
        const double HIGH_PX = std::max(OPEN_PX, CLOSE_PX) + 380.0;
        const double LOW_PX = std::min(OPEN_PX, CLOSE_PX) - 360.0;
        bars.push_back(kernel::OhlcSample{
            .m_open = OPEN_PX,
            .m_high = HIGH_PX,
            .m_low = LOW_PX,
            .m_close = CLOSE_PX,
            .m_label = "D" + std::to_string(idx + 1U),
        });
        prev_close = CLOSE_PX;
    }
    if (!candles->SetSamples(std::span<const kernel::OhlcSample>{bars})) {
        return composite;
    }

    // Layer 1: SMA(5) & EMA(10) Technical Overlay Lines aligned with candle X indices
    auto indicators = std::make_shared<kernel::ChartLine>(config);
    std::vector<ds::DataPoint2D> sma_pts;
    std::vector<ds::DataPoint2D> ema_pts;
    sma_pts.reserve(SESSION_COUNT);
    ema_pts.reserve(SESSION_COUNT);

    constexpr double EMA_ALPHA = 2.0 / 11.0;
    double ema_val = bars.front().m_close;
    for (std::size_t idx = 0U; idx < SESSION_COUNT; ++idx) {
        const auto X_POS = static_cast<double>(idx);
        const std::size_t WIN_START = (idx >= SMA_PERIOD) ? (idx + 1U - SMA_PERIOD) : 0U;
        double sum = 0.0;
        for (std::size_t win = WIN_START; win <= idx; ++win) {
            sum += bars.at(win).m_close;
        }
        const double SMA_VAL = sum / static_cast<double>(idx - WIN_START + 1U);
        ema_val = (idx == 0U)
                      ? bars.at(idx).m_close
                      : ((EMA_ALPHA * bars.at(idx).m_close) + ((1.0 - EMA_ALPHA) * ema_val));
        sma_pts.push_back(ds::DataPoint2D{
            .m_x = X_POS,
            .m_y = SMA_VAL,
        });
        ema_pts.push_back(ds::DataPoint2D{
            .m_x = X_POS,
            .m_y = ema_val,
        });
    }

    kernel::LineSeriesSpec sma_spec;
    sma_spec.m_name = "SMA (5)";
    sma_spec.m_mode = kernel::LineSeriesMode::LINE_ONLY;
    sma_spec.m_custom_color = render::ColorRgba::Rgb(250U, 204U, 21U);
    sma_spec.m_line_width = 2.4;

    kernel::LineSeriesSpec ema_spec;
    ema_spec.m_name = "EMA (10)";
    ema_spec.m_mode = kernel::LineSeriesMode::LINE_ONLY;
    ema_spec.m_custom_color = render::ColorRgba::Rgb(56U, 189U, 248U);
    ema_spec.m_dash_style = render::LineDashStyle::DASHED;
    ema_spec.m_line_width = 2.2;

    if (!indicators->AddSeries(sma_spec, std::span<const ds::DataPoint2D>{sma_pts}) ||
        !indicators->AddSeries(ema_spec, std::span<const ds::DataPoint2D>{ema_pts})) {
        return composite;
    }

    if (!composite->AddLayer(candles, kernel::CompositeYAxis::PRIMARY) ||
        !composite->AddLayer(indicators, kernel::CompositeYAxis::PRIMARY)) {
        return composite;
    }

    return composite;
}

CompositeExampleFrame::CompositeExampleFrame(const wxString &title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1120, 720)),
      m_chart(BuildCompositeExampleChart(m_theme_preset, m_dimension)) {
    CreateStatusBar(2);
    SetStatusText(wxS("Drag to zoom | Shift+Drag to pan | Right-click for menu"), 0);

    auto *root_panel = make_wx_owned<wxPanel>(this, wxID_ANY);
    auto *root_sizer = make_wx_owned<wxBoxSizer>(wxVERTICAL);
    BuildToolbar(root_panel, root_sizer);

    m_chart_ctrl = make_wx_owned<ui::wx::wxChartPlusCtrl>(root_panel, wxID_ANY);
    m_chart_ctrl->SetChart(m_chart);
    m_chart_ctrl->SetReadoutFormatter(
        [](double data_x, double data_y, double /*norm_x*/, double /*norm_y*/) -> std::string {
            return std::format("Session {:.0f}  |  Price = ${:.2f}", data_x + 1.0, data_y);
        });

    root_sizer->Add(m_chart_ctrl, wxSizerFlags(1).Expand().Border(wxALL, 8));
    root_panel->SetSizer(root_sizer);
    Centre();
}

void CompositeExampleFrame::BuildToolbar(wxWindow *parent, wxSizer *root_sizer) {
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
    m_theme_choice->Bind(wxEVT_CHOICE, &CompositeExampleFrame::OnThemeSelected, this);
    bar_sizer->Add(m_theme_choice, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    m_dim_toggle = make_wx_owned<wxToggleButton>(parent, wxID_ANY, wxS("3D Extrusion"));
    m_dim_toggle->Bind(wxEVT_TOGGLEBUTTON, &CompositeExampleFrame::OnDimensionToggled, this);
    bar_sizer->Add(m_dim_toggle, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 12));

    auto *reset_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Reset Zoom"));
    reset_btn->Bind(wxEVT_BUTTON, &CompositeExampleFrame::OnResetZoom, this);
    bar_sizer->Add(reset_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *export_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Export SVG/PDF/PNG..."));
    export_btn->Bind(wxEVT_BUTTON, &CompositeExampleFrame::OnExportChart, this);
    bar_sizer->Add(export_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *copy_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Copy Image"));
    copy_btn->Bind(wxEVT_BUTTON, &CompositeExampleFrame::OnCopyClipboard, this);
    bar_sizer->Add(copy_btn, wxSizerFlags(0).CenterVertical().Border(wxRIGHT, 8));

    auto *print_btn = make_wx_owned<wxButton>(parent, wxID_ANY, wxS("Print..."));
    print_btn->Bind(wxEVT_BUTTON, &CompositeExampleFrame::OnPrintChart, this);
    bar_sizer->Add(print_btn, wxSizerFlags(0).CenterVertical());

    root_sizer->Add(bar_sizer, wxSizerFlags(0).Expand().Border(wxALL, 8));
}

void CompositeExampleFrame::ApplyAppearance() {
    m_chart = BuildCompositeExampleChart(m_theme_preset, m_dimension);
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->SetChart(m_chart);
    }
}

void CompositeExampleFrame::OnThemeSelected(wxCommandEvent & /*evt*/) {
    if (m_theme_choice != nullptr) {
        m_theme_preset = theme_from_selection(m_theme_choice->GetSelection());
        ApplyAppearance();
    }
}

void CompositeExampleFrame::OnDimensionToggled(wxCommandEvent & /*evt*/) {
    if (m_dim_toggle != nullptr) {
        m_dimension = m_dim_toggle->GetValue() ? kernel::RenderDimension::DIM_3D
                                               : kernel::RenderDimension::DIM_2D;
        ApplyAppearance();
    }
}

void CompositeExampleFrame::OnResetZoom(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        m_chart_ctrl->ResetZoom();
    }
}

void CompositeExampleFrame::OnExportChart(wxCommandEvent & /*evt*/) {
    if (m_chart_ctrl != nullptr) {
        static_cast<void>(m_chart_ctrl->ShowExportDialog(this));
    }
}

void CompositeExampleFrame::OnCopyClipboard(wxCommandEvent & /*evt*/) {
    if ((m_chart_ctrl != nullptr) && m_chart_ctrl->CopyToClipboard()) {
        SetStatusText(wxS("Chart image copied to clipboard."), 1);
    }
}

void CompositeExampleFrame::OnPrintChart(wxCommandEvent & /*evt*/) {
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
                    std::cerr << "composite example smoke test failed with code " << STATUS << '\n';
                }
                return STATUS;
            }
        }
    }
    wxApp::SetInstance(
        chartplus::examples::make_wx_owned<chartplus::examples::CompositeExampleApp>());
    return wxEntry(argc, argv);
}
