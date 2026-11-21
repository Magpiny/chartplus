// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/geometry/viewport.hpp
// Purpose:     Screen-space geometry primitives and validated chart viewport
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/sanitize.hpp"

#include <cmath>
#include <cstdint>
#include <expected>

namespace chartplus::geometry {

/// @brief Error states returned by geometry and coordinate transform operations.
enum class GeometryError : std::uint8_t {
    NON_FINITE_COORDINATE = 0,  ///< Input coordinate or dimension is NaN or Infinity.
    INVALID_DIMENSIONS = 1,     ///< Width, height, or margins produce a collapsed viewport.
    INVALID_DATA_BOUNDS = 2,    ///< Data minimum is >= data maximum.
    INVALID_LOG_DOMAIN = 3,     ///< Logarithmic axis received non-positive (<= 0.0) value.
    EMPTY_DATA_RANGE = 4,       ///< Cannot compute bounds from an empty sample span.
    BUFFER_TOO_SMALL = 5,       ///< Destination span cannot hold all projected points.
};

/// @brief Axis scaling mode for data-to-screen coordinate projection.
enum class ScaleType : std::uint8_t {
    LINEAR = 0,       ///< Standard affine linear mapping.
    LOGARITHMIC = 1,  ///< Base-10 logarithmic mapping (requires strictly positive domain).
};

/// @brief 2D point in screen/pixel coordinates (origin at top-left, +Y downward).
struct ScreenPoint {
    double m_x_coord{
        0.0,
    };  ///< Horizontal pixel coordinate.
    double m_y_coord{
        0.0,
    };  ///< Vertical pixel coordinate.

    /// @brief Checks whether both pixel coordinates are finite numbers.
    /// @return true if neither coordinate is NaN or Infinity.
    [[nodiscard]] constexpr bool IsFinite() const noexcept {
        return std::isfinite(m_x_coord) && std::isfinite(m_y_coord);
    }
};

/// @brief Directed line segment in screen/pixel coordinates.
struct ScreenSegment {
    ScreenPoint m_start{};  ///< Starting pixel coordinate.
    ScreenPoint m_end{};    ///< Ending pixel coordinate.
};

/// @brief Axis-aligned rectangle in screen/pixel coordinates.
struct RectBounds {
    double m_left{
        0.0,
    };  ///< Left edge X coordinate in pixels.
    double m_top{
        0.0,
    };  ///< Top edge Y coordinate in pixels.
    double m_width{
        0.0,
    };  ///< Horizontal extent in pixels (> 0).
    double m_height{
        0.0,
    };  ///< Vertical extent in pixels (> 0).

    /// @brief Returns the right edge X coordinate (m_left + m_width).
    [[nodiscard]] constexpr double Right() const noexcept { return m_left + m_width; }

    /// @brief Returns the bottom edge Y coordinate (m_top + m_height).
    [[nodiscard]] constexpr double Bottom() const noexcept { return m_top + m_height; }

    /// @brief Checks whether a screen point lies inside or on the rectangle edges.
    /// @param point Screen coordinate to test.
    /// @return true if point is within [m_left, Right()] x [m_top, Bottom()].
    [[nodiscard]] constexpr bool Contains(const ScreenPoint &point) const noexcept {
        if (!point.IsFinite()) [[unlikely]] {
            return false;
        }
        const bool WITHIN_X = (point.m_x_coord >= m_left) && (point.m_x_coord <= Right());
        const bool WITHIN_Y = (point.m_y_coord >= m_top) && (point.m_y_coord <= Bottom());
        return WITHIN_X && WITHIN_Y;
    }
};

/// @brief Pixel padding reserved around the inner plot area for axes, ticks, and titles.
struct Margins {
    double m_left{
        56.0,
    };  ///< Left margin for Y-axis labels.
    double m_right{
        20.0,
    };  ///< Right padding.
    double m_top{
        24.0,
    };  ///< Top margin for chart title.
    double m_bottom{
        40.0,
    };  ///< Bottom margin for X-axis labels.

    /// @brief Verifies all four margin values are finite and non-negative.
    /// @return true if valid.
    [[nodiscard]] constexpr bool IsValid() const noexcept {
        return utilities::validate_non_negative_finite(m_left).has_value() &&
               utilities::validate_non_negative_finite(m_right).has_value() &&
               utilities::validate_non_negative_finite(m_top).has_value() &&
               utilities::validate_non_negative_finite(m_bottom).has_value();
    }
};

/// @brief Validated surface dimensions and inner plot area for a chart frame.
///
/// Invariant: m_total_width > 0.0 && m_total_height > 0.0
/// Invariant: GetPlotRect().m_width >= 1.0 && GetPlotRect().m_height >= 1.0
class Viewport {
public:
    /// @brief Validates outer dimensions and margins to construct a Viewport.
    /// @param total_width  Outer surface width in pixels.
    /// @param total_height Outer surface height in pixels.
    /// @param margins      Padding reserving space for axes and legends.
    /// @return Validated Viewport on success, or GeometryError on invalid dimensions.
    [[nodiscard]] static constexpr auto Create(double total_width,
                                               double total_height,
                                               Margins margins = Margins{}) noexcept
        -> std::expected<Viewport, GeometryError> {
        constexpr double MIN_PLOT_EXTENT = 1.0;

        if (!std::isfinite(total_width) || !std::isfinite(total_height) || !margins.IsValid()) {
            return std::unexpected(GeometryError::NON_FINITE_COORDINATE);
        }
        const double PLOT_WIDTH = total_width - (margins.m_left + margins.m_right);
        const double PLOT_HEIGHT = total_height - (margins.m_top + margins.m_bottom);
        if (PLOT_WIDTH < MIN_PLOT_EXTENT || PLOT_HEIGHT < MIN_PLOT_EXTENT) {
            return std::unexpected(GeometryError::INVALID_DIMENSIONS);
        }
        return Viewport{total_width, total_height, margins};
    }

    /// @brief Returns the outer surface width in pixels.
    [[nodiscard]] constexpr double TotalWidth() const noexcept { return m_total_width; }

    /// @brief Returns the outer surface height in pixels.
    [[nodiscard]] constexpr double TotalHeight() const noexcept { return m_total_height; }

    /// @brief Returns the active axis/title margins.
    [[nodiscard]] constexpr Margins GetMargins() const noexcept { return m_margins; }

    /// @brief Computes the inner pixel rectangle where data series are drawn.
    [[nodiscard]] constexpr RectBounds GetPlotRect() const noexcept {
        return RectBounds{
            .m_left = m_margins.m_left,
            .m_top = m_margins.m_top,
            .m_width = m_total_width - (m_margins.m_left + m_margins.m_right),
            .m_height = m_total_height - (m_margins.m_top + m_margins.m_bottom),
        };
    }

    /// @brief Checks whether a pixel coordinate falls inside the active plot rectangle.
    /// @param point Screen coordinate to test.
    /// @return true if inside the inner plot area.
    [[nodiscard]] constexpr bool ContainsPlotPoint(const ScreenPoint &point) const noexcept {
        return GetPlotRect().Contains(point);
    }

private:
    constexpr Viewport(double total_width, double total_height, Margins margins) noexcept
        : m_total_width(total_width), m_total_height(total_height), m_margins(margins) {}

    double m_total_width{
        800.0,
    };
    double m_total_height{
        600.0,
    };
    Margins m_margins{};
};

}  // namespace chartplus::geometry
