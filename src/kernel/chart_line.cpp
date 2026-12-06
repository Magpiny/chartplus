// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_line.cpp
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
#include <cstdint>
#include <iterator>
#include <ranges>
#include <span>
#include <utility>
#include <vector>

namespace chartplus::kernel {

namespace {

constexpr double LINE_BOUNDS_PAD_RATIO = 0.05;
constexpr double MARKER_RADIUS_PX = 3.2;
constexpr double MARKER_BORDER_WIDTH = 1.2;
constexpr std::uint8_t AREA_FILL_ALPHA_2D = 56U;
constexpr std::uint8_t AREA_FILL_ALPHA_3D = 120U;
constexpr double LINE_3D_RIBBON_DEPTH_RATIO = 0.25;
constexpr std::size_t MIN_COMPACTION_SLACK = 64U;
constexpr std::size_t MAX_COMPACTION_SLACK = 16384U;

[[nodiscard]] std::size_t compute_compaction_slack(std::size_t max_retained) noexcept {
    return std::clamp(max_retained / 2U, MIN_COMPACTION_SLACK, MAX_COMPACTION_SLACK);
}

[[nodiscard]] bool is_monotonic_non_decreasing_x(std::span<const ds::DataPoint2D> points) noexcept {
    if (points.size() < 2U) {
        return true;
    }
    return std::ranges::all_of(std::views::zip(points, points.subspan(1U)),
                               [](const auto &pair_pts) noexcept {
                                   const auto &[prev_pt, next_pt] = pair_pts;
                                   return next_pt.m_x >= prev_pt.m_x;
                               });
}

[[nodiscard]] bool validate_series_points(std::span<const ds::DataPoint2D> points) noexcept {
    return std::ranges::all_of(points, &ds::DataPoint2D::IsFinite);
}

[[nodiscard]] render::ColorRgba resolve_series_color(const LineSeriesSpec &spec,
                                                     const ChartTheme &theme,
                                                     std::size_t series_idx) noexcept {
    if (spec.m_custom_color.has_value()) {
        return *spec.m_custom_color;
    }
    return theme.SeriesColor(series_idx);
}

[[nodiscard]] double resolve_series_width(const LineSeriesSpec &spec,
                                          const ChartTheme &theme) noexcept {
    return (spec.m_line_width > 0.0) ? spec.m_line_width : theme.m_series_line_width;
}

[[nodiscard]] auto compute_static_series_bounds(
    std::span<const std::span<const ds::DataPoint2D>> visible_series, double y_pad_ratio) noexcept
    -> std::expected<geometry::DataBounds, geometry::GeometryError> {
    if (visible_series.empty()) [[unlikely]] {
        return std::unexpected(geometry::GeometryError::EMPTY_DATA_RANGE);
    }

    const auto FIRST_BOUNDS = geometry::DataBounds::FromPoints(visible_series.front());
    if (!FIRST_BOUNDS) [[unlikely]] {
        return std::unexpected(FIRST_BOUNDS.error());
    }

    geometry::DataBounds combined = *FIRST_BOUNDS;
    for (const std::span<const ds::DataPoint2D> SERIES_SPAN : visible_series.subspan(1U)) {
        const auto SERIES_BOUNDS = geometry::DataBounds::FromPoints(SERIES_SPAN);
        if (!SERIES_BOUNDS) [[unlikely]] {
            return std::unexpected(SERIES_BOUNDS.error());
        }
        combined = combined.UnionWith(*SERIES_BOUNDS);
    }

    const double Y_PAD = combined.SpanY() * std::max(0.0, y_pad_ratio);
    return geometry::DataBounds::Create(combined.MinX(),
                                        combined.MaxX(),
                                        combined.MinY() - Y_PAD,
                                        combined.MaxY() + Y_PAD);
}

/// @brief Slices a sorted point buffer down to the visible X window plus 1-sample
///        padding on each side so lines and area fills connect cleanly at plot edges.
[[nodiscard]] std::span<const ds::DataPoint2D> slice_visible_x_window(
    std::span<const ds::DataPoint2D> points, const geometry::DataBounds &bounds) noexcept {
    constexpr std::size_t MIN_POINTS = 2U;
    if (points.size() <= MIN_POINTS) {
        return points;
    }

    const double MIN_X = bounds.MinX();
    const double MAX_X = bounds.MaxX();

    auto begin_it =
        std::ranges::lower_bound(points, MIN_X, std::ranges::less{}, &ds::DataPoint2D::m_x);
    if (begin_it != points.begin()) {
        std::ranges::advance(begin_it, -1);
    }

    auto end_it = std::ranges::upper_bound(
        begin_it, points.end(), MAX_X, std::ranges::less{}, &ds::DataPoint2D::m_x);
    if (end_it != points.end()) {
        std::ranges::advance(end_it, 1);
    }

    const auto START_IDX =
        static_cast<std::size_t>(std::ranges::distance(points.begin(), begin_it));
    const auto COUNT = static_cast<std::size_t>(std::ranges::distance(begin_it, end_it));
    if (COUNT < MIN_POINTS) {
        return points;
    }
    return points.subspan(START_IDX, COUNT);
}

[[nodiscard]] std::span<const ds::DataPoint2D> decimate_for_render(
    std::span<const ds::DataPoint2D> source,
    const LineSeriesSpec &spec,
    std::vector<ds::DataPoint2D> &scratch) {
    if ((spec.m_decimation == DecimationAlgorithm::NONE) ||
        (source.size() <= spec.m_max_render_points) || (spec.m_max_render_points < 3U)) {
        return source;
    }

    scratch.resize(spec.m_max_render_points);
    const std::span<ds::DataPoint2D> DEST{scratch};

    if (spec.m_decimation == DecimationAlgorithm::MIN_MAX) {
        const std::size_t BUCKET_COUNT = std::max<std::size_t>(1U, spec.m_max_render_points / 2U);
        const auto DECIM_RES = Decimator::DecimateMinMax(source, DEST, BUCKET_COUNT);
        if (!DECIM_RES) [[unlikely]] {
            return source;
        }
        return std::span<const ds::DataPoint2D>{scratch.data(), *DECIM_RES};
    }

    const auto DECIM_RES = Decimator::DecimateLttb(source, DEST, spec.m_max_render_points);
    if (!DECIM_RES) [[unlikely]] {
        return source;
    }
    return std::span<const ds::DataPoint2D>{scratch.data(), *DECIM_RES};
}

[[nodiscard]] auto project_points_to_screen(std::span<const ds::DataPoint2D> data_points,
                                            const geometry::CoordinateTransform &transform,
                                            std::vector<geometry::ScreenPoint> &screen_scratch)
    -> std::expected<void, ChartError> {
    screen_scratch.reserve(data_points.size() + 2U);
    screen_scratch.resize(data_points.size());

    const auto BATCH_RES =
        transform.ProjectBatch(data_points, std::span<geometry::ScreenPoint>{screen_scratch});
    if (!BATCH_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return {};
}

[[nodiscard]] double compute_area_baseline_y(const ChartFrameContext &ctx) noexcept {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    if ((ctx.m_primary_bounds.MinY() <= 0.0) && (ctx.m_primary_bounds.MaxY() >= 0.0)) {
        const double MID_X = 0.5 * (ctx.m_primary_bounds.MinX() + ctx.m_primary_bounds.MaxX());
        const auto ZERO_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = MID_X,
            .m_y = 0.0,
        });
        if (ZERO_PT.has_value()) {
            return std::clamp(ZERO_PT->m_y_coord, PLOT_RECT.m_top, PLOT_RECT.Bottom());
        }
    }
    return PLOT_RECT.Bottom();
}

[[nodiscard]] auto emit_area_2d(std::vector<geometry::ScreenPoint> &screen_scratch,
                                double baseline_y,
                                render::ColorRgba color,
                                render::FrameList &frame) -> std::expected<void, ChartError> {
    if (screen_scratch.size() < 2U) {
        return {};
    }

    const std::size_t ORIG_SIZE = screen_scratch.size();
    const double FIRST_X = screen_scratch.front().m_x_coord;
    const double LAST_X = screen_scratch.back().m_x_coord;
    screen_scratch.push_back(geometry::ScreenPoint{
        .m_x_coord = LAST_X,
        .m_y_coord = baseline_y,
    });
    screen_scratch.push_back(geometry::ScreenPoint{
        .m_x_coord = FIRST_X,
        .m_y_coord = baseline_y,
    });

    const render::FillStyle AREA_FILL{
        .m_color =
            render::ColorRgba::Rgba(color.m_red, color.m_green, color.m_blue, AREA_FILL_ALPHA_2D),
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle NO_STROKE{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_width = 0.0,
        .m_dash = render::LineDashStyle::SOLID,
    };
    const auto RES = frame.PushPolygon(std::span<const geometry::ScreenPoint>{screen_scratch},
                                       AREA_FILL,
                                       NO_STROKE);
    screen_scratch.resize(ORIG_SIZE);
    if (!RES) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto emit_area_3d(std::span<const geometry::ScreenPoint> screen_pts,
                                double baseline_y,
                                double z_depth,
                                render::ColorRgba color,
                                const ChartFrameContext &ctx,
                                render::FrameList &frame) -> std::expected<void, ChartError> {
    const render::FillStyle AREA_FILL{
        .m_color =
            render::ColorRgba::Rgba(color.m_red, color.m_green, color.m_blue, AREA_FILL_ALPHA_3D),
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle EDGE_STROKE{
        .m_color = ChartTheme::AdjustBrightness(color, 1.15),
        .m_width = 0.8,
        .m_dash = render::LineDashStyle::SOLID,
    };

    if (screen_pts.size() < 2U) {
        return {};
    }
    for (const auto &[start_pt, end_pt] : std::views::zip(screen_pts, screen_pts.subspan(1U))) {
        const geometry::ScreenPoint TOP_LEFT = ctx.m_projection.ProjectPoint(start_pt, z_depth);
        const geometry::ScreenPoint TOP_RIGHT = ctx.m_projection.ProjectPoint(end_pt, z_depth);
        const geometry::ScreenPoint BOT_RIGHT = ctx.m_projection.ProjectPoint(
            geometry::ScreenPoint{
                .m_x_coord = end_pt.m_x_coord,
                .m_y_coord = baseline_y,
            },
            z_depth);
        const geometry::ScreenPoint BOT_LEFT = ctx.m_projection.ProjectPoint(
            geometry::ScreenPoint{
                .m_x_coord = start_pt.m_x_coord,
                .m_y_coord = baseline_y,
            },
            z_depth);

        const std::array<geometry::ScreenPoint, 4U> QUAD{
            TOP_LEFT,
            TOP_RIGHT,
            BOT_RIGHT,
            BOT_LEFT,
        };
        if (const auto RES = frame.PushPolygon(std::span<const geometry::ScreenPoint>{QUAD},
                                               AREA_FILL,
                                               EDGE_STROKE);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

[[nodiscard]] auto emit_line_3d_ribbon(std::span<const geometry::ScreenPoint> screen_pts,
                                       double z_start,
                                       double ribbon_depth,
                                       render::ColorRgba color,
                                       const ChartFrameContext &ctx,
                                       render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const render::StrokeStyle EDGE_STROKE{
        .m_color = ChartTheme::AdjustBrightness(color, 1.25),
        .m_width = 1.0,
        .m_dash = render::LineDashStyle::SOLID,
    };

    if (screen_pts.size() < 2U) {
        return {};
    }
    for (const auto &[start_pt, end_pt] : std::views::zip(screen_pts, screen_pts.subspan(1U))) {
        const Ribbon3DQuad RIBBON =
            ctx.m_projection.BuildRibbonQuad(start_pt, end_pt, z_start, ribbon_depth, color);
        const render::FillStyle RIBBON_FILL{
            .m_color = RIBBON.m_surface_color,
            .m_mode = render::FillMode::SOLID,
        };
        if (const auto RES = frame.PushPolygon(
                std::span<const geometry::ScreenPoint>{RIBBON.m_quad}, RIBBON_FILL, EDGE_STROKE);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

[[nodiscard]] auto emit_series_markers(std::span<const geometry::ScreenPoint> screen_pts,
                                       double z_depth,
                                       render::ColorRgba color,
                                       const ChartFrameContext &ctx,
                                       render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const render::FillStyle MARKER_FILL{
        .m_color = ctx.m_theme.m_plot_background_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle MARKER_STROKE{
        .m_color = color,
        .m_width = MARKER_BORDER_WIDTH,
        .m_dash = render::LineDashStyle::SOLID,
    };

    for (const geometry::ScreenPoint &screen_pt : screen_pts) {
        const geometry::ScreenPoint RENDER_PT =
            ctx.m_projection.Is3D() ? ctx.m_projection.ProjectPoint(screen_pt, z_depth) : screen_pt;
        if (const auto RES =
                frame.PushCircle(RENDER_PT, MARKER_RADIUS_PX, MARKER_FILL, MARKER_STROKE);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

[[nodiscard]] auto emit_series_stroke_and_markers(
    std::span<const geometry::ScreenPoint> screen_span,
    const LineSeriesSpec &spec,
    render::ColorRgba series_color,
    double line_width,
    double z_start,
    double ribbon_depth,
    const ChartFrameContext &ctx,
    render::FrameList &frame) -> std::expected<void, ChartError> {
    if (screen_span.size() >= 2U) {
        if (ctx.m_projection.Is3D()) {
            if (const auto RIBBON_RES = emit_line_3d_ribbon(
                    screen_span, z_start, ribbon_depth, series_color, ctx, frame);
                !RIBBON_RES) [[unlikely]] {
                return std::unexpected(RIBBON_RES.error());
            }
        } else {
            const render::StrokeStyle LINE_STROKE{
                .m_color = series_color,
                .m_width = line_width,
                .m_dash = spec.m_dash_style,
            };
            if (const auto POLY_RES = frame.PushPolyline(screen_span, LINE_STROKE); !POLY_RES)
                [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    if (spec.m_show_markers) {
        if (const auto MARKER_RES =
                emit_series_markers(screen_span, z_start, series_color, ctx, frame);
            !MARKER_RES) [[unlikely]] {
            return std::unexpected(MARKER_RES.error());
        }
    }
    return {};
}

[[nodiscard]] std::optional<geometry::CoordinateTransform> resolve_hit_test_transform(
    const geometry::Viewport &base_viewport,
    const ChartConfig &cfg,
    std::span<const LegendEntry> legend_entries,
    const geometry::DataBounds &raw_bounds,
    bool is_live_sliding,
    const LiveStreamBoundsTracker &live_tracker,
    std::size_t active_samples) {
    const ChartTheme THEME =
        ChartTheme::FromPreset(cfg.m_theme_preset)
            .ScaledForViewport(base_viewport.TotalWidth(), base_viewport.TotalHeight());
    const LegendLayout LEGEND =
        ChartBase::ComputeLegendLayout(base_viewport, cfg, THEME, legend_entries);

    constexpr double PT_TO_DIP = 96.0 / 72.0;
    const double TITLE_LINE_H = THEME.m_axis_title_font_pt * PT_TO_DIP * 1.25;
    geometry::Margins margins = base_viewport.GetMargins();
    margins.m_top = std::max(margins.m_top, LEGEND.m_reserved_top_px);
    if (!cfg.m_y_axis_title.empty()) {
        margins.m_left += TITLE_LINE_H + 6.0;
    }
    if (!cfg.m_x_axis_title.empty()) {
        margins.m_bottom += TITLE_LINE_H + 6.0;
    }
    if (cfg.m_has_secondary_y_axis) {
        margins.m_right = std::max(margins.m_right, 54.0);
        if (!cfg.m_secondary_y_axis_title.empty()) {
            margins.m_right += TITLE_LINE_H + 6.0;
        }
    }
    const Projection3D PROJECTION{cfg.m_projection_3d};
    if (PROJECTION.Is3D()) {
        const geometry::ScreenPoint DEPTH_SHIFT = PROJECTION.TotalDepthShift();
        margins.m_right += std::max(0.0, DEPTH_SHIFT.m_x_coord);
        margins.m_top += std::max(0.0, DEPTH_SHIFT.m_y_coord);
    }

    const auto EFF_VP = geometry::Viewport::Create(base_viewport.TotalWidth(),
                                                   base_viewport.TotalHeight(),
                                                   margins);
    if (!EFF_VP) {
        return std::nullopt;
    }

    AxisScaleConfig x_cfg = cfg.m_x_axis_config;
    AxisScaleConfig y_cfg = cfg.m_y_axis_config;
    if (is_live_sliding) {
        const AdaptiveGridMetrics METRICS =
            live_tracker.ComputeAdaptiveMetrics(active_samples,
                                                raw_bounds.SpanY(),
                                                THEME.m_axis_label_font_pt,
                                                x_cfg.m_target_tick_count,
                                                y_cfg.m_target_tick_count);
        x_cfg.m_target_tick_count = METRICS.m_x_target_ticks;
        x_cfg.m_snap_bounds_to_ticks = false;
        y_cfg.m_target_tick_count = METRICS.m_y_target_ticks;
    }

    const auto SNAPPED_BOUNDS = AxisScale::ComputeNiceBounds(raw_bounds, x_cfg, y_cfg);
    if (!SNAPPED_BOUNDS) {
        return std::nullopt;
    }

    const auto TRANSFORM = geometry::CoordinateTransform::Create(*EFF_VP,
                                                                 *SNAPPED_BOUNDS,
                                                                 x_cfg.m_scale_type,
                                                                 y_cfg.m_scale_type);
    if (!TRANSFORM) {
        return std::nullopt;
    }
    return *TRANSFORM;
}

}  // namespace

ChartLine::ChartLine(ChartConfig config) noexcept
    : IChartBase(std::move(config)), m_live_tracker(GetConfig().m_live_stream_config) {}

void ChartLine::SetConfig(ChartConfig config) noexcept {
    m_live_tracker.SetConfig(config.m_live_stream_config);
    IChartBase::SetConfig(std::move(config));
}

auto ChartLine::AddSeries(LineSeriesSpec spec, std::span<const ds::DataPoint2D> points)
    -> std::expected<std::size_t, ChartError> {
    if (!validate_series_points(points)) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    std::span<const ds::DataPoint2D> retained_view = points;
    if ((spec.m_max_retained_samples > 0U) &&
        (retained_view.size() > spec.m_max_retained_samples)) {
        retained_view = retained_view.last(spec.m_max_retained_samples);
    }

    std::vector<ds::DataPoint2D> copied_points(retained_view.begin(), retained_view.end());
    const bool IS_SORTED = is_monotonic_non_decreasing_x(retained_view);

    if (spec.m_visible) {
        m_live_tracker.ObserveSamples(retained_view);
    }

    const std::size_t NEW_INDEX = m_series.size();
    m_series.push_back(SeriesStorage{
        .m_spec = std::move(spec),
        .m_points = std::move(copied_points),
        .m_start_offset = 0U,
        .m_is_x_sorted = IS_SORTED,
    });
    RebuildLegendEntries();
    return NEW_INDEX;
}

auto ChartLine::UpdateSeriesData(std::size_t series_idx, std::span<const ds::DataPoint2D> points)
    -> std::expected<void, ChartError> {
    if (series_idx >= m_series.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (!validate_series_points(points)) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    SeriesStorage &storage = m_series.at(series_idx);
    const std::size_t MAX_RETAINED = storage.m_spec.m_max_retained_samples;
    std::span<const ds::DataPoint2D> retained_view = points;
    if ((MAX_RETAINED > 0U) && (retained_view.size() > MAX_RETAINED)) {
        retained_view = retained_view.last(MAX_RETAINED);
    }

    storage.m_points.assign(retained_view.begin(), retained_view.end());
    storage.m_start_offset = 0U;
    storage.m_is_x_sorted = is_monotonic_non_decreasing_x(retained_view);

    if (storage.m_spec.m_visible) {
        m_live_tracker.ObserveSamples(retained_view);
    }
    return {};
}

auto ChartLine::PushLiveSample(std::size_t series_idx, const ds::DataPoint2D &point)
    -> std::expected<void, ChartError> {
    const std::array<ds::DataPoint2D, 1U> SINGLE{
        point,
    };
    return PushLiveSamples(series_idx, std::span<const ds::DataPoint2D>{SINGLE});
}

auto ChartLine::PushLiveSamples(std::size_t series_idx, std::span<const ds::DataPoint2D> points)
    -> std::expected<void, ChartError> {
    if (series_idx >= m_series.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (points.empty()) {
        return {};
    }
    if (!validate_series_points(points)) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    SeriesStorage &storage = m_series.at(series_idx);
    if (storage.m_spec.m_visible) {
        m_live_tracker.ObserveSamples(points);
    }

    const std::size_t MAX_RETAINED = storage.m_spec.m_max_retained_samples;
    if ((MAX_RETAINED > 0U) && (points.size() >= MAX_RETAINED)) {
        const std::span<const ds::DataPoint2D> TAIL_VIEW = points.last(MAX_RETAINED);
        storage.m_points.assign(TAIL_VIEW.begin(), TAIL_VIEW.end());
        storage.m_start_offset = 0U;
        storage.m_is_x_sorted = is_monotonic_non_decreasing_x(TAIL_VIEW);
        return {};
    }

    const std::span<const ds::DataPoint2D> PREV_ACTIVE = storage.ActiveSpan();
    const bool BATCH_SORTED = is_monotonic_non_decreasing_x(points);
    const bool CONNECTS_SORTED =
        PREV_ACTIVE.empty() || (points.front().m_x >= PREV_ACTIVE.back().m_x);

    if (MAX_RETAINED > 0U) {
        const std::size_t SLACK = compute_compaction_slack(MAX_RETAINED);
        const std::size_t TARGET_CAP = MAX_RETAINED + SLACK;
        if (storage.m_points.capacity() < TARGET_CAP &&
            (PREV_ACTIVE.size() + points.size() > MAX_RETAINED)) {
            storage.m_points.reserve(TARGET_CAP);
        }
    }

    storage.m_points.insert(storage.m_points.end(), points.begin(), points.end());

    const std::size_t ACTIVE_NOW = storage.m_points.size() - storage.m_start_offset;
    if ((MAX_RETAINED > 0U) && (ACTIVE_NOW > MAX_RETAINED)) {
        storage.m_start_offset += (ACTIVE_NOW - MAX_RETAINED);
        const std::size_t SLACK = compute_compaction_slack(MAX_RETAINED);
        if (storage.m_start_offset >= SLACK) {
            const std::span<const ds::DataPoint2D> ACTIVE_WINDOW = storage.ActiveSpan();
            std::ranges::copy(ACTIVE_WINDOW, storage.m_points.begin());
            storage.m_points.resize(ACTIVE_WINDOW.size());
            storage.m_start_offset = 0U;
        }
        if (storage.m_is_x_sorted && BATCH_SORTED && CONNECTS_SORTED) {
            storage.m_is_x_sorted = true;
        } else {
            storage.m_is_x_sorted = is_monotonic_non_decreasing_x(storage.ActiveSpan());
        }
    } else {
        storage.m_is_x_sorted = storage.m_is_x_sorted && BATCH_SORTED && CONNECTS_SORTED;
    }

    return {};
}

auto ChartLine::SetSeriesVisible(std::size_t series_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    if (series_idx >= m_series.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_series.at(series_idx).m_spec.m_visible = visible;
    m_legend_entries.at(series_idx).m_visible = visible;
    return {};
}

void ChartLine::ClearSeries() noexcept {
    m_series.clear();
    m_legend_entries.clear();
    m_live_tracker.ResetSessionYBounds();
}

std::size_t ChartLine::ActiveSampleCount() const noexcept {
    std::size_t max_count = 0U;
    for (const SeriesStorage &storage : m_series) {
        if (storage.m_spec.m_visible) {
            max_count = std::max(max_count, storage.ActiveSpan().size());
        }
    }
    return max_count;
}

auto ChartLine::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    m_visible_spans_scratch.clear();
    for (const SeriesStorage &storage : m_series) {
        const std::span<const ds::DataPoint2D> ACTIVE_PTS = storage.ActiveSpan();
        if (storage.m_spec.m_visible && !ACTIVE_PTS.empty()) {
            m_visible_spans_scratch.push_back(ACTIVE_PTS);
        }
    }

    if (m_visible_spans_scratch.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const std::span<const std::span<const ds::DataPoint2D>> SPANS{m_visible_spans_scratch};
    const auto BOUNDS_RES = IsLiveSlidingMode()
                                ? m_live_tracker.ComputeLiveBounds(SPANS)
                                : compute_static_series_bounds(SPANS, LINE_BOUNDS_PAD_RATIO);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

auto ChartLine::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const double BASELINE_Y = compute_area_baseline_y(ctx);
    const double TOTAL_DEPTH = ctx.m_projection.Config().m_depth_pixels;
    const double RIBBON_DEPTH = TOTAL_DEPTH * LINE_3D_RIBBON_DEPTH_RATIO;
    const double SERIES_STEP_Z =
        m_series.empty() ? 0.0 : (TOTAL_DEPTH / static_cast<double>(m_series.size()));

    for (const auto &[SERIES_IDX, storage] : std::views::zip(std::views::iota(0UZ), m_series)) {
        const std::span<const ds::DataPoint2D> ACTIVE_PTS = storage.ActiveSpan();
        if (!storage.m_spec.m_visible || ACTIVE_PTS.empty()) {
            continue;
        }

        const std::span<const ds::DataPoint2D> VISIBLE_SPAN =
            storage.m_is_x_sorted ? slice_visible_x_window(ACTIVE_PTS, ctx.m_primary_bounds)
                                  : ACTIVE_PTS;
        const std::span<const ds::DataPoint2D> RENDER_SPAN =
            decimate_for_render(VISIBLE_SPAN, storage.m_spec, m_decimation_scratch);

        if (const auto PROJ_RES =
                project_points_to_screen(RENDER_SPAN, ctx.m_primary_transform, m_screen_scratch);
            !PROJ_RES) [[unlikely]] {
            return std::unexpected(PROJ_RES.error());
        }

        const render::ColorRgba SERIES_COLOR =
            resolve_series_color(storage.m_spec, ctx.m_theme, SERIES_IDX);
        const double LINE_WIDTH = resolve_series_width(storage.m_spec, ctx.m_theme);
        const double Z_START = static_cast<double>(SERIES_IDX) * SERIES_STEP_Z;

        if (storage.m_spec.m_mode == LineSeriesMode::AREA_FILLED) {
            const auto AREA_RES =
                ctx.m_projection.Is3D()
                    ? emit_area_3d(std::span<const geometry::ScreenPoint>{m_screen_scratch},
                                   BASELINE_Y,
                                   Z_START,
                                   SERIES_COLOR,
                                   ctx,
                                   frame)
                    : emit_area_2d(m_screen_scratch, BASELINE_Y, SERIES_COLOR, frame);
            if (!AREA_RES) [[unlikely]] {
                return std::unexpected(AREA_RES.error());
            }
        }

        const std::span<const geometry::ScreenPoint> SCREEN_SPAN{m_screen_scratch};
        if (const auto STROKE_RES = emit_series_stroke_and_markers(SCREEN_SPAN,
                                                                   storage.m_spec,
                                                                   SERIES_COLOR,
                                                                   LINE_WIDTH,
                                                                   Z_START,
                                                                   RIBBON_DEPTH,
                                                                   ctx,
                                                                   frame);
            !STROKE_RES) [[unlikely]] {
            return std::unexpected(STROKE_RES.error());
        }
    }

    return {};
}

std::optional<LineHitResult> ChartLine::FindNearestPoint(const geometry::Viewport &base_viewport,
                                                         const geometry::ScreenPoint &cursor_pos,
                                                         double max_radius_px) const {
    const geometry::RectBounds BASE_PLOT = base_viewport.GetPlotRect();
    const bool VIEWPORT_OK = std::isfinite(base_viewport.TotalWidth()) &&
                             std::isfinite(base_viewport.TotalHeight()) &&
                             (BASE_PLOT.m_width >= 1.0) && (BASE_PLOT.m_height >= 1.0);
    if (!VIEWPORT_OK || !cursor_pos.IsFinite() || (max_radius_px <= 0.0)) {
        return std::nullopt;
    }

    const auto RAW_BOUNDS = ComputePrimaryBounds();
    if (!RAW_BOUNDS) {
        return std::nullopt;
    }

    const auto TRANSFORM = resolve_hit_test_transform(base_viewport,
                                                      GetConfig(),
                                                      GetLegendEntries(),
                                                      *RAW_BOUNDS,
                                                      IsLiveSlidingMode(),
                                                      m_live_tracker,
                                                      ActiveSampleCount());
    if (!TRANSFORM) {
        return std::nullopt;
    }

    const auto LEFT_BOUND_DATA = TRANSFORM->ScreenToData(geometry::ScreenPoint{
        .m_x_coord = cursor_pos.m_x_coord - max_radius_px,
        .m_y_coord = cursor_pos.m_y_coord,
    });
    const auto RIGHT_BOUND_DATA = TRANSFORM->ScreenToData(geometry::ScreenPoint{
        .m_x_coord = cursor_pos.m_x_coord + max_radius_px,
        .m_y_coord = cursor_pos.m_y_coord,
    });
    const bool HAS_X_WINDOW = LEFT_BOUND_DATA.has_value() && RIGHT_BOUND_DATA.has_value();
    const double SEARCH_MIN_X =
        HAS_X_WINDOW ? std::min(LEFT_BOUND_DATA->m_x, RIGHT_BOUND_DATA->m_x) : 0.0;
    const double SEARCH_MAX_X =
        HAS_X_WINDOW ? std::max(LEFT_BOUND_DATA->m_x, RIGHT_BOUND_DATA->m_x) : 0.0;

    double best_dist_sq = max_radius_px * max_radius_px;
    std::optional<LineHitResult> best_hit{std::nullopt};

    for (const auto &[SERIES_IDX, storage] : std::views::zip(std::views::iota(0UZ), m_series)) {
        const std::span<const ds::DataPoint2D> ACTIVE_PTS = storage.ActiveSpan();
        if (!storage.m_spec.m_visible || ACTIVE_PTS.empty()) {
            continue;
        }

        std::size_t start_idx = 0U;
        std::size_t end_idx = ACTIVE_PTS.size();
        if (storage.m_is_x_sorted && HAS_X_WINDOW && (ACTIVE_PTS.size() > 32U)) {
            const auto LOW_IT = std::ranges::lower_bound(ACTIVE_PTS,
                                                         SEARCH_MIN_X,
                                                         std::ranges::less{},
                                                         &ds::DataPoint2D::m_x);
            const auto HIGH_IT = std::ranges::upper_bound(
                LOW_IT, ACTIVE_PTS.end(), SEARCH_MAX_X, std::ranges::less{}, &ds::DataPoint2D::m_x);
            start_idx = static_cast<std::size_t>(std::ranges::distance(ACTIVE_PTS.begin(), LOW_IT));
            end_idx = static_cast<std::size_t>(std::ranges::distance(ACTIVE_PTS.begin(), HIGH_IT));
        }

        const std::span<const ds::DataPoint2D> CANDIDATE_PTS =
            ACTIVE_PTS.subspan(start_idx, end_idx - start_idx);
        for (const auto &[SAMPLE_IDX, sample_pt] :
             std::views::zip(std::views::iota(start_idx), CANDIDATE_PTS)) {
            const auto SCREEN_PT = TRANSFORM->DataToScreen(sample_pt);
            if (!SCREEN_PT) {
                continue;
            }
            const double DELTA_X = SCREEN_PT->m_x_coord - cursor_pos.m_x_coord;
            const double DELTA_Y = SCREEN_PT->m_y_coord - cursor_pos.m_y_coord;
            const double DIST_SQ = (DELTA_X * DELTA_X) + (DELTA_Y * DELTA_Y);
            if (DIST_SQ <= best_dist_sq) {
                best_dist_sq = DIST_SQ;
                best_hit = LineHitResult{
                    .m_series_idx = SERIES_IDX,
                    .m_sample_idx = SAMPLE_IDX,
                    .m_data_point = sample_pt,
                    .m_screen_point = *SCREEN_PT,
                    .m_distance_sq = DIST_SQ,
                };
            }
        }
    }

    return best_hit;
}

void ChartLine::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_series.size());

    for (const auto &[SERIES_IDX, storage] : std::views::zip(std::views::iota(0UZ), m_series)) {
        m_legend_entries.push_back(LegendEntry{
            .m_label = storage.m_spec.m_name,
            .m_color = resolve_series_color(storage.m_spec, THEME, SERIES_IDX),
            .m_visible = storage.m_spec.m_visible,
        });
    }
}

}  // namespace chartplus::kernel
