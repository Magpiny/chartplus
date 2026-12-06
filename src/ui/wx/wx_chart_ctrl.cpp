// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ui/wx/wx_chart_ctrl.cpp
// Purpose:     Implementation of interactive DPI-aware WxChartCtrl widget
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-25
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ui/wx/wx_chart_ctrl.hpp"

#include <wx/brush.h>
#include <wx/colour.h>
#include <wx/dcbuffer.h>
#include <wx/dcclient.h>
#include <wx/dcmemory.h>
#include <wx/graphics.h>
#include <wx/pen.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

namespace chartplus::ui::wx {

// NOLINTNEXTLINE(bugprone-throwing-static-initialization,cert-err58-cpp)
wxDEFINE_EVENT(EVT_CHARTPLUS_LEGEND_TOGGLED, wxCommandEvent);
// NOLINTNEXTLINE(bugprone-throwing-static-initialization,cert-err58-cpp)
wxDEFINE_EVENT(EVT_CHARTPLUS_ZOOM_CHANGED, wxCommandEvent);

namespace {

constexpr double MIN_DRAG_ZOOM_PX = 8.0;
constexpr double MIN_DOMAIN_SPAN = 1.0e-12;
constexpr double IMMEDIATE_MODE_HZ_THRESHOLD = 30.0;
constexpr double EMA_SMOOTHING_ALPHA = 0.25;

[[nodiscard]] bool is_valid_domain(const ZoomDomainBounds &bounds) noexcept {
    return std::isfinite(bounds.m_min_x) && std::isfinite(bounds.m_max_x) &&
           std::isfinite(bounds.m_min_y) && std::isfinite(bounds.m_max_y) &&
           (bounds.m_max_x - bounds.m_min_x > MIN_DOMAIN_SPAN) &&
           (bounds.m_max_y - bounds.m_min_y > MIN_DOMAIN_SPAN);
}

[[nodiscard]] ZoomDomainBounds clamp_domain_to_limits(
    ZoomDomainBounds candidate, const std::optional<ZoomDomainBounds> &limits) noexcept {
    if (!limits.has_value() || !is_valid_domain(*limits)) {
        return candidate;
    }

    const ZoomDomainBounds &max_bounds = *limits;
    const double MAX_SPAN_X = max_bounds.m_max_x - max_bounds.m_min_x;
    const double MAX_SPAN_Y = max_bounds.m_max_y - max_bounds.m_min_y;

    double span_x = std::clamp(candidate.m_max_x - candidate.m_min_x, MIN_DOMAIN_SPAN, MAX_SPAN_X);
    double span_y = std::clamp(candidate.m_max_y - candidate.m_min_y, MIN_DOMAIN_SPAN, MAX_SPAN_Y);

    double min_x = std::clamp(candidate.m_min_x, max_bounds.m_min_x, max_bounds.m_max_x - span_x);
    double min_y = std::clamp(candidate.m_min_y, max_bounds.m_min_y, max_bounds.m_max_y - span_y);

    return ZoomDomainBounds{
        .m_min_x = min_x,
        .m_max_x = min_x + span_x,
        .m_min_y = min_y,
        .m_max_y = min_y + span_y,
    };
}

[[nodiscard]] geometry::ScreenPoint to_screen_point(const wxPoint &pnt) noexcept {
    return geometry::ScreenPoint{
        .m_x_coord = static_cast<double>(pnt.x),
        .m_y_coord = static_cast<double>(pnt.y),
    };
}

template<typename DcType>
    requires requires(wxGraphicsRenderer &renderer, const DcType &d_c) {
        renderer.CreateContext(d_c);
        wxGraphicsContext::Create(d_c);
    }
[[nodiscard]] std::unique_ptr<wxGraphicsContext> create_graphics_context_from_dc(
    const DcType &d_c, RenderBackend backend) {
    if ((backend == RenderBackend::AUTO) || (backend == RenderBackend::HARDWARE_ACCEL)) {
        wxGraphicsRenderer *default_renderer = wxGraphicsRenderer::GetDefaultRenderer();
        if (default_renderer != nullptr) {
            if (wxGraphicsContext *ctx = default_renderer->CreateContext(d_c); ctx != nullptr) {
                return std::unique_ptr<wxGraphicsContext>{ctx};
            }
        }
    }

    return std::unique_ptr<wxGraphicsContext>{
        wxGraphicsContext::Create(d_c),
    };
}

[[nodiscard]] std::unique_ptr<wxGraphicsContext> create_graphics_context(wxDC &target_dc,
                                                                         RenderBackend backend) {
    if (const auto *window_dc = wxDynamicCast(&target_dc, wxWindowDC); window_dc != nullptr) {
        return create_graphics_context_from_dc(*window_dc, backend);
    }
    if (const auto *memory_dc = wxDynamicCast(&target_dc, wxMemoryDC); memory_dc != nullptr) {
        return create_graphics_context_from_dc(*memory_dc, backend);
    }
    return nullptr;
}

}  // namespace

WxChartCtrl::WxChartCtrl(
    wxWindow *parent, wxWindowID win_id, const wxPoint &pos, const wxSize &size, long style)
    : wxControl(parent,
                win_id,
                pos,
                size,
                static_cast<long>(static_cast<unsigned long>(style) |
                                  static_cast<unsigned long>(wxFULL_REPAINT_ON_RESIZE) |
                                  static_cast<unsigned long>(wxWANTS_CHARS))) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    BindEvents();
}

