// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ui/wx/wx_chart_ctrl.cpp
// Purpose:     Implementation of flagship DPI-aware wxChartPlusCtrl widget
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-25
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ui/wx/wx_chart_ctrl.hpp"

#include "chartplus/export/pdf_exporter.hpp"
#include "chartplus/export/png_exporter.hpp"
#include "chartplus/export/svg_exporter.hpp"
#include "chartplus/ui/wx/wx_chart_sync.hpp"
#include "chartplus/ui/wx/wx_font_resolver.hpp"
#include <wx/brush.h>
#include <wx/clipbrd.h>
#include <wx/colour.h>
#include <wx/dataobj.h>
#include <wx/dcbuffer.h>
#include <wx/dcclient.h>
#include <wx/dcmemory.h>
#include <wx/filedlg.h>
#include <wx/graphics.h>
#include <wx/image.h>
#include <wx/imagpng.h>
#include <wx/menu.h>
#include <wx/msgdlg.h>
#include <wx/pen.h>
#include <wx/print.h>
#include <wx/settings.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <format>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace chartplus::ui::wx {

wxIMPLEMENT_DYNAMIC_CLASS(wxChartPlusCtrl, wxControl);

namespace {

constexpr double MIN_DRAG_ZOOM_PX = 8.0;
constexpr double MIN_DOMAIN_SPAN = 1.0e-12;
constexpr double IMMEDIATE_MODE_HZ_THRESHOLD = 30.0;
constexpr double EMA_SMOOTHING_ALPHA = 0.25;
constexpr double KEYBOARD_PAN_FRACTION = 0.12;

[[nodiscard]] bool is_valid_domain(const ZoomDomainBounds &bounds) noexcept {
    return std::isfinite(bounds.m_min_x) && std::isfinite(bounds.m_max_x) &&
           std::isfinite(bounds.m_min_y) && std::isfinite(bounds.m_max_y) &&
           ((bounds.m_max_x - bounds.m_min_x) > MIN_DOMAIN_SPAN) &&
           ((bounds.m_max_y - bounds.m_min_y) > MIN_DOMAIN_SPAN);
}

[[nodiscard]] ZoomDomainBounds clamp_domain_to_limits(
    ZoomDomainBounds candidate, const std::optional<ZoomDomainBounds> &limits) noexcept {
    if (!limits.has_value() || !is_valid_domain(*limits)) {
        return candidate;
    }

    const ZoomDomainBounds &max_bounds = *limits;
    const double MAX_SPAN_X = max_bounds.m_max_x - max_bounds.m_min_x;
    const double MAX_SPAN_Y = max_bounds.m_max_y - max_bounds.m_min_y;

    const double SPAN_X =
        std::clamp(candidate.m_max_x - candidate.m_min_x, MIN_DOMAIN_SPAN, MAX_SPAN_X);
    const double SPAN_Y =
        std::clamp(candidate.m_max_y - candidate.m_min_y, MIN_DOMAIN_SPAN, MAX_SPAN_Y);

    const double MIN_X =
        std::clamp(candidate.m_min_x, max_bounds.m_min_x, max_bounds.m_max_x - SPAN_X);
    const double MIN_Y =
        std::clamp(candidate.m_min_y, max_bounds.m_min_y, max_bounds.m_max_y - SPAN_Y);

    return ZoomDomainBounds{
        .m_min_x = MIN_X,
        .m_max_x = MIN_X + SPAN_X,
        .m_min_y = MIN_Y,
        .m_max_y = MIN_Y + SPAN_Y,
    };
}

[[nodiscard]] geometry::ScreenPoint to_screen_point(const wxPoint &pnt) noexcept {
    return geometry::ScreenPoint{
        .m_x_coord = static_cast<double>(pnt.x),
        .m_y_coord = static_cast<double>(pnt.y),
    };
}

[[nodiscard]] bool is_radial_stage_kernel(const kernel::IChartBase *chart) noexcept {
    return (chart != nullptr) && !chart->HasCartesianAxes();
}

struct ResolvedExportTarget {
    std::string m_file_path;
    exporter::ExportFormat m_format = exporter::ExportFormat::PNG;
    bool m_path_rewritten = false;
};

[[nodiscard]] constexpr int filter_index_for_format(exporter::ExportFormat format) noexcept {
    switch (format) {
        case exporter::ExportFormat::PNG:
            return 0;
        case exporter::ExportFormat::SVG:
            return 1;
        case exporter::ExportFormat::PDF:
            return 2;
    }
    return 0;
}

[[nodiscard]] constexpr exporter::ExportFormat format_for_filter_index(int filter_index) noexcept {
    if (filter_index == 1) {
        return exporter::ExportFormat::SVG;
    }
    if (filter_index == 2) {
        return exporter::ExportFormat::PDF;
    }
    return exporter::ExportFormat::PNG;
}

[[nodiscard]] constexpr std::string_view extension_for_format(
    exporter::ExportFormat format) noexcept {
    switch (format) {
        case exporter::ExportFormat::PNG:
            return ".png";
        case exporter::ExportFormat::SVG:
            return ".svg";
        case exporter::ExportFormat::PDF:
            return ".pdf";
    }
    return ".png";
}

[[nodiscard]] ResolvedExportTarget resolve_export_target(std::string_view raw_path,
                                                         int selected_filter_idx,
                                                         int initial_filter_idx) {
    std::filesystem::path fs_path{raw_path};
    std::string ext = fs_path.extension().string();
    for (char &chr : ext) {
        chr = static_cast<char>(std::tolower(static_cast<unsigned char>(chr)));
    }

    const exporter::ExportFormat SELECTED_FMT = format_for_filter_index(selected_filter_idx);
    const std::string_view INITIAL_EXT =
        extension_for_format(format_for_filter_index(initial_filter_idx));

    // If the user switched the filter dropdown in wxFileDialog while leaving the initial default
    // extension untouched (common on wxGTK3 where changing the filter keeps "chart.png"), honor
    // the newly selected filter and update the file extension to match.
    if ((selected_filter_idx != initial_filter_idx) && (ext.empty() || (ext == INITIAL_EXT))) {
        fs_path.replace_extension(extension_for_format(SELECTED_FMT));
        const std::string REWRITTEN = fs_path.string();
        return ResolvedExportTarget{
            .m_file_path = REWRITTEN,
            .m_format = SELECTED_FMT,
            .m_path_rewritten = (REWRITTEN != raw_path),
        };
    }

    if (ext == ".svg") {
        return ResolvedExportTarget{
            .m_file_path = std::string{raw_path},
            .m_format = exporter::ExportFormat::SVG,
            .m_path_rewritten = false,
        };
    }
    if (ext == ".pdf") {
        return ResolvedExportTarget{
            .m_file_path = std::string{raw_path},
            .m_format = exporter::ExportFormat::PDF,
            .m_path_rewritten = false,
        };
    }
    if (ext == ".png") {
        return ResolvedExportTarget{
            .m_file_path = std::string{raw_path},
            .m_format = exporter::ExportFormat::PNG,
            .m_path_rewritten = false,
        };
    }

    fs_path.replace_extension(extension_for_format(SELECTED_FMT));
    const std::string REWRITTEN = fs_path.string();
    return ResolvedExportTarget{
        .m_file_path = REWRITTEN,
        .m_format = SELECTED_FMT,
        .m_path_rewritten = (REWRITTEN != raw_path),
    };
}

[[nodiscard]] double resolve_gc_coord_scale(const wxGraphicsContext &graphics_ctx,
                                            const geometry::Viewport &viewport,
                                            double fallback_scale) noexcept {
    double gc_width = 0.0;
    double gc_height = 0.0;
    graphics_ctx.GetSize(&gc_width, &gc_height);
    if ((gc_width > 1.0) && (viewport.TotalWidth() > 1.0)) {
        const double RATIO = gc_width / viewport.TotalWidth();
        if (std::isfinite(RATIO) && (RATIO > 0.1)) {
            return RATIO;
        }
    }
    return fallback_scale;
}

template<typename DcType>
    requires requires(wxGraphicsRenderer &renderer, const DcType &target_dc) {
        renderer.CreateContext(target_dc);
        wxGraphicsContext::Create(target_dc);
    }
[[nodiscard]] std::unique_ptr<wxGraphicsContext> create_graphics_context_from_dc(
    const DcType &target_dc, RenderBackend backend) {
    if ((backend == RenderBackend::AUTO) || (backend == RenderBackend::HARDWARE_ACCEL)) {
        wxGraphicsRenderer *default_renderer = wxGraphicsRenderer::GetDefaultRenderer();
        if (default_renderer != nullptr) {
            if (wxGraphicsContext *ctx = default_renderer->CreateContext(target_dc);
                ctx != nullptr) {
                return std::unique_ptr<wxGraphicsContext>{ctx};
            }
        }
    }

    return std::unique_ptr<wxGraphicsContext>{
        wxGraphicsContext::Create(target_dc),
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

wxChartPlusCtrl::wxChartPlusCtrl(wxWindow *parent,
                                 wxWindowID win_id,
                                 const wxPoint &pos,
                                 const wxSize &size,
                                 long style,
                                 const wxValidator &validator,
                                 const wxString &name) {
    Create(parent, win_id, pos, size, style, validator, name);
}

wxChartPlusCtrl::~wxChartPlusCtrl() {
    if (m_sync_group != nullptr) {
        m_sync_group->Detach(this);
        m_sync_group = nullptr;
    }
}

bool wxChartPlusCtrl::Create(wxWindow *parent,
                             wxWindowID win_id,
                             const wxPoint &pos,
                             const wxSize &size,
                             long style,
                             const wxValidator &validator,
                             const wxString &name) {
    ApplyStyleFlags(style);

    // Strip custom wxCP_* bits before passing standard window style flags to wxControl
    constexpr unsigned long CUSTOM_MASK = 0x00FFUL;
    const unsigned long WX_STYLE_BITS = (static_cast<unsigned long>(style) & ~CUSTOM_MASK) |
                                        static_cast<unsigned long>(wxFULL_REPAINT_ON_RESIZE) |
                                        static_cast<unsigned long>(wxWANTS_CHARS);

    if (!wxControl::Create(
            parent, win_id, pos, size, static_cast<long>(WX_STYLE_BITS), validator, name)) {
        return false;
    }

    SetBackgroundStyle(wxBG_STYLE_PAINT);
    BindEvents();
    SetInitialSize(size);
    return true;
}

void wxChartPlusCtrl::ApplyStyleFlags(long style) noexcept {
    const auto BITS = static_cast<unsigned long>(style);
    if ((BITS & 0x00FFUL) == 0UL) {
        return;
    }
    m_interaction_config.m_enable_crosshair = ((BITS & wxCP_CROSSHAIR) != 0UL);
    m_interaction_config.m_enable_drag_zoom = ((BITS & wxCP_DRAG_ZOOM) != 0UL);
    m_interaction_config.m_enable_wheel_zoom = ((BITS & wxCP_WHEEL_ZOOM) != 0UL);
    m_interaction_config.m_enable_pan = ((BITS & wxCP_PAN) != 0UL);
    m_interaction_config.m_enable_legend_toggle = ((BITS & wxCP_LEGEND_TOGGLE) != 0UL);
    m_interaction_config.m_enable_context_menu = ((BITS & wxCP_CONTEXT_MENU) != 0UL);
    m_interaction_config.m_enable_keyboard_shortcuts = ((BITS & wxCP_KEYBOARD_SHORTCUTS) != 0UL);
    m_auto_system_theme = ((BITS & wxCP_AUTO_SYSTEM_THEME) != 0UL);
}

wxSize wxChartPlusCtrl::DoGetBestClientSize() const {
    return FromDIP(wxSize(480, 320));
}

void wxChartPlusCtrl::BindEvents() {
    Bind(wxEVT_PAINT, &wxChartPlusCtrl::OnPaint, this);
    Bind(wxEVT_SIZE, &wxChartPlusCtrl::OnSize, this);
    Bind(wxEVT_DPI_CHANGED, &wxChartPlusCtrl::OnDpiChanged, this);
    Bind(wxEVT_SYS_COLOUR_CHANGED, &wxChartPlusCtrl::OnSysColourChanged, this);
    Bind(wxEVT_CONTEXT_MENU, &wxChartPlusCtrl::OnContextMenu, this);
    Bind(wxEVT_MOTION, &wxChartPlusCtrl::OnMouseMove, this);
    Bind(wxEVT_LEFT_DOWN, &wxChartPlusCtrl::OnMouseLeftDown, this);
    Bind(wxEVT_LEFT_UP, &wxChartPlusCtrl::OnMouseLeftUp, this);
    Bind(wxEVT_LEFT_DCLICK, &wxChartPlusCtrl::OnMouseLeftDClick, this);
    Bind(wxEVT_MIDDLE_DOWN, &wxChartPlusCtrl::OnMouseMiddleDown, this);
    Bind(wxEVT_MIDDLE_UP, &wxChartPlusCtrl::OnMouseMiddleUp, this);
    Bind(wxEVT_MOUSEWHEEL, &wxChartPlusCtrl::OnMouseWheel, this);
    Bind(wxEVT_LEAVE_WINDOW, &wxChartPlusCtrl::OnMouseLeave, this);
    Bind(wxEVT_MOUSE_CAPTURE_LOST, &wxChartPlusCtrl::OnMouseCaptureLost, this);
    Bind(wxEVT_KEY_DOWN, &wxChartPlusCtrl::OnKeyDown, this);
}

void wxChartPlusCtrl::SetChart(kernel::IChartBase *chart) {
    m_owned_chart.reset();
    m_chart = chart;
    m_has_saved_axis_config = false;
    m_is_live_paused = false;
    m_hover_overlay.m_active = false;
    m_initial_bounds.reset();
    m_active_bounds.reset();
    if ((m_chart != nullptr) && m_chart->HasCartesianAxes()) {
        if (const auto BOUNDS = m_chart->GetPrimaryDataBounds(); BOUNDS.has_value()) {
            const ZoomDomainBounds AUTO_BOUNDS{
                .m_min_x = BOUNDS->MinX(),
                .m_max_x = BOUNDS->MaxX(),
                .m_min_y = BOUNDS->MinY(),
                .m_max_y = BOUNDS->MaxY(),
            };
            if (is_valid_domain(AUTO_BOUNDS)) {
                m_initial_bounds = AUTO_BOUNDS;
                m_active_bounds = AUTO_BOUNDS;
            }
        }
    }
    ApplySystemThemeIfEnabled();
    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;
    Refresh(false);
}

void wxChartPlusCtrl::SetChart(std::shared_ptr<kernel::IChartBase> chart) {
    m_owned_chart = std::move(chart);
    m_chart = m_owned_chart.get();
    m_has_saved_axis_config = false;
    m_is_live_paused = false;
    m_hover_overlay.m_active = false;
    m_initial_bounds.reset();
    m_active_bounds.reset();
    if ((m_chart != nullptr) && m_chart->HasCartesianAxes()) {
        if (const auto BOUNDS = m_chart->GetPrimaryDataBounds(); BOUNDS.has_value()) {
            const ZoomDomainBounds AUTO_BOUNDS{
                .m_min_x = BOUNDS->MinX(),
                .m_max_x = BOUNDS->MaxX(),
                .m_min_y = BOUNDS->MinY(),
                .m_max_y = BOUNDS->MaxY(),
            };
            if (is_valid_domain(AUTO_BOUNDS)) {
                m_initial_bounds = AUTO_BOUNDS;
                m_active_bounds = AUTO_BOUNDS;
            }
        }
    }
    ApplySystemThemeIfEnabled();
    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;
    Refresh(false);
}

void wxChartPlusCtrl::Toggle3D() {
    if (m_chart == nullptr) {
        return;
    }
    kernel::ChartConfig cfg = m_chart->GetConfig();
    cfg.m_projection_3d.m_dimension =
        (cfg.m_projection_3d.m_dimension == kernel::RenderDimension::DIM_3D)
            ? kernel::RenderDimension::DIM_2D
            : kernel::RenderDimension::DIM_3D;
    m_chart->SetConfig(std::move(cfg));
    RefreshChart();
}

void wxChartPlusCtrl::SetAutoSystemTheme(bool enabled) {
    m_auto_system_theme = enabled;
    ApplySystemThemeIfEnabled();
}

void wxChartPlusCtrl::ApplySystemThemeIfEnabled() {
    if (!m_auto_system_theme || (m_chart == nullptr)) {
        return;
    }
    const bool IS_DARK = wxSystemSettings::GetAppearance().IsDark();
    const kernel::ThemePreset TARGET_PRESET =
        IS_DARK ? kernel::ThemePreset::MIDNIGHT_PRO : kernel::ThemePreset::CLINICAL_LIGHT;
    kernel::ChartConfig cfg = m_chart->GetConfig();
    if (cfg.m_theme_preset != TARGET_PRESET) {
        cfg.m_theme_preset = TARGET_PRESET;
        m_chart->SetConfig(std::move(cfg));
        m_is_frame_dirty = true;
        m_is_bitmap_dirty = true;
        Refresh(false);
    }
}

void wxChartPlusCtrl::SetSyncGroup(WxChartSyncGroup *sync_group) {
    if (m_sync_group == sync_group) {
        return;
    }
    if (m_sync_group != nullptr) {
        m_sync_group->Detach(this);
    }
    if (sync_group != nullptr) {
        sync_group->Attach(this);
    }
}

bool wxChartPlusCtrl::IsCartesianInteractionEnabled() const noexcept {
    if (m_interaction_config.m_domain_mode == InteractionDomainMode::CARTESIAN_2D) {
        return true;
    }
    if (m_interaction_config.m_domain_mode == InteractionDomainMode::RADIAL_STAGE) {
        return false;
    }
    return !is_radial_stage_kernel(m_chart);
}

void wxChartPlusCtrl::SetInitialDataBounds(ZoomDomainBounds bounds) {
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

void wxChartPlusCtrl::ResetZoom() {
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

    PostZoomChangedEvents(false);
    if (m_sync_group != nullptr) {
        m_sync_group->BroadcastResetZoom(this);
    }
}

void wxChartPlusCtrl::PostZoomChangedEvents(bool zoom_active) {
    wxChartPlusEvent typed_evt(wxEVT_CHARTPLUS_ZOOM_CHANGED, GetId());
    typed_evt.SetEventObject(this);
    typed_evt.SetZoomActive(zoom_active);
    typed_evt.SetZoomBounds(m_active_bounds);
    ProcessWindowEvent(typed_evt);

    wxCommandEvent legacy_evt(EVT_CHARTPLUS_ZOOM_CHANGED, GetId());
    legacy_evt.SetEventObject(this);
    legacy_evt.SetInt(zoom_active ? 1 : 0);
    ProcessWindowEvent(legacy_evt);
}

void wxChartPlusCtrl::SetRenderBackend(RenderBackend backend) {
    if (m_render_backend != backend) {
        m_render_backend = backend;
        m_is_bitmap_dirty = true;
        Refresh(false);
    }
}

void wxChartPlusCtrl::SetUiRenderMode(UiRenderMode mode) {
    if (m_ui_render_mode != mode) {
        m_ui_render_mode = mode;
        m_is_bitmap_dirty = true;
        Refresh(false);
    }
}

void wxChartPlusCtrl::SetAntialiasQuality(AntialiasQuality quality) {
    m_renderer.SetAntialiasQuality(quality);
    m_is_bitmap_dirty = true;
    Refresh(false);
}

void wxChartPlusCtrl::SetInteractionConfig(ChartInteractionConfig config) noexcept {
    m_interaction_config = config;
    if (!m_interaction_config.m_enable_crosshair && m_hover_overlay.m_active) {
        m_hover_overlay.m_active = false;
        Refresh(false);
    }
}

void wxChartPlusCtrl::SetLegendToggleCallback(LegendToggleCallback callback) {
    m_legend_toggle_callback = std::move(callback);
}

void wxChartPlusCtrl::SetReadoutFormatter(ReadoutFormatter formatter) {
    m_readout_formatter = std::move(formatter);
}

void wxChartPlusCtrl::RefreshChart() {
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

UiRenderMode wxChartPlusCtrl::GetEffectiveUiRenderMode() const noexcept {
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

geometry::Viewport wxChartPlusCtrl::BuildLogicalViewport() const noexcept {
    const wxSize CLIENT_SIZE = GetClientSize();
    const double WIDTH = std::max(static_cast<double>(CLIENT_SIZE.GetWidth()), 120.0);
    const double HEIGHT = std::max(static_cast<double>(CLIENT_SIZE.GetHeight()), 90.0);

    if (const auto VPT = geometry::Viewport::Create(WIDTH, HEIGHT); VPT.has_value()) {
        return *VPT;
    }
    return m_frame_list.GetViewport();
}

geometry::RectBounds wxChartPlusCtrl::ComputeEffectivePlotRect(
    const geometry::Viewport &base_viewport) const noexcept {
    if (m_chart == nullptr) {
        return base_viewport.GetPlotRect();
    }

    const kernel::ChartConfig &cfg = m_chart->GetConfig();
    const bool HAS_CARTESIAN = m_chart->HasCartesianAxes();
    const kernel::ChartTheme SCALED_THEME =
        kernel::ChartTheme::FromPreset(cfg.m_theme_preset)
            .ScaledForViewport(base_viewport.TotalWidth(), base_viewport.TotalHeight());
    const kernel::LegendLayout LEGEND_LAYOUT = kernel::ChartBase::ComputeLegendLayout(
        base_viewport, cfg, SCALED_THEME, m_chart->GetLegendEntries(), HAS_CARTESIAN);

    geometry::Margins margins = base_viewport.GetMargins();
    if (!HAS_CARTESIAN) {
        margins.m_left = std::min(margins.m_left, 16.0);
        margins.m_right = std::min(margins.m_right, 16.0);
        margins.m_bottom = std::min(margins.m_bottom, 16.0);
    }
    margins.m_top = std::max(margins.m_top, LEGEND_LAYOUT.m_reserved_top_px);
    if (const auto EFFECTIVE_VP = geometry::Viewport::Create(base_viewport.TotalWidth(),
                                                             base_viewport.TotalHeight(),
                                                             margins);
        EFFECTIVE_VP.has_value()) {
        return EFFECTIVE_VP->GetPlotRect();
    }
    return base_viewport.GetPlotRect();
}

bool wxChartPlusCtrl::RebuildFrameIfNeeded(const geometry::Viewport &viewport) {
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

    if (m_chart->HasCartesianAxes() && !m_has_saved_axis_config) {
        if (const auto BOUNDS = m_chart->GetPrimaryDataBounds(); BOUNDS.has_value()) {
            const ZoomDomainBounds AUTO_BOUNDS{
                .m_min_x = BOUNDS->MinX(),
                .m_max_x = BOUNDS->MaxX(),
                .m_min_y = BOUNDS->MinY(),
                .m_max_y = BOUNDS->MaxY(),
            };
            if (is_valid_domain(AUTO_BOUNDS)) {
                m_initial_bounds = AUTO_BOUNDS;
                m_active_bounds = AUTO_BOUNDS;
            }
        }
    }

    m_is_frame_dirty = false;
    m_is_bitmap_dirty = true;
    return true;
}

exporter::ExportOptions wxChartPlusCtrl::PrepareExportOptions(
    const exporter::ExportOptions &options) const {
    exporter::ExportOptions resolved = options;
    if (resolved.m_font == nullptr) {
        resolved.m_font = WxFontResolver::ResolveDefaultUnicodeFont();
    }
    if (resolved.m_title.empty() && (m_chart != nullptr)) {
        resolved.m_title = m_chart->GetConfig().m_title;
    }
    return resolved;
}

auto wxChartPlusCtrl::ExportSvg(const exporter::ExportOptions &options)
    -> std::expected<std::string, exporter::ExportError> {
    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    if (!RebuildFrameIfNeeded(VIEWPORT)) {
        return std::unexpected(exporter::ExportError::RENDER_FAILURE);
    }
    return exporter::ExportToSvg(m_frame_list, PrepareExportOptions(options));
}

auto wxChartPlusCtrl::ExportPdf(const exporter::ExportOptions &options)
    -> std::expected<std::vector<std::uint8_t>, exporter::ExportError> {
    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    if (!RebuildFrameIfNeeded(VIEWPORT)) {
        return std::unexpected(exporter::ExportError::RENDER_FAILURE);
    }
    return exporter::ExportToPdf(m_frame_list, PrepareExportOptions(options));
}

auto wxChartPlusCtrl::ExportPng(const exporter::ExportOptions &options)
    -> std::expected<std::vector<std::uint8_t>, exporter::ExportError> {
    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    if (!RebuildFrameIfNeeded(VIEWPORT)) {
        return std::unexpected(exporter::ExportError::RENDER_FAILURE);
    }
    return exporter::ExportToPng(m_frame_list, PrepareExportOptions(options));
}

auto wxChartPlusCtrl::ExportToFile(std::string_view file_path,
                                   exporter::ExportFormat format,
                                   const exporter::ExportOptions &options)
    -> std::expected<void, exporter::ExportError> {
    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    if (!RebuildFrameIfNeeded(VIEWPORT)) {
        return std::unexpected(exporter::ExportError::RENDER_FAILURE);
    }
    const auto RES =
        exporter::ExportToFile(m_frame_list, file_path, format, PrepareExportOptions(options));
    if (RES) {
        wxChartPlusEvent done_evt(wxEVT_CHARTPLUS_EXPORT_COMPLETED, GetId());
        done_evt.SetEventObject(this);
        done_evt.SetExportFormat(format);
        done_evt.SetFilePath(wxString::FromUTF8(file_path.data(), file_path.size()));
        ProcessWindowEvent(done_evt);
    }
    return RES;
}

bool wxChartPlusCtrl::ShowExportDialog(wxWindow *dialog_parent) {
    if (m_chart == nullptr) {
        return false;
    }
    wxWindow *parent_win = (dialog_parent != nullptr) ? dialog_parent : this;

    wxMenu format_menu{};
    format_menu.Append(ID_CTX_EXPORT_SVG, wxS("Export as SVG Vector (.svg)..."));
    format_menu.Append(ID_CTX_EXPORT_PDF, wxS("Export as PDF Document (.pdf)..."));
    format_menu.Append(ID_CTX_EXPORT_PNG, wxS("Export as PNG Image (.png)..."));

    const int CHOICE = parent_win->GetPopupMenuSelectionFromUser(format_menu);
    if (CHOICE == ID_CTX_EXPORT_SVG) {
        return ShowExportDialog(parent_win, exporter::ExportFormat::SVG);
    }
    if (CHOICE == ID_CTX_EXPORT_PDF) {
        return ShowExportDialog(parent_win, exporter::ExportFormat::PDF);
    }
    if (CHOICE == ID_CTX_EXPORT_PNG) {
        return ShowExportDialog(parent_win, exporter::ExportFormat::PNG);
    }
    return false;
}

bool wxChartPlusCtrl::ShowExportDialog(wxWindow *dialog_parent,
                                       exporter::ExportFormat initial_format) {
    if (m_chart == nullptr) {
        return false;
    }
    wxWindow *parent_win = (dialog_parent != nullptr) ? dialog_parent : this;
    const wxString WILDCARD =
        wxS("PNG Image (*.png)|*.png|SVG Vector (*.svg)|*.svg|PDF Document (*.pdf)|*.pdf");
    const int INITIAL_FILTER_IDX = filter_index_for_format(initial_format);
    const std::string DEFAULT_FILENAME =
        std::string{"chart"}.append(extension_for_format(initial_format));

    wxFileDialog dlg(parent_win,
                     wxS("Export Chart"),
                     wxEmptyString,
                     wxString::FromUTF8(DEFAULT_FILENAME.data(), DEFAULT_FILENAME.size()),
                     WILDCARD,
                     wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    dlg.SetFilterIndex(INITIAL_FILTER_IDX);
    if (dlg.ShowModal() != wxID_OK) {
        return false;
    }

    const std::string RAW_PATH = dlg.GetPath().utf8_string();
    const ResolvedExportTarget TARGET =
        resolve_export_target(RAW_PATH, dlg.GetFilterIndex(), INITIAL_FILTER_IDX);

    if (TARGET.m_path_rewritten && std::filesystem::exists(TARGET.m_file_path)) {
        const wxString PROMPT_MSG = wxString::FromUTF8(TARGET.m_file_path) +
                                    wxS(" already exists.\nDo you want to replace it?");
        if (wxMessageBox(PROMPT_MSG,
                         wxS("Confirm Export Overwrite"),
                         wxYES_NO | wxICON_QUESTION,
                         parent_win) != wxYES) {
            return false;
        }
    }

    exporter::ExportOptions opts{};
    if (TARGET.m_format == exporter::ExportFormat::PNG) {
        opts.m_scale = 2.0;
    }
    return ExportToFile(TARGET.m_file_path, TARGET.m_format, opts).has_value();
}

wxBitmap wxChartPlusCtrl::RenderToBitmap(double scale) {
    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    if (!RebuildFrameIfNeeded(VIEWPORT)) {
        return wxNullBitmap;
    }

    const double CLAMP_SCALE = std::clamp(std::isfinite(scale) ? scale : 2.0, 1.0, 4.0);
    const int PHYS_W =
        std::max(1, static_cast<int>(std::lround(VIEWPORT.TotalWidth() * CLAMP_SCALE)));
    const int PHYS_H =
        std::max(1, static_cast<int>(std::lround(VIEWPORT.TotalHeight() * CLAMP_SCALE)));

    // Allocate an unscaled physical-pixel bitmap (scaleFactor == 1.0) so wxGraphicsContext does
    // not apply an implicit Cairo/Quartz DIP multiplier on top of WxRenderer's explicit DPI scale.
    wxBitmap bitmap(PHYS_W, PHYS_H, 32);
    if (!bitmap.IsOk()) {
        return wxNullBitmap;
    }

    wxMemoryDC mem_dc(bitmap);
    if (mem_dc.IsOk()) {
        std::unique_ptr<wxGraphicsContext> mem_gc =
            create_graphics_context_from_dc(mem_dc, RenderBackend::CPU_SOFTWARE);
        if (mem_gc != nullptr) {
            const double RENDER_SCALE = resolve_gc_coord_scale(*mem_gc, VIEWPORT, CLAMP_SCALE);
            WxRenderer snap_renderer{};
            snap_renderer.SetDpiScale(RENDER_SCALE);
            snap_renderer.SetAntialiasQuality(AntialiasQuality::HIGH_QUALITY);
            const ScopedWxContext CTX_GUARD(snap_renderer, mem_gc.get());
            if (const auto RES = m_frame_list.ReplayTo(snap_renderer); !RES) {
                mem_dc.SelectObject(wxNullBitmap);
                return wxNullBitmap;
            }
        }
        mem_dc.SelectObject(wxNullBitmap);
    }
    return bitmap;
}

bool wxChartPlusCtrl::CopyToClipboard(double scale) {
    const wxBitmap SNAP = RenderToBitmap(scale);
    if (!SNAP.IsOk() || (wxTheClipboard == nullptr)) {
        return false;
    }
    // wxGTK's wxBitmapDataObject encodes clipboard bitmaps as PNG via wxImage.
    // Ensure wxPNGHandler is registered so callers do not need wxInitAllImageHandlers().
    if (wxImage::FindHandler(wxBITMAP_TYPE_PNG) == nullptr) {
        wxImage::AddHandler(new wxPNGHandler);
    }
    if (!wxTheClipboard->Open()) {
        return false;
    }
    auto data_obj = std::make_unique<wxBitmapDataObject>(SNAP);
    const bool COPIED = wxTheClipboard->SetData(data_obj.release());
    wxTheClipboard->Close();
    return COPIED;
}

std::unique_ptr<WxChartPrintout> wxChartPlusCtrl::CreatePrintout(const wxString &title,
                                                                 bool light_theme_for_print) const {
    if (m_owned_chart == nullptr) {
        return nullptr;
    }
    const wxString JOB_TITLE =
        title.empty() ? wxString::FromUTF8(m_owned_chart->GetConfig().m_title) : title;
    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    const wxSize LOG_SIZE(std::max(120, static_cast<int>(std::lround(VIEWPORT.TotalWidth()))),
                          std::max(90, static_cast<int>(std::lround(VIEWPORT.TotalHeight()))));
    const std::optional<kernel::ThemePreset> OVERRIDE_THEME =
        light_theme_for_print
            ? std::optional<kernel::ThemePreset>{kernel::ThemePreset::CLINICAL_LIGHT}
            : std::nullopt;
    return std::make_unique<WxChartPrintout>(m_owned_chart, JOB_TITLE, LOG_SIZE, OVERRIDE_THEME);
}

bool wxChartPlusCtrl::PrintChart(bool show_prompt) {
    auto printout = CreatePrintout();
    if (printout == nullptr) {
        return false;
    }
    wxPrinter printer{};
    return printer.Print(this, printout.get(), show_prompt);
}

void wxChartPlusCtrl::OnPaint(wxPaintEvent & /*evt*/) {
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

void wxChartPlusCtrl::RenderImmediatePath(wxDC &target_dc, const geometry::Viewport &viewport) {
    if ((viewport.TotalWidth() <= 0.0) || (viewport.TotalHeight() <= 0.0)) {
        return;
    }

    std::unique_ptr<wxGraphicsContext> graphics_ctx =
        create_graphics_context(target_dc, m_render_backend);
    if (graphics_ctx == nullptr) {
        return;
    }

    const double CONTENT_SCALE =
        resolve_gc_coord_scale(*graphics_ctx, viewport, std::max(1.0, GetContentScaleFactor()));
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

void wxChartPlusCtrl::RefreshRetainedBitmapIfNeeded(const geometry::Viewport &viewport,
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
        const double RENDER_SCALE = resolve_gc_coord_scale(*mem_gc, viewport, content_scale);
        m_renderer.SetDpiScale(RENDER_SCALE);
        m_renderer.AttachContext(mem_gc.get());
        if (const auto REPLAY_RES = m_frame_list.ReplayTo(m_renderer); REPLAY_RES) {
            m_is_bitmap_dirty = false;
        }
        m_renderer.DetachContext();
    }
    mem_dc.SelectObject(wxNullBitmap);
}

void wxChartPlusCtrl::RenderRetainedPath(wxDC &target_dc, const geometry::Viewport &viewport) {
    const double CONTENT_SCALE = std::max(1.0, GetContentScaleFactor());
    RefreshRetainedBitmapIfNeeded(viewport, CONTENT_SCALE);

    if (m_retained_bitmap.IsOk()) {
        target_dc.DrawBitmap(m_retained_bitmap, 0, 0, false);
    } else {
        std::unique_ptr<wxGraphicsContext> fallback_gc =
            create_graphics_context(target_dc, m_render_backend);
        if (fallback_gc != nullptr) {
            const double RENDER_SCALE =
                resolve_gc_coord_scale(*fallback_gc, viewport, CONTENT_SCALE);
            m_renderer.SetDpiScale(RENDER_SCALE);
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

void wxChartPlusCtrl::DrawHoverOverlay(wxGraphicsContext &graphics_ctx,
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
    const double SCALE =
        resolve_gc_coord_scale(graphics_ctx, viewport, std::max(1.0, GetContentScaleFactor()));
    const double CUR_X = CURSOR.m_x_coord * SCALE;
    const double CUR_Y = CURSOR.m_y_coord * SCALE;

    if (IsCartesianInteractionEnabled()) {
        wxGraphicsPenInfo guide_pen(wxColour(THEME.m_tooltip_border_stroke.m_color.m_red,
                                             THEME.m_tooltip_border_stroke.m_color.m_green,
                                             THEME.m_tooltip_border_stroke.m_color.m_blue,
                                             190U),
                                    std::max(1.0, SCALE));
        guide_pen.Style(wxPENSTYLE_SHORT_DASH);
        graphics_ctx.SetPen(graphics_ctx.CreatePen(guide_pen));
        graphics_ctx.StrokeLine(CUR_X, PLOT_RECT.m_top * SCALE, CUR_X, PLOT_RECT.Bottom() * SCALE);
        graphics_ctx.StrokeLine(PLOT_RECT.m_left * SCALE, CUR_Y, PLOT_RECT.Right() * SCALE, CUR_Y);
    }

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

void wxChartPlusCtrl::DrawSelectionBoxOverlay(wxGraphicsContext &graphics_ctx) const {
    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    const double CONTENT_SCALE =
        resolve_gc_coord_scale(graphics_ctx, VIEWPORT, std::max(1.0, GetContentScaleFactor()));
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

void wxChartPlusCtrl::OnSize(wxSizeEvent &evt) {
    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;
    Refresh(false);
    evt.Skip();
}

void wxChartPlusCtrl::OnDpiChanged(wxDPIChangedEvent &evt) {
    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;
    Refresh(false);
    evt.Skip();
}

void wxChartPlusCtrl::OnSysColourChanged(wxSysColourChangedEvent &evt) {
    ApplySystemThemeIfEnabled();
    evt.Skip();
}

void wxChartPlusCtrl::OnContextMenu(wxContextMenuEvent & /*evt*/) {
    if (!m_interaction_config.m_enable_context_menu || (m_chart == nullptr)) {
        return;
    }

    wxMenu menu{};
    if (IsCartesianInteractionEnabled()) {
        menu.Append(ID_CTX_RESET_ZOOM, wxS("Reset Zoom\tEsc"));
    }
    menu.Append(ID_CTX_TOGGLE_3D, wxS("Toggle 2D / 3D View"));
    menu.AppendSeparator();
    menu.Append(ID_CTX_COPY_IMAGE, wxS("Copy Image to Clipboard\tCtrl+C"));
    menu.AppendSeparator();
    menu.Append(ID_CTX_EXPORT_SVG, wxS("Export as SVG Vector (.svg)..."));
    menu.Append(ID_CTX_EXPORT_PDF, wxS("Export as PDF Document (.pdf)..."));
    menu.Append(ID_CTX_EXPORT_PNG, wxS("Export as PNG Image (.png)...\tCtrl+S"));
    if (m_owned_chart != nullptr) {
        menu.AppendSeparator();
        menu.Append(ID_CTX_PRINT_CHART, wxS("Print Chart...\tCtrl+P"));
    }

    const int CHOICE = GetPopupMenuSelectionFromUser(menu);
    if (CHOICE == ID_CTX_RESET_ZOOM) {
        ResetZoom();
    } else if (CHOICE == ID_CTX_TOGGLE_3D) {
        Toggle3D();
    } else if (CHOICE == ID_CTX_COPY_IMAGE) {
        static_cast<void>(CopyToClipboard());
    } else if (CHOICE == ID_CTX_EXPORT_SVG) {
        static_cast<void>(ShowExportDialog(this, exporter::ExportFormat::SVG));
    } else if (CHOICE == ID_CTX_EXPORT_PDF) {
        static_cast<void>(ShowExportDialog(this, exporter::ExportFormat::PDF));
    } else if (CHOICE == ID_CTX_EXPORT_PNG) {
        static_cast<void>(ShowExportDialog(this, exporter::ExportFormat::PNG));
    } else if (CHOICE == ID_CTX_PRINT_CHART) {
        static_cast<void>(PrintChart());
    }
}

void wxChartPlusCtrl::OnMouseMove(wxMouseEvent &evt) {
    const geometry::ScreenPoint CURSOR_PT = to_screen_point(evt.GetPosition());

    if (m_drag_action == DragAction::ZOOM_BOX) {
        m_drag_current_pt = CURSOR_PT;
        Refresh(false);
        return;
    }

    if (m_drag_action == DragAction::PAN_VIEW) {
        const geometry::Viewport VIEWPORT = BuildLogicalViewport();
        const geometry::RectBounds PLOT_RECT = ComputeEffectivePlotRect(VIEWPORT);
        ApplyPanDelta(CURSOR_PT.m_x_coord - m_drag_start_pt.m_x_coord,
                      CURSOR_PT.m_y_coord - m_drag_start_pt.m_y_coord,
                      PLOT_RECT);
        return;
    }

    if (m_interaction_config.m_enable_crosshair) {
        UpdateHoverAtCursor(CURSOR_PT);
    }
}

void wxChartPlusCtrl::OnMouseLeftDown(wxMouseEvent &evt) {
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

    if (!IsCartesianInteractionEnabled()) {
        EmitPointClickEvent(CLICK_PT);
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
    } else {
        EmitPointClickEvent(CLICK_PT);
    }
}

void wxChartPlusCtrl::OnMouseLeftUp(wxMouseEvent &evt) {
    const DragAction COMPLETED_ACTION = m_drag_action;
    const geometry::ScreenPoint RELEASE_PT = to_screen_point(evt.GetPosition());
    m_drag_action = DragAction::NONE;
    ReleaseMouseCaptureIfHeld();

    if (COMPLETED_ACTION == DragAction::ZOOM_BOX) {
        const double DRAG_DIST = std::hypot(RELEASE_PT.m_x_coord - m_drag_start_pt.m_x_coord,
                                            RELEASE_PT.m_y_coord - m_drag_start_pt.m_y_coord);
        if (DRAG_DIST < MIN_DRAG_ZOOM_PX) {
            EmitPointClickEvent(RELEASE_PT);
        } else {
            const geometry::Viewport VIEWPORT = BuildLogicalViewport();
            const geometry::RectBounds PLOT_RECT = ComputeEffectivePlotRect(VIEWPORT);
            ApplyZoomRect(m_drag_start_pt, RELEASE_PT, PLOT_RECT);
        }
        Refresh(false);
    }
}

void wxChartPlusCtrl::OnMouseLeftDClick(wxMouseEvent & /*evt*/) {
    if (IsCartesianInteractionEnabled()) {
        ResetZoom();
    }
}

void wxChartPlusCtrl::OnMouseMiddleDown(wxMouseEvent &evt) {
    SetFocus();
    if ((m_chart == nullptr) || !m_interaction_config.m_enable_pan ||
        !IsCartesianInteractionEnabled()) {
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

void wxChartPlusCtrl::OnMouseMiddleUp(wxMouseEvent & /*evt*/) {
    if (m_drag_action == DragAction::PAN_VIEW) {
        m_drag_action = DragAction::NONE;
        ReleaseMouseCaptureIfHeld();
    }
}

void wxChartPlusCtrl::OnMouseWheel(wxMouseEvent &evt) {
    if ((m_chart == nullptr) || !m_interaction_config.m_enable_wheel_zoom ||
        !IsCartesianInteractionEnabled()) {
        evt.Skip();
        return;
    }

    const int WHEEL_ROTATION = evt.GetWheelRotation();
    const int WHEEL_STEP_DELTA = std::max(1, evt.GetWheelDelta());
    if (WHEEL_ROTATION == 0) {
        return;
    }

    const geometry::ScreenPoint CURSOR_PT = to_screen_point(evt.GetPosition());
    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    const geometry::RectBounds PLOT_RECT = ComputeEffectivePlotRect(VIEWPORT);
    if (!PLOT_RECT.Contains(CURSOR_PT)) {
        return;
    }

    const double STEPS =
        static_cast<double>(WHEEL_ROTATION) / static_cast<double>(WHEEL_STEP_DELTA);
    const double FACTOR = std::max(1.01, m_interaction_config.m_wheel_zoom_factor);
    const double ZOOM_SCALE = std::pow(FACTOR, -STEPS);

    // Ctrl+Wheel zooms X-axis only; Alt+Wheel zooms Y-axis only; plain Wheel zooms both axes
    const double SCALE_X = evt.AltDown() ? 1.0 : ZOOM_SCALE;
    const double SCALE_Y = evt.ControlDown() ? 1.0 : ZOOM_SCALE;
    ApplyWheelZoom(CURSOR_PT, SCALE_X, SCALE_Y, PLOT_RECT);
}

void wxChartPlusCtrl::OnMouseLeave(wxMouseEvent & /*evt*/) {
    if (m_hover_overlay.m_active && (m_drag_action == DragAction::NONE)) {
        m_hover_overlay.m_active = false;
        Refresh(false);
        if (m_sync_group != nullptr) {
            m_sync_group->BroadcastHoverClear(this);
        }
    }
}

void wxChartPlusCtrl::OnMouseCaptureLost(wxMouseCaptureLostEvent & /*evt*/) {
    m_drag_action = DragAction::NONE;
    Refresh(false);
}

void wxChartPlusCtrl::OnKeyDown(wxKeyEvent &evt) {
    const int KEY_CODE = evt.GetKeyCode();
    if (KEY_CODE == WXK_ESCAPE) {
        if (m_drag_action != DragAction::NONE) {
            m_drag_action = DragAction::NONE;
            ReleaseMouseCaptureIfHeld();
            Refresh(false);
            return;
        }
        ResetZoom();
        return;
    }

    if (!m_interaction_config.m_enable_keyboard_shortcuts) {
        evt.Skip();
        return;
    }

    if (evt.ControlDown()) {
        if (KEY_CODE == 'C') {
            static_cast<void>(CopyToClipboard());
            return;
        }
        if (KEY_CODE == 'S') {
            static_cast<void>(ShowExportDialog());
            return;
        }
        if (KEY_CODE == 'P') {
            static_cast<void>(PrintChart());
            return;
        }
    }

    if (!IsCartesianInteractionEnabled()) {
        evt.Skip();
        return;
    }

    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    const geometry::RectBounds PLOT_RECT = ComputeEffectivePlotRect(VIEWPORT);
    const geometry::ScreenPoint CENTER_PT{
        .m_x_coord = PLOT_RECT.m_left + (0.5 * PLOT_RECT.m_width),
        .m_y_coord = PLOT_RECT.m_top + (0.5 * PLOT_RECT.m_height),
    };

    switch (KEY_CODE) {
        case WXK_HOME:
            ResetZoom();
            break;
        case '+':
        case '=':
        case WXK_NUMPAD_ADD: {
            const double INV = 1.0 / std::max(1.01, m_interaction_config.m_wheel_zoom_factor);
            ApplyWheelZoom(CENTER_PT, INV, INV, PLOT_RECT);
            break;
        }
        case '-':
        case WXK_NUMPAD_SUBTRACT: {
            const double FAC = std::max(1.01, m_interaction_config.m_wheel_zoom_factor);
            ApplyWheelZoom(CENTER_PT, FAC, FAC, PLOT_RECT);
            break;
        }
        case WXK_LEFT:
        case WXK_RIGHT:
        case WXK_UP:
        case WXK_DOWN: {
            m_pan_start_bounds =
                m_active_bounds.value_or(m_initial_bounds.value_or(ZoomDomainBounds{}));
            const double STEP_X = PLOT_RECT.m_width * KEYBOARD_PAN_FRACTION;
            const double STEP_Y = PLOT_RECT.m_height * KEYBOARD_PAN_FRACTION;
            double delta_x = 0.0;
            double delta_y = 0.0;
            if (KEY_CODE == WXK_LEFT) {
                delta_x = STEP_X;
            } else if (KEY_CODE == WXK_RIGHT) {
                delta_x = -STEP_X;
            } else if (KEY_CODE == WXK_UP) {
                delta_y = STEP_Y;
            } else {
                delta_y = -STEP_Y;
            }
            ApplyPanDelta(delta_x, delta_y, PLOT_RECT);
            break;
        }
        default:
            evt.Skip();
            break;
    }
}

void wxChartPlusCtrl::UpdateHoverAtCursor(const geometry::ScreenPoint &cursor_pt) {
    if (m_chart == nullptr) {
        return;
    }

    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    const geometry::RectBounds PLOT_RECT = ComputeEffectivePlotRect(VIEWPORT);
    if (!PLOT_RECT.Contains(cursor_pt)) {
        if (m_hover_overlay.m_active) {
            m_hover_overlay.m_active = false;
            Refresh(false);
            if (m_sync_group != nullptr) {
                m_sync_group->BroadcastHoverClear(this);
            }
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

    if (!IsCartesianInteractionEnabled() && !m_readout_formatter) {
        if (m_hover_overlay.m_active) {
            m_hover_overlay.m_active = false;
            Refresh(false);
            if (m_sync_group != nullptr) {
                m_sync_group->BroadcastHoverClear(this);
            }
        }
        return;
    }

    const ZoomDomainBounds ACTIVE_DOMAIN =
        IsCartesianInteractionEnabled()
            ? m_active_bounds.value_or(m_initial_bounds.value_or(ZoomDomainBounds{}))
            : ZoomDomainBounds{};
    const double DATA_X =
        IsCartesianInteractionEnabled()
            ? (ACTIVE_DOMAIN.m_min_x + (NORM_X * (ACTIVE_DOMAIN.m_max_x - ACTIVE_DOMAIN.m_min_x)))
            : 0.0;
    const double DATA_Y =
        IsCartesianInteractionEnabled()
            ? (ACTIVE_DOMAIN.m_min_y + (NORM_Y * (ACTIVE_DOMAIN.m_max_y - ACTIVE_DOMAIN.m_min_y)))
            : 0.0;

    const std::string READOUT = m_readout_formatter
                                    ? m_readout_formatter(DATA_X, DATA_Y, NORM_X, NORM_Y)
                                    : std::format("X: {:.3g}  Y: {:.3g}", DATA_X, DATA_Y);

    m_hover_overlay = kernel::HoverOverlay{
        .m_active = true,
        .m_cursor_pos = cursor_pt,
        .m_readout_text = READOUT,
    };
    Refresh(false);

    wxChartPlusEvent hover_evt(wxEVT_CHARTPLUS_POINT_HOVERED, GetId());
    hover_evt.SetEventObject(this);
    hover_evt.SetDataPoint(DATA_X, DATA_Y);
    hover_evt.SetNormalizedPoint(NORM_X, NORM_Y);
    ProcessWindowEvent(hover_evt);

    if ((m_sync_group != nullptr) && IsCartesianInteractionEnabled()) {
        m_sync_group->BroadcastHoverX(this, NORM_X, DATA_X);
    }
}

void wxChartPlusCtrl::EmitPointClickEvent(const geometry::ScreenPoint &click_pt) {
    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    const geometry::RectBounds PLOT_RECT = ComputeEffectivePlotRect(VIEWPORT);
    if (!PLOT_RECT.Contains(click_pt)) {
        return;
    }
    const double NORM_X =
        std::clamp((click_pt.m_x_coord - PLOT_RECT.m_left) / std::max(1.0, PLOT_RECT.m_width),
                   0.0,
                   1.0);
    const double NORM_Y = std::clamp(1.0 - ((click_pt.m_y_coord - PLOT_RECT.m_top) /
                                            std::max(1.0, PLOT_RECT.m_height)),
                                     0.0,
                                     1.0);
    const ZoomDomainBounds ACTIVE_DOMAIN =
        IsCartesianInteractionEnabled()
            ? m_active_bounds.value_or(m_initial_bounds.value_or(ZoomDomainBounds{}))
            : ZoomDomainBounds{};
    const double DATA_X =
        IsCartesianInteractionEnabled()
            ? (ACTIVE_DOMAIN.m_min_x + (NORM_X * (ACTIVE_DOMAIN.m_max_x - ACTIVE_DOMAIN.m_min_x)))
            : 0.0;
    const double DATA_Y =
        IsCartesianInteractionEnabled()
            ? (ACTIVE_DOMAIN.m_min_y + (NORM_Y * (ACTIVE_DOMAIN.m_max_y - ACTIVE_DOMAIN.m_min_y)))
            : 0.0;

    wxChartPlusEvent click_evt(wxEVT_CHARTPLUS_POINT_CLICKED, GetId());
    click_evt.SetEventObject(this);
    click_evt.SetDataPoint(DATA_X, DATA_Y);
    click_evt.SetNormalizedPoint(NORM_X, NORM_Y);
    ProcessWindowEvent(click_evt);
}

void wxChartPlusCtrl::HandleLegendClick(const geometry::ScreenPoint &click_pt) {
    if (m_chart == nullptr) {
        return;
    }

    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    const kernel::ChartConfig &cfg = m_chart->GetConfig();
    const kernel::ChartTheme SCALED_THEME =
        kernel::ChartTheme::FromPreset(cfg.m_theme_preset)
            .ScaledForViewport(VIEWPORT.TotalWidth(), VIEWPORT.TotalHeight());
    const kernel::LegendLayout LEGEND_LAYOUT = kernel::ChartBase::ComputeLegendLayout(
        VIEWPORT, cfg, SCALED_THEME, m_chart->GetLegendEntries(), m_chart->HasCartesianAxes());

    for (const kernel::LegendItemLayout &item : LEGEND_LAYOUT.m_items) {
        if (item.m_hit_rect.Contains(click_pt)) {
            wxChartPlusEvent typed_evt(wxEVT_CHARTPLUS_LEGEND_CLICKED, GetId());
            typed_evt.SetEventObject(this);
            typed_evt.SetSeriesIndex(item.m_series_idx);
            ProcessWindowEvent(typed_evt);
            if (!typed_evt.IsAllowed()) {
                return;
            }

            if (m_legend_toggle_callback) {
                m_legend_toggle_callback(item.m_series_idx);
            } else {
                static_cast<void>(
                    m_chart->SetLegendItemVisible(item.m_series_idx, !item.m_visible));
                if (m_chart->HasCartesianAxes() && !m_is_live_paused) {
                    if (const auto BOUNDS = m_chart->GetPrimaryDataBounds(); BOUNDS.has_value()) {
                        const ZoomDomainBounds AUTO_BOUNDS{
                            .m_min_x = BOUNDS->MinX(),
                            .m_max_x = BOUNDS->MaxX(),
                            .m_min_y = BOUNDS->MinY(),
                            .m_max_y = BOUNDS->MaxY(),
                        };
                        m_initial_bounds = AUTO_BOUNDS;
                        m_active_bounds = AUTO_BOUNDS;
                    }
                }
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

void wxChartPlusCtrl::ApplyZoomRect(const geometry::ScreenPoint &start_pt,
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

    PostZoomChangedEvents(true);
    if (m_sync_group != nullptr) {
        m_sync_group->BroadcastZoomX(this, NEXT_BOUNDS.m_min_x, NEXT_BOUNDS.m_max_x);
    }
}

void wxChartPlusCtrl::ApplyPanDelta(double delta_px_x,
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

    if ((m_sync_group != nullptr) && m_active_bounds.has_value()) {
        m_sync_group->BroadcastZoomX(this, m_active_bounds->m_min_x, m_active_bounds->m_max_x);
    }
}

void wxChartPlusCtrl::ApplyWheelZoom(const geometry::ScreenPoint &cursor_pt,
                                     double zoom_scale_x,
                                     double zoom_scale_y,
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

    const double NEW_SPAN_X = std::max(MIN_DOMAIN_SPAN, OLD_SPAN_X * zoom_scale_x);
    const double NEW_SPAN_Y = std::max(MIN_DOMAIN_SPAN, OLD_SPAN_Y * zoom_scale_y);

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

    PostZoomChangedEvents(true);
    if ((m_sync_group != nullptr) && m_active_bounds.has_value()) {
        m_sync_group->BroadcastZoomX(this, m_active_bounds->m_min_x, m_active_bounds->m_max_x);
    }
}

void wxChartPlusCtrl::SyncZoomBoundsToChartConfig() {
    if ((m_chart == nullptr) || !m_active_bounds.has_value() || !m_is_live_paused) {
        return;
    }

    kernel::ChartConfig cfg = m_chart->GetConfig();
    if (m_chart->HasCartesianAxes() && !m_has_saved_axis_config) {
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

void wxChartPlusCtrl::RestoreSavedAxisConfig() {
    if ((m_chart == nullptr) || !m_has_saved_axis_config) {
        return;
    }

    kernel::ChartConfig cfg = m_chart->GetConfig();
    cfg.m_x_axis_config = m_saved_x_axis_config;
    cfg.m_y_axis_config = m_saved_y_axis_config;
    m_chart->SetConfig(std::move(cfg));
}

void wxChartPlusCtrl::ReleaseMouseCaptureIfHeld() noexcept {
    if (HasCapture()) {
        ReleaseMouse();
    }
}

void wxChartPlusCtrl::ApplySyncedHoverX(double norm_x, double data_x) {
    if ((m_chart == nullptr) || !m_interaction_config.m_enable_crosshair ||
        !IsCartesianInteractionEnabled()) {
        return;
    }
    const geometry::Viewport VIEWPORT = BuildLogicalViewport();
    const geometry::RectBounds PLOT_RECT = ComputeEffectivePlotRect(VIEWPORT);
    const double CLAMP_X = std::clamp(norm_x, 0.0, 1.0);
    m_hover_overlay = kernel::HoverOverlay{
        .m_active = true,
        .m_cursor_pos =
            geometry::ScreenPoint{
                .m_x_coord = PLOT_RECT.m_left + (CLAMP_X * PLOT_RECT.m_width),
                .m_y_coord = PLOT_RECT.m_top + (0.5 * PLOT_RECT.m_height),
            },
        .m_readout_text = std::format("X: {:.3g}", data_x),
    };
    Refresh(false);
}

void wxChartPlusCtrl::ClearSyncedHover() {
    if (m_hover_overlay.m_active) {
        m_hover_overlay.m_active = false;
        Refresh(false);
    }
}

void wxChartPlusCtrl::ApplySyncedZoomX(double min_x, double max_x) {
    if (!IsCartesianInteractionEnabled() || !std::isfinite(min_x) || !std::isfinite(max_x) ||
        ((max_x - min_x) <= MIN_DOMAIN_SPAN)) {
        return;
    }
    ZoomDomainBounds next = m_active_bounds.value_or(m_initial_bounds.value_or(ZoomDomainBounds{}));
    next.m_min_x = min_x;
    next.m_max_x = max_x;
    m_is_live_paused = true;
    m_active_bounds = next;
    SyncZoomBoundsToChartConfig();
    m_is_frame_dirty = true;
    m_is_bitmap_dirty = true;
    Refresh(false);
}

void wxChartPlusCtrl::ApplySyncedResetZoom() {
    if (!IsCartesianInteractionEnabled()) {
        return;
    }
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
}

}  // namespace chartplus::ui::wx
