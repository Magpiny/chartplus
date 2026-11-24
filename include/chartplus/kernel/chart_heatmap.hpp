// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_heatmap.hpp
// Purpose:     2D Matrix Heatmap and 3D Extruded Prism Surface chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/transform.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Perceptually smooth multi-stop color gradients for matrix intensity mapping.
enum class HeatmapColorRamp : std::uint8_t {
    VIRIDIS = 0,              ///< Dark purple -> teal -> green -> bright yellow.
    PLASMA = 1,               ///< Deep indigo -> magenta -> orange -> bright gold.
    THERMAL = 2,              ///< Obsidian black -> crimson -> amber -> white-hot.
    DIVERGING_COOL_WARM = 3,  ///< Cool sapphire -> neutral ivory -> warm crimson.
};

/// @brief Visual and intensity scaling options for @ref ChartHeatmap.
struct HeatmapOptions {
    HeatmapColorRamp m_color_ramp = HeatmapColorRamp::VIRIDIS;
    double m_cell_gap_px = 1.0;
    double m_max_extrude_depth_px = 28.0;
    bool m_show_cell_values = false;
    bool m_show_axis_labels = true;
    std::optional<double> m_min_value_override = std::nullopt;
    std::optional<double> m_max_value_override = std::nullopt;
};

/// @brief 2D Matrix Heatmap and 3D Extruded Surface Prism chart kernel.
class ChartHeatmap final : public IChartBase {
public:
    explicit ChartHeatmap(ChartConfig config = ChartConfig{},
                          HeatmapOptions options = HeatmapOptions{}) noexcept;
    ~ChartHeatmap() override = default;

    ChartHeatmap(const ChartHeatmap &) = default;
    ChartHeatmap &operator=(const ChartHeatmap &) = default;
    ChartHeatmap(ChartHeatmap &&) noexcept = default;
    ChartHeatmap &operator=(ChartHeatmap &&) noexcept = default;

    /// @brief Updates color ramp, cell spacing, 3D extrusion depth, and label visibility.
    void SetOptions(HeatmapOptions options);

    /// @brief Returns the active heatmap configuration options.
    [[nodiscard]] const HeatmapOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Sets optional column labels displayed along the horizontal X-axis.
    void SetXLabels(std::span<const std::string> labels);

    /// @brief Sets optional row labels displayed along the vertical Y-axis.
    void SetYLabels(std::span<const std::string> labels);

    /// @brief Replaces the full row-major scalar matrix after validating all entries.
    [[nodiscard]] auto SetMatrix(std::size_t rows,
                                 std::size_t cols,
                                 std::span<const double> row_major_values)
        -> std::expected<void, ChartError>;

    /// @brief Updates a single matrix cell in-place without reallocating storage.
    [[nodiscard]] auto UpdateCell(std::size_t row, std::size_t col, double value)
        -> std::expected<void, ChartError>;

    /// @brief Removes all matrix values and axis labels.
    void ClearMatrix() noexcept;

    [[nodiscard]] std::size_t RowCount() const noexcept { return m_rows; }
    [[nodiscard]] std::size_t ColCount() const noexcept { return m_cols; }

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

    HeatmapOptions m_options = HeatmapOptions{};
    std::size_t m_rows = 0U;
    std::size_t m_cols = 0U;
    std::vector<double> m_values;
    std::vector<std::string> m_x_labels;
    std::vector<std::string> m_y_labels;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
