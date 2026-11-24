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
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"

#include <expected>
#include <span>
#include <string>
#include <string_view>

namespace chartplus::kernel {

/// @brief Error codes returned during chart frame generation.
enum class ChartError : std::uint8_t {
    EMPTY_SERIES = 0,      ///< Chart contains no visible data series to plot.
    GEOMETRY_FAILURE = 1,  ///< Viewport or coordinate transform failed validation.
    RENDER_FAILURE = 2,    ///< FrameList rejected a draw command during emission.
    INVALID_CONFIG = 3,    ///< Chart configuration parameters are out of valid bounds.
};

/// @brief Legend item descriptor emitted in the chart header bar.
struct LegendEntry {
    std::string m_label;
    render::ColorRgba m_color{};
    bool m_visible{
        true,
    };
};

/// @brief Interactive hover crosshair and floating tooltip readout state.
struct HoverOverlay {
    bool m_active{
        false,
    };
    geometry::ScreenPoint m_cursor_pos{};
    std::string m_readout_text;
};

/// @brief Visual and structural configuration shared across all Chartplus charts.
struct ChartConfig {
    std::string m_title;
    std::string m_subtitle;
    std::string m_x_axis_title;
    std::string m_y_axis_title;
    std::string m_secondary_y_axis_title;

    bool m_has_secondary_y_axis{
        false,
    };
    bool m_show_grid{
        true,
    };
    bool m_show_legend{
        true,
    };

    ThemePreset m_theme_preset{
        ThemePreset::MIDNIGHT_PRO,
    };
    Extrusion3DConfig m_projection_3d{};
    AxisScaleConfig m_x_axis_config{};
    AxisScaleConfig m_y_axis_config{};
    AxisScaleConfig m_secondary_y_axis_config{};
};

/// @brief Resolved per-frame layout, transforms, and theme passed to chart kernels.
struct ChartFrameContext {
    geometry::Viewport m_effective_viewport;
    geometry::DataBounds m_primary_bounds;
    geometry::DataBounds m_secondary_bounds;
    geometry::CoordinateTransform m_primary_transform;
    geometry::CoordinateTransform m_secondary_transform;
    ComputedAxis m_x_axis{};
    ComputedAxis m_y_axis{};
    ComputedAxis m_secondary_y_axis{};
    ChartTheme m_theme{};
    Projection3D m_projection;
};

/// @brief Base class orchestrating publication-grade layout, axes, 2D/3D stage,
///        legends, and hover crosshairs for all Chartplus chart kernels.
class IChartBase {
public:
    explicit IChartBase(ChartConfig config = ChartConfig{}) noexcept;
    virtual ~IChartBase() = default;

    IChartBase(const IChartBase &) = default;
    IChartBase &operator=(const IChartBase &) = default;
    IChartBase(IChartBase &&) noexcept = default;
    IChartBase &operator=(IChartBase &&) noexcept = default;

    /// @brief Replaces the active chart configuration.
    void SetConfig(ChartConfig config) noexcept { m_config = std::move(config); }

    /// @brief Returns the active chart configuration.
    [[nodiscard]] const ChartConfig &GetConfig() const noexcept { return m_config; }

    /// @brief Updates interactive hover crosshair and tooltip state.
    void SetHoverOverlay(HoverOverlay overlay) noexcept { m_hover = std::move(overlay); }

    /// @brief Clears any active hover crosshair overlay.
    void ClearHoverOverlay() noexcept { m_hover.m_active = false; }

    /// @brief Builds a complete, backend-agnostic FrameList for the given viewport.
    [[nodiscard]] auto BuildFrame(const geometry::Viewport &base_viewport,
                                  render::FrameList &frame) const
        -> std::expected<void, ChartError>;

protected:
    /// @brief Computes tight primary data bounds across visible series.
    [[nodiscard]] virtual auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> = 0;

    /// @brief Computes optional secondary Y-axis bounds (used by Mixed Column+Line charts).
    [[nodiscard]] virtual auto ComputeSecondaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError>;

    /// @brief Returns legend entries for all configured series.
    [[nodiscard]] virtual std::span<const LegendEntry> GetLegendEntries() const noexcept = 0;

    /// @brief Emits chart-specific data primitives (lines, columns, candles, pies, etc.).
    [[nodiscard]] virtual auto RenderPlotContent(const ChartFrameContext &ctx,
                                                 render::FrameList &frame) const
        -> std::expected<void, ChartError> = 0;

private:
    [[nodiscard]] auto ComputeEffectiveViewport(const geometry::Viewport &base_viewport,
                                                const Projection3D &projection) const noexcept
        -> std::expected<geometry::Viewport, ChartError>;

    [[nodiscard]] auto RenderStageAndGrid(const ChartFrameContext &ctx,
                                          render::FrameList &frame) const
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto RenderAxesAndTicks(const ChartFrameContext &ctx,
                                          render::FrameList &frame) const
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto RenderHeaderAndLegend(const geometry::Viewport &base_viewport,
                                             const ChartTheme &theme,
                                             render::FrameList &frame) const
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto RenderHoverOverlay(const ChartFrameContext &ctx,
                                          render::FrameList &frame) const
        -> std::expected<void, ChartError>;

    ChartConfig m_config{};
    HoverOverlay m_hover{};
};

}  // namespace chartplus::kernel
