// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ui/wx/wx_chart_ctrl.hpp
// Purpose:     Flagship DPI-aware wxWidgets chart control (wxChartPlusCtrl)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-25
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

/// @file wx_chart_ctrl.hpp
/// @ingroup ui_wx
/// @brief Flagship DPI-aware wxWidgets custom control (`wxChartPlusCtrl`) for all 33 ChartPlus
///        chart views, with built-in SVG/PDF/PNG export, printing, clipboard, XRC, and sync.
///
/// @details
/// `wxChartPlusCtrl` is the primary consumer widget of `libwxchartplus` (`CMake` target
/// `chartplus::wx`). It embeds any backend-agnostic `chartplus::kernel::IChartBase` kernel
/// into a native `wxControl` window using `WxRenderer` (Direct2D on Windows, CoreGraphics on
/// macOS, Cairo on Linux/Wayland).
///
/// ### Key Capabilities
/// - **Idiomatic wxWidgets Control:** Supports two-step `Create()`, RTTI
///   (`wxDECLARE_DYNAMIC_CLASS`), sizer-friendly `DoGetBestClientSize()`, XRC via
///   `wxChartPlusXmlHandler`, per-monitor `wxEVT_DPI_CHANGED`, and OS Light/Dark theme sync.
/// - **2-Layer Retained + Transient Overlay Compositor:** Keeps heavy chart geometry cached
///   in a HiDPI `wxBitmap` while drawing crosshairs, floating tooltips, and zoom rubber-bands
///   in an `O(1)` overlay pass on every mouse move.
/// - **Domain-Aware Interactions:** Automatically detects radial/stage charts (`ChartPie`,
///   `ChartRadar`, `ChartPolar`, `ChartSmith`, `ChartFunnel`, `ChartWindRose`, `ChartSunburst`,
///   `ChartSankey`, `ChartTreemap`, `ChartCalendarHeatmap`) vs. Cartesian 2D charts via
///   `HasCartesianAxes()`, with `Ctrl+Wheel` X-axis zoom, `Alt+Wheel` Y-axis zoom, keyboard
///   navigation, and multi-pane `WxChartSyncGroup` linking.
/// - **One-Call Export, Clipboard & Printing:** Built-in `ExportSvg()`, `ExportPdf()`,
///   `ExportPng()`, `ExportToFile()`, `ShowExportDialog()`, `CopyToClipboard()`, and
///   `CreatePrintout()` / `PrintChart()` with automatic full-Unicode `.ttf` font resolution.

#include "chartplus/export/export_types.hpp"
#include "chartplus/geometry/transform.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/render/frame_list.hpp"
#include "chartplus/ui/wx/wx_chart_event.hpp"
#include "chartplus/ui/wx/wx_chart_printout.hpp"
#include "chartplus/ui/wx/wx_renderer.hpp"
#include <wx/bitmap.h>
#include <wx/control.h>
#include <wx/event.h>
#include <wx/string.h>
#include <wx/validate.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace chartplus::ui::wx {

class WxChartSyncGroup;

/// @ingroup ui_wx
/// @brief Default wxWidgets control class name string for `wxChartPlusCtrl`.
inline constexpr const char *WX_CHARTPLUS_CTRL_NAME = "wxChartPlusCtrl";

/// @ingroup ui_wx
/// @brief Window style flags (`wxCP_*`) controlling default `wxChartPlusCtrl` behavior.
enum WxChartPlusStyle : unsigned long {
    wxCP_NONE = 0x0000UL,           ///< Minimal static chart display without interactive chrome.
    wxCP_CROSSHAIR = 0x0001UL,      ///< Enables cursor-tracking crosshair & tooltip readout.
    wxCP_DRAG_ZOOM = 0x0002UL,      ///< Enables left-button rubber-band rectangle zoom.
    wxCP_WHEEL_ZOOM = 0x0004UL,     ///< Enables mouse-wheel zoom (Ctrl=X, Alt=Y, plain=XY).
    wxCP_PAN = 0x0008UL,            ///< Enables Shift+Left-drag and Middle-drag panning.
    wxCP_LEGEND_TOGGLE = 0x0010UL,  ///< Enables clicking legend items to toggle series.
    wxCP_CONTEXT_MENU = 0x0020UL,   ///< Enables built-in right-click Export/Copy/Print menu.
    wxCP_KEYBOARD_SHORTCUTS = 0x0040UL,  ///< Enables Ctrl+C/S/P, +/-, arrows, Home, Esc keys.
    wxCP_AUTO_SYSTEM_THEME = 0x0080UL,   ///< Syncs Light/Dark chart theme with OS appearance.
    wxCP_DEFAULT_STYLE = wxCP_CROSSHAIR | wxCP_DRAG_ZOOM | wxCP_WHEEL_ZOOM | wxCP_PAN |
        wxCP_LEGEND_TOGGLE | wxCP_CONTEXT_MENU | wxCP_KEYBOARD_SHORTCUTS,
};

