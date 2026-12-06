// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ui/wx/wx_chart_event.hpp
// Purpose:     Typed vetoable wxNotifyEvent subclass for wxChartPlusCtrl
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

/// @file wx_chart_event.hpp
/// @ingroup ui_wx
/// @brief Typed, vetoable `wxNotifyEvent` events emitted by `wxChartPlusCtrl`.
///
/// @details
/// Provides idiomatic wxWidgets event types (`wxEVT_CHARTPLUS_*`) carrying typed chart
/// interaction metadata (series index, data-space coordinates, active zoom bounds, and
/// completed export path/format). Because `wxChartPlusEvent` inherits from `wxNotifyEvent`,
/// application handlers may call `evt.Veto()` on cancelable actions such as legend toggles
/// or zoom transitions.

#include "chartplus/export/export_types.hpp"
#include <wx/event.h>
#include <wx/string.h>

#include <cstddef>
#include <optional>

namespace chartplus::ui::wx {

/// @ingroup ui_wx
/// @brief Explicit 2D data-space axis domain used by `wxChartPlusCtrl` for zoom and pan tracking.
///
/// @details
/// Represents axis-aligned bounds in primary data units (as opposed to logical screen pixels).
/// Passed to `wxChartPlusCtrl::SetInitialDataBounds()` and carried by `wxChartPlusEvent`.
///
/// @warning Ensure `m_min_x < m_max_x` and `m_min_y < m_max_y` (and strictly positive bounds
///          when the corresponding axis uses `kernel::ScaleType::LOGARITHMIC`).
struct ZoomDomainBounds {
    double m_min_x{
        0.0,
    };  ///< Lower horizontal domain bound in primary X-axis data units.
    double m_max_x{
        1.0,
    };  ///< Upper horizontal domain bound in primary X-axis data units.
    double m_min_y{
        0.0,
    };  ///< Lower vertical domain bound in primary Y-axis data units.
    double m_max_y{
        1.0,
    };  ///< Upper vertical domain bound in primary Y-axis data units.
};

/// @ingroup ui_wx
/// @brief Typed `wxNotifyEvent` posted by `wxChartPlusCtrl` for user interactions and exports.
///
/// @par Example: Subscribing to Legend Clicks and Export Completion
/// @code{.cpp}
/// ctrl->Bind(wxEVT_CHARTPLUS_LEGEND_CLICKED, [&](wxChartPlusEvent &evt) {
///     const std::size_t idx = evt.GetSeriesIndex();
///     line_chart->SetSeriesVisible(idx, !line_chart->IsSeriesVisible(idx));
///     ctrl->RefreshChart();
/// });
///
/// ctrl->Bind(wxEVT_CHARTPLUS_EXPORT_COMPLETED, [](wxChartPlusEvent &evt) {
///     wxLogMessage("Exported chart to %s", evt.GetFilePath());
/// });
/// @endcode
class wxChartPlusEvent : public wxNotifyEvent {
public:
    /// @brief Constructs a `wxChartPlusEvent` with optional event type and window ID.
    explicit wxChartPlusEvent(wxEventType event_type = wxEVT_NULL, int win_id = 0);

    /// @brief Copy constructor required by wxWidgets event cloning (`Clone()`).
    wxChartPlusEvent(const wxChartPlusEvent &other) = default;

    /// @brief Default virtual destructor.
    ~wxChartPlusEvent() override = default;

    /// @brief Clones this event onto the heap for queued `wxEvtHandler::QueueEvent()` dispatch.
    [[nodiscard]] wxEvent *Clone() const override;

    /// @brief Sets the zero-based series index associated with this event.
    void SetSeriesIndex(std::size_t series_idx) noexcept { m_series_idx = series_idx; }

    /// @brief Returns the zero-based series index (for legend clicks or point events).
    [[nodiscard]] std::size_t GetSeriesIndex() const noexcept { return m_series_idx; }

    /// @brief Sets the projected primary data-space X/Y coordinates at the cursor.
    void SetDataPoint(double data_x, double data_y) noexcept {
        m_data_x = data_x;
        m_data_y = data_y;
    }

    /// @brief Returns the projected data-space X coordinate.
    [[nodiscard]] double GetDataX() const noexcept { return m_data_x; }

    /// @brief Returns the projected data-space Y coordinate.
    [[nodiscard]] double GetDataY() const noexcept { return m_data_y; }