void WxChartCtrl::BindEvents() {
    Bind(wxEVT_PAINT, &WxChartCtrl::OnPaint, this);
    Bind(wxEVT_SIZE, &WxChartCtrl::OnSize, this);
    Bind(wxEVT_MOTION, &WxChartCtrl::OnMouseMove, this);
    Bind(wxEVT_LEFT_DOWN, &WxChartCtrl::OnMouseLeftDown, this);
    Bind(wxEVT_LEFT_UP, &WxChartCtrl::OnMouseLeftUp, this);
    Bind(wxEVT_LEFT_DCLICK, &WxChartCtrl::OnMouseLeftDClick, this);
    Bind(wxEVT_MIDDLE_DOWN, &WxChartCtrl::OnMouseMiddleDown, this);
    Bind(wxEVT_MIDDLE_UP, &WxChartCtrl::OnMouseMiddleUp, this);
    Bind(wxEVT_MOUSEWHEEL, &WxChartCtrl::OnMouseWheel, this);
    Bind(wxEVT_LEAVE_WINDOW, &WxChartCtrl::OnMouseLeave, this);
    Bind(wxEVT_MOUSE_CAPTURE_LOST, &WxChartCtrl::OnMouseCaptureLost, this);
    Bind(wxEVT_KEY_DOWN, &WxChartCtrl::OnKeyDown, this);
}

void WxChartCtrl::SetChart(kernel::IChartBase *chart) {
    m_owned_chart.reset();
    m_chart = chart;
    m_has_saved_axis_config = false;
    m_is_live_paused = false;
    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;
    Refresh(false);
}

void WxChartCtrl::SetChart(std::shared_ptr<kernel::IChartBase> chart) {
    m_owned_chart = std::move(chart);
    m_chart = m_owned_chart.get();
    m_has_saved_axis_config = false;
    m_is_live_paused = false;
    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;
    Refresh(false);
}

void WxChartCtrl::SetInitialDataBounds(ZoomDomainBounds bounds) {
    if (!is_valid_domain(bounds)) {
        return;
    }
    m_initial_bounds = bounds;
    m_active_bounds = bounds;
    m_is_live_paused = false;
    RestoreSavedAxisConfig();
    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;
    Refresh(false);
}

void WxChartCtrl::ResetZoom() {
    m_is_live_paused = false;
    if (m_initial_bounds.has_value()) {
        m_active_bounds = m_initial_bounds;
    } else {
        m_active_bounds.reset();
    }
    RestoreSavedAxisConfig();
    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;
    Refresh(false);

    wxCommandEvent zoom_evt(EVT_CHARTPLUS_ZOOM_CHANGED, GetId());
    zoom_evt.SetEventObject(this);
    ProcessWindowEvent(zoom_evt);
}

void WxChartCtrl::SetRenderBackend(RenderBackend backend) {
    if (m_render_backend != backend) {
        m_render_backend = backend;
        m_is_bitmap_dirty = true;
        Refresh(false);
    }
}

void WxChartCtrl::SetUiRenderMode(UiRenderMode mode) {
    if (m_ui_render_mode != mode) {
        m_ui_render_mode = mode;
        m_is_bitmap_dirty = true;
        Refresh(false);
    }
}

void WxChartCtrl::SetAntialiasQuality(AntialiasQuality quality) {
    m_renderer.SetAntialiasQuality(quality);
    m_is_bitmap_dirty = true;
    Refresh(false);
}

void WxChartCtrl::SetInteractionConfig(ChartInteractionConfig config) noexcept {
    m_interaction_config = config;
    if (!m_interaction_config.m_enable_crosshair && m_hover_overlay.m_active) {
        m_hover_overlay.m_active = false;
        Refresh(false);
    }
}

void WxChartCtrl::SetLegendToggleCallback(LegendToggleCallback callback) {
    m_legend_toggle_callback = std::move(callback);
}

void WxChartCtrl::SetReadoutFormatter(ReadoutFormatter formatter) {
    m_readout_formatter = std::move(formatter);
}

void WxChartCtrl::RefreshChart() {
    const auto NOW = std::chrono::steady_clock::now();
    const double ELAPSED_SEC = std::chrono::duration<double>(NOW - m_last_refresh_tp).count();
    m_last_refresh_tp = NOW;

    if (ELAPSED_SEC > 1.0e-5) {
        const double INSTANT_HZ = 1.0 / ELAPSED_SEC;
        m_smoothed_refresh_hz = (m_smoothed_refresh_hz <= 0.0)
                                    ? INSTANT_HZ
                                    : ((EMA_SMOOTHING_ALPHA * INSTANT_HZ) +
                                       ((1.0 - EMA_SMOOTHING_ALPHA) * m_smoothed_refresh_hz));
    }

    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;
    Refresh(false);
}

UiRenderMode WxChartCtrl::GetEffectiveUiRenderMode() const noexcept {
    if (m_ui_render_mode != UiRenderMode::AUTO) {
        return m_ui_render_mode;
    }
    if ((m_chart != nullptr) && m_chart->IsLiveSlidingMode() && !m_is_live_paused) {
        return UiRenderMode::IMMEDIATE;
    }
    if (m_smoothed_refresh_hz >= IMMEDIATE_MODE_HZ_THRESHOLD) {
        return UiRenderMode::IMMEDIATE;
    }
    return UiRenderMode::RETAINED;
}

