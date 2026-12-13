// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_base.hpp
// Purpose:     Base chart orchestrator for layout, axes, 2D/3D chrome & legends
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/transform.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/axis_scale.hpp"
#include "chartplus/kernel/live_stream_bounds.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chartplus::kernel {

/// @brief Error codes returned during chart frame generation.
enum class ChartError : std::uint8_t {
    EMPTY_SERIES = 0,      ///< Chart contains no visible data series to plot.
    GEOMETRY_FAILURE = 1,  ///< Viewport or coordinate transform failed validation.
    RENDER_FAILURE = 2,    ///< FrameList rejected a draw command during emission.
    INVALID_CONFIG = 3,    ///< Chart configuration parameters are out of valid bounds.
};

/// @brief Selects static full-dataset bounds vs. live sliding-window scaling.
enum class ChartScaleMode : std::uint8_t {
    STATIC_FIT = 0,    ///< Fit entire dataset floor/ceiling on both X and Y axes.
    LIVE_SLIDING = 1,  ///< Sliding trailing X-window + cumulative session Y envelope.
};

/// @brief Legend item descriptor emitted in the chart header bar.
struct LegendEntry {
    std::string m_label;
    render::ColorRgba m_color;
    bool m_visible = true;
};

/// @brief Resolved screen coordinates for a single wrapped legend item.
struct LegendItemLayout {
    std::size_t m_series_idx = 0U;
    geometry::RectBounds m_swatch_rect;
    geometry::ScreenPoint m_label_anchor;
    geometry::RectBounds m_hit_rect;
    std::string m_display_label;
    render::ColorRgba m_color;
    bool m_visible = true;
};

/// @brief Complete header and multi-row wrapped legend layout for a frame.
struct LegendLayout {
    bool m_has_title = false;
    geometry::ScreenPoint m_title_anchor;
    bool m_has_subtitle = false;
    geometry::ScreenPoint m_subtitle_anchor;
    std::vector<LegendItemLayout> m_items;
    std::size_t m_overflow_count = 0U;
    geometry::ScreenPoint m_overflow_anchor;
    double m_reserved_top_px = 24.0;
};

/// @brief Interactive hover crosshair and floating tooltip readout state.
struct HoverOverlay {
    bool m_active = false;
    geometry::ScreenPoint m_cursor_pos;
    std::string m_readout_text;
};

/// @brief Visual and structural configuration shared across all Chartplus charts.
struct ChartConfig {
    std::string m_title;
    std::string m_subtitle;
    std::string m_x_axis_title;
    std::string m_y_axis_title;
    std::string m_secondary_y_axis_title;

    bool m_has_secondary_y_axis = false;
    bool m_show_grid = true;
    bool m_show_legend = true;
    bool m_highlight_zero_origin = true;

    ChartScaleMode m_scale_mode = ChartScaleMode::STATIC_FIT;
    LiveStreamConfig m_live_stream_config;

    ThemePreset m_theme_preset = ThemePreset::MIDNIGHT_PRO;
    Extrusion3DConfig m_projection_3d;
    AxisScaleConfig m_x_axis_config;
    AxisScaleConfig m_y_axis_config;
    AxisScaleConfig m_secondary_y_axis_config;
};

/// @brief Resolved per-frame layout, transforms, and theme passed to chart kernels.
struct ChartFrameContext {
    geometry::Viewport m_effective_viewport;
    geometry::DataBounds m_primary_bounds;
    geometry::DataBounds m_secondary_bounds;
    geometry::CoordinateTransform m_primary_transform;
    geometry::CoordinateTransform m_secondary_transform;
    ComputedAxis m_x_axis;
    ComputedAxis m_y_axis;
    ComputedAxis m_secondary_y_axis;
    AdaptiveGridMetrics m_grid_metrics;
    ChartTheme m_theme;
    Projection3D m_projection;
};

/// @brief Base class orchestrating publication-grade layout, axes, 2D/3D stage,
///        responsive typography, wrapped legends, and hover crosshairs.
class ChartBase {
public:
    explicit ChartBase(ChartConfig config = ChartConfig{}) noexcept;
    virtual ~ChartBase() = default;

    ChartBase(const ChartBase &) = default;
    ChartBase &operator=(const ChartBase &) = default;
    ChartBase(ChartBase &&) noexcept = default;
    ChartBase &operator=(ChartBase &&) noexcept = default;

    /// @brief Replaces the active chart configuration.
    virtual void SetConfig(ChartConfig config) noexcept { m_config = std::move(config); }

    /// @brief Returns the active chart configuration.
    [[nodiscard]] const ChartConfig &GetConfig() const noexcept { return m_config; }

