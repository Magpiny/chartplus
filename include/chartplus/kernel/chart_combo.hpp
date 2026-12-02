// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_combo.hpp
// Purpose:     2D & 3D Mixed Column + Line/Area Combo chart with dual Y-axes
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
#include "chartplus/kernel/chart_line.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"

#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Line/Area overlay series specification aligned to category indices 0..N-1.
/// @details Can be bound either to the secondary (right) Y-axis or to the shared primary
///          (left) Y-axis depending on @ref m_use_secondary_y_axis.
struct ComboLineSeriesSpec {
    std::string m_name;  ///< Display name shown in the chart legend.
    std::optional<render::ColorRgba>
        m_custom_color;  ///< Optional color overriding the theme palette.
    LineSeriesMode m_mode =
        LineSeriesMode::LINE_ONLY;  ///< Polyline-only or area-filled curve mode.
    render::LineDashStyle m_dash_style =
        render::LineDashStyle::SOLID;  ///< Line stroke dash pattern.
    double m_line_width = 0.0;         ///< Stroke width in pixels (<= 0.0 uses theme default).
    bool m_show_markers = true;        ///< Draws circular vertex markers in 2D mode.
    bool m_use_secondary_y_axis =
        true;                      ///< Maps Y values to the secondary (right) Y-axis when enabled.
    bool m_visible = true;         ///< Visibility toggle controlled by legend state.
    std::vector<double> m_values;  ///< Ordered numeric Y values aligned with category indices.
};

/// @brief Multi-series 2D and 3D Mixed Column + Line Combo chart kernel.
/// @details Renders grouped or stacked vertical columns against the primary (left) Y-axis
///          overlaid with line/area curves mapped to either the secondary (right) Y-axis
///          or the shared primary Y-axis. In 3D mode, columns occupy the background Z-plane
///          while line ribbons float cleanly in the foreground Z-plane.
class ChartCombo final : public IChartBase {
public:
    /// @brief Constructs a mixed column + line combo chart.
    /// @param config Shared chart title, dual-axis, theme, and 3D extrusion settings.
    /// @param column_stack_mode Grouped or stacked arrangement for vertical columns.
    explicit ChartCombo(
        ChartConfig config = ChartConfig{},
        CategoricalStackMode column_stack_mode = CategoricalStackMode::GROUPED) noexcept;

    ~ChartCombo() override = default;

    ChartCombo(const ChartCombo &) = default;
    ChartCombo &operator=(const ChartCombo &) = default;
    ChartCombo(ChartCombo &&) noexcept = default;
    ChartCombo &operator=(ChartCombo &&) noexcept = default;

    /// @brief Sets whether column series render grouped side-by-side or stacked cumulatively.
    /// @param mode Desired @ref CategoricalStackMode.
    void SetColumnStackMode(CategoricalStackMode mode) noexcept { m_stack_mode = mode; }

    /// @brief Sets ordered category labels along the shared horizontal X-axis.
    /// @param categories Span of UTF-8 category label strings.
    void SetCategories(std::span<const std::string> categories);

    /// @brief Adds a vertical column series plotted against the primary (left) Y-axis.
    /// @param spec Column series name, styling, and numeric sample vector.
    /// @return Zero-based index of the added column series, or @ref ChartError::INVALID_CONFIG on
    /// non-finite values.
    [[nodiscard]] auto AddColumnSeries(CategoricalSeriesSpec spec)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Adds a line or area overlay series plotted against the secondary or primary Y-axis.
    /// @param spec Line series name, styling, axis binding, and numeric sample vector.
    /// @return Zero-based index of the added line series, or @ref ChartError::INVALID_CONFIG on
    /// non-finite values.
    [[nodiscard]] auto AddLineSeries(ComboLineSeriesSpec spec)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Removes all column series, line series, categories, and legend entries.
    void ClearAll() noexcept;

    /// @brief Returns the number of configured vertical column series.
    [[nodiscard]] std::size_t ColumnSeriesCount() const noexcept { return m_column_series.size(); }

    /// @brief Returns the number of configured line overlay series.
    [[nodiscard]] std::size_t LineSeriesCount() const noexcept { return m_line_series.size(); }

protected:
    /// @brief Computes primary X category range and primary (left) Y value bounds.
    /// @return Validated @ref geometry::DataBounds, or @ref ChartError::EMPTY_SERIES if no visible
    /// data exists.
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    /// @brief Computes secondary (right) Y-axis value bounds across secondary-bound line series.
    /// @return Validated secondary @ref geometry::DataBounds.
    [[nodiscard]] auto ComputeSecondaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    /// @brief Returns combined legend descriptors for all column and line series.
    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

    /// @brief Emits background columns, foreground line curves/ribbons, and category axis labels.
    /// @param ctx Resolved per-frame viewport, transforms, theme, and 3D projection.
    /// @param frame Target command buffer receiving draw primitives.
    /// @return Empty expected on success, or @ref ChartError on geometry or emission failure.
    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

private:
    /// @brief Synchronizes @ref m_legend_entries across both column and line series lists.
    void RebuildLegendEntries();

    CategoricalStackMode m_stack_mode = CategoricalStackMode::GROUPED;
    std::vector<std::string> m_categories;
    std::vector<CategoricalSeriesSpec> m_column_series;
    std::vector<ComboLineSeriesSpec> m_line_series;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::vector<geometry::ScreenPoint> m_screen_scratch;
};

}  // namespace chartplus::kernel