geometry::Viewport WxChartCtrl::BuildLogicalViewport() const noexcept {
    const wxSize CLIENT_SIZE = GetClientSize();
    const double WIDTH = std::max(static_cast<double>(CLIENT_SIZE.GetWidth()), 120.0);
    const double HEIGHT = std::max(static_cast<double>(CLIENT_SIZE.GetHeight()), 90.0);

    if (const auto VPT = geometry::Viewport::Create(WIDTH, HEIGHT); VPT.has_value()) {
        return *VPT;
    }
    return m_frame_list.GetViewport();
}

geometry::RectBounds WxChartCtrl::ComputeEffectivePlotRect(
    const geometry::Viewport &base_viewport) const noexcept {
    if (m_chart == nullptr) {
        return base_viewport.GetPlotRect();
    }

    const kernel::ChartConfig &cfg = m_chart->GetConfig();
    const kernel::ChartTheme SCALED_THEME =
        kernel::ChartTheme::FromPreset(cfg.m_theme_preset)
            .ScaledForViewport(base_viewport.TotalWidth(), base_viewport.TotalHeight());
    const kernel::LegendLayout LEGEND_LAYOUT = kernel::ChartBase::ComputeLegendLayout(
        base_viewport, cfg, SCALED_THEME, m_chart->GetLegendEntries());

    geometry::Margins margins = base_viewport.GetMargins();
    margins.m_top = std::max(margins.m_top, LEGEND_LAYOUT.m_reserved_top_px);
    if (const auto EFFECTIVE_VP = geometry::Viewport::Create(base_viewport.TotalWidth(),
                                                             base_viewport.TotalHeight(),
                                                             margins);
        EFFECTIVE_VP.has_value()) {
        return EFFECTIVE_VP->GetPlotRect();
    }
    return base_viewport.GetPlotRect();
}

bool WxChartCtrl::RebuildFrameIfNeeded(const geometry::Viewport &viewport) {
    if (m_chart == nullptr) {
        return false;
    }

    const bool SIZE_CHANGED =
        (std::abs(m_frame_list.GetViewport().TotalWidth() - viewport.TotalWidth()) > 0.5) ||
        (std::abs(m_frame_list.GetViewport().TotalHeight() - viewport.TotalHeight()) > 0.5);

    if (!m_is_frame_dirty && !SIZE_CHANGED && !m_frame_list.IsEmpty()) {
        return true;
    }

    const auto BUILD_RES = m_chart->BuildFrame(viewport, m_frame_list);
    if (!BUILD_RES) {
        return false;
    }

    m_is_frame_dirty = false;
    m_is_bitmap_dirty = true;
    return true;
}

void WxChartCtrl::OnPaint(wxPaintEvent & /*evt*/) {
    wxAutoBufferedPaintDC paint_dc(this);

    if (m_chart == nullptr) {
        paint_dc.SetBackground(wxBrush(wxColour(13, 17, 23)));
        paint_dc.Clear();
        return;
    }

    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    if (!RebuildFrameIfNeeded(VIEWPORT)) {
        paint_dc.SetBackground(wxBrush(wxColour(13, 17, 23)));
        paint_dc.Clear();
        return;
    }

    if (GetEffectiveUiRenderMode() == UiRenderMode::IMMEDIATE) {
        RenderImmediatePath(paint_dc, VIEWPORT);
    } else {
        RenderRetainedPath(paint_dc, VIEWPORT);
    }
}

void WxChartCtrl::RenderImmediatePath(wxDC &target_dc, const geometry::Viewport &viewport) {
    if ((viewport.TotalWidth() <= 0.0) || (viewport.TotalHeight() <= 0.0)) {
        return;
    }

    std::unique_ptr<wxGraphicsContext> graphics_ctx =
        create_graphics_context(target_dc, m_render_backend);
    if (graphics_ctx == nullptr) {
        return;
    }

    const double CONTENT_SCALE = std::max(1.0, GetContentScaleFactor());
    m_renderer.SetDpiScale(CONTENT_SCALE);
    m_renderer.AttachContext(graphics_ctx.get());
    const auto REPLAY_RES = m_frame_list.ReplayTo(m_renderer);
    m_renderer.DetachContext();
    if (!REPLAY_RES) {
        return;
    }

    if (m_drag_action == DragAction::ZOOM_BOX) {
        DrawSelectionBoxOverlay(*graphics_ctx);
    } else if (m_hover_overlay.m_active) {
        DrawHoverOverlay(*graphics_ctx, viewport);
    }
}

