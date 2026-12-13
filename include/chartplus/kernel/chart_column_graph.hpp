// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_column_graph.hpp
// Purpose:     2D & 3D Grouped and Stacked Vertical Column chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/transform.hpp"
#include "chartplus/kernel/categorical_series.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/render/frame_list.hpp"

#include <cstddef>
#include <expected>
#include <span>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Layout, spacing, and data-label options for @ref ChartColumnGraph.
struct ColumnGraphOptions {
    CategoricalStackMode m_stack_mode =
        CategoricalStackMode::GROUPED;  ///< Grouped or stacked arrangement.
    double m_category_fill_ratio =
        0.72;  ///< Fraction of category slot width occupied by columns [0.15, 0.95].
    double m_group_gap_ratio =
        0.12;  ///< Fractional spacing between adjacent grouped columns [0.0, 0.5].
    bool m_show_category_labels = true;  ///< Renders category labels along the bottom X-axis.
    bool m_show_value_labels =
        false;  ///< Renders numeric value labels above/below grouped columns.
};

/// @brief Multi-series 2D and 3D Vertical Column chart kernel.
/// @details Distributes discrete categories evenly along the horizontal X-axis and
///          projects numeric magnitudes vertically along the primary Y-axis. Supports
///          both flat 2D rectangles and shaded extruded 3D prisms via @ref Projection3D.
class ChartColumnGraph final : public IChartBase {
public:
    /// @brief Constructs a vertical column chart with base configuration and layout options.
    /// @param config Shared chart title, axis, theme, and 3D extrusion settings.
    /// @param options Column grouping, spacing, and label display options.
    explicit ChartColumnGraph(ChartConfig config = ChartConfig{},
                              ColumnGraphOptions options = ColumnGraphOptions{}) noexcept;

    ~ChartColumnGraph() override = default;

    ChartColumnGraph(const ChartColumnGraph &) = default;
    ChartColumnGraph &operator=(const ChartColumnGraph &) = default;
    ChartColumnGraph(ChartColumnGraph &&) noexcept = default;
    ChartColumnGraph &operator=(ChartColumnGraph &&) noexcept = default;

    /// @brief Replaces active column layout and label display options.
    /// @param options Updated column layout options.
    void SetOptions(ColumnGraphOptions options) noexcept { m_options = options; }

    /// @brief Returns the active column layout options.
    /// @return Const reference to current @ref ColumnGraphOptions.
    [[nodiscard]] const ColumnGraphOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Sets ordered X-axis category labels corresponding to sample indices 0..N-1.
    /// @param categories Span of UTF-8 category label strings.
    void SetCategories(std::span<const std::string> categories);

    /// @brief Appends a vertical column series aligned 1-to-1 with category indices.
    /// @param spec Series name, styling, and numeric sample vector.
    /// @return Zero-based index of the added series, or @ref ChartError::INVALID_CONFIG if values
    /// contain NaN/Inf.
    [[nodiscard]] auto AddSeries(CategoricalSeriesSpec spec)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Replaces numeric values for an existing series without reallocating metadata.
    /// @param series_idx Zero-based index of the target series.
    /// @param values Replacement finite numeric samples.
    /// @return Empty expected on success, or @ref ChartError::INVALID_CONFIG on out-of-range index
    /// or non-finite values.
    [[nodiscard]] auto UpdateSeriesValues(std::size_t series_idx, std::span<const double> values)
        -> std::expected<void, ChartError>;

    /// @brief Toggles visibility of a series and synchronizes its legend entry.
    /// @param series_idx Zero-based index of the target series.
    /// @param visible True to render the series; false to exclude it from bounds and drawing.
    /// @return Empty expected on success, or @ref ChartError::INVALID_CONFIG if index is out of
    /// range.
    [[nodiscard]] auto SetSeriesVisible(std::size_t series_idx, bool visible) noexcept
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
        -> std::expected<void, ChartError> override {
        return SetSeriesVisible(item_idx, visible);
    }

    /// @brief Removes all registered series, categories, and legend entries.
    void ClearAll() noexcept;

    /// @brief Returns the number of configured column series.
    [[nodiscard]] std::size_t SeriesCount() const noexcept { return m_series.size(); }

    /// @brief Returns the number of explicitly configured category labels.
    [[nodiscard]] std::size_t CategoryCount() const noexcept { return m_categories.size(); }

protected:
    /// @brief Computes primary X category range and Y value domain across visible series.
    /// @return Validated @ref geometry::DataBounds, or @ref ChartError::EMPTY_SERIES if no visible
    /// data exists.
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    /// @brief Returns legend descriptors for all configured column series.
    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

    [[nodiscard]] bool ShouldRenderNumericXTicks() const noexcept override { return false; }

    /// @brief Emits 2D or 3D vertical column geometry and X-axis category labels into the frame
    /// list.
    /// @param ctx Resolved per-frame viewport, transforms, theme, and 3D projection.
    /// @param frame Target command buffer receiving draw primitives.
    /// @return Empty expected on success, or @ref ChartError on geometry or emission failure.
    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

private:
    /// @brief Synchronizes @ref m_legend_entries with current series names, colors, and visibility.
    void RebuildLegendEntries();

    ColumnGraphOptions m_options;
    std::vector<std::string> m_categories;
    std::vector<CategoricalSeriesSpec> m_series;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
