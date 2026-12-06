// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ui/wx/wx_chart_ctrl.hpp
// Purpose:     Interactive DPI-aware wxWidgets 3.3 chart control widget
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-25
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

/// @file wx_chart_ctrl.hpp
/// @brief Embeddable, DPI-aware wxWidgets 3.3 custom control for rendering Chartplus kernels.
///
/// @details
/// `wx_chart_ctrl.hpp` is the primary consumer entry point for the `wxChartPlus` UI library
/// (`CMake` target `chartplus::wx`). It bridges any backend-agnostic chart kernel implementing
/// `chartplus::kernel::IChartBase` (e.g., `ChartLine`, `ChartScatter`, `ChartColumnGraph`,
/// `ChartBarGraph`, `ChartCombo`, `ChartCandlestick`, `ChartPie`, `ChartHeatmap`,
/// `ChartHistogram`) to a native wxWidgets `wxControl` window via `WxRenderer`.
///
/// ### Architectural Highlights
/// - **Zero Kernel Coupling:** Chart kernels emit platform-neutral primitives into
///   `chartplus::render::FrameList`. `WxChartCtrl` owns the `FrameList` and replays it onto
///   a `wxGraphicsContext` (Direct2D on Windows, CoreGraphics on macOS, Cairo on Linux/Wayland).
/// - **Adaptive Rendering Pipeline:** Supports both off-screen `wxBitmap` caching
///   (`UiRenderMode::RETAINED`) for instantaneous crosshair/rubber-band overlays on static plots,
///   and direct frame replay (`UiRenderMode::IMMEDIATE`) when `RefreshChart()` is driven at
///   high telemetry frequencies (`>= 30 Hz`) under `UiRenderMode::AUTO`.
/// - **Static & Live Streaming Workflows:** Seamlessly supports full-dataset static plots
///   (`ChartScaleMode::STATIC_FIT`) as well as real-time sliding-window streams
///   (`ChartScaleMode::LIVE_SLIDING`) with automatic pause-on-inspect when the user zooms or
///   pans backward into historical samples.
///
/// @par CMake Integration
/// @code{.cmake}
/// find_package(wxChartPlus REQUIRED)
/// target_link_libraries(my_wx_app PRIVATE chartplus::wx)
/// @endcode
///
/// @par Quickstart: Embedding a Static Chart in a wxPanel / wxFrame
/// @code{.cpp}
/// #include "chartplus/kernel/chart_line.hpp"
/// #include "chartplus/ui/wx/wx_chart_ctrl.hpp"
///
/// #include <wx/sizer.h>
/// #include <memory>
/// #include <vector>
///
/// void SetupChartPanel(wxWindow *parent) {
///     using namespace chartplus;
///
///     // 1. Configure and populate any IChartBase kernel.
///     kernel::ChartConfig cfg{};
///     cfg.m_title = "Sensor Voltage vs. Time";
///     cfg.m_x_axis_title = "Time (s)";
///     cfg.m_y_axis_title = "Amplitude (V)";
///     cfg.m_theme_preset = kernel::ThemePreset::MIDNIGHT_PRO;
///
///     auto line_chart = std::make_shared<kernel::ChartLine>(cfg);
///     std::vector<ds::DataPoint2D> samples = {
///         {0.0, 1.2}, {1.0, 2.8}, {2.0, 2.1}, {3.0, 4.5}, {4.0, 3.9}
///     };
///     (void)line_chart->AddSeries({.m_name = "Channel A"}, samples);
///
///     // 2. Instantiate WxChartCtrl and bind the shared chart kernel.
///     auto *chart_ctrl = new ui::wx::WxChartCtrl(parent, wxID_ANY);
///     chart_ctrl->SetChart(line_chart);
///
///     // 3. Optional: subscribe to interactive legend or zoom notifications.
///     chart_ctrl->Bind(ui::wx::EVT_CHARTPLUS_LEGEND_TOGGLED, [](wxCommandEvent &evt) {
///         const int series_index = evt.GetInt();
///         wxLogMessage("Toggled series #%d", series_index);
///     });
///
///     auto *sizer = new wxBoxSizer(wxVERTICAL);
///     sizer->Add(chart_ctrl, 1, wxEXPAND | wxALL, 8);
///     parent->SetSizer(sizer);
/// }
/// @endcode
///
/// @par Quickstart: Live Streaming Telemetry with Pause-on-Inspect
/// @code{.cpp}
/// // Configure the kernel for trailing-window live streaming:
/// chartplus::kernel::ChartConfig live_cfg{};
/// live_cfg.m_scale_mode = chartplus::kernel::ChartScaleMode::LIVE_SLIDING;
/// live_cfg.m_live_stream_config.m_window_duration = 30.0;  // 30-second sliding X window
///
/// auto live_chart = std::make_shared<chartplus::kernel::ChartLine>(live_cfg);
/// chart_ctrl->SetChart(live_chart);
///
/// // On each UI timer tick (or wxEvtHandler::CallAfter from a worker thread):
/// (void)live_chart->PushLiveSample(0U, {elapsed_sec, latest_value});
/// chart_ctrl->RefreshChart();  // Auto-follows live edge unless user zoomed/panned
/// @endcode