void WxChartCtrl::RefreshRetainedBitmapIfNeeded(const geometry::Viewport &viewport,
                                                double content_scale) {
    const int LOGICAL_W = std::max(1, static_cast<int>(std::lround(viewport.TotalWidth())));
    const int LOGICAL_H = std::max(1, static_cast<int>(std::lround(viewport.TotalHeight())));
    const int BITMAP_W =
        std::max(1, static_cast<int>(std::lround(viewport.TotalWidth() * content_scale)));
    const int BITMAP_H =
        std::max(1, static_cast<int>(std::lround(viewport.TotalHeight() * content_scale)));

    const bool NEEDS_REALLOC = !m_retained_bitmap.IsOk() ||
                               (m_retained_bitmap.GetWidth() != BITMAP_W) ||
                               (m_retained_bitmap.GetHeight() != BITMAP_H);
    if (!NEEDS_REALLOC && !m_is_bitmap_dirty) {
        return;
    }
    if (NEEDS_REALLOC) {
        m_retained_bitmap.CreateWithDIPSize(wxSize(LOGICAL_W, LOGICAL_H), content_scale, 32);
    }

    wxMemoryDC mem_dc(m_retained_bitmap);
    if (!mem_dc.IsOk()) {
        return;
    }
    std::unique_ptr<wxGraphicsContext> mem_gc =
        create_graphics_context_from_dc(mem_dc, RenderBackend::CPU_SOFTWARE);
    if (mem_gc != nullptr) {
        m_renderer.SetDpiScale(content_scale);
        m_renderer.AttachContext(mem_gc.get());
        if (const auto REPLAY_RES = m_frame_list.ReplayTo(m_renderer); REPLAY_RES) {
            m_is_bitmap_dirty = false;
        }
        m_renderer.DetachContext();
    }
    mem_dc.SelectObject(wxNullBitmap);
}

void WxChartCtrl::RenderRetainedPath(wxDC &target_dc, const geometry::Viewport &viewport) {
    const double CONTENT_SCALE = std::max(1.0, GetContentScaleFactor());
    RefreshRetainedBitmapIfNeeded(viewport, CONTENT_SCALE);

    if (m_retained_bitmap.IsOk()) {
        target_dc.DrawBitmap(m_retained_bitmap, 0, 0, false);
    } else {
        std::unique_ptr<wxGraphicsContext> fallback_gc =
            create_graphics_context(target_dc, m_render_backend);
        if (fallback_gc != nullptr) {
            m_renderer.SetDpiScale(CONTENT_SCALE);
            m_renderer.AttachContext(fallback_gc.get());
            const auto FALLBACK_RES = m_frame_list.ReplayTo(m_renderer);
            m_renderer.DetachContext();
            if (!FALLBACK_RES) {
                return;
            }
        }
    }

    if ((m_drag_action == DragAction::ZOOM_BOX) || m_hover_overlay.m_active) {
        std::unique_ptr<wxGraphicsContext> overlay_gc =
            create_graphics_context(target_dc, m_render_backend);
        if (overlay_gc != nullptr) {
            if (m_drag_action == DragAction::ZOOM_BOX) {
                DrawSelectionBoxOverlay(*overlay_gc);
            } else {
                DrawHoverOverlay(*overlay_gc, viewport);
            }
        }
    }
}

void WxChartCtrl::DrawHoverOverlay(wxGraphicsContext &graphics_ctx,
                                   const geometry::Viewport &viewport) const {
    if ((m_chart == nullptr) || !m_hover_overlay.m_active) {
        return;
    }

    const geometry::RectBounds PLOT_RECT = ComputeEffectivePlotRect(viewport);
    const geometry::ScreenPoint CURSOR = m_hover_overlay.m_cursor_pos;
    if (!PLOT_RECT.Contains(CURSOR)) {
        return;
    }

    const kernel::ChartTheme THEME =
        kernel::ChartTheme::FromPreset(m_chart->GetConfig().m_theme_preset);
    const double SCALE = std::max(1.0, GetContentScaleFactor());
    const double CUR_X = CURSOR.m_x_coord * SCALE;
    const double CUR_Y = CURSOR.m_y_coord * SCALE;

    wxGraphicsPenInfo guide_pen(wxColour(THEME.m_tooltip_border_stroke.m_color.m_red,
                                         THEME.m_tooltip_border_stroke.m_color.m_green,
                                         THEME.m_tooltip_border_stroke.m_color.m_blue,
                                         190U),
                                std::max(1.0, SCALE));
    guide_pen.Style(wxPENSTYLE_SHORT_DASH);
    graphics_ctx.SetPen(graphics_ctx.CreatePen(guide_pen));
    graphics_ctx.StrokeLine(CUR_X, PLOT_RECT.m_top * SCALE, CUR_X, PLOT_RECT.Bottom() * SCALE);
    graphics_ctx.StrokeLine(PLOT_RECT.m_left * SCALE, CUR_Y, PLOT_RECT.Right() * SCALE, CUR_Y);

    if (m_hover_overlay.m_readout_text.empty()) {
        return;
    }

    const wxString TEXT = wxString::FromUTF8(m_hover_overlay.m_readout_text.data(),
                                             m_hover_overlay.m_readout_text.size());
    const wxGraphicsFont BADGE_FONT =
        graphics_ctx.CreateFont(11.0 * (96.0 / 72.0) * SCALE,
                                wxString{},
                                wxFONTFLAG_DEFAULT,
                                wxColour(THEME.m_title_color.m_red,
                                         THEME.m_title_color.m_green,
                                         THEME.m_title_color.m_blue,
                                         THEME.m_title_color.m_alpha));
    graphics_ctx.SetFont(BADGE_FONT);

    double txt_w = 0.0;
    double txt_h = 0.0;
    double desc = 0.0;
    double lead = 0.0;
    graphics_ctx.GetTextExtent(TEXT, &txt_w, &txt_h, &desc, &lead);

    const double PAD_X = 8.0 * SCALE;
    const double PAD_Y = 4.0 * SCALE;
    const double BOX_W = txt_w + (2.0 * PAD_X);
    const double BOX_H = txt_h + (2.0 * PAD_Y);
    const double GAP = 10.0 * SCALE;

    double box_x = CUR_X + GAP;
    double box_y = CUR_Y - BOX_H - GAP;
    if ((box_x + BOX_W) > (PLOT_RECT.Right() * SCALE)) {
        box_x = CUR_X - BOX_W - GAP;
    }
    if (box_y < (PLOT_RECT.m_top * SCALE)) {
        box_y = CUR_Y + GAP;
    }

    graphics_ctx.SetBrush(
        graphics_ctx.CreateBrush(wxBrush(wxColour(THEME.m_tooltip_bg_color.m_red,
                                                  THEME.m_tooltip_bg_color.m_green,
                                                  THEME.m_tooltip_bg_color.m_blue,
                                                  THEME.m_tooltip_bg_color.m_alpha))));
    graphics_ctx.SetPen(graphics_ctx.CreatePen(
        wxGraphicsPenInfo(wxColour(THEME.m_tooltip_border_stroke.m_color.m_red,
                                   THEME.m_tooltip_border_stroke.m_color.m_green,
                                   THEME.m_tooltip_border_stroke.m_color.m_blue,
                                   THEME.m_tooltip_border_stroke.m_color.m_alpha),
                          std::max(1.0, SCALE))));
    graphics_ctx.DrawRoundedRectangle(box_x, box_y, BOX_W, BOX_H, 4.0 * SCALE);
    graphics_ctx.DrawText(TEXT, box_x + PAD_X, box_y + PAD_Y);
}