/// @ingroup ui_wx
/// @brief Selects how pointer zoom/pan gestures interpret the bound chart's coordinate space.
enum class InteractionDomainMode : std::uint8_t {
    AUTO = 0,          ///< Auto-detects radial/stage kernels vs. Cartesian 2D charts.
    CARTESIAN_2D = 1,  ///< Full 2D X/Y zoom, pan, and Cartesian crosshair projection.
    RADIAL_STAGE = 2,  ///< Locks axis zoom/pan for radial/stage charts (Pie, Radar, Polar, Smith,
                       ///< Funnel, WindRose, Sunburst, Sankey, Treemap, CalendarHeatmap).
};

/// @ingroup ui_wx
/// @brief Fine-grained feature flags and sensitivity parameters governing user input.
struct ChartInteractionConfig {
    bool m_enable_crosshair{
        true,
    };  ///< Enables cursor-tracking crosshair lines and readout tooltip.
    bool m_enable_drag_zoom{
        true,
    };  ///< Enables left-button rubber-band rectangle zoom in plot area.
    bool m_enable_wheel_zoom{
        true,
    };  ///< Enables cursor-anchored zoom in/out via mouse wheel.
    bool m_enable_pan{
        true,
    };  ///< Enables 2D panning via `Shift` + Left-drag or Middle-drag.
    bool m_enable_legend_toggle{
        true,
    };  ///< Enables hit-testing and click notifications on legend items.
    bool m_enable_context_menu{
        true,
    };  ///< Enables built-in right-click context menu (Reset, 2D/3D, Copy, Export, Print).
    bool m_enable_keyboard_shortcuts{
        true,
    };  ///< Enables keyboard navigation (`Esc`, `Home`, `+/-`, arrows, `Ctrl+C/S/P`).
    double m_wheel_zoom_factor{
        1.15,
    };  ///< Per-notch zoom multiplier (`> 1.0`; higher values zoom faster).
    InteractionDomainMode m_domain_mode{
        InteractionDomainMode::AUTO,
    };  ///< Cartesian vs. radial/stage interaction policy.
};

/// @ingroup ui_wx
/// @brief Flagship interactive, HiDPI wxWidgets custom control rendering any `IChartBase` kernel.
///
/// @details
/// Supports all 33 ChartPlus chart views with zero kernel coupling, two-step `Create()`,
/// XRC loading, retained-bitmap + transient-overlay compositing, vector printing, clipboard
/// snapshot copy, and one-call SVG/PDF/PNG export with automatic Unicode TrueType font discovery.
///
/// @par Thread Safety
/// All methods must be called from the main wxWidgets UI thread. Background worker threads
/// should push telemetry into lock-free queues (`ds::SpscQueue`) and invoke `RefreshChart()`
/// via `wxEvtHandler::CallAfter()`.
class wxChartPlusCtrl : public wxControl {
public:
    /// @brief Callback signature invoked when a user clicks a legend item in the chart header.
    using LegendToggleCallback = std::function<void(std::size_t series_idx)>;

    /// @brief Custom formatter signature for the hover crosshair tooltip readout string.
    using ReadoutFormatter =
        std::function<std::string(double data_x, double data_y, double norm_x, double norm_y)>;