#include "chartplus/geometry/transform.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/render/frame_list.hpp"
#include "chartplus/ui/wx/wx_renderer.hpp"
#include <wx/bitmap.h>
#include <wx/control.h>
#include <wx/event.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace chartplus::ui::wx {

/// @brief Command event posted when a user clicks a series swatch/label in the chart legend.
///
/// @details
/// Fired during left-mouse release over a legend item hit-box whenever
/// `ChartInteractionConfig::m_enable_legend_toggle` is `true`.
/// - `event.GetInt()` contains the zero-based `std::size_t` series index cast to `int`.
/// - `event.GetEventObject()` points to the originating `WxChartCtrl` instance.
///
/// @note Because `IChartBase` exposes a uniform series-agnostic interface, `WxChartCtrl` does
///       not mutate series visibility directly; handle either this event or
///       `SetLegendToggleCallback()` to toggle visibility on your concrete kernel (for example,
///       `ChartLine::SetSeriesVisible()`) and then call `RefreshChart()`.
/// @see WxChartCtrl::SetLegendToggleCallback
wxDECLARE_EVENT(EVT_CHARTPLUS_LEGEND_TOGGLED, wxCommandEvent);

/// @brief Command event posted whenever the active zoom or pan domain changes.
///
/// @details
/// Emitted after rubber-band drag-zoom completion, mouse-wheel zoom steps, drag-pan gestures,
/// and `ResetZoom()` calls (via double-click, `Esc`, or programmatic invocation).
/// - `event.GetInt()` is `1` when a custom zoom/pan domain is active, or `0` when the control
///   has been reset to its unzoomed domain (`ResetZoom()`).
/// - `event.GetEventObject()` points to the originating `WxChartCtrl` instance.
/// @see WxChartCtrl::ResetZoom, WxChartCtrl::IsLiveFollowPaused
wxDECLARE_EVENT(EVT_CHARTPLUS_ZOOM_CHANGED, wxCommandEvent);

/// @brief Explicit 2D data-space axis domain used by `WxChartCtrl` for zoom and pan tracking.
///
/// @details
/// Represents axis-aligned bounds in data units (as opposed to logical screen pixels).
/// Passed to `WxChartCtrl::SetInitialDataBounds()` to anchor unzoomed reset limits when
/// automatic bounds inference from the chart kernel is insufficient or overridden.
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

