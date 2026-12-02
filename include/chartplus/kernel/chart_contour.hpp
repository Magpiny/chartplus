// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_contour.hpp
// Purpose:     2D Scientific Contour (Filled Iso-Bands & Iso-Lines) kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/transform.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"
#include "chartplus/utilities/color_ramp.hpp"
#include "chartplus/utilities/marching_squares.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

namespace chartplus::kernel {

/// @brief Rendering style for scalar field contours.
enum class ContourRenderMode : std::uint8_t {
    FILLED_AND_LINES = 0,  ///< Watertight filled iso-bands overlaid with crisp iso-lines.
    FILLED_ONLY = 1,       ///< Filled perceptual iso-bands without line outlines.
    LINES_ONLY = 2,        ///< Color-coded iso-contour line segments only.
};

/// @brief Configuration options for @ref ChartContour.
struct ContourOptions {
    std::size_t m_level_count = 10U;  ///< Number of contour levels [2, 64].
    ContourRenderMode m_render_mode = ContourRenderMode::FILLED_AND_LINES;
    utilities::ColorRampPreset m_color_ramp = utilities::ColorRampPreset::VIRIDIS;
    double m_line_width_px = 1.1;
    bool m_show_level_labels = true;
    std::optional<double> m_min_level_override;
    std::optional<double> m_max_level_override;
};

/// @brief 2D Scientific Contour chart kernel powered by saddle-disambiguated Marching Squares.
class ChartContour final : public IChartBase {
public:
    explicit ChartContour(ChartConfig config = ChartConfig{},
                          ContourOptions options = ContourOptions{}) noexcept;
    ~ChartContour() override = default;

    ChartContour(const ChartContour &) = default;
    ChartContour &operator=(const ChartContour &) = default;
    ChartContour(ChartContour &&) noexcept = default;
    ChartContour &operator=(ChartContour &&) noexcept = default;

    /// @brief Updates contour level count, render mode, and color ramp.
    [[nodiscard]] auto SetOptions(ContourOptions options) -> std::expected<void, ChartError>;

    [[nodiscard]] const ContourOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Sets a rectilinear scalar field z(x[col], y[row]) with explicit axis coordinates.
    [[nodiscard]] auto SetGrid(std::span<const double> x_coords,
                               std::span<const double> y_coords,
                               std::span<const double> row_major_values)
        -> std::expected<void, ChartError>;

    /// @brief Sets a uniformly spaced scalar field over [x_min, x_max] x [y_min, y_max].
    [[nodiscard]] auto SetUniformGrid(std::size_t rows,
                                      std::size_t cols,
                                      double x_min,
                                      double x_max,
                                      double y_min,
                                      double y_max,
                                      std::span<const double> row_major_values)
        -> std::expected<void, ChartError>;

    /// @brief Clears stored scalar field data.
    void ClearGrid() noexcept;

    [[nodiscard]] std::size_t RowCount() const noexcept { return m_y_coords.size(); }
    [[nodiscard]] std::size_t ColCount() const noexcept { return m_x_coords.size(); }

protected:
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

private:
    void RebuildLegendEntries();

    ContourOptions m_options;
    std::vector<double> m_x_coords;
    std::vector<double> m_y_coords;
    std::vector<double> m_values;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::vector<utilities::ContourSegment2D> m_segment_scratch;
    mutable std::vector<utilities::ContourCellPolygon> m_polygon_scratch;
};

}  // namespace chartplus::kernel