    /// @brief Default constructor for two-step creation (`Create()`) and XRC / RTTI instantiation.
    wxChartPlusCtrl() = default;

    /// @brief Constructs and immediately creates a `wxChartPlusCtrl` child window.
    /// @param parent    Parent `wxWindow` container (must not be `nullptr`).
    /// @param win_id    Window identifier (`wxID_ANY` default).
    /// @param pos       Initial position in parent coordinates.
    /// @param size      Initial size in logical DIPs (`wxDefaultSize` uses
    /// `DoGetBestClientSize()`).
    /// @param style     Combination of `wxWindow` styles and `wxCP_*` flags (`wxCP_DEFAULT_STYLE`).
    /// @param validator Optional wxWidgets validator.
    /// @param name      Window name for diagnostics and XRC lookup.
    wxChartPlusCtrl(wxWindow *parent,
                    wxWindowID win_id = wxID_ANY,
                    const wxPoint &pos = wxDefaultPosition,
                    const wxSize &size = wxDefaultSize,
                    long style = static_cast<long>(wxCP_DEFAULT_STYLE),
                    const wxValidator &validator = wxDefaultValidator,
                    const wxString &name = wxASCII_STR(WX_CHARTPLUS_CTRL_NAME));

    /// @brief Destructor automatically detaching this control from any `WxChartSyncGroup`.
    ~wxChartPlusCtrl() override;

    wxChartPlusCtrl(const wxChartPlusCtrl &) = delete;
    wxChartPlusCtrl &operator=(const wxChartPlusCtrl &) = delete;
    wxChartPlusCtrl(wxChartPlusCtrl &&) = delete;
    wxChartPlusCtrl &operator=(wxChartPlusCtrl &&) = delete;

    /// @brief Two-step window creation method for subclassing, XRC handlers, and form builders.
    /// @return `true` if the native control window was successfully created.
    bool Create(wxWindow *parent,
                wxWindowID win_id = wxID_ANY,
                const wxPoint &pos = wxDefaultPosition,
                const wxSize &size = wxDefaultSize,
                long style = static_cast<long>(wxCP_DEFAULT_STYLE),
                const wxValidator &validator = wxDefaultValidator,
                const wxString &name = wxASCII_STR(WX_CHARTPLUS_CTRL_NAME));

    // -------------------------------------------------------------------------
    // Chart Binding & Appearance
    // -------------------------------------------------------------------------

    /// @brief Binds a non-owning chart kernel pointer to display in the control.
    void SetChart(kernel::IChartBase *chart);

    /// @brief Binds a shared-ownership chart kernel to display in the control (preferred).
    void SetChart(std::shared_ptr<kernel::IChartBase> chart);

    /// @brief Returns the currently attached chart kernel pointer (or `nullptr`).
    [[nodiscard]] kernel::IChartBase *GetChart() const noexcept { return m_chart; }

    /// @brief Returns the shared chart owner if attached via `SetChart(std::shared_ptr<...>)`.
    [[nodiscard]] std::shared_ptr<kernel::IChartBase> GetOwnedChart() const noexcept {
        return m_owned_chart;
    }

    /// @brief Toggles the bound chart between `DIM_2D` and `DIM_3D` projection and refreshes.
    void Toggle3D();

    /// @brief Enables or disables automatic Light/Dark theme synchronization with OS appearance.
    void SetAutoSystemTheme(bool enabled);

    /// @brief Returns `true` when automatic OS Light/Dark theme sync is active.
    [[nodiscard]] bool IsAutoSystemThemeEnabled() const noexcept { return m_auto_system_theme; }

    /// @brief Marks cached geometry and bitmap layers dirty and schedules an asynchronous repaint.
    void RefreshChart();

    // -------------------------------------------------------------------------
    // Zoom, Pan & Multi-Pane Synchronization
    // -------------------------------------------------------------------------

    /// @brief Sets the canonical unzoomed data domain used for interactive zoom and pan math.
    void SetInitialDataBounds(ZoomDomainBounds bounds);

    /// @brief Resets active zoom/pan overrides and resumes live trailing-edge auto-follow.
    void ResetZoom();