/// @brief Feature flags and sensitivity parameters governing `WxChartCtrl` user input.
///
/// @details
/// Pass an instance to `WxChartCtrl::SetInteractionConfig()` to selectively enable or lock
/// down mouse and keyboard gestures (for example, disabling zoom/pan on fixed sparklines
/// while retaining hover crosshairs).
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
    double m_wheel_zoom_factor{
        1.15,
    };  ///< Per-notch zoom multiplier (`> 1.0`; higher values zoom faster).
};

/// @brief Interactive, high-DPI wxWidgets 3.3 custom control rendering any `IChartBase` kernel.
///
/// @details
/// `WxChartCtrl` encapsulates frame generation (`kernel::IChartBase::BuildFrame`), off-screen
/// retained bitmap caching, hardware/software `wxGraphicsContext` dispatch (`WxRenderer`),
/// and full pointer/keyboard interaction behind a standard `wxControl` interface.
///
/// ### Supported Built-In User Interactions
/// | Gesture | Action | Config Gate |
/// | :--- | :--- | :--- |
/// | **Mouse Hover** | Updates crosshair lines and formatted coordinate tooltip |
/// `m_enable_crosshair` | | **Left-Drag** | Draws rubber-band selection box and zooms into region |
/// `m_enable_drag_zoom` | | **`Shift` + Left-Drag** | Pans the data viewport smoothly across X and
/// Y | `m_enable_pan` | | **Middle-Button Drag** | Pans the data viewport smoothly across X and Y |
/// `m_enable_pan` | | **Mouse Wheel** | Zooms in/out anchored at the cursor's data coordinate |
/// `m_enable_wheel_zoom` | | **Left Double-Click** | Resets zoom/pan and resumes live trailing-edge
/// follow | `m_enable_drag_zoom` / `m_enable_wheel_zoom` / `m_enable_pan` | | **`Esc` Key** |
/// Cancels an active drag gesture, or resets zoom if idle | Always active | | **Legend Item Click**
/// | Invokes `LegendToggleCallback` and posts `EVT_CHARTPLUS_LEGEND_TOGGLED` |
/// `m_enable_legend_toggle` |
///
/// ### Ownership & Threading Contract
/// - **Kernel Ownership:** Call `SetChart(std::shared_ptr<kernel::IChartBase>)` for shared
///   lifetime management, or `SetChart(kernel::IChartBase*)` when an external controller owns
///   the kernel. In non-owning mode, the caller must keep the kernel alive while attached.
/// - **UI Thread Affinity:** Like all `wxWindow` subclasses, all methods on `WxChartCtrl` must
///   be invoked exclusively from the main wxWidgets UI thread. Background acquisition threads
///   should push samples into thread-safe buffers and schedule `RefreshChart()` via
///   `wxEvtHandler::CallAfter()`.
///
/// ### Live Streaming & Pause-on-Inspect
/// When the bound kernel operates in `kernel::ChartScaleMode::LIVE_SLIDING`, `WxChartCtrl`
/// automatically tracks the trailing edge as new samples arrive. Performing any manual zoom or
/// pan transitions `IsLiveFollowPaused()` to `true` so historical anomalies remain locked in
/// view; double-clicking, pressing `Esc`, or calling `ResetZoom()` clears the manual override
/// and snaps back to the live stream.
class WxChartCtrl : public wxControl {
public:
    /// @brief Callback signature invoked when a user clicks a legend item in the chart header.
    /// @param series_idx Zero-based index of the clicked series within
    /// `IChartBase::GetLegendEntries()`.
    using LegendToggleCallback = std::function<void(std::size_t series_idx)>;

    /// @brief Custom formatter signature for the hover crosshair tooltip readout string.
    /// @param data_x Cursor X position projected into primary data-space coordinates.
    /// @param data_y Cursor Y position projected into primary data-space coordinates.
    /// @param norm_x Normalized horizontal cursor position within the plot area (`[0.0, 1.0]`).
    /// @param norm_y Normalized vertical cursor position within the plot area (`[0.0, 1.0]`).
    /// @return UTF-8 string rendered inside the floating crosshair readout badge.
    using ReadoutFormatter =
        std::function<std::string(double data_x, double data_y, double norm_x, double norm_y)>;

