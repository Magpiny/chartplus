// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/utilities/marching_squares.hpp
// Purpose:     Saddle-disambiguated Marching Squares iso-line & iso-band solver
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

namespace chartplus::utilities {

/// @brief Error codes returned by the Marching Squares contour extractor.
enum class ContourError : std::uint8_t {
    INVALID_GRID = 0,      ///< Fewer than 2x2 vertices, size mismatch, or overflow.
    NON_FINITE_VALUE = 1,  ///< Grid coordinates, scalar values, or iso-level are non-finite.
    INVALID_LEVELS = 2,    ///< Iso-band lower bound >= upper bound.
};

/// @brief 2D point in grid data coordinates emitted by Marching Squares.
struct ContourPoint2D {
    double m_x = 0.0;
    double m_y = 0.0;
};

/// @brief Single iso-line segment across a scalar grid cell.
struct ContourSegment2D {
    ContourPoint2D m_start;
    ContourPoint2D m_end;
};

/// @brief Stack-bounded convex/simple polygon (up to 8 vertices) for a single cell iso-band.
struct ContourCellPolygon {
    static constexpr std::size_t MAX_VERTICES = 8U;

    std::array<ContourPoint2D, MAX_VERTICES> m_vertices{};
    std::size_t m_count = 0U;

    [[nodiscard]] std::span<const ContourPoint2D> Vertices() const noexcept {
        return std::span<const ContourPoint2D>{m_vertices.data(), m_count};
    }
};

/// @brief Extracts iso-contour line segments at scalar @p iso_level from a row-major 2D field.
/// @details Uses asymptotic average-center saddle disambiguation for cases 5 and 10.
///          Clears and reuses @p out_segments capacity to avoid per-frame allocations.
[[nodiscard]] auto extract_iso_segments(std::span<const double> x_coords,
                                        std::span<const double> y_coords,
                                        std::span<const double> row_major_values,
                                        double iso_level,
                                        std::vector<ContourSegment2D> &out_segments)
    -> std::expected<std::size_t, ContourError>;

/// @brief Extracts filled iso-band cell polygons where scalar values lie in [low_level,
/// high_level].
/// @details Uses Sutherland-Hodgman half-space clipping of each cell quad against
///          value >= low_level and value <= high_level for watertight, gap-free filled bands.
///          Clears and reuses @p out_polygons capacity across frames.
[[nodiscard]] auto extract_iso_band_polygons(std::span<const double> x_coords,
                                             std::span<const double> y_coords,
                                             std::span<const double> row_major_values,
                                             double low_level,
                                             double high_level,
                                             std::vector<ContourCellPolygon> &out_polygons)
    -> std::expected<std::size_t, ContourError>;

}  // namespace chartplus::utilities