void WxChartCtrl::DrawSelectionBoxOverlay(wxGraphicsContext &graphics_ctx) const {
    const double CONTENT_SCALE = std::max(1.0, GetContentScaleFactor());
    const double LEFT =
        std::min(m_drag_start_pt.m_x_coord, m_drag_current_pt.m_x_coord) * CONTENT_SCALE;
    const double TOP =
        std::min(m_drag_start_pt.m_y_coord, m_drag_current_pt.m_y_coord) * CONTENT_SCALE;
    const double WIDTH =
        std::abs(m_drag_current_pt.m_x_coord - m_drag_start_pt.m_x_coord) * CONTENT_SCALE;
    const double HEIGHT =
        std::abs(m_drag_current_pt.m_y_coord - m_drag_start_pt.m_y_coord) * CONTENT_SCALE;

    if ((WIDTH < 2.0) || (HEIGHT < 2.0)) {
        return;
    }

    graphics_ctx.SetPen(
        graphics_ctx.CreatePen(wxGraphicsPenInfo(wxColour(56, 189, 248, 220), 1.25)));
    graphics_ctx.SetBrush(graphics_ctx.CreateBrush(wxBrush(wxColour(56, 189, 248, 42))));
    graphics_ctx.DrawRectangle(LEFT, TOP, WIDTH, HEIGHT);
}

void WxChartCtrl::OnSize(wxSizeEvent &evt) {
    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;
    Refresh(false);
    evt.Skip();
}

void WxChartCtrl::OnMouseMove(wxMouseEvent &evt) {
    const geometry::ScreenPoint CURSOR_PT = to_screen_point(evt.GetPosition());

    if (m_drag_action == DragAction::ZOOM_BOX) {
        m_drag_current_pt = CURSOR_PT;
        Refresh(false);
        return;
    }

    if (m_drag_action == DragAction::PAN_VIEW) {
        const geometry::Viewport VIEWPORT = BuildLogicalViewport();
        const geometry::RectBounds PLOT_RECT = ComputeEffectivePlotRect(VIEWPORT);
        const double DELTA_X = CURSOR_PT.m_x_coord - m_drag_start_pt.m_x_coord;
        const double DELTA_Y = CURSOR_PT.m_y_coord - m_drag_start_pt.m_y_coord;
        ApplyPanDelta(DELTA_X, DELTA_Y, PLOT_RECT);
        return;
    }

    if (m_interaction_config.m_enable_crosshair) {
        UpdateHoverAtCursor(CURSOR_PT);
    }
}

void WxChartCtrl::OnMouseLeftDown(wxMouseEvent &evt) {
    SetFocus();
    if (m_chart == nullptr) {
        evt.Skip();
        return;
    }

    const geometry::ScreenPoint CLICK_PT = to_screen_point(evt.GetPosition());
    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    const geometry::RectBounds PLOT_RECT = ComputeEffectivePlotRect(VIEWPORT);

    if (!PLOT_RECT.Contains(CLICK_PT)) {
        if (m_interaction_config.m_enable_legend_toggle) {
            HandleLegendClick(CLICK_PT);
        }
        return;
    }

    if (evt.ShiftDown() && m_interaction_config.m_enable_pan) {
        const ZoomDomainBounds CURRENT_BOUNDS =
            m_active_bounds.value_or(m_initial_bounds.value_or(ZoomDomainBounds{}));
        if (is_valid_domain(CURRENT_BOUNDS)) {
            m_drag_action = DragAction::PAN_VIEW;
            m_drag_start_pt = CLICK_PT;
            m_drag_current_pt = CLICK_PT;
            m_pan_start_bounds = CURRENT_BOUNDS;
            CaptureMouse();
        }
        return;
    }

    if (m_interaction_config.m_enable_drag_zoom) {
        m_drag_action = DragAction::ZOOM_BOX;
        m_drag_start_pt = CLICK_PT;
        m_drag_current_pt = CLICK_PT;
        CaptureMouse();
    }
}

