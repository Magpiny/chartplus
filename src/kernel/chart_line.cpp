// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/line_chart.cpp
// Purpose:     Implementation of 2D & 3D Line and Area chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-23
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_line.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

[[nodiscard]] render::ColorRgba resolve_series_color(const LineSeriesSpec &spec,
                                                     const ChartTheme &theme,
                                                     std::size_t series_idx) noexcept {
    return spec.m_custom_color.value_or(theme.SeriesColor(series_idx));
}

[[nodiscard]] render::StrokeStyle resolve_series_stroke(const LineSeriesSpec &spec,
                                                        const ChartTheme &theme,
                                                        render::ColorRgba color) noexcept {
    const double WIDTH = (spec.m_line_width > 0.0) ? spec.m_line_width : theme.m_series_line_width;
    return render::StrokeStyle{
        .m_color = color,
        .m_width = WIDTH,
        .m_dash = spec.m_dash_style,
    };
}

[[nodiscard]] auto decimate_for_render(std::span<const ds::DataPoint2D> raw_points,
                                       const LineSeriesSpec &spec,
                                       std::vector<ds::DataPoint2D> &scratch)
    -> std::expected<std::span<const ds::DataPoint2D>, ChartError> {
    if (spec.m_decimation == DecimationAlgorithm::NONE ||
        raw_points.size() <= spec.m_max_render_points || spec.m_max_render_points < 3U) {
        return raw_points;
    }

    if (spec.m_decimation == DecimationAlgorithm::MIN_MAX) {
        const std::size_t BUCKETS = std::max<std::size_t>(spec.m_max_render_points / 2U, 1U);
        scratch.resize(BUCKETS * 2U);
        const auto WRITTEN =
            Decimator::DecimateMinMax(raw_points, std::span<ds::DataPoint2D>{scratch}, BUCKETS);
        if (!WRITTEN) {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        return std::span<const ds::DataPoint2D>{scratch}.first(*WRITTEN);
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

[[nodiscard]] auto emit_2d_area_fill(std::span<const geometry::ScreenPoint> screen_points,
                                     const ChartFrameContext &ctx,
                                     render::ColorRgba series_color,
                                     std::vector<geometry::ScreenPoint> &poly_scratch,
                                     render::FrameList &frame) -> std::expected<void, ChartError> {
    if (screen_points.size() < 2U) {
        return {};
    }

    const double CLAMPED_ZERO_Y =
        std::clamp(0.0, ctx.m_primary_bounds.MinY(), ctx.m_primary_bounds.MaxY());
    const auto BASELINE_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = ctx.m_primary_bounds.MinX(),
        .m_y = CLAMPED_ZERO_Y,
    });
    if (!BASELINE_PT) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const double BASE_Y = BASELINE_PT->m_y_coord;
    poly_scratch.clear();
    poly_scratch.reserve(screen_points.size() + 2U);
    poly_scratch.push_back(geometry::ScreenPoint{
        .m_x_coord = screen_points.front().m_x_coord,
        .m_y_coord = BASE_Y,
    });
    poly_scratch.insert(poly_scratch.end(), screen_points.begin(), screen_points.end());
    poly_scratch.push_back(geometry::ScreenPoint{
        .m_x_coord = screen_points.back().m_x_coord,
        .m_y_coord = BASE_Y,
    });

    const render::FillStyle AREA_FILL{
        .m_color = render::ColorRgba::Rgba(series_color.m_red,
                                           series_color.m_green,
                                           series_color.m_blue,
                                           ctx.m_theme.m_area_fill_alpha),
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle NO_STROKE{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_width = 0.0,
        .m_dash = render::LineDashStyle::SOLID,
    };

    if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{poly_scratch},
                           AREA_FILL,
                           NO_STROKE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto render_2d_series(std::span<const geometry::ScreenPoint> screen_points,
                                    const LineSeriesSpec &spec,
                                    const ChartFrameContext &ctx,
                                    render::ColorRgba series_color,
                                    std::vector<geometry::ScreenPoint> &poly_scratch,
                                    render::FrameList &frame) -> std::expected<void, ChartError> {
    if (screen_points.size() < 2U) {
        return {};
    }

    if (spec.m_mode == LineSeriesMode::AREA_FILLED) {
        if (const auto AREA_RES =
                emit_2d_area_fill(screen_points, ctx, series_color, poly_scratch, frame);
            !AREA_RES) {
            return std::unexpected(AREA_RES.error());
        }
    }

    const render::StrokeStyle LINE_STROKE = resolve_series_stroke(spec, ctx.m_theme, series_color);
    if (!frame.PushPolyline(screen_points, LINE_STROKE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    constexpr std::size_t MAX_MARKER_COUNT = 250U;
    if (spec.m_show_markers && screen_points.size() <= MAX_MARKER_COUNT) {
        const render::FillStyle MARKER_FILL{
            .m_color = series_color,
            .m_mode = render::FillMode::SOLID,
        };
        const render::StrokeStyle MARKER_RIM{
            .m_color = ctx.m_theme.m_plot_background_color,
            .m_width = 1.25,
            .m_dash = render::LineDashStyle::SOLID,
        };
        for (const geometry::ScreenPoint &vertex : screen_points) {
            if (!frame.PushCircle(vertex, ctx.m_theme.m_marker_radius, MARKER_FILL, MARKER_RIM)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }
    return {};
}

[[nodiscard]] auto render_3d_series(std::span<const geometry::ScreenPoint> screen_points,
                                    const LineSeriesSpec &spec,
                                    const ChartFrameContext &ctx,
                                    render::ColorRgba series_color,
                                    double z_start,
                                    double z_depth,
                                    render::FrameList &frame) -> std::expected<void, ChartError> {
    if (screen_points.size() < 2U) {
        return {};
    }

    const render::StrokeStyle EDGE_STROKE{
        .m_color = ChartTheme::AdjustBrightness(series_color, 1.25),
        .m_width = 1.0,
        .m_dash = render::LineDashStyle::SOLID,
    };

    for (const auto &[start_pt, end_pt] : screen_points | std::views::adjacent<2>) {
        const Ribbon3DQuad RIBBON =
            ctx.m_projection.BuildRibbonQuad(start_pt, end_pt, z_start, z_depth, series_color);
        const render::FillStyle RIBBON_FILL{
            .m_color = RIBBON.m_surface_color,
            .m_mode = render::FillMode::SOLID,
        };
        if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{RIBBON.m_quad},
                               RIBBON_FILL,
                               EDGE_STROKE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (spec.m_mode == LineSeriesMode::AREA_FILLED) {
        const double CLAMPED_ZERO_Y =
            std::clamp(0.0, ctx.m_primary_bounds.MinY(), ctx.m_primary_bounds.MaxY());
        const auto BASELINE_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = ctx.m_primary_bounds.MinX(),
            .m_y = CLAMPED_ZERO_Y,
        });
        if (!BASELINE_PT) {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        const double BASE_Y = BASELINE_PT->m_y_coord;
        const render::FillStyle CURTAIN_FILL{
            .m_color = render::ColorRgba::Rgba(series_color.m_red,
                                               series_color.m_green,
                                               series_color.m_blue,
                                               ctx.m_theme.m_area_fill_alpha),
            .m_mode = render::FillMode::SOLID,
        };
        const render::StrokeStyle NO_STROKE{
            .m_color = render::ColorRgba::TRANSPARENT,
            .m_width = 0.0,
            .m_dash = render::LineDashStyle::SOLID,
        };

        for (const auto &[start_pt, end_pt] : screen_points | std::views::adjacent<2>) {
            const geometry::ScreenPoint F_0 = ctx.m_projection.ProjectPoint(start_pt, z_start);
            const geometry::ScreenPoint F_1 = ctx.m_projection.ProjectPoint(end_pt, z_start);
            const geometry::ScreenPoint B_1 = ctx.m_projection.ProjectPoint(
                geometry::ScreenPoint{
                    .m_x_coord = end_pt.m_x_coord,
                    .m_y_coord = BASE_Y,
                },
                z_start);
            const geometry::ScreenPoint B_0 = ctx.m_projection.ProjectPoint(
                geometry::ScreenPoint{
                    .m_x_coord = start_pt.m_x_coord,
                    .m_y_coord = BASE_Y,
                },
                z_start);
            const std::array<geometry::ScreenPoint, 4> CURTAIN_QUAD{
                F_0,
                F_1,
                B_1,
                B_0,
            };
            if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{CURTAIN_QUAD},
                                   CURTAIN_FILL,
                                   NO_STROKE)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    return {};
}

}  // namespace

ChartLine::ChartLine(ChartConfig config) noexcept : IChartBase(std::move(config)) {}

auto ChartLine::AddSeries(LineSeriesSpec spec, std::span<const ds::DataPoint2D> points)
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

auto ChartLine::UpdateSeriesData(std::size_t series_idx, std::span<const ds::DataPoint2D> points)
    -> std::expected<void, ChartError> {
    if (series_idx >= m_series.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (!std::ranges::all_of(points, &ds::DataPoint2D::IsFinite)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    std::vector<ds::DataPoint2D> &target_vec = m_series.at(series_idx).m_points;
    target_vec.assign(points.begin(), points.end());
    return {};
}

auto ChartLine::SetSeriesVisible(std::size_t series_idx, bool visible) noexcept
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

void ChartLine::ClearSeries() noexcept {
    m_series.clear();
    m_legend_entries.clear();
}

void ChartLine::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_series.size());

    for (std::size_t series_idx = 0U; series_idx < m_series.size(); ++series_idx) {
        const SeriesStorage &item = m_series.at(series_idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = item.m_spec.m_name,
            .m_color = resolve_series_color(item.m_spec, THEME, series_idx),
            .m_visible = item.m_spec.m_visible,
        });
    }
}

auto ChartLine::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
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

auto ChartLine::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const std::size_t SERIES_TOTAL = m_series.size();
    if (SERIES_TOTAL == 0U) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const double TOTAL_DEPTH = ctx.m_projection.Config().m_depth_pixels;
    const double SLICE_STRIDE = TOTAL_DEPTH / static_cast<double>(SERIES_TOTAL);
    const double RIBBON_THICKNESS = SLICE_STRIDE * 0.72;

    std::vector<geometry::ScreenPoint> area_poly_scratch{};

    // Render back-to-front (highest index deepest in Z) so 3D painter's order is exact
    for (std::size_t rev_idx = 0U; rev_idx < SERIES_TOTAL; ++rev_idx) {
        const std::size_t SERIES_IDX = (SERIES_TOTAL - 1U) - rev_idx;
        const SeriesStorage &item = m_series.at(SERIES_IDX);
        if (!item.m_spec.m_visible || item.m_points.size() < 2U) {
            continue;
        }

        const auto RENDER_POINTS =
            decimate_for_render(std::span<const ds::DataPoint2D>{item.m_points},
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

        const render::ColorRgba COLOR = resolve_series_color(item.m_spec, ctx.m_theme, SERIES_IDX);
        const std::span<const geometry::ScreenPoint> SCREEN_SPAN{m_screen_scratch};

        if (ctx.m_projection.Is3D()) {
            const double Z_START = static_cast<double>(SERIES_IDX) * SLICE_STRIDE;
            if (const auto RES_3D = render_3d_series(
                    SCREEN_SPAN, item.m_spec, ctx, COLOR, Z_START, RIBBON_THICKNESS, frame);
                !RES_3D) {
                return std::unexpected(RES_3D.error());
            }
        } else {
            if (const auto RES_2D = render_2d_series(
                    SCREEN_SPAN, item.m_spec, ctx, COLOR, area_poly_scratch, frame);
                !RES_2D) {
                return std::unexpected(RES_2D.error());
            }
        }
    }

    return {};
}

std::optional<LineHitResult> ChartLine::FindNearestPoint(const geometry::Viewport &base_viewport,
                                                         const geometry::ScreenPoint &cursor_pos,
                                                         double max_radius_px) const {
    if (!cursor_pos.IsFinite() || max_radius_px <= 0.0) {
        return std::nullopt;
    }

    const auto RAW_BOUNDS = ComputePrimaryBounds();
    if (!RAW_BOUNDS) {
        return std::nullopt;
    }
    const auto NICE_BOUNDS = AxisScale::ComputeNiceBounds(*RAW_BOUNDS,
                                                          GetConfig().m_x_axis_config,
                                                          GetConfig().m_y_axis_config);
    if (!NICE_BOUNDS) {
        return std::nullopt;
    }

    const auto XFORM =
        geometry::CoordinateTransform::Create(base_viewport,
                                              *NICE_BOUNDS,
                                              GetConfig().m_x_axis_config.m_scale_type,
                                              GetConfig().m_y_axis_config.m_scale_type);
    if (!XFORM) {
        return std::nullopt;
    }

    double best_dist_sq = max_radius_px * max_radius_px;
    std::optional<LineHitResult> best_hit{};

    for (std::size_t series_idx = 0U; series_idx < m_series.size(); ++series_idx) {
        const SeriesStorage &item = m_series.at(series_idx);
        if (!item.m_spec.m_visible) {
            continue;
        }
        for (std::size_t sample_idx = 0U; sample_idx < item.m_points.size(); ++sample_idx) {
            const ds::DataPoint2D &sample = item.m_points.at(sample_idx);
            const auto SCREEN_PT = XFORM->DataToScreen(sample);
            if (!SCREEN_PT) {
                continue;
            }
            const double D_X = SCREEN_PT->m_x_coord - cursor_pos.m_x_coord;
            const double D_Y = SCREEN_PT->m_y_coord - cursor_pos.m_y_coord;
            const double DIST_SQ = (D_X * D_X) + (D_Y * D_Y);
            if (DIST_SQ <= best_dist_sq) {
                best_dist_sq = DIST_SQ;
                best_hit = LineHitResult{
                    .m_series_idx = series_idx,
                    .m_sample_idx = sample_idx,
                    .m_data_point = sample,
                    .m_screen_point = *SCREEN_PT,
                    .m_distance_sq = DIST_SQ,
                };
            }
        }
    }

    return best_hit;
}

}  // namespace chartplus::kernel
