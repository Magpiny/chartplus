// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/geometry/transform.hpp
// Purpose:     Data domain bounds and Boost-accelerated coordinate projections
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"

#include <cstddef>
#include <expected>
#include <optional>
#include <span>

namespace chartplus::geometry {

/// @brief Validated 2D data-space domain [m_min_x, m_max_x] x [m_min_y, m_max_y].
///
/// Invariant: All four bounds are finite, m_min_x < m_max_x, and m_min_y < m_max_y.
class DataBounds {
public:
    /// @brief Constructs validated data bounds where min < max on both axes.
    /// @param min_x Minimum X domain value.
    /// @param max_x Maximum X domain value.
    /// @param min_y Minimum Y domain value.
    /// @param max_y Maximum Y domain value.
    /// @return Validated DataBounds on success, or GeometryError.
    [[nodiscard]] static auto Create(double min_x,
                                     double max_x,
                                     double min_y,
                                     double max_y) noexcept
        -> std::expected<DataBounds, GeometryError>;

    /// @brief Computes tight data bounds across a contiguous span of 2D samples.
    ///
    /// Automatically applies symmetric padding if all samples share an identical
    /// X or Y value (e.g., flat-line medical telemetry) so spans remain strictly > 0.
    ///
    /// @param points Contiguous view of data samples.
    /// @return Computed DataBounds, or GeometryError::EMPTY_DATA_RANGE / NON_FINITE_COORDINATE.
    [[nodiscard]] static auto FromPoints(std::span<const ds::DataPoint2D> points) noexcept
        -> std::expected<DataBounds, GeometryError>;

    /// @brief Returns a new DataBounds expanded to encompass another DataBounds.
    /// @param other Bounds to union with this instance.
    /// @return Combined DataBounds.
    [[nodiscard]] DataBounds UnionWith(const DataBounds &other) const noexcept;

    [[nodiscard]] constexpr double MinX() const noexcept { return m_min_x; }
    [[nodiscard]] constexpr double MaxX() const noexcept { return m_max_x; }
    [[nodiscard]] constexpr double MinY() const noexcept { return m_min_y; }
    [[nodiscard]] constexpr double MaxY() const noexcept { return m_max_y; }
    [[nodiscard]] constexpr double SpanX() const noexcept { return m_max_x - m_min_x; }
    [[nodiscard]] constexpr double SpanY() const noexcept { return m_max_y - m_min_y; }

private:
    constexpr DataBounds(double min_x, double max_x, double min_y, double max_y) noexcept
        : m_min_x(min_x), m_max_x(max_x), m_min_y(min_y), m_max_y(max_y) {}

    double m_min_x{
        0.0,
    };
    double m_max_x{
        1.0,
    };
    double m_min_y{
        0.0,
    };
    double m_max_y{
        1.0,
    };
};

/// @brief Maps coordinates between mathematical DataBounds and pixel Viewport space.
///
/// Supports independent linear or base-10 logarithmic scaling per axis,
/// zero-allocation batch projection, segment clipping, and Boost.Geometry
/// point-to-segment squared distance queries for interactive hit-testing.
class CoordinateTransform {
public:
    /// @brief Constructs a validated coordinate transformer.
    /// @param viewport Target pixel viewport.
    /// @param bounds   Source data domain bounds.
    /// @param x_scale  Horizontal axis scale mode (LINEAR or LOGARITHMIC).
    /// @param y_scale  Vertical axis scale mode (LINEAR or LOGARITHMIC).
    /// @return Validated CoordinateTransform, or GeometryError::INVALID_LOG_DOMAIN.
    [[nodiscard]] static auto Create(const Viewport &viewport,
                                     const DataBounds &bounds,
                                     ScaleType x_scale = ScaleType::LINEAR,
                                     ScaleType y_scale = ScaleType::LINEAR) noexcept
        -> std::expected<CoordinateTransform, GeometryError>;

