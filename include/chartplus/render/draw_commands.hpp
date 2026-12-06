// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/render/draw_commands.hpp
// Purpose:     Renderer-agnostic 2D drawing primitives and command variants
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/viewport.hpp"

#include <cstddef>
#include <cstdint>
#include <variant>

#ifdef TRANSPARENT
#undef TRANSPARENT
#endif

namespace chartplus::render {

/// @brief Error codes returned by frame list construction and renderer execution.
enum class RenderError : std::uint8_t {
    INVALID_VIEWPORT = 0,      ///< Frame viewport dimensions are invalid or uninitialized.
    EMPTY_GEOMETRY = 1,        ///< Polyline or polygon command contained too few vertices.
    NON_FINITE_GEOMETRY = 2,   ///< Draw primitive contained NaN or Infinity coordinates.
    INVALID_ARENA_SLICE = 3,   ///< Point or text arena offset/length exceeded buffer bounds.
    RENDERER_NOT_READY = 4,    ///< Backend adapter called outside BeginFrame/EndFrame lifecycle.
    BACKEND_DRAW_FAILURE = 5,  ///< Underlying platform graphics API reported an error.
};

/// @brief Stroke dash pattern for lines, grids, and outlines.
enum class LineDashStyle : std::uint8_t {
    SOLID = 0,
    DASHED = 1,
    DOTTED = 2,
};

/// @brief Interior fill behavior for closed shapes.
enum class FillMode : std::uint8_t {
    NONE = 0,
    SOLID = 1,
};

/// @brief Horizontal text alignment relative to the anchor point.
enum class TextAlign : std::uint8_t {
    LEFT = 0,
    CENTER = 1,
    RIGHT = 2,
};

/// @brief Vertical text baseline alignment relative to the anchor point.
enum class TextBaseline : std::uint8_t {
    TOP = 0,
    MIDDLE = 1,
    BOTTOM = 2,
};

/// @brief 8-bit per channel RGBA color value.
struct ColorRgba {
    std::uint8_t m_red{
        0U,
    };
    std::uint8_t m_green{
        0U,
    };
    std::uint8_t m_blue{
        0U,
    };
    std::uint8_t m_alpha{
        255U,
    };

    /// @brief Creates an opaque RGB color (alpha = 255).
    [[nodiscard]] static constexpr ColorRgba Rgb(std::uint8_t red,
                                                 std::uint8_t green,
                                                 std::uint8_t blue) noexcept {
        return ColorRgba{
            .m_red = red,
            .m_green = green,
            .m_blue = blue,
            .m_alpha = 255U,
        };
    }

    /// @brief Creates an RGBA color with explicit alpha channel.
    [[nodiscard]] static constexpr ColorRgba Rgba(std::uint8_t red,
                                                  std::uint8_t green,
                                                  std::uint8_t blue,
                                                  std::uint8_t alpha) noexcept {
        return ColorRgba{
            .m_red = red,
            .m_green = green,
            .m_blue = blue,
            .m_alpha = alpha,
        };
    }

    [[nodiscard]] constexpr bool IsTransparent() const noexcept { return m_alpha == 0U; }

    static const ColorRgba TRANSPARENT;
    static const ColorRgba BLACK;
    static const ColorRgba WHITE;
};

inline constexpr ColorRgba ColorRgba::TRANSPARENT{
    .m_red = 0U,
    .m_green = 0U,
    .m_blue = 0U,
    .m_alpha = 0U,
};

inline constexpr ColorRgba ColorRgba::BLACK{
    .m_red = 0U,
    .m_green = 0U,
    .m_blue = 0U,
    .m_alpha = 255U,
};

inline constexpr ColorRgba ColorRgba::WHITE{
    .m_red = 255U,
    .m_green = 255U,
    .m_blue = 255U,
    .m_alpha = 255U,
};

/// @brief Line stroke appearance parameters.
struct StrokeStyle {
    ColorRgba m_color{ColorRgba::WHITE};
    double m_width{
        1.0,
    };
    LineDashStyle m_dash{
        LineDashStyle::SOLID,
    };