    /// @brief Constructs and initializes an interactive `WxChartCtrl` widget.
    ///
    /// @details
    /// Configures `wxBG_STYLE_PAINT` for flicker-free double-buffered rendering, binds all
    /// paint, resize, mouse, and keyboard handlers, and initializes `RenderBackend::AUTO` and
    /// `UiRenderMode::AUTO`.
    ///
    /// @param parent Parent `wxWindow` container (must not be `nullptr`).
    /// @param win_id Window identifier (defaults to `wxID_ANY`).
    /// @param pos Initial widget position in parent coordinates.
    /// @param size Initial widget size in logical DIPs (`wxDefaultSize` lets sizers manage layout).
    /// @param style Window style flags (defaults to `wxBORDER_NONE`).
    WxChartCtrl(wxWindow *parent,
                wxWindowID win_id = wxID_ANY,
                const wxPoint &pos = wxDefaultPosition,
                const wxSize &size = wxDefaultSize,
                long style = wxBORDER_NONE);

    /// @brief Default virtual destructor.
    ~WxChartCtrl() override = default;

    WxChartCtrl(const WxChartCtrl &) = delete;
    WxChartCtrl &operator=(const WxChartCtrl &) = delete;
    WxChartCtrl(WxChartCtrl &&) = delete;
    WxChartCtrl &operator=(WxChartCtrl &&) = delete;

    /// @brief Binds a non-owning chart kernel pointer to display in the control.
    ///
    /// @details
    /// Releases any previously held `std::shared_ptr` chart reference, resets active zoom/pan
    /// overrides and live-pause state, marks the cached `FrameList` and retained bitmap dirty,
    /// and schedules an asynchronous repaint.
    ///
    /// @param chart Pointer to a concrete `kernel::IChartBase` instance, or `nullptr` to clear
    ///              the control. The caller retains ownership and must ensure `chart` outlives
    ///              its attachment to this control.
    /// @see SetChart(std::shared_ptr<kernel::IChartBase>), GetChart()
    void SetChart(kernel::IChartBase *chart);

    /// @brief Binds a shared-ownership chart kernel to display in the control.
    ///
    /// @details
    /// Preferred overload when the UI widget should safely extend the lifetime of the chart
    /// kernel across asynchronous paint events. Resets active zoom/pan overrides and schedules
    /// a repaint.
    ///
    /// @param chart Shared pointer to a concrete `kernel::IChartBase` instance (may be empty).
    /// @see SetChart(kernel::IChartBase *), GetChart()
    void SetChart(std::shared_ptr<kernel::IChartBase> chart);

    /// @brief Returns the currently attached chart kernel pointer.
    /// @return Raw non-owning pointer to the active `kernel::IChartBase`, or `nullptr` if none
    ///         is currently bound.
    [[nodiscard]] kernel::IChartBase *GetChart() const noexcept { return m_chart; }

    /// @brief Sets the baseline unzoomed data domain used for interactive zoom and pan math.
    ///
    /// @details
    /// By default, `WxChartCtrl` derives unzoomed bounds dynamically from the bound chart's
    /// axis configuration or visible data envelope. Call this method when your application wants
    /// `ResetZoom()` and pan clamping to target an explicit canonical domain.
    ///
    /// @param bounds Canonical unzoomed X/Y domain bounds in data units.
    /// @see ResetZoom()
    void SetInitialDataBounds(ZoomDomainBounds bounds);

    /// @brief Resets active zoom/pan overrides and resumes live trailing-edge auto-follow.
    ///
    /// @details
    /// Restores the chart kernel's pre-zoom `AxisScaleConfig` settings, clears `m_active_bounds`,
    /// sets `IsLiveFollowPaused()` back to `false`, posts `EVT_CHARTPLUS_ZOOM_CHANGED` with
    /// `GetInt() == 0`, and triggers an immediate frame rebuild and repaint.
    ///
    /// @post `IsLiveFollowPaused() == false`.
    /// @see IsLiveFollowPaused(), SetInitialDataBounds()
    void ResetZoom();

