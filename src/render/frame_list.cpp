// /////////////////////////////////////////////////////////////////////////////
// Name:        src/render/frame_list.cpp
// Purpose:     Implementation of FrameList command recording and replay
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/render/frame_list.hpp"

#include "chartplus/utilities/logger.hpp"

#include <algorithm>
#include <cmath>
#include <type_traits>
#include <utility>
#include <variant>

namespace chartplus::render {

namespace {

[[nodiscard]] bool are_points_finite(std::span<const geometry::ScreenPoint> points) noexcept {
    return std::ranges::all_of(points, &geometry::ScreenPoint::IsFinite);
}

[[nodiscard]] bool is_rect_finite(const geometry::RectBounds &rect) noexcept {
    return std::isfinite(rect.m_left) && std::isfinite(rect.m_top) && std::isfinite(rect.m_width) &&
           std::isfinite(rect.m_height);
}

/// @brief Visitor dispatching resolved DrawCommand variants to an IRenderer backend.
class CommandDispatcher {
public:
    CommandDispatcher(const FrameList &frame, IRenderer &renderer) noexcept
        : m_frame_ptr(&frame), m_renderer_ptr(&renderer) {}

    [[nodiscard]] auto operator()(const ClearCmd &cmd) const -> std::expected<void, RenderError> {
        m_renderer_ptr->Clear(cmd);
        return {};
    }

    [[nodiscard]] auto operator()(const SetClipCmd &cmd) const -> std::expected<void, RenderError> {
        m_renderer_ptr->SetClip(cmd);
        return {};
    }

    [[nodiscard]] auto operator()(const ResetClipCmd &cmd) const
        -> std::expected<void, RenderError> {
        static_cast<void>(cmd);
        m_renderer_ptr->ResetClip();
        return {};
    }

    [[nodiscard]] auto operator()(const DrawLineCmd &cmd) const
        -> std::expected<void, RenderError> {
        m_renderer_ptr->DrawLine(cmd);
        return {};
    }

    [[nodiscard]] auto operator()(const DrawRectCmd &cmd) const
        -> std::expected<void, RenderError> {
        m_renderer_ptr->DrawRect(cmd);
        return {};
    }

    [[nodiscard]] auto operator()(const DrawCircleCmd &cmd) const
        -> std::expected<void, RenderError> {
        m_renderer_ptr->DrawCircle(cmd);
        return {};
    }

    [[nodiscard]] auto operator()(const DrawPolylineCmd &cmd) const
        -> std::expected<void, RenderError> {
        const auto RESOLVED = m_frame_ptr->ResolvePoints(cmd.m_point_offset, cmd.m_point_count);
        if (!RESOLVED) [[unlikely]] {
            return std::unexpected(RESOLVED.error());
        }
        m_renderer_ptr->DrawPolyline(*RESOLVED, cmd.m_stroke);
        return {};
    }

    [[nodiscard]] auto operator()(const DrawPolygonCmd &cmd) const
        -> std::expected<void, RenderError> {
        const auto RESOLVED = m_frame_ptr->ResolvePoints(cmd.m_point_offset, cmd.m_point_count);
        if (!RESOLVED) [[unlikely]] {
            return std::unexpected(RESOLVED.error());
        }
        m_renderer_ptr->DrawPolygon(*RESOLVED, cmd.m_fill, cmd.m_stroke);
        return {};
    }

    [[nodiscard]] auto operator()(const DrawArcSectorCmd &cmd) const
        -> std::expected<void, RenderError> {
        m_renderer_ptr->DrawArcSector(cmd);
        return {};
    }

