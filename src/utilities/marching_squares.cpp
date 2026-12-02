// /////////////////////////////////////////////////////////////////////////////
// Name:        src/utilities/marching_squares.cpp
// Purpose:     Saddle-disambiguated Marching Squares iso-line & iso-band solver
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/marching_squares.hpp"

#include "chartplus/utilities/sanitize.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <ranges>

namespace chartplus::utilities {

namespace {

struct ScalarVertex {
    double m_x = 0.0;
    double m_y = 0.0;
    double m_val = 0.0;
};

struct ClippedRing {
    std::array<ScalarVertex, ContourCellPolygon::MAX_VERTICES> m_verts{};
    std::size_t m_count = 0U;
};

[[nodiscard]] bool all_finite(std::span<const double> values) noexcept {
    return std::ranges::all_of(values, [](double val) noexcept { return std::isfinite(val); });
}

[[nodiscard]] auto validate_scalar_grid(std::span<const double> x_coords,
                                        std::span<const double> y_coords,
                                        std::span<const double> row_major_values) noexcept
    -> std::expected<void, ContourError> {
    if (x_coords.size() < 2U || y_coords.size() < 2U) [[unlikely]] {
        return std::unexpected(ContourError::INVALID_GRID);
    }
    const auto TOTAL_RES = checked_mul_size(y_coords.size(), x_coords.size());
    if (!TOTAL_RES || *TOTAL_RES != row_major_values.size()) [[unlikely]] {
        return std::unexpected(ContourError::INVALID_GRID);
    }
    if (!all_finite(x_coords) || !all_finite(y_coords) || !all_finite(row_major_values))
        [[unlikely]] {
        return std::unexpected(ContourError::NON_FINITE_VALUE);
    }
    return {};
}

[[nodiscard]] double span_at(std::span<const double> values, std::size_t idx) noexcept {
    return *std::next(values.begin(), static_cast<std::ptrdiff_t>(idx));
}

[[nodiscard]] ContourPoint2D interpolate_edge(const ScalarVertex &start_v,
                                              const ScalarVertex &end_v,
                                              double iso_level) noexcept {
    const double DIFF = end_v.m_val - start_v.m_val;
    const double RATIO =
        (std::abs(DIFF) > 1e-15) ? std::clamp((iso_level - start_v.m_val) / DIFF, 0.0, 1.0) : 0.5;
    return ContourPoint2D{
        .m_x = start_v.m_x + (RATIO * (end_v.m_x - start_v.m_x)),
        .m_y = start_v.m_y + (RATIO * (end_v.m_y - start_v.m_y)),
    };
}

[[nodiscard]] ScalarVertex interpolate_vertex(const ScalarVertex &start_v,
                                              const ScalarVertex &end_v,
                                              double threshold) noexcept {
    const double DIFF = end_v.m_val - start_v.m_val;
    const double RATIO =
        (std::abs(DIFF) > 1e-15) ? std::clamp((threshold - start_v.m_val) / DIFF, 0.0, 1.0) : 0.5;
    return ScalarVertex{
        .m_x = start_v.m_x + (RATIO * (end_v.m_x - start_v.m_x)),
        .m_y = start_v.m_y + (RATIO * (end_v.m_y - start_v.m_y)),
        .m_val = threshold,
    };
}

void push_ring_vertex(ClippedRing &ring, const ScalarVertex &vert) noexcept {
    if (ring.m_count < ContourCellPolygon::MAX_VERTICES) {
        ring.m_verts.at(ring.m_count) = vert;
        ++ring.m_count;
    }
}

[[nodiscard]] ClippedRing clip_polygon_half_space(const ClippedRing &input,
                                                  double threshold,
                                                  bool keep_greater_equal) noexcept {
    ClippedRing output{};
    if (input.m_count < 3U) {
        return output;
    }

    auto is_inside = [threshold, keep_greater_equal](double scalar) noexcept {
        return keep_greater_equal ? (scalar >= threshold) : (scalar <= threshold);
    };

    ScalarVertex prev_v = input.m_verts.at(input.m_count - 1U);
    bool prev_in = is_inside(prev_v.m_val);

    for (std::size_t idx = 0U; idx < input.m_count; ++idx) {
        const ScalarVertex &curr_v = input.m_verts.at(idx);
        const bool CURR_IN = is_inside(curr_v.m_val);
        if (CURR_IN) {
            if (!prev_in) {
                push_ring_vertex(output, interpolate_vertex(prev_v, curr_v, threshold));
            }
            push_ring_vertex(output, curr_v);
        } else if (prev_in) {
            push_ring_vertex(output, interpolate_vertex(prev_v, curr_v, threshold));
        }
        prev_v = curr_v;
        prev_in = CURR_IN;
    }

    return output;
}

void emit_clipped_triangle(const ScalarVertex &vert_a,
                           const ScalarVertex &vert_b,
                           const ScalarVertex &vert_c,
                           double low_level,
                           double high_level,
                           std::vector<ContourCellPolygon> &out_polygons) {
    ClippedRing tri_ring{};
    push_ring_vertex(tri_ring, vert_a);
    push_ring_vertex(tri_ring, vert_b);
    push_ring_vertex(tri_ring, vert_c);

    const ClippedRing ABOVE_LOW = clip_polygon_half_space(tri_ring, low_level, true);
    if (ABOVE_LOW.m_count < 3U) {
        return;
    }
    const ClippedRing IN_BAND = clip_polygon_half_space(ABOVE_LOW, high_level, false);
    if (IN_BAND.m_count < 3U) {
        return;
    }

    ContourCellPolygon poly{};
    poly.m_count = IN_BAND.m_count;
    for (std::size_t idx = 0U; idx < IN_BAND.m_count; ++idx) {
        poly.m_vertices.at(idx) = ContourPoint2D{
            .m_x = IN_BAND.m_verts.at(idx).m_x,
            .m_y = IN_BAND.m_verts.at(idx).m_y,
        };
    }
    out_polygons.push_back(poly);
}

void emit_cell_iso_segments(const std::array<ScalarVertex, 4U> &corners,
                            double iso_level,
                            std::vector<ContourSegment2D> &out_segments) {
    // Corner layout: 0 = bottom-left, 1 = bottom-right, 2 = top-right, 3 = top-left
    std::uint8_t case_mask = 0U;
    if (corners.at(0U).m_val >= iso_level) {
        case_mask |= 1U;
    }
    if (corners.at(1U).m_val >= iso_level) {
        case_mask |= 2U;
    }
    if (corners.at(2U).m_val >= iso_level) {
        case_mask |= 4U;
    }
    if (corners.at(3U).m_val >= iso_level) {
        case_mask |= 8U;
    }
    if (case_mask == 0U || case_mask == 15U) {
        return;
    }

    // Edge indices: 0 = bottom (0-1), 1 = right (1-2), 2 = top (2-3), 3 = left (3-0)
    auto edge_pt = [&](std::uint8_t edge_id) noexcept {
        switch (edge_id) {
            case 0U:
                return interpolate_edge(corners.at(0U), corners.at(1U), iso_level);
            case 1U:
                return interpolate_edge(corners.at(1U), corners.at(2U), iso_level);
            case 2U:
                return interpolate_edge(corners.at(2U), corners.at(3U), iso_level);
            default:
                return interpolate_edge(corners.at(3U), corners.at(0U), iso_level);
        }
    };

    auto push_pair = [&](std::uint8_t edge_a, std::uint8_t edge_b) {
        out_segments.push_back(ContourSegment2D{
            .m_start = edge_pt(edge_a),
            .m_end = edge_pt(edge_b),
        });
    };

    const double CENTER_VAL = 0.25 * (corners.at(0U).m_val + corners.at(1U).m_val +
                                      corners.at(2U).m_val + corners.at(3U).m_val);

    switch (case_mask) {
        case 1U:
        case 14U:
            push_pair(3U, 0U);
            break;
        case 2U:
        case 13U:
            push_pair(0U, 1U);
            break;
        case 3U:
        case 12U:
            push_pair(3U, 1U);
            break;
        case 4U:
        case 11U:
            push_pair(1U, 2U);
            break;
        case 5U:
            if (CENTER_VAL >= iso_level) {
                push_pair(3U, 2U);
                push_pair(0U, 1U);
            } else {
                push_pair(3U, 0U);
                push_pair(1U, 2U);
            }
            break;
        case 6U:
        case 9U:
            push_pair(0U, 2U);
            break;
        case 7U:
        case 8U:
            push_pair(3U, 2U);
            break;
        case 10U:
            if (CENTER_VAL >= iso_level) {
                push_pair(3U, 0U);
                push_pair(1U, 2U);
            } else {
                push_pair(3U, 2U);
                push_pair(0U, 1U);
            }
            break;
        default:
            break;
    }
}

}  // namespace

auto extract_iso_segments(std::span<const double> x_coords,
                          std::span<const double> y_coords,
                          std::span<const double> row_major_values,
                          double iso_level,
                          std::vector<ContourSegment2D> &out_segments)
    -> std::expected<std::size_t, ContourError> {
    if (const auto GRID_OK = validate_scalar_grid(x_coords, y_coords, row_major_values); !GRID_OK)
        [[unlikely]] {
        return std::unexpected(GRID_OK.error());
    }
    if (!std::isfinite(iso_level)) [[unlikely]] {
        return std::unexpected(ContourError::NON_FINITE_VALUE);
    }

    out_segments.clear();
    const std::size_t ROWS = y_coords.size();
    const std::size_t COLS = x_coords.size();

    for (std::size_t row_idx = 0U; row_idx + 1U < ROWS; ++row_idx) {
        const double Y_LOW = span_at(y_coords, row_idx);
        const double Y_HIGH = span_at(y_coords, row_idx + 1U);
        const std::size_t ROW_OFF_0 = row_idx * COLS;
        const std::size_t ROW_OFF_1 = (row_idx + 1U) * COLS;

        for (std::size_t col_idx = 0U; col_idx + 1U < COLS; ++col_idx) {
            const double X_LEFT = span_at(x_coords, col_idx);
            const double X_RIGHT = span_at(x_coords, col_idx + 1U);
            const std::array<ScalarVertex, 4U> CORNERS{
                ScalarVertex{
                    .m_x = X_LEFT,
                    .m_y = Y_LOW,
                    .m_val = span_at(row_major_values, ROW_OFF_0 + col_idx),
                },
                ScalarVertex{
                    .m_x = X_RIGHT,
                    .m_y = Y_LOW,
                    .m_val = span_at(row_major_values, ROW_OFF_0 + col_idx + 1U),
                },
                ScalarVertex{
                    .m_x = X_RIGHT,
                    .m_y = Y_HIGH,
                    .m_val = span_at(row_major_values, ROW_OFF_1 + col_idx + 1U),
                },
                ScalarVertex{
                    .m_x = X_LEFT,
                    .m_y = Y_HIGH,
                    .m_val = span_at(row_major_values, ROW_OFF_1 + col_idx),
                },
            };
            emit_cell_iso_segments(CORNERS, iso_level, out_segments);
        }
    }

    return out_segments.size();
}

auto extract_iso_band_polygons(std::span<const double> x_coords,
                               std::span<const double> y_coords,
                               std::span<const double> row_major_values,
                               double low_level,
                               double high_level,
                               std::vector<ContourCellPolygon> &out_polygons)
    -> std::expected<std::size_t, ContourError> {
    if (const auto GRID_OK = validate_scalar_grid(x_coords, y_coords, row_major_values); !GRID_OK)
        [[unlikely]] {
        return std::unexpected(GRID_OK.error());
    }
    if (!std::isfinite(low_level) || !std::isfinite(high_level)) [[unlikely]] {
        return std::unexpected(ContourError::NON_FINITE_VALUE);
    }
    if (low_level >= high_level) [[unlikely]] {
        return std::unexpected(ContourError::INVALID_LEVELS);
    }

    out_polygons.clear();
    const std::size_t ROWS = y_coords.size();
    const std::size_t COLS = x_coords.size();

    for (std::size_t row_idx = 0U; row_idx + 1U < ROWS; ++row_idx) {
        const double Y_LOW = span_at(y_coords, row_idx);
        const double Y_HIGH = span_at(y_coords, row_idx + 1U);
        const double Y_MID = 0.5 * (Y_LOW + Y_HIGH);
        const std::size_t ROW_OFF_0 = row_idx * COLS;
        const std::size_t ROW_OFF_1 = (row_idx + 1U) * COLS;

        for (std::size_t col_idx = 0U; col_idx + 1U < COLS; ++col_idx) {
            const double X_LEFT = span_at(x_coords, col_idx);
            const double X_RIGHT = span_at(x_coords, col_idx + 1U);
            const double X_MID = 0.5 * (X_LEFT + X_RIGHT);

            const ScalarVertex VERT_00{
                .m_x = X_LEFT,
                .m_y = Y_LOW,
                .m_val = span_at(row_major_values, ROW_OFF_0 + col_idx),
            };
            const ScalarVertex VERT_10{
                .m_x = X_RIGHT,
                .m_y = Y_LOW,
                .m_val = span_at(row_major_values, ROW_OFF_0 + col_idx + 1U),
            };
            const ScalarVertex VERT_11{
                .m_x = X_RIGHT,
                .m_y = Y_HIGH,
                .m_val = span_at(row_major_values, ROW_OFF_1 + col_idx + 1U),
            };
            const ScalarVertex VERT_01{
                .m_x = X_LEFT,
                .m_y = Y_HIGH,
                .m_val = span_at(row_major_values, ROW_OFF_1 + col_idx),
            };

            const double CELL_MIN = std::min({
                VERT_00.m_val,
                VERT_10.m_val,
                VERT_11.m_val,
                VERT_01.m_val,
            });
            const double CELL_MAX = std::max({
                VERT_00.m_val,
                VERT_10.m_val,
                VERT_11.m_val,
                VERT_01.m_val,
            });
            if (CELL_MAX < low_level || CELL_MIN > high_level) {
                continue;
            }

            const ScalarVertex CENTER_V{
                .m_x = X_MID,
                .m_y = Y_MID,
                .m_val = 0.25 * (VERT_00.m_val + VERT_10.m_val + VERT_11.m_val + VERT_01.m_val),
            };

            // Four center-fan triangles preserve saddle topology identically to iso-segments
            emit_clipped_triangle(VERT_00, VERT_10, CENTER_V, low_level, high_level, out_polygons);
            emit_clipped_triangle(VERT_10, VERT_11, CENTER_V, low_level, high_level, out_polygons);
            emit_clipped_triangle(VERT_11, VERT_01, CENTER_V, low_level, high_level, out_polygons);
            emit_clipped_triangle(VERT_01, VERT_00, CENTER_V, low_level, high_level, out_polygons);
        }
    }

    return out_polygons.size();
}

}  // namespace chartplus::utilities
