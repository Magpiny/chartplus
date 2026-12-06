// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ui/wx/wx_chart_printout.hpp
// Purpose:     Native vector wxPrintout adapter for printing ChartPlus charts
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

/// @file wx_chart_printout.hpp
/// @ingroup ui_wx
/// @brief Vector `wxPrintout` subclass for native OS printing and print preview.
///
/// @details
/// Renders any `chartplus::kernel::IChartBase` directly onto a `wxPrinterDC` (via
/// `wxGraphicsContext` and `WxRenderer`) at full printer DPI with aspect-preserving fit-to-page
/// margins and an optional ink-saving `ThemePreset::CLINICAL_LIGHT` override that restores
/// the chart's original theme cleanly on exit.

#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/ui/wx/wx_renderer.hpp"
#include <wx/print.h>
#include <wx/string.h>

#include <memory>
#include <optional>

namespace chartplus::ui::wx {

/// @ingroup ui_wx
/// @brief Native wxWidgets vector printout rendering a ChartPlus kernel at printer DPI.
class WxChartPrintout final : public wxPrintout {
public:
    /// @brief Constructs a vector printout bound to a chart kernel.
    /// @param chart                  Shared chart kernel to print.
    /// @param title                  Print job title shown in OS print dialogs.
    /// @param logical_size_px        Logical reference chart dimensions in DIPs (`800 x 500`
    /// default).
    /// @param print_theme_override   Optional ink-saving theme applied only during printing.
    explicit WxChartPrintout(std::shared_ptr<kernel::IChartBase> chart,
                             const wxString &title = wxS("ChartPlus Chart"),
                             wxSize logical_size_px = wxSize(800, 500),
                             std::optional<kernel::ThemePreset> print_theme_override =
                                 kernel::ThemePreset::CLINICAL_LIGHT);

    ~WxChartPrintout() override = default;

    WxChartPrintout(const WxChartPrintout &) = delete;
    WxChartPrintout &operator=(const WxChartPrintout &) = delete;
    WxChartPrintout(WxChartPrintout &&) = delete;
    WxChartPrintout &operator=(WxChartPrintout &&) = delete;

    /// @brief Renders page 1 onto the active printer `wxDC` with aspect-preserving fit-to-page.
    bool OnPrintPage(int page_num) override;

    /// @brief Reports single-page availability (`page_num == 1`).
    bool HasPage(int page_num) override;

    /// @brief Reports the printable page range (`1..1`).
    void GetPageInfo(int *min_page, int *max_page, int *sel_page_from, int *sel_page_to) override;

private:
    std::shared_ptr<kernel::IChartBase> m_chart;
    wxSize m_logical_size;
    std::optional<kernel::ThemePreset> m_print_theme_override;
};

}  // namespace chartplus::ui::wx
