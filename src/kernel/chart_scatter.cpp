// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/scatter_chart.cpp
// Purpose:     Implementation of 2D & 3D Scatter chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-23
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_scatter.hpp"

#include <algorithm>
#include <utility>

namespace chartplus::kernel {

namespace {

[[nodiscard]] render::ColorRgba resolve_scatter_color(const ScatterSeriesSpec &spec,
                                                      const ChartTheme &theme,
                                                      std::size_t series_idx) noexcept {
    return spec.m_custom_color.value_or(theme.SeriesColor(series_idx));
}

[[nodiscard]] auto resolve_scatter_points(std::span<const ds::DataPoint2D> raw_points,
                                          const ScatterSeriesSpec &spec,
                                          std::vector<ds::DataPoint2D> &scratch)
    -> std::expected<std::span<const ds::DataPoint2D>, ChartError> {
    if (spec.m_decimation == DecimationAlgorithm::NONE ||
        raw_points.size() <= spec.m_max_render_points || spec.m_max_render_points < 3U) {
        return raw_points;
    }

    scratch.resize(spec.m_max_render_points);
    const auto WRITTEN = Decimator::DecimateLttb(raw_points,
                                                 std::span<ds::DataPoint2D>{scratch},
                                                 spec.m_max_render_points);
    if (!WRITTEN) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return std::span<const ds::DataPoint2D>{scratch}.first(*WRITTEN);
}

[[nodiscard]] auto render_scatter_markers(std::span<const geometry::ScreenPoint> screen_points,
                                          const ScatterSeriesSpec &spec,
                                          const ChartFrameContext &ctx,
                                          render::ColorRgba series_color,
                                          double z_offset,
                                          render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const double RADIUS = std::max(1.0, spec.m_point_radius);
    const render::FillStyle MARKER_FILL{
        .m_color = render::ColorRgba::Rgba(
            series_color.m_red, series_color.m_green, series_color.m_blue, spec.m_fill_alpha),
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle RIM_STROKE{
        .m_color = ChartTheme::AdjustBrightness(series_color, 1.25),
        .m_width = 1.1,
        .m_dash = render::LineDashStyle::SOLID,
    };
    const render::StrokeStyle STEM_STROKE{
        .m_color = render::ColorRgba::Rgba(
            series_color.m_red, series_color.m_green, series_color.m_blue, 90U),
        .m_width = 1.0,
        .m_dash = render::LineDashStyle::DOTTED,
    };

    const double FLOOR_Y = ctx.m_effective_viewport.GetPlotRect().Bottom();

    for (const geometry::ScreenPoint &base_pt : screen_points) {
        const geometry::ScreenPoint PROJECTED_PT = ctx.m_projection.ProjectPoint(base_pt, z_offset);

        if (ctx.m_projection.Is3D() && spec.m_show_drop_stems_in_3d) {
            const geometry::ScreenPoint FLOOR_PT = ctx.m_projection.ProjectPoint(
                geometry::ScreenPoint{
                    .m_x_coord = base_pt.m_x_coord,
                    .m_y_coord = FLOOR_Y,
                },
                z_offset);
            if (!frame.PushLine(
                    geometry::ScreenSegment{
                        .m_start = FLOOR_PT,
                        .m_end = PROJECTED_PT,
                    },
                    STEM_STROKE)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }

        if (!frame.PushCircle(PROJECTED_PT, RADIUS, MARKER_FILL, RIM_STROKE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

}  // namespace

ChartScatter::ChartScatter(ChartConfig config) noexcept : IChartBase(std::move(config)) {}

auto ChartScatter::AddSeries(ScatterSeriesSpec spec, std::span<const ds::DataPoint2D> points)
    -> std::expected<std::size_t, ChartError> {
    if (!std::ranges::all_of(points, &ds::DataPoint2D::IsFinite)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    const std::size_t NEW_INDEX = m_series.size();
    m_series.push_back(SeriesStorage{
        .m_spec = std::move(spec),
        .m_points = std::vector<ds::DataPoint2D>(points.begin(), points.end()),
    });
    RebuildLegendEntries();
    return NEW_INDEX;
}

auto ChartScatter::UpdateSeriesData(std::size_t series_idx, std::span<const ds::DataPoint2D> points)
    -> std::expected<void, ChartError> {
    if (series_idx >= m_series.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (!std::ranges::all_of(points, &ds::DataPoint2D::IsFinite)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    m_series.at(series_idx).m_points.assign(points.begin(), points.end());
    return {};
}

auto ChartScatter::SetSeriesVisible(std::size_t series_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    if (series_idx >= m_series.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_series.at(series_idx).m_spec.m_visible = visible;
    if (series_idx < m_legend_entries.size()) {
        m_legend_entries.at(series_idx).m_visible = visible;
    }
    return {};
}

void ChartScatter::ClearSeries() noexcept {
    m_series.clear();
    m_legend_entries.clear();
}

void ChartScatter::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_series.size());

    for (std::size_t series_idx = 0U; series_idx < m_series.size(); ++series_idx) {
        const SeriesStorage &item = m_series.at(series_idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = item.m_spec.m_name,
            .m_color = resolve_scatter_color(item.m_spec, THEME, series_idx),
            .m_visible = item.m_spec.m_visible,
        });
    }
}

auto ChartScatter::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    std::optional<geometry::DataBounds> combined_bounds{};

    for (const SeriesStorage &item : m_series) {
        if (!item.m_spec.m_visible || item.m_points.empty()) {
            continue;
        }
        const auto SERIES_BOUNDS =
            geometry::DataBounds::FromPoints(std::span<const ds::DataPoint2D>{item.m_points});
        if (!SERIES_BOUNDS) {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        combined_bounds = combined_bounds.has_value() ? combined_bounds->UnionWith(*SERIES_BOUNDS)
                                                      : *SERIES_BOUNDS;
    }

    if (!combined_bounds.has_value()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    return *combined_bounds;
}

auto ChartScatter::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const std::size_t SERIES_TOTAL = m_series.size();
    if (SERIES_TOTAL == 0U) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const double TOTAL_DEPTH = ctx.m_projection.Config().m_depth_pixels;
    const double SLICE_STRIDE = TOTAL_DEPTH / static_cast<double>(SERIES_TOTAL);

    for (std::size_t rev_idx = 0U; rev_idx < SERIES_TOTAL; ++rev_idx) {
        const std::size_t SERIES_IDX = (SERIES_TOTAL - 1U) - rev_idx;
        const SeriesStorage &item = m_series.at(SERIES_IDX);
        if (!item.m_spec.m_visible || item.m_points.empty()) {
            continue;
        }

        const auto RENDER_POINTS =
            resolve_scatter_points(std::span<const ds::DataPoint2D>{item.m_points},
                                   item.m_spec,
                                   m_decimation_scratch);
        if (!RENDER_POINTS) {
            return std::unexpected(RENDER_POINTS.error());
        }

        m_screen_scratch.resize(RENDER_POINTS->size());
        const auto PROJ_RES = ctx.m_primary_transform.ProjectBatch(*RENDER_POINTS,
                                                                   std::span<geometry::ScreenPoint>{
                                                                       m_screen_scratch});
        if (!PROJ_RES) {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }

        const render::ColorRgba COLOR = resolve_scatter_color(item.m_spec, ctx.m_theme, SERIES_IDX);
        const double Z_OFFSET = ctx.m_projection.Is3D()
                                    ? ((static_cast<double>(SERIES_IDX) + 0.5) * SLICE_STRIDE)
                                    : 0.0;

        if (const auto MARKER_RES =
                render_scatter_markers(std::span<const geometry::ScreenPoint>{m_screen_scratch},
                                       item.m_spec,
                                       ctx,
                                       COLOR,
                                       Z_OFFSET,
                                       frame);
            !MARKER_RES) {
            return std::unexpected(MARKER_RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