    /// @brief Sets the normalized `[0.0, 1.0]` plot-area cursor coordinates.
    void SetNormalizedPoint(double norm_x, double norm_y) noexcept {
        m_norm_x = norm_x;
        m_norm_y = norm_y;
    }

    /// @brief Returns the normalized `[0.0, 1.0]` horizontal plot coordinate.
    [[nodiscard]] double GetNormalizedX() const noexcept { return m_norm_x; }

    /// @brief Returns the normalized `[0.0, 1.0]` vertical plot coordinate.
    [[nodiscard]] double GetNormalizedY() const noexcept { return m_norm_y; }

    /// @brief Sets whether a custom zoom/pan domain is currently active.
    void SetZoomActive(bool zoom_active) noexcept { m_zoom_active = zoom_active; }

    /// @brief Returns `true` when zoomed/panned, or `false` after `ResetZoom()`.
    [[nodiscard]] bool IsZoomActive() const noexcept { return m_zoom_active; }

    /// @brief Attaches the active data-space zoom domain bounds.
    void SetZoomBounds(std::optional<ZoomDomainBounds> bounds) noexcept { m_zoom_bounds = bounds; }

    /// @brief Returns the active zoom bounds, if any.
    [[nodiscard]] std::optional<ZoomDomainBounds> GetZoomBounds() const noexcept {
        return m_zoom_bounds;
    }

    /// @brief Sets the output format for `wxEVT_CHARTPLUS_EXPORT_COMPLETED`.
    void SetExportFormat(exporter::ExportFormat format) noexcept { m_export_format = format; }

    /// @brief Returns the export format for `wxEVT_CHARTPLUS_EXPORT_COMPLETED`.
    [[nodiscard]] exporter::ExportFormat GetExportFormat() const noexcept {
        return m_export_format;
    }

    /// @brief Sets the destination file path for `wxEVT_CHARTPLUS_EXPORT_COMPLETED`.
    void SetFilePath(const wxString &file_path) { m_file_path = file_path; }

    /// @brief Returns the destination file path for `wxEVT_CHARTPLUS_EXPORT_COMPLETED`.
    [[nodiscard]] const wxString &GetFilePath() const noexcept { return m_file_path; }

private:
    std::size_t m_series_idx{
        0U,
    };
    double m_data_x{
        0.0,
    };
    double m_data_y{
        0.0,
    };
    double m_norm_x{
        0.0,
    };
    double m_norm_y{
        0.0,
    };
    bool m_zoom_active{
        false,
    };
    std::optional<ZoomDomainBounds> m_zoom_bounds;
    exporter::ExportFormat m_export_format{
        exporter::ExportFormat::PNG,
    };
    wxString m_file_path;
};

/// @ingroup ui_wx
/// @brief Posted when a user clicks a series item in the chart legend (vetoable).
wxDECLARE_EVENT(wxEVT_CHARTPLUS_LEGEND_CLICKED, wxChartPlusEvent);

/// @ingroup ui_wx
/// @brief Posted when the active zoom or pan domain changes or resets (vetoable).
wxDECLARE_EVENT(wxEVT_CHARTPLUS_ZOOM_CHANGED, wxChartPlusEvent);

/// @ingroup ui_wx
/// @brief Posted as the pointer moves inside the plot area with projected data coordinates.
wxDECLARE_EVENT(wxEVT_CHARTPLUS_POINT_HOVERED, wxChartPlusEvent);

/// @ingroup ui_wx
/// @brief Posted when the user clicks (without dragging) inside the plot area.
wxDECLARE_EVENT(wxEVT_CHARTPLUS_POINT_CLICKED, wxChartPlusEvent);

/// @ingroup ui_wx
/// @brief Posted after `wxChartPlusCtrl::ExportToFile()` or `ShowExportDialog()` succeeds.
wxDECLARE_EVENT(wxEVT_CHARTPLUS_EXPORT_COMPLETED, wxChartPlusEvent);

/// @ingroup ui_wx
/// @brief Legacy `wxCommandEvent` posted on legend toggle (kept for backward compatibility).
wxDECLARE_EVENT(EVT_CHARTPLUS_LEGEND_TOGGLED, wxCommandEvent);

/// @ingroup ui_wx
/// @brief Legacy `wxCommandEvent` posted on zoom change (kept for backward compatibility).
wxDECLARE_EVENT(EVT_CHARTPLUS_ZOOM_CHANGED, wxCommandEvent);

}  // namespace chartplus::ui::wx