    /// @brief Indicates whether live trailing-edge auto-follow is paused for manual inspection.
    [[nodiscard]] bool IsLiveFollowPaused() const noexcept { return m_is_live_paused; }

    /// @brief Returns the currently active zoomed/panned domain, if any.
    [[nodiscard]] std::optional<ZoomDomainBounds> GetActiveZoomBounds() const noexcept {
        return m_active_bounds;
    }

    /// @brief Attaches this control to a `WxChartSyncGroup` (or `nullptr` to detach).
    void SetSyncGroup(WxChartSyncGroup *sync_group);

    /// @brief Returns the currently attached `WxChartSyncGroup` (or `nullptr`).
    [[nodiscard]] WxChartSyncGroup *GetSyncGroup() const noexcept { return m_sync_group; }

    // -------------------------------------------------------------------------
    // Rendering & Interaction Policies
    // -------------------------------------------------------------------------

    /// @brief Configures the runtime compositor/rasterizer selection policy.
    void SetRenderBackend(RenderBackend backend);

    /// @brief Configures retained bitmap caching vs. immediate direct rendering policy.
    void SetUiRenderMode(UiRenderMode mode);

    /// @brief Configures vector antialiasing and interpolation quality on `WxRenderer`.
    void SetAntialiasQuality(AntialiasQuality quality);

    /// @brief Updates interactive mouse, keyboard, and context-menu flags.
    void SetInteractionConfig(ChartInteractionConfig config) noexcept;

    /// @brief Registers a callback invoked synchronously when a legend item is clicked.
    void SetLegendToggleCallback(LegendToggleCallback callback);

    /// @brief Registers a custom formatter for hover crosshair tooltip readouts.
    void SetReadoutFormatter(ReadoutFormatter formatter);

    [[nodiscard]] RenderBackend GetRenderBackend() const noexcept { return m_render_backend; }
    [[nodiscard]] UiRenderMode GetUiRenderMode() const noexcept { return m_ui_render_mode; }
    [[nodiscard]] UiRenderMode GetEffectiveUiRenderMode() const noexcept;
    [[nodiscard]] const ChartInteractionConfig &GetInteractionConfig() const noexcept {
        return m_interaction_config;
    }

    /// @brief Resolves whether Cartesian 2D zoom/pan is active for the currently bound chart.
    [[nodiscard]] bool IsCartesianInteractionEnabled() const noexcept;

    /// @brief Indicates whether the interactive hover readout overlay is currently visible.
    [[nodiscard]] bool IsHoverOverlayActive() const noexcept { return m_hover_overlay.m_active; }

    // -------------------------------------------------------------------------
    // Export (SVG / PDF / PNG), Clipboard & Printing
    // -------------------------------------------------------------------------

    /// @brief Exports the current chart to an in-memory UTF-8 SVG document.
    [[nodiscard]] auto ExportSvg(const exporter::ExportOptions &options = {})
        -> std::expected<std::string, exporter::ExportError>;

    /// @brief Exports the current chart to an in-memory vector PDF 1.7 byte buffer.
    /// Automatically resolves a system Unicode `.ttf` font if `options.m_font == nullptr`.
    [[nodiscard]] auto ExportPdf(const exporter::ExportOptions &options = {})
        -> std::expected<std::vector<std::uint8_t>, exporter::ExportError>;

    /// @brief Exports the current chart to an in-memory anti-aliased RGBA8 PNG byte buffer.
    /// Automatically resolves a system Unicode `.ttf` font if `options.m_font == nullptr`.
    [[nodiscard]] auto ExportPng(const exporter::ExportOptions &options = {})
        -> std::expected<std::vector<std::uint8_t>, exporter::ExportError>;

    /// @brief Exports the current chart directly to a file in SVG, PDF, or PNG format.
    /// Posts `wxEVT_CHARTPLUS_EXPORT_COMPLETED` upon success.
    [[nodiscard]] auto ExportToFile(std::string_view file_path,
                                    exporter::ExportFormat format,
                                    const exporter::ExportOptions &options = {})
        -> std::expected<void, exporter::ExportError>;

