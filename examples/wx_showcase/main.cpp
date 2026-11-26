// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/main.cpp
// Purpose:     Material 3 wxWidgets 3.3 live showcase application entry point
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chart_01_line_area.hpp"
#include "chart_02_scatter.hpp"
#include "chart_03_column_graph.hpp"
#include "chart_04_bar_graph.hpp"
#include "chart_05_combo.hpp"
#include "chart_06_candlestick.hpp"
#include "chart_07_pie.hpp"
#include "chart_08_histogram.hpp"
#include "chart_09_heatmap.hpp"
#include "chart_10_live_telemetry.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "live_api_client.hpp"
#include "material3_tokens.hpp"
#include <wx/app.h>
#include <wx/button.h>
#include <wx/choice.h>
#include <wx/frame.h>
#include <wx/notebook.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/tglbtn.h>

#include <array>
#include <memory>
#include <utility>

namespace chartplus::showcase {

namespace {

[[nodiscard]] kernel::ThemePreset ThemeFromChoiceIndex(int choice_idx) noexcept {
    switch (choice_idx) {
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

}  // namespace

/// @brief Main Material 3 showcase window hosting all 10 live-API & streaming charts.
class ShowcaseFrame final : public wxFrame {
public:
    ShowcaseFrame()
        : wxFrame(nullptr,
                  wxID_ANY,
                  "wxChartPlus Live Studio  •  All 10 Core Kernels (Material 3 & C++23)",
                  wxDefaultPosition,
                  wxSize{1380, 860}) {
        SetMinSize(wxSize{1040, 680});
        BuildUserInterface();
        ApplySurfaceChrome();
        TriggerLiveRefresh();
        Centre();
    }

private:
    void BuildUserInterface() {
        m_root_panel = new wxPanel(this, wxID_ANY);
        auto *root_sizer = new wxBoxSizer(wxVERTICAL);

        auto *header_sizer = new wxBoxSizer(wxHORIZONTAL);
        m_title_label = new wxStaticText(m_root_panel, wxID_ANY, "wxChartPlus Live Studio");
        wxFont title_font = m_title_label->GetFont();
        title_font.SetPointSize(title_font.GetPointSize() + 4);
        title_font.SetWeight(wxFONTWEIGHT_BOLD);
        m_title_label->SetFont(title_font);

        m_status_label =
            new wxStaticText(m_root_panel,
                             wxID_ANY,
                             "Source: Initializing live REST feeds & 1 kHz SPSC stream...");

        const std::array<wxString, 4> THEME_LABELS{
            "Midnight Pro (Dark)",
            "Clinical Light (M3)",
            "Nordic Slate",
            "Terminal Amber",
        };
        m_theme_choice = new wxChoice(m_root_panel,
                                      wxID_ANY,
                                      wxDefaultPosition,
                                      wxDefaultSize,
                                      static_cast<int>(THEME_LABELS.size()),
                                      THEME_LABELS.data());
        m_theme_choice->SetSelection(0);

        m_dim_toggle = new wxToggleButton(m_root_panel, wxID_ANY, "3D Isometric");
        m_refresh_btn = new wxButton(m_root_panel, wxID_ANY, "Refresh Live APIs");

        header_sizer->Add(m_title_label, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 14);
        header_sizer->Add(m_status_label, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, 12);
        header_sizer->Add(m_theme_choice, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
        header_sizer->Add(m_dim_toggle, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
        header_sizer->Add(m_refresh_btn, 0, wxALIGN_CENTER_VERTICAL);

        root_sizer->Add(header_sizer, 0, wxEXPAND | wxALL, 14);

        // Complete 10-Chart Showcase Notebook (Charts 1 - 10 of 10)
        m_notebook = new wxNotebook(m_root_panel, wxID_ANY);
        m_line_page = std::make_unique<LineAreaShowcasePage>(m_notebook);
        m_scatter_page = std::make_unique<ScatterShowcasePage>(m_notebook);
        m_column_page = std::make_unique<ColumnGraphShowcasePage>(m_notebook);
        m_bar_page = std::make_unique<BarGraphShowcasePage>(m_notebook);
        m_combo_page = std::make_unique<ComboShowcasePage>(m_notebook);
        m_candlestick_page = std::make_unique<CandlestickShowcasePage>(m_notebook);
        m_pie_page = std::make_unique<PieShowcasePage>(m_notebook);
        m_histogram_page = std::make_unique<HistogramShowcasePage>(m_notebook);
        m_heatmap_page = std::make_unique<HeatmapShowcasePage>(m_notebook);
        m_live_stream_page = std::make_unique<LiveTelemetryShowcasePage>(m_notebook);

        m_notebook->AddPage(m_line_page->GetControl(), "1. Line & Area", false);
        m_notebook->AddPage(m_scatter_page->GetControl(), "2. Scatter", false);
        m_notebook->AddPage(m_column_page->GetControl(), "3. Column", false);
        m_notebook->AddPage(m_bar_page->GetControl(), "4. Bar", false);
        m_notebook->AddPage(m_combo_page->GetControl(), "5. Combo", false);
        m_notebook->AddPage(m_candlestick_page->GetControl(), "6. Candlestick", false);
        m_notebook->AddPage(m_pie_page->GetControl(), "7. Pie & Doughnut", false);
        m_notebook->AddPage(m_histogram_page->GetControl(), "8. Histogram", false);
        m_notebook->AddPage(m_heatmap_page->GetControl(), "9. Heatmap", true);
        m_notebook->AddPage(m_live_stream_page->GetControl(), "10. Live 1kHz Stream", false);

        root_sizer->Add(m_notebook, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 14);
        m_root_panel->SetSizer(root_sizer);

        m_theme_choice->Bind(wxEVT_CHOICE, &ShowcaseFrame::OnThemeChanged, this);
        m_dim_toggle->Bind(wxEVT_TOGGLEBUTTON, &ShowcaseFrame::OnDimensionToggled, this);
        m_refresh_btn->Bind(wxEVT_BUTTON, &ShowcaseFrame::OnRefreshClicked, this);
    }

    void ApplySurfaceChrome() {
        const wxColour BG_COLOR = Material3Tokens::ContainerBackground(m_preset);
        const wxColour FG_COLOR = Material3Tokens::OnSurfaceText(m_preset);
        m_root_panel->SetBackgroundColour(BG_COLOR);
        m_title_label->SetForegroundColour(FG_COLOR);
        m_status_label->SetForegroundColour(FG_COLOR);
        m_root_panel->Refresh();
    }

    void SyncAllCharts() {
        ApplySurfaceChrome();
        m_line_page->ApplyAppearance(m_preset, m_dimension);
        m_scatter_page->ApplyAppearance(m_preset, m_dimension);
        m_column_page->ApplyAppearance(m_preset, m_dimension);
        m_bar_page->ApplyAppearance(m_preset, m_dimension);
        m_combo_page->ApplyAppearance(m_preset, m_dimension);
        m_candlestick_page->ApplyAppearance(m_preset, m_dimension);
        m_pie_page->ApplyAppearance(m_preset, m_dimension);
        m_histogram_page->ApplyAppearance(m_preset, m_dimension);
        m_heatmap_page->ApplyAppearance(m_preset, m_dimension);
        m_live_stream_page->ApplyAppearance(m_preset, m_dimension);
    }

    void TriggerLiveRefresh() {
        m_status_label->SetLabel(
            "Syncing Open-Meteo, USGS, World Bank, REST Countries, Kraken & CoinGecko...");
        m_api_client.FetchKisumuWeather([this](WeatherForecastDataset dataset) {
            const bool IS_LIVE = dataset.m_is_live;
            m_line_page->UpdateDataset(std::move(dataset));
            m_status_label->SetLabel(
                IS_LIVE
                    ? "Live APIs Connected (6 Public Feeds) + 1,000 Hz Lock-Free Telemetry Active"
                    : "Offline Fallback Active: Cached Baselines + 1,000 Hz Lock-Free Telemetry "
                      "Active");
        });
        m_api_client.FetchUsgsEarthquakes([this](SeismicClusterDataset dataset) {
            m_scatter_page->UpdateDataset(std::move(dataset));
        });
        m_api_client.FetchEastAfricaGdp([this](EastAfricaGdpDataset dataset) {
            m_column_page->UpdateDataset(std::move(dataset));
        });
        m_api_client.FetchAfricaDemographics([this](AfricaDemographicsDataset dataset) {
            m_bar_page->UpdateDataset(std::move(dataset));
        });
        m_api_client.FetchNairobiHydroCombo([this](NairobiHydroComboDataset dataset) {
            m_combo_page->UpdateDataset(std::move(dataset));
        });
        m_api_client.FetchBitcoinOhlc([this](BitcoinOhlcDataset dataset) {
            m_candlestick_page->UpdateDataset(std::move(dataset));
        });
        m_api_client.FetchCryptoDominance([this](CryptoDominanceDataset dataset) {
            m_pie_page->UpdateDataset(std::move(dataset));
        });
        m_api_client.FetchSeismicMagnitudeHistogram(
            [this](SeismicMagnitudeHistogramDataset dataset) {
                m_histogram_page->UpdateDataset(std::move(dataset));
            });
        m_api_client.FetchNairobiThermalMatrix([this](NairobiThermalMatrixDataset dataset) {
            m_heatmap_page->UpdateDataset(std::move(dataset));
        });
        m_live_stream_page->ResetSessionEnvelope();
    }

    void OnThemeChanged(wxCommandEvent &evt) {
        static_cast<void>(evt);
        m_preset = ThemeFromChoiceIndex(m_theme_choice->GetSelection());
        SyncAllCharts();
    }

    void OnDimensionToggled(wxCommandEvent &evt) {
        static_cast<void>(evt);
        m_dimension = m_dim_toggle->GetValue() ? kernel::RenderDimension::DIM_3D
                                               : kernel::RenderDimension::DIM_2D;
        SyncAllCharts();
    }

    void OnRefreshClicked(wxCommandEvent &evt) {
        static_cast<void>(evt);
        TriggerLiveRefresh();
    }

    LiveApiClient m_api_client;
    kernel::ThemePreset m_preset = kernel::ThemePreset::MIDNIGHT_PRO;
    kernel::RenderDimension m_dimension = kernel::RenderDimension::DIM_2D;

    wxPanel *m_root_panel = nullptr;
    wxStaticText *m_title_label = nullptr;
    wxStaticText *m_status_label = nullptr;
    wxChoice *m_theme_choice = nullptr;
    wxToggleButton *m_dim_toggle = nullptr;
    wxButton *m_refresh_btn = nullptr;
    wxNotebook *m_notebook = nullptr;

    std::unique_ptr<LineAreaShowcasePage> m_line_page;
    std::unique_ptr<ScatterShowcasePage> m_scatter_page;
    std::unique_ptr<ColumnGraphShowcasePage> m_column_page;
    std::unique_ptr<BarGraphShowcasePage> m_bar_page;
    std::unique_ptr<ComboShowcasePage> m_combo_page;
    std::unique_ptr<CandlestickShowcasePage> m_candlestick_page;
    std::unique_ptr<PieShowcasePage> m_pie_page;
    std::unique_ptr<HistogramShowcasePage> m_histogram_page;
    std::unique_ptr<HeatmapShowcasePage> m_heatmap_page;
    std::unique_ptr<LiveTelemetryShowcasePage> m_live_stream_page;
};

/// @brief wxWidgets application entry wrapper launching ShowcaseFrame.
class ShowcaseApp final : public wxApp {
public:
    bool OnInit() override {
        if (!wxApp::OnInit()) {
            return false;
        }
        auto *frame = new ShowcaseFrame();
        frame->Show(true);
        return true;
    }
};

}  // namespace chartplus::showcase

wxIMPLEMENT_APP(chartplus::showcase::ShowcaseApp);