    /// @brief Projects a single data-space point into screen pixel coordinates.
    /// @param point Data-space coordinate.
    /// @return Pixel coordinate on success, or GeometryError.
    [[nodiscard]] auto DataToScreen(const ds::DataPoint2D &point) const noexcept
        -> std::expected<ScreenPoint, GeometryError>;

    /// @brief Inverse-projects a screen pixel coordinate back into data space.
    ///
    /// Essential for mouse hover crosshairs, zoom boxes, and tooltip readouts.
    ///
    /// @param pixel Pixel coordinate in viewport space.
    /// @return Data-space coordinate on success, or GeometryError::NON_FINITE_COORDINATE.
    [[nodiscard]] auto ScreenToData(const ScreenPoint &pixel) const noexcept
        -> std::expected<ds::DataPoint2D, GeometryError>;

    /// @brief Projects a span of data points into a pre-allocated screen-point buffer.
    ///
    /// Zero-allocation hot-path helper for rendering live telemetry frames.
    ///
    /// @param source_points Input data samples.
    /// @param dest_points   Pre-allocated output buffer (size must be >= source_points.size()).
    /// @return Number of projected points written, or GeometryError.
    [[nodiscard]] auto ProjectBatch(std::span<const ds::DataPoint2D> source_points,
                                    std::span<ScreenPoint> dest_points) const noexcept
        -> std::expected<std::size_t, GeometryError>;

    /// @brief Clips a screen-space line segment to the active inner plot rectangle.
    ///
    /// Ensures zoomed or out-of-range chart series never draw over axis labels
    /// or borders.
    ///
    /// @param segment Unclipped screen-space line segment.
    /// @return Clipped ScreenSegment if visible inside the plot box, or std::nullopt.
    [[nodiscard]] std::optional<ScreenSegment> ClipSegmentToPlot(
        const ScreenSegment &segment) const noexcept;

    /// @brief Computes exact squared pixel distance from a cursor point to a segment.
    ///
    /// Backed by Boost.Geometry comparable_distance for fast hit-testing without
    /// unnecessary square-root calls in tight loops.
    ///
    /// @param cursor_pos Mouse or touch coordinate in pixels.
    /// @param segment    Rendered screen-space segment to test against.
    /// @return Squared Euclidean distance in pixels^2 (or +inf if inputs are non-finite).
    [[nodiscard]] static double SquaredDistanceToSegment(const ScreenPoint &cursor_pos,
                                                         const ScreenSegment &segment) noexcept;

    [[nodiscard]] const Viewport &GetViewport() const noexcept { return m_viewport; }
    [[nodiscard]] const DataBounds &GetBounds() const noexcept { return m_bounds; }
    [[nodiscard]] ScaleType GetXScale() const noexcept { return m_x_scale; }
    [[nodiscard]] ScaleType GetYScale() const noexcept { return m_y_scale; }

private:
    CoordinateTransform(Viewport viewport,
                        DataBounds bounds,
                        ScaleType x_scale,
                        ScaleType y_scale,
                        double mapped_min_x,
                        double mapped_max_x,
                        double mapped_min_y,
                        double mapped_max_y,
                        double plot_left,
                        double plot_bottom,
                        double pixel_scale_x,
                        double pixel_scale_y) noexcept;

    Viewport m_viewport;
    DataBounds m_bounds;
    ScaleType m_x_scale = ScaleType::LINEAR;
    ScaleType m_y_scale = ScaleType::LINEAR;
    double m_mapped_min_x = 0.0;
    double m_mapped_max_x = 1.0;
    double m_mapped_min_y = 0.0;
    double m_mapped_max_y = 1.0;
    double m_plot_left = 0.0;
    double m_plot_bottom = 1.0;
    double m_pixel_scale_x = 1.0;
    double m_pixel_scale_y = 1.0;
};

}  // namespace chartplus::geometry