    /// @brief Indicates whether live trailing-edge auto-follow is paused for manual inspection.
    ///
    /// @details
    /// In `kernel::ChartScaleMode::LIVE_SLIDING`, zooming or panning sets this flag to `true`
    /// so incoming samples do not shift the user's inspection window. Calling `ResetZoom()`
    /// (or double-clicking / pressing `Esc`) resets it to `false`.
    ///
    /// @return `true` if the user is inspecting a manually zoomed/panned historical region;
    ///         `false` if the control is unzoomed or actively following live updates.
    [[nodiscard]] bool IsLiveFollowPaused() const noexcept { return m_is_live_paused; }

    /// @brief Configures the runtime compositor/rasterizer selection policy.
    ///
    /// @param backend Desired `RenderBackend` policy (`AUTO`, `HARDWARE_ACCEL`, or
    ///                `CPU_SOFTWARE`). Invalidates the off-screen bitmap cache and repaints.
    /// @see GetRenderBackend()
    void SetRenderBackend(RenderBackend backend);

    /// @brief Configures retained bitmap caching vs. immediate direct rendering policy.
    ///
    /// @details
    /// - `UiRenderMode::RETAINED` caches the rendered chart layer in an off-screen `wxBitmap`
    ///   so mouse-move crosshairs and rubber-band zoom boxes repaint at full frame rate without
    ///   re-rasterizing dense geometry.
    /// - `UiRenderMode::IMMEDIATE` replays `FrameList` directly on every paint cycle, avoiding
    ///   off-screen bitmap allocation overhead during continuous high-frequency streaming.
    /// - `UiRenderMode::AUTO` (default) switches dynamically based on measured `RefreshChart()`
    ///   cadence (`>= 30 Hz` promotes to `IMMEDIATE`).
    ///
    /// @param mode Desired `UiRenderMode` policy.
    /// @see GetUiRenderMode(), GetEffectiveUiRenderMode()
    void SetUiRenderMode(UiRenderMode mode);

    /// @brief Configures vector antialiasing and interpolation quality on `WxRenderer`.
    ///
    /// @param quality `AntialiasQuality::HIGH_QUALITY` for crisp sub-pixel desktop rendering,
    ///                or `AntialiasQuality::FAST_DRAFT` for ultra-high-frequency telemetry bursts.
    void SetAntialiasQuality(AntialiasQuality quality);

    /// @brief Updates interactive mouse and keyboard navigation flags.
    ///
    /// @details
    /// If `config.m_enable_crosshair` is disabled while a crosshair overlay is currently visible,
    /// the active hover overlay is cleared and the chart is refreshed immediately.
    ///
    /// @param config Updated `ChartInteractionConfig` structure.
    /// @see GetInteractionConfig()
    void SetInteractionConfig(ChartInteractionConfig config) noexcept;

    /// @brief Registers a callback invoked when the user clicks a legend item in the header.
    ///
    /// @details
    /// Invoked synchronously right before `EVT_CHARTPLUS_LEGEND_TOGGLED` is posted. Passing an
    /// empty `std::function{}` clears any previously registered callback.
    ///
    /// @param callback Callable receiving the zero-based `std::size_t` series index.
    /// @see EVT_CHARTPLUS_LEGEND_TOGGLED
    void SetLegendToggleCallback(LegendToggleCallback callback);

