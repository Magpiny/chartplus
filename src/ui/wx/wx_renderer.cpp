// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ui/wx/wx_renderer.cpp
// Purpose:     Implementation of WxRenderer over wxGraphicsContext
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ui/wx/wx_renderer.hpp"

#include <wx/brush.h>
#include <wx/colour.h>
#include <wx/font.h>
#include <wx/graphics.h>
#include <wx/pen.h>
#include <wx/string.h>

#include <cmath>
#include <numbers>
#include <ranges>
#include <utility>

namespace chartplus::ui::wx {

namespace {

[[nodiscard]] wxColour to_wx_colour(render::ColorRgba color) noexcept {
    return wxColour{color.m_red, color.m_green, color.m_blue, color.m_alpha};
}

[[nodiscard]] wxPenStyle to_wx_pen_style(render::LineDashStyle dash_style) noexcept {
    switch (dash_style) {
        case render::LineDashStyle::SOLID:
            return wxPENSTYLE_SOLID;
        case render::LineDashStyle::DASHED:
            return wxPENSTYLE_SHORT_DASH;
        case render::LineDashStyle::DOTTED:
            return wxPENSTYLE_DOT;
    }
    return wxPENSTYLE_SOLID;
}

[[nodiscard]] constexpr bool colors_equal(render::ColorRgba lhs, render::ColorRgba rhs) noexcept {
    return (lhs.m_red == rhs.m_red) && (lhs.m_green == rhs.m_green) && (lhs.m_blue == rhs.m_blue) &&
           (lhs.m_alpha == rhs.m_alpha);
}

[[nodiscard]] constexpr bool strokes_equal(const render::StrokeStyle &lhs,
                                           const render::StrokeStyle &rhs) noexcept {
    const bool LHS_VIS = lhs.IsVisible();
    const bool RHS_VIS = rhs.IsVisible();
    if (!LHS_VIS && !RHS_VIS) {
        return true;
    }
    return LHS_VIS && RHS_VIS && colors_equal(lhs.m_color, rhs.m_color) &&
           (lhs.m_width == rhs.m_width) && (lhs.m_dash == rhs.m_dash);
}

[[nodiscard]] constexpr bool fills_equal(const render::FillStyle &lhs,
                                         const render::FillStyle &rhs) noexcept {
    const bool LHS_VIS = lhs.IsVisible();
    const bool RHS_VIS = rhs.IsVisible();
    if (!LHS_VIS && !RHS_VIS) {
        return true;
    }
    return LHS_VIS && RHS_VIS && (lhs.m_mode == rhs.m_mode) &&
           colors_equal(lhs.m_color, rhs.m_color);
}

void append_circular_arc(wxGraphicsPath &path_obj,
                         double center_x,
                         double center_y,
                         double radius_px,
                         double start_rad,
                         double sweep_rad) {
    constexpr double FULL_CIRCLE_RAD = 2.0 * std::numbers::pi;
    constexpr double FULL_CIRCLE_EPS = 1.0e-5;
    const bool IS_CLOCKWISE = (sweep_rad >= 0.0);

    if (std::abs(sweep_rad) >= (FULL_CIRCLE_RAD - FULL_CIRCLE_EPS)) {
        const double HALF_SWEEP = 0.5 * sweep_rad;
        const double MID_RAD = start_rad + HALF_SWEEP;
        const double END_RAD = start_rad + sweep_rad;
        path_obj.AddArc(center_x, center_y, radius_px, start_rad, MID_RAD, IS_CLOCKWISE);
        path_obj.AddArc(center_x, center_y, radius_px, MID_RAD, END_RAD, IS_CLOCKWISE);
        return;
    }

    path_obj.AddArc(center_x, center_y, radius_px, start_rad, start_rad + sweep_rad, IS_CLOCKWISE);
}

[[nodiscard]] wxGraphicsPath build_arc_sector_path(wxGraphicsContext &graphics_ctx,
                                                   const render::DrawArcSectorCmd &cmd,
                                                   double dpi_scale) {
    wxGraphicsPath path_obj = graphics_ctx.CreatePath();

    const double CENTER_X = cmd.m_center.m_x_coord * dpi_scale;
    const double CENTER_Y = cmd.m_center.m_y_coord * dpi_scale;
    const double OUTER_RAD = cmd.m_outer_radius * dpi_scale;
    const double INNER_RAD = cmd.m_inner_radius * dpi_scale;
    const double START_RAD = cmd.m_start_angle_rad;
    const double SWEEP_RAD = cmd.m_sweep_angle_rad;
    const double END_RAD = START_RAD + SWEEP_RAD;

    const double OUTER_START_X = CENTER_X + (OUTER_RAD * std::cos(START_RAD));
    const double OUTER_START_Y = CENTER_Y + (OUTER_RAD * std::sin(START_RAD));
    path_obj.MoveToPoint(OUTER_START_X, OUTER_START_Y);

    append_circular_arc(path_obj, CENTER_X, CENTER_Y, OUTER_RAD, START_RAD, SWEEP_RAD);

    if (INNER_RAD > 0.0) {
        const double INNER_END_X = CENTER_X + (INNER_RAD * std::cos(END_RAD));
        const double INNER_END_Y = CENTER_Y + (INNER_RAD * std::sin(END_RAD));
        path_obj.AddLineToPoint(INNER_END_X, INNER_END_Y);
        append_circular_arc(path_obj, CENTER_X, CENTER_Y, INNER_RAD, END_RAD, -SWEEP_RAD);
    } else {
        path_obj.AddLineToPoint(CENTER_X, CENTER_Y);
    }

    path_obj.CloseSubpath();
    return path_obj;
}

[[nodiscard]] geometry::ScreenPoint resolve_text_offset(render::TextAlign align,
                                                        render::TextBaseline baseline,
                                                        double text_width,
                                                        double text_height) noexcept {
    double offset_x = 0.0;
    switch (align) {
        case render::TextAlign::LEFT:
            offset_x = 0.0;
            break;
        case render::TextAlign::CENTER:
            offset_x = -0.5 * text_width;
            break;
        case render::TextAlign::RIGHT:
            offset_x = -text_width;
            break;
    }

    double offset_y = 0.0;
    switch (baseline) {
        case render::TextBaseline::TOP:
            offset_y = 0.0;
            break;
        case render::TextBaseline::MIDDLE:
            offset_y = -0.5 * text_height;
            break;
        case render::TextBaseline::BOTTOM:
            offset_y = -text_height;
            break;
    }

    return geometry::ScreenPoint{
        .m_x_coord = offset_x,
        .m_y_coord = offset_y,
    };
}

}  // namespace

void WxRenderer::ResetStateCache() noexcept {
    m_has_cached_stroke = false;
    m_has_cached_fill = false;
    m_has_cached_font = false;
}

void WxRenderer::ApplyStroke(const render::StrokeStyle &stroke) {
    if (m_has_cached_stroke && strokes_equal(m_cached_stroke, stroke)) {
        return;
    }
    if (!stroke.IsVisible()) {
        m_context->SetPen(wxNullGraphicsPen);
    } else {
        const wxColour PEN_COLOR = to_wx_colour(stroke.m_color);
        const double SCALED_WIDTH = stroke.m_width * m_dpi_scale;
        const wxPenStyle PEN_STYLE = to_wx_pen_style(stroke.m_dash);

        wxGraphicsPenInfo pen_info(PEN_COLOR, SCALED_WIDTH);
        pen_info.Style(PEN_STYLE);
        pen_info.Cap(wxCAP_ROUND);
        pen_info.Join(wxJOIN_ROUND);

        m_context->SetPen(m_context->CreatePen(pen_info));
    }
    m_cached_stroke = stroke;
    m_has_cached_stroke = true;
}

void WxRenderer::ApplyFill(const render::FillStyle &fill) {
    if (m_has_cached_fill && fills_equal(m_cached_fill, fill)) {
        return;
    }
    if (!fill.IsVisible()) {
        m_context->SetBrush(wxNullGraphicsBrush);
    } else {
        const wxBrush RAW_BRUSH(to_wx_colour(fill.m_color), wxBRUSHSTYLE_SOLID);
        m_context->SetBrush(m_context->CreateBrush(RAW_BRUSH));
    }
    m_cached_fill = fill;
    m_has_cached_fill = true;
}

void WxRenderer::ApplyFont(double font_size_pt, render::ColorRgba color) {
    if (m_has_cached_font && (m_cached_font_pt == font_size_pt) &&
        colors_equal(m_cached_font_color, color)) {
        return;
    }
    constexpr double PT_TO_DIP = 96.0 / 72.0;
    const double FONT_SIZE_PX = font_size_pt * PT_TO_DIP * m_dpi_scale;
    const wxString FACE_NAME =
        m_font_face_name.empty()
            ? wxString{}
            : wxString::FromUTF8(m_font_face_name.data(), m_font_face_name.size());
    const wxGraphicsFont GFX_FONT =
        m_context->CreateFont(FONT_SIZE_PX, FACE_NAME, wxFONTFLAG_DEFAULT, to_wx_colour(color));
    m_context->SetFont(GFX_FONT);
    m_cached_font_pt = font_size_pt;
    m_cached_font_color = color;
    m_has_cached_font = true;
}

void WxRenderer::AttachContext(wxGraphicsContext *context) noexcept {
    m_context = context;
    ResetStateCache();
}

void WxRenderer::DetachContext() noexcept {
    m_context = nullptr;
    m_is_frame_active = false;
    ResetStateCache();
}

void WxRenderer::SetDpiScale(double dpi_scale) noexcept {
    if (std::isfinite(dpi_scale) && (dpi_scale > 0.0)) {
        if (m_dpi_scale != dpi_scale) {
            m_dpi_scale = dpi_scale;
            ResetStateCache();
        }
    }
}

void WxRenderer::SetAntialiasQuality(AntialiasQuality quality) noexcept {
    m_antialias_quality = quality;
}

void WxRenderer::SetFontFaceName(std::string font_face_name) {
    if (m_font_face_name != font_face_name) {
        m_font_face_name = std::move(font_face_name);
        m_has_cached_font = false;
    }
}

auto WxRenderer::BeginFrame(const geometry::Viewport &viewport)
    -> std::expected<void, render::RenderError> {
    if (m_context == nullptr) [[unlikely]] {
        return std::unexpected(render::RenderError::RENDERER_NOT_READY);
    }

    m_viewport = viewport;
    m_is_frame_active = true;
    ResetStateCache();

    if (m_antialias_quality == AntialiasQuality::HIGH_QUALITY) {
        m_context->SetAntialiasMode(wxANTIALIAS_DEFAULT);
        m_context->SetInterpolationQuality(wxINTERPOLATION_GOOD);
    } else {
        m_context->SetAntialiasMode(wxANTIALIAS_NONE);
        m_context->SetInterpolationQuality(wxINTERPOLATION_FAST);
    }

    m_context->ResetClip();
    return {};
}

auto WxRenderer::EndFrame() -> std::expected<void, render::RenderError> {
    if ((m_context == nullptr) || !m_is_frame_active) [[unlikely]] {
        return std::unexpected(render::RenderError::RENDERER_NOT_READY);
    }

    m_context->ResetClip();
    m_context->Flush();
    m_is_frame_active = false;
    return {};
}

void WxRenderer::Clear(const render::ClearCmd &cmd) {
    if ((m_context == nullptr) || !m_is_frame_active) [[unlikely]] {
        return;
    }

    m_context->ResetClip();
    ApplyStroke(render::StrokeStyle{.m_color = render::ColorRgba::TRANSPARENT, .m_width = 0.0});
    ApplyFill(render::FillStyle{.m_color = cmd.m_color, .m_mode = render::FillMode::SOLID});

    const double FULL_WIDTH = m_viewport.TotalWidth() * m_dpi_scale;
    const double FULL_HEIGHT = m_viewport.TotalHeight() * m_dpi_scale;
    m_context->DrawRectangle(0.0, 0.0, FULL_WIDTH, FULL_HEIGHT);
}

void WxRenderer::SetClip(const render::SetClipCmd &cmd) {
    if ((m_context == nullptr) || !m_is_frame_active) [[unlikely]] {
        return;
    }

    m_context->ResetClip();
    m_context->Clip(cmd.m_clip_rect.m_left * m_dpi_scale,
                    cmd.m_clip_rect.m_top * m_dpi_scale,
                    cmd.m_clip_rect.m_width * m_dpi_scale,
                    cmd.m_clip_rect.m_height * m_dpi_scale);
}

void WxRenderer::ResetClip() {
    if ((m_context == nullptr) || !m_is_frame_active) [[unlikely]] {
        return;
    }

    m_context->ResetClip();
}

void WxRenderer::DrawLine(const render::DrawLineCmd &cmd) {
    if ((m_context == nullptr) || !m_is_frame_active || !cmd.m_stroke.IsVisible()) {
        return;
    }

    ApplyStroke(cmd.m_stroke);
    m_context->StrokeLine(cmd.m_segment.m_start.m_x_coord * m_dpi_scale,
                          cmd.m_segment.m_start.m_y_coord * m_dpi_scale,
                          cmd.m_segment.m_end.m_x_coord * m_dpi_scale,
                          cmd.m_segment.m_end.m_y_coord * m_dpi_scale);
}

void WxRenderer::DrawRect(const render::DrawRectCmd &cmd) {
    if ((m_context == nullptr) || !m_is_frame_active) [[unlikely]] {
        return;
    }
    if (!cmd.m_fill.IsVisible() && !cmd.m_stroke.IsVisible()) {
        return;
    }

    ApplyFill(cmd.m_fill);
    ApplyStroke(cmd.m_stroke);

    m_context->DrawRectangle(cmd.m_rect.m_left * m_dpi_scale,
                             cmd.m_rect.m_top * m_dpi_scale,
                             cmd.m_rect.m_width * m_dpi_scale,
                             cmd.m_rect.m_height * m_dpi_scale);
}

void WxRenderer::DrawCircle(const render::DrawCircleCmd &cmd) {
    if ((m_context == nullptr) || !m_is_frame_active || (cmd.m_radius <= 0.0)) {
        return;
    }
    if (!cmd.m_fill.IsVisible() && !cmd.m_stroke.IsVisible()) {
        return;
    }

    ApplyFill(cmd.m_fill);
    ApplyStroke(cmd.m_stroke);

    const double SCALED_RAD = cmd.m_radius * m_dpi_scale;
    const double DIAMETER = 2.0 * SCALED_RAD;
    const double LEFT_X = (cmd.m_center.m_x_coord * m_dpi_scale) - SCALED_RAD;
    const double TOP_Y = (cmd.m_center.m_y_coord * m_dpi_scale) - SCALED_RAD;

    m_context->DrawEllipse(LEFT_X, TOP_Y, DIAMETER, DIAMETER);
}

void WxRenderer::DrawPolyline(std::span<const geometry::ScreenPoint> points,
                              const render::StrokeStyle &stroke) {
    constexpr std::size_t MIN_POLYLINE_PTS = 2U;
    if ((m_context == nullptr) || !m_is_frame_active || (points.size() < MIN_POLYLINE_PTS)) {
        return;
    }
    if (!stroke.IsVisible()) {
        return;
    }

    wxGraphicsPath path_obj = m_context->CreatePath();
    const geometry::ScreenPoint FIRST_PT = points.front();
    path_obj.MoveToPoint(FIRST_PT.m_x_coord * m_dpi_scale, FIRST_PT.m_y_coord * m_dpi_scale);

    for (const geometry::ScreenPoint &vertex : points | std::views::drop(1)) {
        path_obj.AddLineToPoint(vertex.m_x_coord * m_dpi_scale, vertex.m_y_coord * m_dpi_scale);
    }

    ApplyStroke(stroke);
    m_context->StrokePath(path_obj);
}

void WxRenderer::DrawPolygon(std::span<const geometry::ScreenPoint> points,
                             const render::FillStyle &fill,
                             const render::StrokeStyle &stroke) {
    constexpr std::size_t MIN_POLYGON_PTS = 3U;
    if ((m_context == nullptr) || !m_is_frame_active || (points.size() < MIN_POLYGON_PTS)) {
        return;
    }
    if (!fill.IsVisible() && !stroke.IsVisible()) {
        return;
    }

    wxGraphicsPath path_obj = m_context->CreatePath();
    const geometry::ScreenPoint FIRST_PT = points.front();
    path_obj.MoveToPoint(FIRST_PT.m_x_coord * m_dpi_scale, FIRST_PT.m_y_coord * m_dpi_scale);

    for (const geometry::ScreenPoint &vertex : points | std::views::drop(1)) {
        path_obj.AddLineToPoint(vertex.m_x_coord * m_dpi_scale, vertex.m_y_coord * m_dpi_scale);
    }
    path_obj.CloseSubpath();

    ApplyFill(fill);
    ApplyStroke(stroke);
    m_context->DrawPath(path_obj, wxWINDING_RULE);
}

void WxRenderer::DrawArcSector(const render::DrawArcSectorCmd &cmd) {
    if ((m_context == nullptr) || !m_is_frame_active || (cmd.m_outer_radius <= 0.0)) {
        return;
    }
    if (!cmd.m_fill.IsVisible() && !cmd.m_stroke.IsVisible()) {
        return;
    }

    const wxGraphicsPath SECTOR_PATH = build_arc_sector_path(*m_context, cmd, m_dpi_scale);
    ApplyFill(cmd.m_fill);
    ApplyStroke(cmd.m_stroke);
    m_context->DrawPath(SECTOR_PATH, wxODDEVEN_RULE);
}

void WxRenderer::DrawText(const render::DrawTextCmd &cmd, std::string_view label) {
    if ((m_context == nullptr) || !m_is_frame_active || label.empty() ||
        cmd.m_color.IsTransparent()) {
        return;
    }

    constexpr double DEG_TO_RAD = std::numbers::pi / 180.0;
    constexpr double ROTATION_EPS = 1.0e-5;

    ApplyFont(cmd.m_font_size_pt, cmd.m_color);

    const wxString WX_LABEL = wxString::FromUTF8(label.data(), label.size());
    double text_width = 0.0;
    double text_height = 0.0;
    double descent_px = 0.0;
    double leading_px = 0.0;
    m_context->GetTextExtent(WX_LABEL, &text_width, &text_height, &descent_px, &leading_px);

    const geometry::ScreenPoint OFFSET =
        resolve_text_offset(cmd.m_align, cmd.m_baseline, text_width, text_height);
    const double ANCHOR_X = cmd.m_anchor.m_x_coord * m_dpi_scale;
    const double ANCHOR_Y = cmd.m_anchor.m_y_coord * m_dpi_scale;

    if (std::abs(cmd.m_rotation_deg) > ROTATION_EPS) {
        m_context->PushState();
        m_context->Translate(ANCHOR_X, ANCHOR_Y);
        m_context->Rotate(cmd.m_rotation_deg * DEG_TO_RAD);
        m_context->DrawText(WX_LABEL, OFFSET.m_x_coord, OFFSET.m_y_coord);
        m_context->PopState();
    } else {
        m_context->DrawText(WX_LABEL, ANCHOR_X + OFFSET.m_x_coord, ANCHOR_Y + OFFSET.m_y_coord);
    }
}

}  // namespace chartplus::ui::wx
