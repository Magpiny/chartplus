// /////////////////////////////////////////////////////////////////////////////
// Name:        src/geometry/transform.cpp
// Purpose:     Implementation of DataBounds and Boost-backed CoordinateTransform
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/transform.hpp"

#include <boost/geometry/algorithms/comparable_distance.hpp>
#include <boost/geometry/geometries/point_xy.hpp>
#include <boost/geometry/geometries/segment.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <ranges>

namespace chartplus::geometry {

namespace {

using BoostPoint = boost::geometry::model::d2::point_xy<double>;
using BoostSegment = boost::geometry::model::segment<BoostPoint>;

void pad_degenerate_range(double &min_val, double &max_val) noexcept {
    if (min_val < max_val) {
        return;
    }
    constexpr double ZERO_PAD = 1.0;
    constexpr double RELATIVE_PAD_RATIO = 0.05;
    const double PAD_DELTA =
        (std::abs(min_val) > 0.0) ? (std::abs(min_val) * RELATIVE_PAD_RATIO) : ZERO_PAD;
    min_val -= PAD_DELTA;
    max_val += PAD_DELTA;
}

[[nodiscard]] auto validate_axis_domain(double min_val, double max_val, ScaleType scale) noexcept
    -> std::expected<void, GeometryError> {
    if (scale == ScaleType::LOGARITHMIC && (min_val <= 0.0 || max_val <= 0.0)) [[unlikely]] {
        return std::unexpected(GeometryError::INVALID_LOG_DOMAIN);
    }
    return {};
}

[[nodiscard]] double map_domain_edge(double edge_val, ScaleType scale) noexcept {
    switch (scale) {
        case ScaleType::LINEAR:
            return edge_val;
        case ScaleType::LOGARITHMIC:
            return std::log10(edge_val);
    }
    return edge_val;
}

[[nodiscard]] auto map_single_axis(double raw_val, ScaleType scale) noexcept
    -> std::expected<double, GeometryError> {
    if (!std::isfinite(raw_val)) [[unlikely]] {
        return std::unexpected(GeometryError::NON_FINITE_COORDINATE);
    }
    switch (scale) {
        case ScaleType::LINEAR:
            return raw_val;
        case ScaleType::LOGARITHMIC:
            if (raw_val <= 0.0) [[unlikely]] {
                return std::unexpected(GeometryError::INVALID_LOG_DOMAIN);
            }
            return std::log10(raw_val);
    }
    return std::unexpected(GeometryError::NON_FINITE_COORDINATE);
}

[[nodiscard]] double unproject_single_axis(double norm_val,
                                           ScaleType scale,
                                           double mapped_min,
                                           double mapped_span) noexcept {
    const double MAPPED_VAL = mapped_min + (norm_val * mapped_span);
    switch (scale) {
        case ScaleType::LINEAR:
            return MAPPED_VAL;
        case ScaleType::LOGARITHMIC:
            return std::pow(10.0, MAPPED_VAL);
    }
    return MAPPED_VAL;
}

/// @brief Updates parametric [param_min, param_max] interval for Liang-Barsky clipping.
[[nodiscard]] bool clip_axis_interval(double delta,
                                      double edge_offset,
                                      double &param_min,
                                      double &param_max) noexcept {
    if (delta == 0.0) {
        return edge_offset >= 0.0;
    }
    const double RATIO = edge_offset / delta;
    if (delta < 0.0) {
        if (RATIO > param_max) {
            return false;
        }
        param_min = std::max(param_min, RATIO);
    } else {
        if (RATIO < param_min) {
            return false;
        }
        param_max = std::min(param_max, RATIO);
    }
    return true;
}
}  // namespace

auto DataBounds::Create(double min_x, double max_x, double min_y, double max_y) noexcept
    -> std::expected<DataBounds, GeometryError> {
    const bool ALL_FINITE = std::isfinite(min_x) && std::isfinite(max_x) && std::isfinite(min_y) &&
                            std::isfinite(max_y);
    if (!ALL_FINITE) [[unlikely]] {
        return std::unexpected(GeometryError::NON_FINITE_COORDINATE);
    }
    if (min_x >= max_x || min_y >= max_y) [[unlikely]] {
        return std::unexpected(GeometryError::INVALID_DATA_BOUNDS);
    }
    const double SPAN_X = max_x - min_x;
    const double SPAN_Y = max_y - min_y;
    if (!std::isfinite(SPAN_X) || !std::isfinite(SPAN_Y)) [[unlikely]] {
        return std::unexpected(GeometryError::NON_FINITE_COORDINATE);
    }
    if (SPAN_X <= 0.0 || SPAN_Y <= 0.0) [[unlikely]] {
        return std::unexpected(GeometryError::INVALID_DATA_BOUNDS);
    }
    return DataBounds{min_x, max_x, min_y, max_y};
}

auto DataBounds::FromPoints(std::span<const ds::DataPoint2D> points) noexcept
    -> std::expected<DataBounds, GeometryError> {
    if (points.empty()) [[unlikely]] {
        return std::unexpected(GeometryError::EMPTY_DATA_RANGE);
    }
    if (!points.front().IsFinite()) [[unlikely]] {
        return std::unexpected(GeometryError::NON_FINITE_COORDINATE);
    }

    double min_x = points.front().m_x;
    double max_x = points.front().m_x;
    double min_y = points.front().m_y;
    double max_y = points.front().m_y;

    for (const ds::DataPoint2D &sample : points.subspan(1U)) {
        if (!sample.IsFinite()) [[unlikely]] {
            return std::unexpected(GeometryError::NON_FINITE_COORDINATE);
        }
        min_x = std::min(min_x, sample.m_x);
        max_x = std::max(max_x, sample.m_x);
        min_y = std::min(min_y, sample.m_y);
        max_y = std::max(max_y, sample.m_y);
    }

    pad_degenerate_range(min_x, max_x);
    pad_degenerate_range(min_y, max_y);
    return Create(min_x, max_x, min_y, max_y);
}

DataBounds DataBounds::UnionWith(const DataBounds &other) const noexcept {
    return DataBounds{
        std::min(m_min_x, other.m_min_x),
        std::max(m_max_x, other.m_max_x),
        std::min(m_min_y, other.m_min_y),
        std::max(m_max_y, other.m_max_y),
    };
}

CoordinateTransform::CoordinateTransform(Viewport viewport,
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
                                         double pixel_scale_y) noexcept
    : m_viewport(viewport),
      m_bounds(bounds),
      m_x_scale(x_scale),
      m_y_scale(y_scale),
      m_mapped_min_x(mapped_min_x),
      m_mapped_max_x(mapped_max_x),
      m_mapped_min_y(mapped_min_y),
      m_mapped_max_y(mapped_max_y),
      m_plot_left(plot_left),
      m_plot_bottom(plot_bottom),
      m_pixel_scale_x(pixel_scale_x),
      m_pixel_scale_y(pixel_scale_y) {}

auto CoordinateTransform::Create(const Viewport &viewport,
                                 const DataBounds &bounds,
                                 ScaleType x_scale,
                                 ScaleType y_scale) noexcept
    -> std::expected<CoordinateTransform, GeometryError> {
    if (const auto X_VALID = validate_axis_domain(bounds.MinX(), bounds.MaxX(), x_scale);
        !X_VALID) {
        return std::unexpected(X_VALID.error());
    }
    if (const auto Y_VALID = validate_axis_domain(bounds.MinY(), bounds.MaxY(), y_scale);
        !Y_VALID) {
        return std::unexpected(Y_VALID.error());
    }

    const double MAPPED_MIN_X = map_domain_edge(bounds.MinX(), x_scale);
    const double MAPPED_MAX_X = map_domain_edge(bounds.MaxX(), x_scale);
    const double MAPPED_MIN_Y = map_domain_edge(bounds.MinY(), y_scale);
    const double MAPPED_MAX_Y = map_domain_edge(bounds.MaxY(), y_scale);

    const double MAPPED_SPAN_X = MAPPED_MAX_X - MAPPED_MIN_X;
    const double MAPPED_SPAN_Y = MAPPED_MAX_Y - MAPPED_MIN_Y;
    if (!std::isfinite(MAPPED_SPAN_X) || !std::isfinite(MAPPED_SPAN_Y) || MAPPED_SPAN_X <= 0.0 ||
        MAPPED_SPAN_Y <= 0.0) [[unlikely]] {
        return std::unexpected(GeometryError::INVALID_DATA_BOUNDS);
    }

    const RectBounds PLOT_RECT = viewport.GetPlotRect();
    const double PIXEL_SCALE_X = PLOT_RECT.m_width / MAPPED_SPAN_X;
    const double PIXEL_SCALE_Y = PLOT_RECT.m_height / MAPPED_SPAN_Y;
    if (!std::isfinite(PIXEL_SCALE_X) || !std::isfinite(PIXEL_SCALE_Y)) [[unlikely]] {
        return std::unexpected(GeometryError::NON_FINITE_COORDINATE);
    }

    return CoordinateTransform{
        viewport,
        bounds,
        x_scale,
        y_scale,
        MAPPED_MIN_X,
        MAPPED_MAX_X,
        MAPPED_MIN_Y,
        MAPPED_MAX_Y,
        PLOT_RECT.m_left,
        PLOT_RECT.Bottom(),
        PIXEL_SCALE_X,
        PIXEL_SCALE_Y,
    };
}

auto CoordinateTransform::DataToScreen(const ds::DataPoint2D &point) const noexcept
    -> std::expected<ScreenPoint, GeometryError> {
    const auto MAPPED_X = map_single_axis(point.m_x, m_x_scale);
    if (!MAPPED_X) [[unlikely]] {
        return std::unexpected(MAPPED_X.error());
    }

    const auto MAPPED_Y = map_single_axis(point.m_y, m_y_scale);
    if (!MAPPED_Y) [[unlikely]] {
        return std::unexpected(MAPPED_Y.error());
    }

    const double PIXEL_X = m_plot_left + ((*MAPPED_X - m_mapped_min_x) * m_pixel_scale_x);
    // Screen Y axis increases downward, whereas mathematical data Y increases upward
    const double PIXEL_Y = m_plot_bottom - ((*MAPPED_Y - m_mapped_min_y) * m_pixel_scale_y);

    const ScreenPoint SCREEN_PT{
        .m_x_coord = PIXEL_X,
        .m_y_coord = PIXEL_Y,
    };
    if (!SCREEN_PT.IsFinite()) [[unlikely]] {
        return std::unexpected(GeometryError::NON_FINITE_COORDINATE);
    }
    return SCREEN_PT;
}

auto CoordinateTransform::ScreenToData(const ScreenPoint &pixel) const noexcept
    -> std::expected<ds::DataPoint2D, GeometryError> {
    if (!pixel.IsFinite()) [[unlikely]] {
        return std::unexpected(GeometryError::NON_FINITE_COORDINATE);
    }

    const RectBounds PLOT_RECT = m_viewport.GetPlotRect();
    const double NORM_X = (pixel.m_x_coord - PLOT_RECT.m_left) / PLOT_RECT.m_width;
    const double NORM_Y = (PLOT_RECT.Bottom() - pixel.m_y_coord) / PLOT_RECT.m_height;

    const double SPAN_X = m_mapped_max_x - m_mapped_min_x;
    const double SPAN_Y = m_mapped_max_y - m_mapped_min_y;

    const double DATA_X = unproject_single_axis(NORM_X, m_x_scale, m_mapped_min_x, SPAN_X);
    const double DATA_Y = unproject_single_axis(NORM_Y, m_y_scale, m_mapped_min_y, SPAN_Y);
    if (!std::isfinite(DATA_X) || !std::isfinite(DATA_Y)) [[unlikely]] {
        return std::unexpected(GeometryError::NON_FINITE_COORDINATE);
    }

    return ds::DataPoint2D{
        .m_x = DATA_X,
        .m_y = DATA_Y,
    };
}

auto CoordinateTransform::ProjectBatch(std::span<const ds::DataPoint2D> source_points,
                                       std::span<ScreenPoint> dest_points) const noexcept
    -> std::expected<std::size_t, GeometryError> {
    const std::size_t COUNT = source_points.size();
    if (dest_points.size() < COUNT) [[unlikely]] {
        return std::unexpected(GeometryError::BUFFER_TOO_SMALL);
    }
    if (COUNT == 0U) {
        return 0U;
    }

    std::span<ScreenPoint> out_slice = dest_points.first(COUNT);

    if (m_x_scale == ScaleType::LINEAR && m_y_scale == ScaleType::LINEAR) {
        for (const ds::DataPoint2D &src_pt : source_points) {
            if (!src_pt.IsFinite()) [[unlikely]] {
                return std::unexpected(GeometryError::NON_FINITE_COORDINATE);
            }
        }

        const double PLOT_LEFT = m_plot_left;
        const double PLOT_BOTTOM = m_plot_bottom;
        const double MIN_X = m_mapped_min_x;
        const double MIN_Y = m_mapped_min_y;
        const double SCALE_X = m_pixel_scale_x;
        const double SCALE_Y = m_pixel_scale_y;

        for (auto &&[src_point, dst_point] : std::views::zip(source_points, out_slice)) {
            dst_point = ScreenPoint{
                .m_x_coord = PLOT_LEFT + ((src_point.m_x - MIN_X) * SCALE_X),
                .m_y_coord = PLOT_BOTTOM - ((src_point.m_y - MIN_Y) * SCALE_Y),
            };
        }

        for (const ScreenPoint &dst_pt : out_slice) {
            if (!dst_pt.IsFinite()) [[unlikely]] {
                return std::unexpected(GeometryError::NON_FINITE_COORDINATE);
            }
        }
        return COUNT;
    }

    for (auto &&[src_point, dst_point] : std::views::zip(source_points, out_slice)) {
        const auto PROJECTED = DataToScreen(src_point);
        if (!PROJECTED) [[unlikely]] {
            return std::unexpected(PROJECTED.error());
        }
        dst_point = *PROJECTED;
    }
    return COUNT;
}

std::optional<ScreenSegment> CoordinateTransform::ClipSegmentToPlot(
    const ScreenSegment &segment) const noexcept {
    if (!segment.m_start.IsFinite() || !segment.m_end.IsFinite()) [[unlikely]] {
        return std::nullopt;
    }

    const RectBounds PLOT_RECT = m_viewport.GetPlotRect();
    const double DELTA_X = segment.m_end.m_x_coord - segment.m_start.m_x_coord;
    const double DELTA_Y = segment.m_end.m_y_coord - segment.m_start.m_y_coord;

    double param_min = 0.0;
    double param_max = 1.0;

    const bool INSIDE_LEFT = clip_axis_interval(-DELTA_X,
                                                segment.m_start.m_x_coord - PLOT_RECT.m_left,
                                                param_min,
                                                param_max);
    const bool INSIDE_RIGHT = clip_axis_interval(DELTA_X,
                                                 PLOT_RECT.Right() - segment.m_start.m_x_coord,
                                                 param_min,
                                                 param_max);
    const bool INSIDE_TOP = clip_axis_interval(-DELTA_Y,
                                               segment.m_start.m_y_coord - PLOT_RECT.m_top,
                                               param_min,
                                               param_max);
    const bool INSIDE_BOTTOM = clip_axis_interval(DELTA_Y,
                                                  PLOT_RECT.Bottom() - segment.m_start.m_y_coord,
                                                  param_min,
                                                  param_max);

    if (!INSIDE_LEFT || !INSIDE_RIGHT || !INSIDE_TOP || !INSIDE_BOTTOM) {
        return std::nullopt;
    }

    return ScreenSegment{
        .m_start =
            ScreenPoint{
                .m_x_coord = segment.m_start.m_x_coord + (param_min * DELTA_X),
                .m_y_coord = segment.m_start.m_y_coord + (param_min * DELTA_Y),
            },
        .m_end =
            ScreenPoint{
                .m_x_coord = segment.m_start.m_x_coord + (param_max * DELTA_X),
                .m_y_coord = segment.m_start.m_y_coord + (param_max * DELTA_Y),
            },
    };
}

double CoordinateTransform::SquaredDistanceToSegment(const ScreenPoint &cursor_pos,
                                                     const ScreenSegment &segment) noexcept {
    if (!cursor_pos.IsFinite() || !segment.m_start.IsFinite() || !segment.m_end.IsFinite())
        [[unlikely]] {
        return std::numeric_limits<double>::infinity();
    }

    const BoostPoint QUERY_POINT{cursor_pos.m_x_coord, cursor_pos.m_y_coord};
    const BoostSegment TARGET_SEGMENT{
        BoostPoint{segment.m_start.m_x_coord, segment.m_start.m_y_coord},
        BoostPoint{segment.m_end.m_x_coord, segment.m_end.m_y_coord},
    };

    return boost::geometry::comparable_distance(QUERY_POINT, TARGET_SEGMENT);
}

}  // namespace chartplus::geometry