void WxChartCtrl::OnMouseLeftUp(wxMouseEvent &evt) {
    const DragAction COMPLETED_ACTION = m_drag_action;
    const geometry::ScreenPoint RELEASE_PT = to_screen_point(evt.GetPosition());
    m_drag_action = DragAction::NONE;
    ReleaseMouseCaptureIfHeld();

    if (COMPLETED_ACTION == DragAction::ZOOM_BOX) {
        const geometry::Viewport VIEWPORT = BuildLogicalViewport();
        const geometry::RectBounds PLOT_RECT = ComputeEffectivePlotRect(VIEWPORT);
        ApplyZoomRect(m_drag_start_pt, RELEASE_PT, PLOT_RECT);
        Refresh(false);
    }
}

void WxChartCtrl::OnMouseLeftDClick(wxMouseEvent & /*evt*/) {
    ResetZoom();
}

void WxChartCtrl::OnMouseMiddleDown(wxMouseEvent &evt) {
    SetFocus();
    if ((m_chart == nullptr) || !m_interaction_config.m_enable_pan) {
        evt.Skip();
        return;
    }

    const geometry::ScreenPoint CLICK_PT = to_screen_point(evt.GetPosition());
    const ZoomDomainBounds CURRENT_BOUNDS =
        m_active_bounds.value_or(m_initial_bounds.value_or(ZoomDomainBounds{}));
    if (is_valid_domain(CURRENT_BOUNDS)) {
        m_drag_action = DragAction::PAN_VIEW;
        m_drag_start_pt = CLICK_PT;
        m_drag_current_pt = CLICK_PT;
        m_pan_start_bounds = CURRENT_BOUNDS;
        CaptureMouse();
    }
}

void WxChartCtrl::OnMouseMiddleUp(wxMouseEvent & /*evt*/) {
    if (m_drag_action == DragAction::PAN_VIEW) {
        m_drag_action = DragAction::NONE;
        ReleaseMouseCaptureIfHeld();
    }
}

void WxChartCtrl::OnMouseWheel(wxMouseEvent &evt) {
    if ((m_chart == nullptr) || !m_interaction_config.m_enable_wheel_zoom) {
        evt.Skip();
        return;
    }

    const int WHEEL_ROTATION = evt.GetWheelRotation();
    const int WHEEL_DELTA = std::max(1, evt.GetWheelDelta());
    if (WHEEL_ROTATION == 0) {
        return;
    }

    const geometry::ScreenPoint CURSOR_PT = to_screen_point(evt.GetPosition());
    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    const geometry::RectBounds PLOT_RECT = ComputeEffectivePlotRect(VIEWPORT);
    if (!PLOT_RECT.Contains(CURSOR_PT)) {
        return;
    }

    const double STEPS = static_cast<double>(WHEEL_ROTATION) / static_cast<double>(WHEEL_DELTA);
    const double FACTOR = std::max(1.01, m_interaction_config.m_wheel_zoom_factor);
    const double ZOOM_SCALE = std::pow(FACTOR, -STEPS);

    ApplyWheelZoom(CURSOR_PT, ZOOM_SCALE, PLOT_RECT);
}

void WxChartCtrl::OnMouseLeave(wxMouseEvent & /*evt*/) {
    if (m_hover_overlay.m_active && (m_drag_action == DragAction::NONE)) {
        m_hover_overlay.m_active = false;
        Refresh(false);
    }
}

void WxChartCtrl::OnMouseCaptureLost(wxMouseCaptureLostEvent & /*evt*/) {
    m_drag_action = DragAction::NONE;
    Refresh(false);
}

void WxChartCtrl::OnKeyDown(wxKeyEvent &evt) {
    if (evt.GetKeyCode() == WXK_ESCAPE) {
        if (m_drag_action != DragAction::NONE) {
            m_drag_action = DragAction::NONE;
            ReleaseMouseCaptureIfHeld();
            Refresh(false);
            return;
        }
        ResetZoom();
        return;
    }
    evt.Skip();
}

void WxChartCtrl::UpdateHoverAtCursor(const geometry::ScreenPoint &cursor_pt) {
    if (m_chart == nullptr) {
        return;
    }

    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    const geometry::RectBounds PLOT_RECT = ComputeEffectivePlotRect(VIEWPORT);
    if (!PLOT_RECT.Contains(cursor_pt)) {
        if (m_hover_overlay.m_active) {
            m_hover_overlay.m_active = false;
            Refresh(false);
        }
        return;
    }

    const double NORM_X =
        std::clamp((cursor_pt.m_x_coord - PLOT_RECT.m_left) / std::max(1.0, PLOT_RECT.m_width),
                   0.0,
                   1.0);
    const double NORM_Y = std::clamp(1.0 - ((cursor_pt.m_y_coord - PLOT_RECT.m_top) /
                                            std::max(1.0, PLOT_RECT.m_height)),
                                     0.0,
                                     1.0);

    const ZoomDomainBounds DOMAIN =
        m_active_bounds.value_or(m_initial_bounds.value_or(ZoomDomainBounds{}));
    const double DATA_X = DOMAIN.m_min_x + (NORM_X * (DOMAIN.m_max_x - DOMAIN.m_min_x));
    const double DATA_Y = DOMAIN.m_min_y + (NORM_Y * (DOMAIN.m_max_y - DOMAIN.m_min_y));

    const std::string READOUT = m_readout_formatter
                                    ? m_readout_formatter(DATA_X, DATA_Y, NORM_X, NORM_Y)
                                    : std::format("X: {:.3g}  Y: {:.3g}", DATA_X, DATA_Y);

    m_hover_overlay = kernel::HoverOverlay{
        .m_active = true,
        .m_cursor_pos = cursor_pt,
        .m_readout_text = READOUT,
    };
    Refresh(false);
}