    [[nodiscard]] constexpr bool IsVisible() const noexcept {
        return (m_width > 0.0) && !m_color.IsTransparent();
    }
};

/// @brief Closed-shape interior fill parameters.
struct FillStyle {
    ColorRgba m_color{ColorRgba::TRANSPARENT};
    FillMode m_mode{
        FillMode::NONE,
    };

    [[nodiscard]] constexpr bool IsVisible() const noexcept {
        return (m_mode != FillMode::NONE) && !m_color.IsTransparent();
    }
};

/// @brief Fills the entire viewport background with a solid color.
struct ClearCmd {
    ColorRgba m_color{ColorRgba::BLACK};
};

/// @brief Restricts subsequent drawing operations to an axis-aligned rectangle.
struct SetClipCmd {
    geometry::RectBounds m_clip_rect{};
};

/// @brief Restores the drawing clip region to the full viewport.
struct ResetClipCmd {};

/// @brief Draws a single line segment in screen coordinates.
struct DrawLineCmd {
    geometry::ScreenSegment m_segment{};
    StrokeStyle m_stroke{};
};

/// @brief Draws an axis-aligned rectangle with optional fill and border stroke.
struct DrawRectCmd {
    geometry::RectBounds m_rect{};
    FillStyle m_fill{};
    StrokeStyle m_stroke{};
};

/// @brief Draws a circle (used for scatter plot points and line-chart markers).
struct DrawCircleCmd {
    geometry::ScreenPoint m_center{};
    double m_radius{
        3.0,
    };
    FillStyle m_fill{};
    StrokeStyle m_stroke{};
};

/// @brief Draws a connected multi-segment polyline referencing FrameList's point arena.
struct DrawPolylineCmd {
    std::size_t m_point_offset{
        0U,
    };
    std::size_t m_point_count{
        0U,
    };
    StrokeStyle m_stroke{};
};

/// @brief Draws a closed filled/stroked polygon referencing FrameList's point arena.
struct DrawPolygonCmd {
    std::size_t m_point_offset{
        0U,
    };
    std::size_t m_point_count{
        0U,
    };
    FillStyle m_fill{};
    StrokeStyle m_stroke{};
};

/// @brief Draws a pie slice or annular doughnut sector.
///
/// When m_inner_radius == 0.0, renders a solid pie wedge; when m_inner_radius > 0.0,
/// renders an annular ring sector. Angles are measured in radians.
struct DrawArcSectorCmd {
    geometry::ScreenPoint m_center{};
    double m_inner_radius{
        0.0,
    };
    double m_outer_radius{
        0.0,
    };
    double m_start_angle_rad{
        0.0,
    };
    double m_sweep_angle_rad{
        0.0,
    };
    FillStyle m_fill{};
    StrokeStyle m_stroke{};
};

/// @brief Draws UTF-8 text referencing FrameList's contiguous character arena.
struct DrawTextCmd {
    geometry::ScreenPoint m_anchor{};
    std::size_t m_text_offset{
        0U,
    };
    std::size_t m_text_length{
        0U,
    };
    double m_font_size_pt{
        11.0,
    };
    ColorRgba m_color{ColorRgba::WHITE};
    TextAlign m_align{
        TextAlign::LEFT,
    };
    TextBaseline m_baseline{
        TextBaseline::MIDDLE,
    };
    double m_rotation_deg{
        0.0,
    };
};

/// @brief Tagged union of all renderer-agnostic 2D drawing commands.
using DrawCommand = std::variant<ClearCmd,
                                 SetClipCmd,
                                 ResetClipCmd,
                                 DrawLineCmd,
                                 DrawRectCmd,
                                 DrawCircleCmd,
                                 DrawPolylineCmd,
                                 DrawPolygonCmd,
                                 DrawArcSectorCmd,
                                 DrawTextCmd>;

}  // namespace chartplus::render