    [[nodiscard]] auto operator()(const DrawTextCmd &cmd) const
        -> std::expected<void, RenderError> {
        const auto RESOLVED = m_frame_ptr->ResolveText(cmd.m_text_offset, cmd.m_text_length);
        if (!RESOLVED) [[unlikely]] {
            return std::unexpected(RESOLVED.error());
        }
        m_renderer_ptr->DrawText(cmd, *RESOLVED);
        return {};
    }

private:
    const FrameList *m_frame_ptr{
        nullptr,
    };
    IRenderer *m_renderer_ptr{
        nullptr,
    };
};

}  // namespace

FrameList::FrameList(geometry::Viewport viewport) noexcept : m_viewport(viewport) {}

void FrameList::Reserve(std::size_t command_capacity,
                        std::size_t point_capacity,
                        std::size_t text_capacity) {
    m_commands.reserve(command_capacity);
    m_point_arena.reserve(point_capacity);
    m_text_arena.reserve(text_capacity);
}

void FrameList::Reset(const geometry::Viewport &viewport) noexcept {
    m_viewport = viewport;
    ++m_frame_index;
    m_commands.clear();
    m_point_arena.clear();
    m_text_arena.clear();
}

void FrameList::PushClear(ColorRgba color) {
    m_commands.emplace_back(ClearCmd{
        .m_color = color,
    });
}

void FrameList::PushClip(const geometry::RectBounds &clip_rect) {
    m_commands.emplace_back(SetClipCmd{
        .m_clip_rect = clip_rect,
    });
}

void FrameList::PushResetClip() {
    m_commands.emplace_back(ResetClipCmd{});
}

auto FrameList::PushLine(const geometry::ScreenSegment &segment, const StrokeStyle &stroke)
    -> std::expected<void, RenderError> {
    if (!segment.m_start.IsFinite() || !segment.m_end.IsFinite() || !std::isfinite(stroke.m_width))
        [[unlikely]] {
        return std::unexpected(RenderError::NON_FINITE_GEOMETRY);
    }
    m_commands.emplace_back(DrawLineCmd{
        .m_segment = segment,
        .m_stroke = stroke,
    });
    return {};
}

auto FrameList::PushRect(const geometry::RectBounds &rect,
                         const FillStyle &fill,
                         const StrokeStyle &stroke) -> std::expected<void, RenderError> {
    if (!is_rect_finite(rect) || !std::isfinite(stroke.m_width)) [[unlikely]] {
        return std::unexpected(RenderError::NON_FINITE_GEOMETRY);
    }
    m_commands.emplace_back(DrawRectCmd{
        .m_rect = rect,
        .m_fill = fill,
        .m_stroke = stroke,
    });
    return {};
}

auto FrameList::PushCircle(const geometry::ScreenPoint &center,
                           double radius,
                           const FillStyle &fill,
                           const StrokeStyle &stroke) -> std::expected<void, RenderError> {
    const bool VALID_PARAMS = center.IsFinite() && std::isfinite(radius) && (radius >= 0.0) &&
                              std::isfinite(stroke.m_width);
    if (!VALID_PARAMS) [[unlikely]] {
        return std::unexpected(RenderError::NON_FINITE_GEOMETRY);
    }
    m_commands.emplace_back(DrawCircleCmd{
        .m_center = center,
        .m_radius = radius,
        .m_fill = fill,
        .m_stroke = stroke,
    });
    return {};
}

auto FrameList::AppendVertices(std::span<const geometry::ScreenPoint> points)
    -> std::expected<std::size_t, RenderError> {
    if (!are_points_finite(points)) [[unlikely]] {
        return std::unexpected(RenderError::NON_FINITE_GEOMETRY);
    }
    const std::size_t START_OFFSET = m_point_arena.size();
    m_point_arena.insert(m_point_arena.end(), points.begin(), points.end());
    return START_OFFSET;
}

auto FrameList::PushPolyline(std::span<const geometry::ScreenPoint> points,
                             const StrokeStyle &stroke) -> std::expected<void, RenderError> {
    constexpr std::size_t MIN_POLYLINE_VERTICES = 2U;
    if (points.size() < MIN_POLYLINE_VERTICES) [[unlikely]] {
        return std::unexpected(RenderError::EMPTY_GEOMETRY);
    }
    if (!std::isfinite(stroke.m_width)) [[unlikely]] {
        return std::unexpected(RenderError::NON_FINITE_GEOMETRY);
    }

    const auto OFFSET_RES = AppendVertices(points);
    if (!OFFSET_RES) [[unlikely]] {
        return std::unexpected(OFFSET_RES.error());
    }

    m_commands.emplace_back(DrawPolylineCmd{
        .m_point_offset = *OFFSET_RES,
        .m_point_count = points.size(),
        .m_stroke = stroke,
    });
    return {};
}

auto FrameList::PushPolygon(std::span<const geometry::ScreenPoint> points,
                            const FillStyle &fill,
                            const StrokeStyle &stroke) -> std::expected<void, RenderError> {
    constexpr std::size_t MIN_POLYGON_VERTICES = 3U;
    if (points.size() < MIN_POLYGON_VERTICES) [[unlikely]] {
        return std::unexpected(RenderError::EMPTY_GEOMETRY);
    }
    if (!std::isfinite(stroke.m_width)) [[unlikely]] {
        return std::unexpected(RenderError::NON_FINITE_GEOMETRY);
    }

    const auto OFFSET_RES = AppendVertices(points);
    if (!OFFSET_RES) [[unlikely]] {
        return std::unexpected(OFFSET_RES.error());
    }

    m_commands.emplace_back(DrawPolygonCmd{
        .m_point_offset = *OFFSET_RES,
        .m_point_count = points.size(),
        .m_fill = fill,
        .m_stroke = stroke,
    });
    return {};
}

auto FrameList::PushArcSector(const DrawArcSectorCmd &sector) -> std::expected<void, RenderError> {
    const bool VALID_RADII =
        std::isfinite(sector.m_inner_radius) && std::isfinite(sector.m_outer_radius) &&
        (sector.m_inner_radius >= 0.0) && (sector.m_outer_radius >= sector.m_inner_radius);
    const bool VALID_ANGLES =
        std::isfinite(sector.m_start_angle_rad) && std::isfinite(sector.m_sweep_angle_rad);
    if (!sector.m_center.IsFinite() || !VALID_RADII || !VALID_ANGLES) [[unlikely]] {
        return std::unexpected(RenderError::NON_FINITE_GEOMETRY);
    }

    m_commands.emplace_back(sector);
    return {};
}

auto FrameList::PushText(const geometry::ScreenPoint &anchor,
                         std::string_view label,
                         double font_size_pt,
                         ColorRgba color,
                         TextAlign align,
                         TextBaseline baseline,
                         double rotation_deg) -> std::expected<void, RenderError> {
    const bool VALID_TEXT_PARAMS = anchor.IsFinite() && std::isfinite(font_size_pt) &&
                                   (font_size_pt > 0.0) && std::isfinite(rotation_deg);
    if (!VALID_TEXT_PARAMS) [[unlikely]] {
        return std::unexpected(RenderError::NON_FINITE_GEOMETRY);
    }

    const std::size_t TEXT_OFFSET = m_text_arena.size();
    m_text_arena.append(label);

    m_commands.emplace_back(DrawTextCmd{
        .m_anchor = anchor,
        .m_text_offset = TEXT_OFFSET,
        .m_text_length = label.size(),
        .m_font_size_pt = font_size_pt,
        .m_color = color,
        .m_align = align,
        .m_baseline = baseline,
        .m_rotation_deg = rotation_deg,
    });
    return {};
}

auto FrameList::ResolvePoints(std::size_t offset, std::size_t count) const noexcept
    -> std::expected<std::span<const geometry::ScreenPoint>, RenderError> {
    if (offset > m_point_arena.size() || count > (m_point_arena.size() - offset)) [[unlikely]] {
        return std::unexpected(RenderError::INVALID_ARENA_SLICE);
    }
    const std::span<const geometry::ScreenPoint> FULL_SPAN{m_point_arena};
    return FULL_SPAN.subspan(offset, count);
}

auto FrameList::ResolveText(std::size_t offset, std::size_t length) const noexcept
    -> std::expected<std::string_view, RenderError> {
    if (offset > m_text_arena.size() || length > (m_text_arena.size() - offset)) [[unlikely]] {
        return std::unexpected(RenderError::INVALID_ARENA_SLICE);
    }
    const std::string_view FULL_VIEW{
        m_text_arena,
    };
    return FULL_VIEW.substr(offset, length);
}

auto FrameList::ReplayTo(IRenderer &renderer) const -> std::expected<void, RenderError> {
    if (const auto BEGIN_RES = renderer.BeginFrame(m_viewport); !BEGIN_RES) [[unlikely]] {
        return std::unexpected(BEGIN_RES.error());
    }

    const CommandDispatcher DISPATCHER(*this, renderer);

    for (const DrawCommand &command : m_commands) {
        if (const auto STEP_RES = std::visit(DISPATCHER, command); !STEP_RES) [[unlikely]] {
            if (const auto END_RES = renderer.EndFrame(); !END_RES) [[unlikely]] {
                utilities::Logger::Warning(
                    "FrameList::ReplayTo: EndFrame failed during draw error recovery (code {})",
                    static_cast<unsigned int>(END_RES.error()));
            }
            return std::unexpected(STEP_RES.error());
        }
    }
    return renderer.EndFrame();
}

}  // namespace chartplus::render