void WxChartCtrl::HandleLegendClick(const geometry::ScreenPoint &click_pt) {
    if (m_chart == nullptr) {
        return;
    }

    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    const kernel::ChartConfig &cfg = m_chart->GetConfig();
    const kernel::ChartTheme SCALED_THEME =
        kernel::ChartTheme::FromPreset(cfg.m_theme_preset)
            .ScaledForViewport(VIEWPORT.TotalWidth(), VIEWPORT.TotalHeight());
    const kernel::LegendLayout LEGEND_LAYOUT = kernel::ChartBase::ComputeLegendLayout(
        VIEWPORT, cfg, SCALED_THEME, m_chart->GetLegendEntries());

    for (const kernel::LegendItemLayout &item : LEGEND_LAYOUT.m_items) {
        if (item.m_hit_rect.Contains(click_pt)) {
            if (m_legend_toggle_callback) {
                m_legend_toggle_callback(item.m_series_idx);
            }
            wxCommandEvent toggle_evt(EVT_CHARTPLUS_LEGEND_TOGGLED, GetId());
            toggle_evt.SetEventObject(this);
            toggle_evt.SetInt(static_cast<int>(item.m_series_idx));
            ProcessWindowEvent(toggle_evt);

            m_is_frame_dirty = true;
            m_is_bitmap_dirty = true;
            Refresh(false);
            return;
        }
    }
}

void WxChartCtrl::ApplyZoomRect(const geometry::ScreenPoint &start_pt,
                                const geometry::ScreenPoint &end_pt,
                                const geometry::RectBounds &plot_rect) {
    const double SEL_LEFT = std::clamp(std::min(start_pt.m_x_coord, end_pt.m_x_coord),
                                       plot_rect.m_left,
                                       plot_rect.Right());
    const double SEL_RIGHT = std::clamp(std::max(start_pt.m_x_coord, end_pt.m_x_coord),
                                        plot_rect.m_left,
                                        plot_rect.Right());
    const double SEL_TOP = std::clamp(std::min(start_pt.m_y_coord, end_pt.m_y_coord),
                                      plot_rect.m_top,
                                      plot_rect.Bottom());
    const double SEL_BOTTOM = std::clamp(std::max(start_pt.m_y_coord, end_pt.m_y_coord),
                                         plot_rect.m_top,
                                         plot_rect.Bottom());

    if (((SEL_RIGHT - SEL_LEFT) < MIN_DRAG_ZOOM_PX) ||
        ((SEL_BOTTOM - SEL_TOP) < MIN_DRAG_ZOOM_PX)) {
        return;
    }

    const ZoomDomainBounds BASE_BOUNDS =
        m_active_bounds.value_or(m_initial_bounds.value_or(ZoomDomainBounds{}));
    if (!is_valid_domain(BASE_BOUNDS)) {
        return;
    }

    const double NORM_X0 = (SEL_LEFT - plot_rect.m_left) / std::max(1.0, plot_rect.m_width);
    const double NORM_X1 = (SEL_RIGHT - plot_rect.m_left) / std::max(1.0, plot_rect.m_width);
    const double NORM_Y0 =
        1.0 - ((SEL_BOTTOM - plot_rect.m_top) / std::max(1.0, plot_rect.m_height));
    const double NORM_Y1 = 1.0 - ((SEL_TOP - plot_rect.m_top) / std::max(1.0, plot_rect.m_height));

    const double SPAN_X = BASE_BOUNDS.m_max_x - BASE_BOUNDS.m_min_x;
    const double SPAN_Y = BASE_BOUNDS.m_max_y - BASE_BOUNDS.m_min_y;

    const ZoomDomainBounds NEXT_BOUNDS{
        .m_min_x = BASE_BOUNDS.m_min_x + (NORM_X0 * SPAN_X),
        .m_max_x = BASE_BOUNDS.m_min_x + (NORM_X1 * SPAN_X),
        .m_min_y = BASE_BOUNDS.m_min_y + (NORM_Y0 * SPAN_Y),
        .m_max_y = BASE_BOUNDS.m_min_y + (NORM_Y1 * SPAN_Y),
    };

    if (!is_valid_domain(NEXT_BOUNDS)) {
        return;
    }

    m_is_live_paused = true;
    m_active_bounds = NEXT_BOUNDS;
    SyncZoomBoundsToChartConfig();
    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;

    wxCommandEvent zoom_evt(EVT_CHARTPLUS_ZOOM_CHANGED, GetId());
    zoom_evt.SetEventObject(this);
    ProcessWindowEvent(zoom_evt);
}

