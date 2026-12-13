// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ui/wx/chartplus_wx.hpp
// Purpose:     Primary umbrella header for libwxchartplus (wxChartPlusCtrl)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

/// @file chartplus_wx.hpp
/// @defgroup ui_wx libwxchartplus (wxWidgets UI Library)
/// @brief Single-include umbrella header for `libwxchartplus` (`chartplus::wx`).
///
/// @details
/// Including `<chartplus/ui/wx/chartplus_wx.hpp>` pulls in `wxChartPlusCtrl`,
/// `wxChartPlusEvent`, `WxChartSyncGroup`, `WxChartPrintout`, `wxChartPlusXmlHandler`,
/// `WxFontResolver`, `WxRenderer`, all 31 concrete ChartPlus chart kernels (covering all 33
/// chart views including hollow Doughnut and Live Telemetry), and the SVG/PDF/PNG export pipeline.
///
/// To make wxWidgets developers feel immediately at home, this umbrella header also brings
/// `wxChartPlusCtrl`, `wxChartPlusEvent`, `wxChartPlusXmlHandler`, `WxChartSyncGroup`,
/// `WxChartPrintout`, `WxFontResolver`, and the `wxCP_*` / `wxEVT_CHARTPLUS_*` symbols into
/// the global namespace (just like `<wx/wx.h>`).

#include "chartplus/export/export_types.hpp"
#include "chartplus/export/pdf_exporter.hpp"
#include "chartplus/export/png_exporter.hpp"
#include "chartplus/export/svg_exporter.hpp"
#include "chartplus/kernel/chart_bar_graph.hpp"
#include "chartplus/kernel/chart_box_whisker.hpp"
#include "chartplus/kernel/chart_bubble.hpp"
#include "chartplus/kernel/chart_calendar_heatmap.hpp"
#include "chartplus/kernel/chart_candlestick.hpp"
#include "chartplus/kernel/chart_column_graph.hpp"
#include "chartplus/kernel/chart_combo.hpp"
#include "chartplus/kernel/chart_composite.hpp"
#include "chartplus/kernel/chart_contour.hpp"
#include "chartplus/kernel/chart_error_bar.hpp"
#include "chartplus/kernel/chart_funnel.hpp"
#include "chartplus/kernel/chart_gantt.hpp"
#include "chartplus/kernel/chart_heatmap.hpp"
#include "chartplus/kernel/chart_heikin_ashi.hpp"
#include "chartplus/kernel/chart_histogram.hpp"
#include "chartplus/kernel/chart_horizon.hpp"
#include "chartplus/kernel/chart_kagi.hpp"
#include "chartplus/kernel/chart_line.hpp"
#include "chartplus/kernel/chart_pie.hpp"
#include "chartplus/kernel/chart_polar.hpp"
#include "chartplus/kernel/chart_radar.hpp"
#include "chartplus/kernel/chart_renko.hpp"
#include "chartplus/kernel/chart_sankey.hpp"
#include "chartplus/kernel/chart_scatter.hpp"
#include "chartplus/kernel/chart_smith.hpp"
#include "chartplus/kernel/chart_sunburst.hpp"
#include "chartplus/kernel/chart_treemap.hpp"
#include "chartplus/kernel/chart_violin.hpp"
#include "chartplus/kernel/chart_volume_profile.hpp"
#include "chartplus/kernel/chart_waterfall.hpp"
#include "chartplus/kernel/chart_wind_rose.hpp"
#include "chartplus/ui/wx/wx_chart_ctrl.hpp"
#include "chartplus/ui/wx/wx_chart_event.hpp"
#include "chartplus/ui/wx/wx_chart_printout.hpp"
#include "chartplus/ui/wx/wx_chart_sync.hpp"
#include "chartplus/ui/wx/wx_chart_xrc.hpp"
#include "chartplus/ui/wx/wx_font_resolver.hpp"
#include "chartplus/ui/wx/wx_renderer.hpp"

// Bring wx-idiomatic control/event symbols into global scope for frictionless wxWidgets usage
using chartplus::ui::wx::wxChartPlusCtrl;
using chartplus::ui::wx::wxChartPlusEvent;
using chartplus::ui::wx::wxChartPlusXmlHandler;
using chartplus::ui::wx::WxChartPrintout;
using chartplus::ui::wx::WxChartSyncGroup;
using chartplus::ui::wx::wxCP_AUTO_SYSTEM_THEME;
using chartplus::ui::wx::wxCP_CONTEXT_MENU;
using chartplus::ui::wx::wxCP_CROSSHAIR;
using chartplus::ui::wx::wxCP_DEFAULT_STYLE;
using chartplus::ui::wx::wxCP_DRAG_ZOOM;
using chartplus::ui::wx::wxCP_KEYBOARD_SHORTCUTS;
using chartplus::ui::wx::wxCP_LEGEND_TOGGLE;
using chartplus::ui::wx::wxCP_NONE;
using chartplus::ui::wx::wxCP_PAN;
using chartplus::ui::wx::wxCP_WHEEL_ZOOM;
using chartplus::ui::wx::wxEVT_CHARTPLUS_EXPORT_COMPLETED;
using chartplus::ui::wx::wxEVT_CHARTPLUS_LEGEND_CLICKED;
using chartplus::ui::wx::wxEVT_CHARTPLUS_POINT_CLICKED;
using chartplus::ui::wx::wxEVT_CHARTPLUS_POINT_HOVERED;
using chartplus::ui::wx::wxEVT_CHARTPLUS_ZOOM_CHANGED;
using chartplus::ui::wx::WxFontResolver;