    /// @brief Prompts the user to choose SVG, PDF, or PNG and opens a native `wxFileDialog`.
    /// @param dialog_parent Optional parent window for the modal file dialog (defaults to `this`).
    /// @return `true` if a file was exported successfully; `false` if canceled or failed.
    bool ShowExportDialog(wxWindow *dialog_parent = nullptr);

    /// @brief Opens a native `wxFileDialog` pre-selected for a specific export format
    /// (SVG, PDF, or PNG) while keeping all three format filters available.
    /// @param dialog_parent Optional parent window for the modal file dialog (defaults to `this`).
    /// @param initial_format Initial export format selected in the save dialog.
    /// @return `true` if a file was exported successfully; `false` if canceled or failed.
    bool ShowExportDialog(wxWindow *dialog_parent, exporter::ExportFormat initial_format);

    /// @brief Rasterizes a crisp HiDPI bitmap of the current chart and copies it to
    /// `wxTheClipboard`.
    /// @param scale HiDPI scale multiplier (default `2.0` for sharp slide/document pasting).
    /// @return `true` if the bitmap was placed onto the system clipboard.
    bool CopyToClipboard(double scale = 2.0);

    /// @brief Renders the current chart into an off-screen `wxBitmap` at the requested scale.
    [[nodiscard]] wxBitmap RenderToBitmap(double scale = 2.0);

    /// @brief Creates a `WxChartPrintout` suitable for `wxPrinter::Print()` or `wxPrintPreview`.
    /// @note Requires the chart to be bound via `SetChart(std::shared_ptr<...>)`.
    [[nodiscard]] std::unique_ptr<WxChartPrintout> CreatePrintout(
        const wxString &title = wxEmptyString, bool light_theme_for_print = true) const;

    /// @brief Invokes the native OS print dialog to print the current chart in vector quality.
    bool PrintChart(bool show_prompt = true);

protected:
    /// @brief Reports a sensible default DIP size (`480 x 320`) so wxWidgets sizers never collapse.
    [[nodiscard]] wxSize DoGetBestClientSize() const override;

private:
    friend class WxChartSyncGroup;

    enum class DragAction : std::uint8_t {
        NONE = 0,
        ZOOM_BOX = 1,
        PAN_VIEW = 2,
    };

    enum ContextMenuId : int {
        ID_CTX_RESET_ZOOM = wxID_HIGHEST + 4100,
        ID_CTX_TOGGLE_3D,
        ID_CTX_COPY_IMAGE,
        ID_CTX_EXPORT_SVG,
        ID_CTX_EXPORT_PDF,
        ID_CTX_EXPORT_PNG,
        ID_CTX_PRINT_CHART,
    };

    void BindEvents();
    void ApplyStyleFlags(long style) noexcept;
    void ApplySystemThemeIfEnabled();

    void OnPaint(wxPaintEvent &evt);
    void OnSize(wxSizeEvent &evt);
    void OnDpiChanged(wxDPIChangedEvent &evt);
    void OnSysColourChanged(wxSysColourChangedEvent &evt);
    void OnContextMenu(wxContextMenuEvent &evt);
    void OnMouseMove(wxMouseEvent &evt);
    void OnMouseLeftDown(wxMouseEvent &evt);
    void OnMouseLeftUp(wxMouseEvent &evt);
    void OnMouseLeftDClick(wxMouseEvent &evt);
    void OnMouseMiddleDown(wxMouseEvent &evt);
    void OnMouseMiddleUp(wxMouseEvent &evt);
    void OnMouseWheel(wxMouseEvent &evt);
    void OnMouseLeave(wxMouseEvent &evt);
    void OnMouseCaptureLost(wxMouseCaptureLostEvent &evt);
    void OnKeyDown(wxKeyEvent &evt);

    [[nodiscard]] geometry::Viewport BuildLogicalViewport() const noexcept;
    [[nodiscard]] geometry::RectBounds ComputeEffectivePlotRect(
        const geometry::Viewport &base_viewport) const noexcept;
    [[nodiscard]] bool RebuildFrameIfNeeded(const geometry::Viewport &viewport);
    [[nodiscard]] exporter::ExportOptions PrepareExportOptions(
        const exporter::ExportOptions &options) const;