    /// @brief Registers a custom formatter for hover crosshair tooltip readouts.
    ///
    /// @details
    /// When unset, `WxChartCtrl` formats coordinates automatically using compact precision
    /// (`"X: <val>  Y: <val>"`). Provide a custom formatter to attach physical units,
    /// timestamps, or domain-specific labels.
    ///
    /// @par Example
    /// @code{.cpp}
    /// chart_ctrl->SetReadoutFormatter([](double x, double y, double, double) {
    ///     return std::format("t = {:.2f} s | P = {:.1f} kPa", x, y);
    /// });
    /// @endcode
    ///
    /// @param formatter Callable returning the formatted UTF-8 tooltip string.
    void SetReadoutFormatter(ReadoutFormatter formatter);

    /// @brief Marks cached geometry and bitmap layers dirty and schedules an asynchronous repaint.
    ///
    /// @details
    /// Call this method on the UI thread whenever the underlying `IChartBase` kernel's data,
    /// series visibility, theme, or configuration has been modified. Also updates the internal
    /// exponential moving average refresh-rate estimator used by `UiRenderMode::AUTO`.
    ///
    /// @note Must be called from the main wxWidgets UI thread.
    void RefreshChart();

    /// @brief Returns the configured `RenderBackend` policy.
    /// @return Active `RenderBackend` setting (`AUTO`, `HARDWARE_ACCEL`, or `CPU_SOFTWARE`).
    [[nodiscard]] RenderBackend GetRenderBackend() const noexcept { return m_render_backend; }

    /// @brief Returns the configured `UiRenderMode` policy.
    /// @return Active `UiRenderMode` setting (`AUTO`, `RETAINED`, or `IMMEDIATE`).
    [[nodiscard]] UiRenderMode GetUiRenderMode() const noexcept { return m_ui_render_mode; }

    /// @brief Resolves the concrete `UiRenderMode` currently in effect.
    ///
    /// @details
    /// If `GetUiRenderMode()` is `UiRenderMode::AUTO`, returns `UiRenderMode::IMMEDIATE` when
    /// the smoothed `RefreshChart()` cadence is `>= 30.0 Hz` and no drag gesture is active;
    /// otherwise returns `UiRenderMode::RETAINED`.
    ///
    /// @return Either `UiRenderMode::RETAINED` or `UiRenderMode::IMMEDIATE` (never `AUTO`).
    [[nodiscard]] UiRenderMode GetEffectiveUiRenderMode() const noexcept;

    /// @brief Returns a read-only reference to the active `ChartInteractionConfig`.
    /// @return Current mouse and keyboard interaction settings.
    [[nodiscard]] const ChartInteractionConfig &GetInteractionConfig() const noexcept {
        return m_interaction_config;
    }

private:
    /// @brief Active pointer drag gesture state machine.
    enum class DragAction : std::uint8_t {
        NONE = 0,      ///< No mouse drag gesture in progress.
        ZOOM_BOX = 1,  ///< Left-button rubber-band rectangle zoom selection in progress.
        PAN_VIEW = 2,  ///< `Shift` + Left-drag or Middle-button viewport pan in progress.
    };

    /// @brief Connects all wxWidgets paint, resize, mouse, and key event handlers.
    void BindEvents();

    /// @brief Handles `wxEVT_PAINT` via `wxAutoBufferedPaintDC` and retained/immediate dispatch.
    void OnPaint(wxPaintEvent &evt);

    /// @brief Handles `wxEVT_SIZE` by invalidating cached layout and retained off-screen bitmaps.
    void OnSize(wxSizeEvent &evt);

    /// @brief Handles `wxEVT_MOTION` for active drag-zoom, drag-pan, and hover crosshair updates.
    void OnMouseMove(wxMouseEvent &evt);

    /// @brief Handles `wxEVT_LEFT_DOWN` to initiate rubber-band zoom, `Shift`-pan, or legend click.
    void OnMouseLeftDown(wxMouseEvent &evt);

    /// @brief Handles `wxEVT_LEFT_UP` to finalize zoom/pan gestures or dispatch legend toggles.
    void OnMouseLeftUp(wxMouseEvent &evt);

    /// @brief Handles `wxEVT_LEFT_DCLICK` inside the plot area to invoke `ResetZoom()`.
    void OnMouseLeftDClick(wxMouseEvent &evt);

