// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/render/frame_list.hpp
// Purpose:     Zero-allocation reusable draw command buffer for a chart frame
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/viewport.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/i_renderer.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chartplus::render {

/// @brief Self-contained, reusable command buffer representing one rendered frame.
///
/// Stores draw commands alongside contiguous vertex and UTF-8 string arenas so
/// individual commands stay trivially copyable without per-command heap allocations.
/// Calling Reset() clears logical counts while retaining heap capacity across frames.
///
/// Thread-safety: Not internally synchronized. Intended to be populated on a
///                compute thread and swapped/replayed on the UI thread.
class FrameList {
public:
    /// @brief Constructs a FrameList bound to an initial viewport.
    explicit FrameList(geometry::Viewport viewport) noexcept;
    ~FrameList() = default;

    FrameList(const FrameList &) = default;
    FrameList &operator=(const FrameList &) = default;
    FrameList(FrameList &&) noexcept = default;
    FrameList &operator=(FrameList &&) noexcept = default;

    /// @brief Pre-allocates arena capacities to eliminate runtime heap allocations.
    void Reserve(std::size_t command_capacity,
                 std::size_t point_capacity,
                 std::size_t text_capacity);

    /// @brief Clears commands and arenas while preserving allocated heap capacity.
    void Reset(const geometry::Viewport &viewport) noexcept;

    /// @brief Appends a surface clear command.
    void PushClear(ColorRgba color);

    /// @brief Appends a rectangular clip command.
    void PushClip(const geometry::RectBounds &clip_rect);

    /// @brief Appends a clip reset command.
    void PushResetClip();

    /// @brief Appends a single line segment command if coordinates are finite.
    [[nodiscard]] auto PushLine(const geometry::ScreenSegment &segment, const StrokeStyle &stroke)
        -> std::expected<void, RenderError>;

    /// @brief Appends a rectangle command if bounds are finite.
    [[nodiscard]] auto PushRect(const geometry::RectBounds &rect,
                                const FillStyle &fill,
                                const StrokeStyle &stroke) -> std::expected<void, RenderError>;

    /// @brief Appends a circle command if center and radius are valid.
    [[nodiscard]] auto PushCircle(const geometry::ScreenPoint &center,
                                  double radius,
                                  const FillStyle &fill,
                                  const StrokeStyle &stroke) -> std::expected<void, RenderError>;

    /// @brief Copies vertices into the point arena and appends a polyline command.
    [[nodiscard]] auto PushPolyline(std::span<const geometry::ScreenPoint> points,
                                    const StrokeStyle &stroke) -> std::expected<void, RenderError>;

    /// @brief Copies vertices into the point arena and appends a closed polygon command.
    [[nodiscard]] auto PushPolygon(std::span<const geometry::ScreenPoint> points,
                                   const FillStyle &fill,
                                   const StrokeStyle &stroke) -> std::expected<void, RenderError>;

    /// @brief Appends a pie or doughnut sector command.
    [[nodiscard]] auto PushArcSector(const DrawArcSectorCmd &sector)
        -> std::expected<void, RenderError>;

    /// @brief Copies UTF-8 text into the string arena and appends a text draw command.
    [[nodiscard]] auto PushText(const geometry::ScreenPoint &anchor,
                                std::string_view label,
                                double font_size_pt,
                                ColorRgba color,
                                TextAlign align = TextAlign::LEFT,
                                TextBaseline baseline = TextBaseline::MIDDLE,
                                double rotation_deg = 0.0) -> std::expected<void, RenderError>;

    /// @brief Resolves a validated subspan of screen points from the vertex arena.
    [[nodiscard]] auto ResolvePoints(std::size_t offset, std::size_t count) const noexcept
        -> std::expected<std::span<const geometry::ScreenPoint>, RenderError>;

    /// @brief Resolves a validated UTF-8 string view from the text arena.
    [[nodiscard]] auto ResolveText(std::size_t offset, std::size_t length) const noexcept
        -> std::expected<std::string_view, RenderError>;

    /// @brief Executes all recorded commands sequentially against a backend IRenderer.
    [[nodiscard]] auto ReplayTo(IRenderer &renderer) const -> std::expected<void, RenderError>;

    [[nodiscard]] const geometry::Viewport &GetViewport() const noexcept { return m_viewport; }
    [[nodiscard]] std::uint64_t FrameIndex() const noexcept { return m_frame_index; }
    [[nodiscard]] std::size_t CommandCount() const noexcept { return m_commands.size(); }
    [[nodiscard]] std::size_t PointCount() const noexcept { return m_point_arena.size(); }
    [[nodiscard]] bool IsEmpty() const noexcept { return m_commands.empty(); }

    [[nodiscard]] std::span<const DrawCommand> Commands() const noexcept {
        return std::span<const DrawCommand>{m_commands};
    }

    [[nodiscard]] std::span<const geometry::ScreenPoint> Points() const noexcept {
        return std::span<const geometry::ScreenPoint>{m_point_arena};
    }

    [[nodiscard]] std::string_view TextArena() const noexcept {
        return std::string_view{
            m_text_arena,
        };
    }

private:
    [[nodiscard]] auto AppendVertices(std::span<const geometry::ScreenPoint> points)
        -> std::expected<std::size_t, RenderError>;

    geometry::Viewport m_viewport;
    std::uint64_t m_frame_index{
        0U,
    };
    std::vector<DrawCommand> m_commands;
    std::vector<geometry::ScreenPoint> m_point_arena;
    std::string m_text_arena;
};

}  // namespace chartplus::render
