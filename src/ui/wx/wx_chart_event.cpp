// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ui/wx/wx_chart_event.cpp
// Purpose:     Implementation of typed wxChartPlusEvent and wxWidgets event tags
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ui/wx/wx_chart_event.hpp"

#include <memory>

namespace chartplus::ui::wx {

// NOLINTNEXTLINE(bugprone-throwing-static-initialization,cert-err58-cpp)
wxDEFINE_EVENT(wxEVT_CHARTPLUS_LEGEND_CLICKED, wxChartPlusEvent);
// NOLINTNEXTLINE(bugprone-throwing-static-initialization,cert-err58-cpp)
wxDEFINE_EVENT(wxEVT_CHARTPLUS_ZOOM_CHANGED, wxChartPlusEvent);
// NOLINTNEXTLINE(bugprone-throwing-static-initialization,cert-err58-cpp)
wxDEFINE_EVENT(wxEVT_CHARTPLUS_POINT_HOVERED, wxChartPlusEvent);
// NOLINTNEXTLINE(bugprone-throwing-static-initialization,cert-err58-cpp)
wxDEFINE_EVENT(wxEVT_CHARTPLUS_POINT_CLICKED, wxChartPlusEvent);
// NOLINTNEXTLINE(bugprone-throwing-static-initialization,cert-err58-cpp)
wxDEFINE_EVENT(wxEVT_CHARTPLUS_EXPORT_COMPLETED, wxChartPlusEvent);

// NOLINTNEXTLINE(bugprone-throwing-static-initialization,cert-err58-cpp)
wxDEFINE_EVENT(EVT_CHARTPLUS_LEGEND_TOGGLED, wxCommandEvent);
// NOLINTNEXTLINE(bugprone-throwing-static-initialization,cert-err58-cpp)
wxDEFINE_EVENT(EVT_CHARTPLUS_ZOOM_CHANGED, wxCommandEvent);

wxChartPlusEvent::wxChartPlusEvent(wxEventType event_type, int win_id)
    : wxNotifyEvent(event_type, win_id) {}

wxEvent *wxChartPlusEvent::Clone() const {
    return std::make_unique<wxChartPlusEvent>(*this).release();
}

}  // namespace chartplus::ui::wx
