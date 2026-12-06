// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ui/wx/wx_chart_sync.hpp
// Purpose:     Multi-chart synchronized crosshair & X-axis zoom coordinator
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

/// @file wx_chart_sync.hpp
/// @ingroup ui_wx
/// @brief Multi-pane chart synchronization group for linked crosshairs and X-axis zoom.
///
/// @details
/// Enables stacked financial or telemetry layouts (for example, a `ChartCandlestick` price
/// pane above a `ChartLine` RSI or `ChartHorizon` latency pane) to share a synchronized
/// vertical crosshair cursor and horizontal zoom/pan range in real time.

#include <cstddef>
#include <vector>

namespace chartplus::ui::wx {

class wxChartPlusCtrl;

/// @ingroup ui_wx
/// @brief Coordinates crosshair tracking and X-axis zoom/pan across linked `wxChartPlusCtrl` panes.
///
/// @details
/// Non-owning coordinator. Controls automatically unregister themselves in `~wxChartPlusCtrl()`,
/// and destroying the `WxChartSyncGroup` cleanly detaches all member controls.
///
/// @par Thread Safety
/// Must be used exclusively on the main wxWidgets UI thread.
class WxChartSyncGroup {
public:
    WxChartSyncGroup() = default;
    ~WxChartSyncGroup();

    WxChartSyncGroup(const WxChartSyncGroup &) = delete;
    WxChartSyncGroup &operator=(const WxChartSyncGroup &) = delete;
    WxChartSyncGroup(WxChartSyncGroup &&) = delete;
    WxChartSyncGroup &operator=(WxChartSyncGroup &&) = delete;

    /// @brief Registers a `wxChartPlusCtrl` with this synchronization group.
    void Attach(wxChartPlusCtrl *ctrl);

    /// @brief Removes a `wxChartPlusCtrl` from this synchronization group.
    void Detach(wxChartPlusCtrl *ctrl);

    /// @brief Returns the number of currently attached chart controls.
    [[nodiscard]] std::size_t MemberCount() const noexcept { return m_members.size(); }

    /// @brief Enables or disables synchronized crosshair broadcasting across member panes.
    void SetSyncCrosshair(bool enabled) noexcept { m_sync_crosshair = enabled; }

    /// @brief Enables or disables synchronized horizontal X-axis zoom/pan across member panes.
    void SetSyncZoomX(bool enabled) noexcept { m_sync_zoom_x = enabled; }

    [[nodiscard]] bool IsSyncCrosshairEnabled() const noexcept { return m_sync_crosshair; }
    [[nodiscard]] bool IsSyncZoomXEnabled() const noexcept { return m_sync_zoom_x; }

    /// @brief Broadcasts a normalized horizontal crosshair position from `source` to peers.
    void BroadcastHoverX(const wxChartPlusCtrl *source, double norm_x, double data_x);

    /// @brief Clears transient hover crosshairs on all peer controls.
    void BroadcastHoverClear(const wxChartPlusCtrl *source);

    /// @brief Broadcasts a new horizontal X-axis zoom/pan range from `source` to peers.
    void BroadcastZoomX(const wxChartPlusCtrl *source, double min_x, double max_x);

    /// @brief Broadcasts a zoom reset from `source` to all peer controls.
    void BroadcastResetZoom(const wxChartPlusCtrl *source);

private:
    std::vector<wxChartPlusCtrl *> m_members;
    bool m_sync_crosshair{
        true,
    };
    bool m_sync_zoom_x{
        true,
    };
    bool m_is_broadcasting{
        false,
    };
};

}  // namespace chartplus::ui::wx