    void RefreshRetainedBitmapIfNeeded(const geometry::Viewport &viewport, double content_scale);
    void RenderRetainedPath(wxDC &target_dc, const geometry::Viewport &viewport);
    void RenderImmediatePath(wxDC &target_dc, const geometry::Viewport &viewport);
    void DrawSelectionBoxOverlay(wxGraphicsContext &graphics_ctx) const;
    void DrawHoverOverlay(wxGraphicsContext &graphics_ctx,
                          const geometry::Viewport &viewport) const;

    void UpdateHoverAtCursor(const geometry::ScreenPoint &cursor_pt);
    void HandleLegendClick(const geometry::ScreenPoint &click_pt);
    void EmitPointClickEvent(const geometry::ScreenPoint &click_pt);
    void ApplyZoomRect(const geometry::ScreenPoint &start_pt,
                       const geometry::ScreenPoint &end_pt,
                       const geometry::RectBounds &plot_rect);
    void ApplyPanDelta(double delta_px_x, double delta_px_y, const geometry::RectBounds &plot_rect);
    void ApplyWheelZoom(const geometry::ScreenPoint &cursor_pt,
                        double zoom_scale_x,
                        double zoom_scale_y,
                        const geometry::RectBounds &plot_rect);
    void SyncZoomBoundsToChartConfig();
    void RestoreSavedAxisConfig();
    void ReleaseMouseCaptureIfHeld() noexcept;
    void PostZoomChangedEvents(bool zoom_active);

    // Sync group internal hooks (called only by WxChartSyncGroup)
    void AssignSyncGroupPointer(WxChartSyncGroup *group) noexcept { m_sync_group = group; }
    void ClearSyncGroupPointer(const WxChartSyncGroup *group) noexcept {
        if (m_sync_group == group) {
            m_sync_group = nullptr;
        }
    }
    void ApplySyncedHoverX(double norm_x, double data_x);
    void ClearSyncedHover();
    void ApplySyncedZoomX(double min_x, double max_x);
    void ApplySyncedResetZoom();

    std::shared_ptr<kernel::IChartBase> m_owned_chart;
    kernel::IChartBase *m_chart{
        nullptr,
    };

    WxRenderer m_renderer;
    render::FrameList m_frame_list{
        geometry::Viewport::Create(800.0, 600.0).value(),
    };
    wxBitmap m_retained_bitmap{};

    RenderBackend m_render_backend{
        RenderBackend::AUTO,
    };
    UiRenderMode m_ui_render_mode{
        UiRenderMode::AUTO,
    };
    ChartInteractionConfig m_interaction_config{};
    bool m_auto_system_theme{
        false,
    };
    WxChartSyncGroup *m_sync_group{
        nullptr,
    };

    LegendToggleCallback m_legend_toggle_callback;
    ReadoutFormatter m_readout_formatter;
    kernel::HoverOverlay m_hover_overlay{};

    std::optional<ZoomDomainBounds> m_initial_bounds;
    std::optional<ZoomDomainBounds> m_active_bounds;
    kernel::AxisScaleConfig m_saved_x_axis_config{};
    kernel::AxisScaleConfig m_saved_y_axis_config{};
    bool m_has_saved_axis_config{
        false,
    };
    bool m_is_live_paused{
        false,
    };

    DragAction m_drag_action{
        DragAction::NONE,
    };
    geometry::ScreenPoint m_drag_start_pt{};
    geometry::ScreenPoint m_drag_current_pt{};
    ZoomDomainBounds m_pan_start_bounds{};

    std::chrono::steady_clock::time_point m_last_refresh_tp{
        std::chrono::steady_clock::now(),
    };
    double m_smoothed_refresh_hz{
        0.0,
    };
    bool m_is_frame_dirty{
        true,
    };
    bool m_is_bitmap_dirty{
        true,
    };

    wxDECLARE_DYNAMIC_CLASS(wxChartPlusCtrl);
};

/// @ingroup ui_wx
/// @brief Backward-compatibility alias for `wxChartPlusCtrl`.
using WxChartCtrl = wxChartPlusCtrl;

}  // namespace chartplus::ui::wx