void WxChartCtrl::ApplyPanDelta(double delta_px_x,
                                double delta_px_y,
                                const geometry::RectBounds &plot_rect) {
    if (!is_valid_domain(m_pan_start_bounds)) {
        return;
    }

    const double SPAN_X = m_pan_start_bounds.m_max_x - m_pan_start_bounds.m_min_x;
    const double SPAN_Y = m_pan_start_bounds.m_max_y - m_pan_start_bounds.m_min_y;

    const double DATA_SHIFT_X = -(delta_px_x / std::max(1.0, plot_rect.m_width)) * SPAN_X;
    const double DATA_SHIFT_Y = (delta_px_y / std::max(1.0, plot_rect.m_height)) * SPAN_Y;

    const ZoomDomainBounds CANDIDATE{
        .m_min_x = m_pan_start_bounds.m_min_x + DATA_SHIFT_X,
        .m_max_x = m_pan_start_bounds.m_max_x + DATA_SHIFT_X,
        .m_min_y = m_pan_start_bounds.m_min_y + DATA_SHIFT_Y,
        .m_max_y = m_pan_start_bounds.m_max_y + DATA_SHIFT_Y,
    };

    m_is_live_paused = true;
    m_active_bounds = clamp_domain_to_limits(CANDIDATE, m_initial_bounds);
    SyncZoomBoundsToChartConfig();
    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;
    Refresh(false);
}

void WxChartCtrl::ApplyWheelZoom(const geometry::ScreenPoint &cursor_pt,
                                 double zoom_scale,
                                 const geometry::RectBounds &plot_rect) {
    const ZoomDomainBounds BASE_BOUNDS =
        m_active_bounds.value_or(m_initial_bounds.value_or(ZoomDomainBounds{}));
    if (!is_valid_domain(BASE_BOUNDS)) {
        return;
    }

    const double NORM_X =
        std::clamp((cursor_pt.m_x_coord - plot_rect.m_left) / std::max(1.0, plot_rect.m_width),
                   0.0,
                   1.0);
    const double NORM_Y = std::clamp(1.0 - ((cursor_pt.m_y_coord - plot_rect.m_top) /
                                            std::max(1.0, plot_rect.m_height)),
                                     0.0,
                                     1.0);

    const double OLD_SPAN_X = BASE_BOUNDS.m_max_x - BASE_BOUNDS.m_min_x;
    const double OLD_SPAN_Y = BASE_BOUNDS.m_max_y - BASE_BOUNDS.m_min_y;
    const double FOCUS_X = BASE_BOUNDS.m_min_x + (NORM_X * OLD_SPAN_X);
    const double FOCUS_Y = BASE_BOUNDS.m_min_y + (NORM_Y * OLD_SPAN_Y);

    const double NEW_SPAN_X = std::max(MIN_DOMAIN_SPAN, OLD_SPAN_X * zoom_scale);
    const double NEW_SPAN_Y = std::max(MIN_DOMAIN_SPAN, OLD_SPAN_Y * zoom_scale);

    const ZoomDomainBounds CANDIDATE{
        .m_min_x = FOCUS_X - (NORM_X * NEW_SPAN_X),
        .m_max_x = FOCUS_X + ((1.0 - NORM_X) * NEW_SPAN_X),
        .m_min_y = FOCUS_Y - (NORM_Y * NEW_SPAN_Y),
        .m_max_y = FOCUS_Y + ((1.0 - NORM_Y) * NEW_SPAN_Y),
    };

    m_is_live_paused = true;
    m_active_bounds = clamp_domain_to_limits(CANDIDATE, m_initial_bounds);
    SyncZoomBoundsToChartConfig();
    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;
    Refresh(false);

    wxCommandEvent zoom_evt(EVT_CHARTPLUS_ZOOM_CHANGED, GetId());
    zoom_evt.SetEventObject(this);
    ProcessWindowEvent(zoom_evt);
}

void WxChartCtrl::SyncZoomBoundsToChartConfig() {
    if ((m_chart == nullptr) || !m_active_bounds.has_value() || !m_is_live_paused) {
        return;
    }

    kernel::ChartConfig cfg = m_chart->GetConfig();
    if (!m_has_saved_axis_config) {
        m_saved_x_axis_config = cfg.m_x_axis_config;
        m_saved_y_axis_config = cfg.m_y_axis_config;
        m_has_saved_axis_config = true;
    }

    cfg.m_x_axis_config.m_snap_bounds_to_ticks = false;
    cfg.m_x_axis_config.m_lower_headroom_ratio = 0.0;
    cfg.m_x_axis_config.m_upper_headroom_ratio = 0.0;
    cfg.m_y_axis_config.m_snap_bounds_to_ticks = false;
    cfg.m_y_axis_config.m_lower_headroom_ratio = 0.0;
    cfg.m_y_axis_config.m_upper_headroom_ratio = 0.0;
    m_chart->SetConfig(std::move(cfg));
}

void WxChartCtrl::RestoreSavedAxisConfig() {
    if ((m_chart == nullptr) || !m_has_saved_axis_config) {
        return;
    }

    kernel::ChartConfig cfg = m_chart->GetConfig();
    cfg.m_x_axis_config = m_saved_x_axis_config;
    cfg.m_y_axis_config = m_saved_y_axis_config;
    m_chart->SetConfig(std::move(cfg));
}

void WxChartCtrl::ReleaseMouseCaptureIfHeld() noexcept {
    if (HasCapture()) {
        ReleaseMouse();
    }
}

}  // namespace chartplus::ui::wx