    /// @brief Handles `wxEVT_MIDDLE_DOWN` inside the plot area to initiate 2D view panning.
    void OnMouseMiddleDown(wxMouseEvent &evt);

    /// @brief Handles `wxEVT_MIDDLE_UP` to finalize middle-button panning and release capture.
    void OnMouseMiddleUp(wxMouseEvent &evt);

    /// @brief Handles `wxEVT_MOUSEWHEEL` to zoom in or out around the cursor's data position.
    void OnMouseWheel(wxMouseEvent &evt);

    /// @brief Handles `wxEVT_LEAVE_WINDOW` by clearing any active hover crosshair overlay.
    void OnMouseLeave(wxMouseEvent &evt);

    /// @brief Handles `wxEVT_MOUSE_CAPTURE_LOST` by safely aborting in-flight drag state.
    void OnMouseCaptureLost(wxMouseCaptureLostEvent &evt);

    /// @brief Handles `wxEVT_KEY_DOWN` (`Esc` cancels active drags or calls `ResetZoom()`).
    void OnKeyDown(wxKeyEvent &evt);

    /// @brief Builds a logical DIP `geometry::Viewport` matching the current client size.
    [[nodiscard]] geometry::Viewport BuildLogicalViewport() const noexcept;

    /// @brief Computes the inner plot rectangle after accounting for title and legend header
    /// height.
    [[nodiscard]] geometry::RectBounds ComputeEffectivePlotRect(
        const geometry::Viewport &base_viewport) const noexcept;

    /// @brief Rebuilds `m_frame_list` from `m_chart` when marked dirty or resized.
    /// @return `true` if `m_frame_list` holds valid draw commands ready for replay.
    [[nodiscard]] bool RebuildFrameIfNeeded(const geometry::Viewport &viewport);

    /// @brief Reallocates and re-rasterizes `m_retained_bitmap` when dirty or resized.
    void RefreshRetainedBitmapIfNeeded(const geometry::Viewport &viewport, double content_scale);

    /// @brief Renders via cached off-screen `m_retained_bitmap` plus live rubber-band overlay.
    void RenderRetainedPath(wxDC &target_dc, const geometry::Viewport &viewport);

    /// @brief Replays `m_frame_list` directly onto `target_dc` without intermediate bitmap caching.
    void RenderImmediatePath(wxDC &target_dc, const geometry::Viewport &viewport);

    /// @brief Draws the translucent rubber-band zoom selection rectangle during
    /// `DragAction::ZOOM_BOX`.
    void DrawSelectionBoxOverlay(wxGraphicsContext &graphics_ctx) const;

    /// @brief Draws the transient crosshair and floating readout badge over the cached chart.
    void DrawHoverOverlay(wxGraphicsContext &graphics_ctx,
                          const geometry::Viewport &viewport) const;

    /// @brief Projects `cursor_pt` to data coordinates and updates `IChartBase` hover overlay
    /// state.
    void UpdateHoverAtCursor(const geometry::ScreenPoint &cursor_pt);

    /// @brief Hit-tests recorded legend primitives at `click_pt` and fires toggle notifications.
    void HandleLegendClick(const geometry::ScreenPoint &click_pt);

    /// @brief Converts a pixel drag rectangle into new `m_active_bounds` (linear or logarithmic).
    void ApplyZoomRect(const geometry::ScreenPoint &start_pt,
                       const geometry::ScreenPoint &end_pt,
                       const geometry::RectBounds &plot_rect);

    /// @brief Shifts `m_pan_start_bounds` by a pixel drag delta across linear or logarithmic axes.
    void ApplyPanDelta(double delta_px_x, double delta_px_y, const geometry::RectBounds &plot_rect);

    /// @brief Scales `m_active_bounds` around `cursor_pt` by `zoom_scale`.
    void ApplyWheelZoom(const geometry::ScreenPoint &cursor_pt,
                        double zoom_scale,
                        const geometry::RectBounds &plot_rect);