    /// @brief Returns true when configured for live sliding-window scaling.
    [[nodiscard]] bool IsLiveSlidingMode() const noexcept {
        return m_config.m_scale_mode == ChartScaleMode::LIVE_SLIDING;
    }

    /// @brief Updates interactive hover crosshair and tooltip state.
    void SetHoverOverlay(HoverOverlay overlay) noexcept { m_hover = std::move(overlay); }

    /// @brief Clears any active hover crosshair overlay.
    void ClearHoverOverlay() noexcept { m_hover.m_active = false; }

    /// @brief Returns legend entries for all configured series.
    [[nodiscard]] virtual std::span<const LegendEntry> GetLegendEntries() const noexcept = 0;

    /// @brief Toggles visibility of a legend entry (series, slice, band, trace, stage, or branch).
    [[nodiscard]] virtual auto SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
        -> std::expected<void, ChartError> {
        static_cast<void>(item_idx);
        static_cast<void>(visible);
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    /// @brief Returns the tight primary data bounds across currently visible series.
    [[nodiscard]] auto GetPrimaryDataBounds() const
        -> std::expected<geometry::DataBounds, ChartError> {
        return ComputePrimaryBounds();
    }

    /// @brief Builds a complete, backend-agnostic FrameList for the given viewport.
    [[nodiscard]] auto BuildFrame(const geometry::Viewport &base_viewport,
                                  render::FrameList &frame) const
        -> std::expected<void, ChartError>;

    /// @brief Computes responsive multi-row wrapped legend geometry and reserved header height.
    [[nodiscard]] static LegendLayout ComputeLegendLayout(const geometry::Viewport &base_viewport,
                                                          const ChartConfig &config,
                                                          const ChartTheme &scaled_theme,
                                                          std::span<const LegendEntry> entries,
                                                          bool has_cartesian_axes = true);

    /// @brief Returns true when this chart renders a Cartesian X/Y stage and axes.
    [[nodiscard]] bool HasCartesianAxes() const noexcept { return ShouldRenderCartesianPlane(); }

protected:
    /// @brief Computes tight primary data bounds across visible series.
    [[nodiscard]] virtual auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> = 0;

    /// @brief Computes optional secondary Y-axis bounds (used by Mixed Column+Line charts).
    [[nodiscard]] virtual auto ComputeSecondaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError>;

    /// @brief Returns active sample count used for adaptive live grid density scaling.
    [[nodiscard]] virtual std::size_t ActiveSampleCount() const noexcept { return 0U; }

    /// @brief Emits chart-specific data primitives (lines, columns, candles, pies, etc.).
    [[nodiscard]] virtual auto RenderPlotContent(const ChartFrameContext &ctx,
                                                 render::FrameList &frame) const
        -> std::expected<void, ChartError> = 0;
    /// @brief Controls whether ChartBase renders the Cartesian stage box, grid, and X/Y axes.
    [[nodiscard]] virtual bool ShouldRenderCartesianPlane() const noexcept { return true; }

    /// @brief Controls whether ChartBase emits numeric X-axis tick labels.
    [[nodiscard]] virtual bool ShouldRenderNumericXTicks() const noexcept { return true; }

    /// @brief Controls whether ChartBase emits numeric Y-axis tick labels.
    [[nodiscard]] virtual bool ShouldRenderNumericYTicks() const noexcept { return true; }

    /// @brief Returns extra left margin in pixels needed for custom category Y-axis labels.
    [[nodiscard]] virtual double ComputeAdditionalLeftMarginPx(
        const ChartTheme &scaled_theme) const noexcept {
        static_cast<void>(scaled_theme);
        return 0.0;
    }

private:
    [[nodiscard]] auto ComputeEffectiveViewport(const geometry::Viewport &base_viewport,
                                                const Projection3D &projection,
                                                const ChartTheme &scaled_theme,
                                                double reserved_top_px) const noexcept
        -> std::expected<geometry::Viewport, ChartError>;

    [[nodiscard]] auto RenderStageAndGrid(const ChartFrameContext &ctx,
                                          render::FrameList &frame) const
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto RenderAxesAndTicks(const ChartFrameContext &ctx,
                                          render::FrameList &frame) const
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto RenderHeaderAndLegend(const LegendLayout &legend_layout,
                                             const ChartTheme &scaled_theme,
                                             render::FrameList &frame) const
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto RenderHoverOverlay(const ChartFrameContext &ctx,
                                          render::FrameList &frame) const
        -> std::expected<void, ChartError>;

    friend class ChartComposite;

    ChartConfig m_config;
    HoverOverlay m_hover;
};

using IChartBase = ChartBase;

}  // namespace chartplus::kernel
