// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ui/wx/wx_chart_printout.cpp
// Purpose:     Implementation of vector WxChartPrintout over wxPrinterDC
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ui/wx/wx_chart_printout.hpp"

#include "chartplus/geometry/viewport.hpp"
#include "chartplus/render/frame_list.hpp"
#include <wx/dc.h>
#include <wx/dcmemory.h>
#include <wx/dcprint.h>
#include <wx/graphics.h>

#include <algorithm>
#include <memory>
#include <utility>

namespace chartplus::ui::wx {

namespace {

class ScopedPrintTheme {
public:
    ScopedPrintTheme(kernel::IChartBase &chart, std::optional<kernel::ThemePreset> override_preset)
        : m_chart(&chart), m_saved(chart.GetConfig()), m_active(override_preset.has_value()) {
        if (m_active) {
            kernel::ChartConfig print_cfg = m_saved;
            print_cfg.m_theme_preset = *override_preset;
            m_chart->SetConfig(std::move(print_cfg));
        }
    }

    ~ScopedPrintTheme() {
        if (m_active && (m_chart != nullptr)) {
            m_chart->SetConfig(std::move(m_saved));
        }
    }

    ScopedPrintTheme(const ScopedPrintTheme &) = delete;
    ScopedPrintTheme &operator=(const ScopedPrintTheme &) = delete;
    ScopedPrintTheme(ScopedPrintTheme &&) = delete;
    ScopedPrintTheme &operator=(ScopedPrintTheme &&) = delete;

private:
    kernel::IChartBase *m_chart{
        nullptr,
    };
    kernel::ChartConfig m_saved;
    bool m_active{
        false,
    };
};

}  // namespace

WxChartPrintout::WxChartPrintout(std::shared_ptr<kernel::IChartBase> chart,
                                 const wxString &title,
                                 wxSize logical_size_px,
                                 std::optional<kernel::ThemePreset> print_theme_override)
    : wxPrintout(title),
      m_chart(std::move(chart)),
      m_logical_size(logical_size_px),
      m_print_theme_override(print_theme_override) {}

bool WxChartPrintout::HasPage(int page_num) {
    return page_num == 1;
}

void WxChartPrintout::GetPageInfo(int *min_page,
                                  int *max_page,
                                  int *sel_page_from,
                                  int *sel_page_to) {
    if (min_page != nullptr) {
        *min_page = 1;
    }
    if (max_page != nullptr) {
        *max_page = 1;
    }
    if (sel_page_from != nullptr) {
        *sel_page_from = 1;
    }
    if (sel_page_to != nullptr) {
        *sel_page_to = 1;
    }
}

bool WxChartPrintout::OnPrintPage(int page_num) {
    if ((page_num != 1) || (m_chart == nullptr)) {
        return false;
    }

    wxDC *printer_dc = GetDC();
    if (printer_dc == nullptr) {
        return false;
    }

    const double LOG_W = std::max(120.0, static_cast<double>(m_logical_size.GetWidth()));
    const double LOG_H = std::max(90.0, static_cast<double>(m_logical_size.GetHeight()));
    const auto VIEWPORT = geometry::Viewport::Create(LOG_W, LOG_H);
    if (!VIEWPORT) {
        return false;
    }

    const ScopedPrintTheme THEME_GUARD(*m_chart, m_print_theme_override);
    render::FrameList frame(*VIEWPORT);
    if (const auto BUILD_RES = m_chart->BuildFrame(*VIEWPORT, frame); !BUILD_RES) {
        return false;
    }

    FitThisSizeToPageMargins(wxSize(static_cast<int>(LOG_W), static_cast<int>(LOG_H)),
                             wxPageSetupDialogData{});

    std::unique_ptr<wxGraphicsContext> graphics_ctx{};
    if (const auto *pdc = wxDynamicCast(printer_dc, wxPrinterDC); pdc != nullptr) {
        graphics_ctx.reset(wxGraphicsContext::Create(*pdc));
    } else if (const auto *mdc = wxDynamicCast(printer_dc, wxMemoryDC); mdc != nullptr) {
        graphics_ctx.reset(wxGraphicsContext::Create(*mdc));
    }
    if (graphics_ctx == nullptr) {
        return false;
    }

    WxRenderer renderer{};
    renderer.SetDpiScale(1.0);
    renderer.SetAntialiasQuality(AntialiasQuality::HIGH_QUALITY);
    const ScopedWxContext CTX_GUARD(renderer, graphics_ctx.get());
    const auto REPLAY_RES = frame.ReplayTo(renderer);
    return REPLAY_RES.has_value();
}

}  // namespace chartplus::ui::wx