    /// @brief Pushes `m_active_bounds` into the attached `IChartBase` X/Y `AxisScaleConfig`.
    void SyncZoomBoundsToChartConfig();

    /// @brief Restores pre-zoom X/Y `AxisScaleConfig` settings onto the attached `IChartBase`.
    void RestoreSavedAxisConfig();

    /// @brief Releases `wxWindow` mouse capture if currently held by this control.
    void ReleaseMouseCaptureIfHeld() noexcept;

    std::shared_ptr<kernel::IChartBase>
        m_owned_chart;  ///< Shared ownership holder (when set via `shared_ptr`).
    kernel::IChartBase *m_chart{
        nullptr,
    };  ///< Active non-owning pointer to bound chart kernel.

    WxRenderer
        m_renderer;  ///< Backend adapter translating `FrameList` commands to `wxGraphicsContext`.
    render::FrameList m_frame_list{
        geometry::Viewport::Create(800.0, 600.0).value(),
    };  ///< Recorded backend-agnostic draw commands for current frame.
    wxBitmap
        m_retained_bitmap{};  ///< Off-screen HiDPI bitmap cache used in `UiRenderMode::RETAINED`.

    RenderBackend m_render_backend{
        RenderBackend::AUTO,
    };  ///< Configured compositor/rasterizer policy.
    UiRenderMode m_ui_render_mode{
        UiRenderMode::AUTO,
    };  ///< Configured retained vs. immediate policy.
    ChartInteractionConfig m_interaction_config{};  ///< Active mouse/keyboard interaction flags.

    LegendToggleCallback
        m_legend_toggle_callback;            ///< Optional C++ callback for legend item clicks.
    ReadoutFormatter m_readout_formatter;    ///< Optional custom hover tooltip formatter.
    kernel::HoverOverlay m_hover_overlay{};  ///< Transient hover crosshair rendered over bitmap.

    std::optional<ZoomDomainBounds>
        m_initial_bounds;  ///< Explicit canonical unzoomed domain bounds.
    std::optional<ZoomDomainBounds>
        m_active_bounds;  ///< Current zoomed/panned domain bounds (`nullopt` = unzoomed).
    kernel::AxisScaleConfig
        m_saved_x_axis_config{};  ///< Snapshot of X-axis config prior to first zoom/pan.
    kernel::AxisScaleConfig
        m_saved_y_axis_config{};  ///< Snapshot of Y-axis config prior to first zoom/pan.
    bool m_has_saved_axis_config{
        false,
    };  ///< `true` when pre-zoom axis configs are snapshotted.
    bool m_is_live_paused{
        false,
    };  ///< `true` when live trailing-edge follow is paused.

    DragAction m_drag_action{
        DragAction::NONE,
    };  ///< Current active drag gesture mode.
    geometry::ScreenPoint
        m_drag_start_pt{};  ///< Logical pixel anchor where the current drag began.
    geometry::ScreenPoint
        m_drag_current_pt{};  ///< Latest logical pixel coordinate during active drag.
    ZoomDomainBounds
        m_pan_start_bounds{};  ///< Snapshot of domain bounds at the start of a pan drag.

    std::chrono::steady_clock::time_point m_last_refresh_tp{
        std::chrono::steady_clock::now(),
    };  ///< Timestamp of prior `RefreshChart()`.
    double m_smoothed_refresh_hz{
        0.0,
    };  ///< EMA-filtered refresh frequency (Hz) for `UiRenderMode::AUTO`.
    bool m_is_frame_dirty{
        true,
    };  ///< `true` when `m_frame_list` must be rebuilt from `m_chart`.
    bool m_is_bitmap_dirty{
        true,
    };  ///< `true` when `m_retained_bitmap` must be re-rasterized.
};

}  // namespace chartplus::ui::wx
