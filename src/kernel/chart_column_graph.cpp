// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_column_graph.cpp
// Purpose:     Implementation of 2D & 3D Vertical Column chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_column_graph.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/axis_scale.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/render/draw_commands.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

/// @brief Vertical Y-axis domain bounds derived from grouped or stacked column values.
struct VerticalDomainRange {
    double m_min_y = 0.0;
    double m_max_y = 1.0;
};

/// @brief Projected screen-space geometry and color for a single column segment.
struct ColumnBoxGeometry {
    double m_raw_value = 0.0;
    geometry::RectBounds m_front_rect;
    render::ColorRgba m_color;
};

/// @brief Validates that every sample in @p values is finite (neither NaN nor Inf).
[[nodiscard]] bool are_column_values_finite(std::span<const double> values) noexcept {
    return std::ranges::all_of(values,
                               [](double sample) noexcept { return std::isfinite(sample); });
}

/// @brief Resolves series color from custom override or cyclic theme palette.
[[nodiscard]] render::ColorRgba resolve_series_color(const CategoricalSeriesSpec &spec,
                                                     const ChartTheme &theme,
                                                     std::size_t series_idx) noexcept {
    return spec.m_custom_color.value_or(theme.SeriesColor(series_idx));
}

/// @brief Determines total category slot count from explicit labels and series lengths.
[[nodiscard]] std::size_t infer_category_total(
    std::span<const std::string> categories,
    std::span<const CategoricalSeriesSpec> series) noexcept {
    std::size_t max_count = categories.size();
    for (const CategoricalSeriesSpec &item : series) {
        max_count = std::max(max_count, item.m_values.size());
    }
    return max_count;
}

/// @brief Counts visible series containing at least one numeric sample.
[[nodiscard]] std::size_t count_active_series(
    std::span<const CategoricalSeriesSpec> series) noexcept {
    std::size_t active_count = 0U;
    for (const CategoricalSeriesSpec &item : series) {
        if (item.m_visible && !item.m_values.empty()) {
            ++active_count;
        }
    }
    return active_count;
}

/// @brief Computes [min_y, max_y] across visible series for side-by-side grouped columns.
[[nodiscard]] VerticalDomainRange compute_grouped_y_domain(
    std::span<const CategoricalSeriesSpec> series) noexcept {
    double min_y = 0.0;
    double max_y = 0.0;
    for (const CategoricalSeriesSpec &item : series) {
        if (!item.m_visible) {
            continue;
        }
        for (const double SAMPLE : item.m_values) {
            min_y = std::min(min_y, SAMPLE);
            max_y = std::max(max_y, SAMPLE);
        }
    }
    if (min_y >= max_y) {
        max_y = min_y + 1.0;
    }
    return VerticalDomainRange{
        .m_min_y = min_y,
        .m_max_y = max_y,
    };
}

/// @brief Computes [min_y, max_y] across cumulative positive and negative stacks per category.
[[nodiscard]] VerticalDomainRange compute_stacked_y_domain(
    std::span<const CategoricalSeriesSpec> series, std::size_t category_count) noexcept {
    double min_y = 0.0;
    double max_y = 0.0;

    for (std::size_t cat_idx = 0U; cat_idx < category_count; ++cat_idx) {
        double pos_sum = 0.0;
        double neg_sum = 0.0;
        for (const CategoricalSeriesSpec &item : series) {
            if (!item.m_visible || cat_idx >= item.m_values.size()) {
                continue;
            }
            const double SAMPLE = item.m_values.at(cat_idx);
            if (SAMPLE >= 0.0) {
                pos_sum += SAMPLE;
            } else {
                neg_sum += SAMPLE;
            }
        }
        min_y = std::min(min_y, neg_sum);
        max_y = std::max(max_y, pos_sum);
    }

    if (min_y >= max_y) {
        max_y = min_y + 1.0;
    }
    return VerticalDomainRange{
        .m_min_y = min_y,
        .m_max_y = max_y,
    };
}

/// @brief Projects a data-space column rectangle into clamped screen-space pixel bounds.
[[nodiscard]] auto project_column_rect(const geometry::CoordinateTransform &transform,
                                       double x_low,
                                       double x_high,
                                       double y_low,
                                       double y_high) noexcept
    -> std::expected<geometry::RectBounds, ChartError> {
    const auto TOP_LEFT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = x_low,
        .m_y = y_high,
    });
    const auto BOT_RIGHT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = x_high,
        .m_y = y_low,
    });
    if (!TOP_LEFT || !BOT_RIGHT) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    return geometry::RectBounds{
        .m_left = std::min(TOP_LEFT->m_x_coord, BOT_RIGHT->m_x_coord),
        .m_top = std::min(TOP_LEFT->m_y_coord, BOT_RIGHT->m_y_coord),
        .m_width = std::max(1.0, std::abs(BOT_RIGHT->m_x_coord - TOP_LEFT->m_x_coord)),
        .m_height = std::max(1.0, std::abs(BOT_RIGHT->m_y_coord - TOP_LEFT->m_y_coord)),
    };
}

/// @brief Emits a flat 2D column rectangle with subtle highlight border.
[[nodiscard]] auto emit_column_2d(const ColumnBoxGeometry &col, render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const render::FillStyle FILL{
        .m_color = col.m_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle STROKE{
        .m_color = ChartTheme::AdjustBrightness(col.m_color, 1.22),
        .m_width = 1.0,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushRect(col.m_front_rect, FILL, STROKE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

/// @brief Emits a shaded 3D column prism (right face, top cap, and front rectangle).
[[nodiscard]] auto emit_column_3d(const ColumnBoxGeometry &col,
                                  const Projection3D &projection,
                                  double z_start,
                                  double z_depth,
                                  render::FrameList &frame) -> std::expected<void, ChartError> {
    const Prism3DFaces PRISM =
        projection.BuildPrismFaces(col.m_front_rect, z_start, z_depth, col.m_color);
    const render::StrokeStyle EDGE_STROKE{
        .m_color = ChartTheme::AdjustBrightness(col.m_color, 0.58),
        .m_width = 0.85,
        .m_dash = render::LineDashStyle::SOLID,
    };

    const render::FillStyle RIGHT_FILL{
        .m_color = PRISM.m_right_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::FillStyle TOP_FILL{
        .m_color = PRISM.m_top_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::FillStyle FRONT_FILL{
        .m_color = PRISM.m_front_color,
        .m_mode = render::FillMode::SOLID,
    };

    if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{PRISM.m_right_quad},
                           RIGHT_FILL,
                           EDGE_STROKE) ||
        !frame.PushPolygon(std::span<const geometry::ScreenPoint>{PRISM.m_top_quad},
                           TOP_FILL,
                           EDGE_STROKE) ||
        !frame.PushRect(PRISM.m_front_rect, FRONT_FILL, EDGE_STROKE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

/// @brief Dispatches either 2D or 3D column rendering based on active projection mode.
[[nodiscard]] auto emit_column_box(const ColumnBoxGeometry &col,
                                   const ChartFrameContext &ctx,
                                   double z_depth,
                                   render::FrameList &frame) -> std::expected<void, ChartError> {
    if (ctx.m_projection.Is3D()) {
        return emit_column_3d(col, ctx.m_projection, 0.0, z_depth, frame);
    }
    return emit_column_2d(col, frame);
}

/// @brief Emits an optional formatted numeric label above or below a vertical column.
[[nodiscard]] auto emit_column_value_label(const ColumnBoxGeometry &col,
                                           bool show_labels,
                                           const ChartTheme &theme,
                                           render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if (!show_labels) {
        return {};
    }

    std::array<char, 64> label_buf{};
    const std::string_view LABEL_TEXT =
        AxisScale::FormatTickValueTo(std::span<char>{label_buf}, col.m_raw_value, 0.1);
    const double CENTER_X = col.m_front_rect.m_left + (col.m_front_rect.m_width * 0.5);
    const double ANCHOR_Y = (col.m_raw_value >= 0.0) ? (col.m_front_rect.m_top - 4.0)
                                                     : (col.m_front_rect.Bottom() + 4.0);
    const render::TextBaseline BASELINE =
        (col.m_raw_value >= 0.0) ? render::TextBaseline::BOTTOM : render::TextBaseline::TOP;

    if (!frame.PushText(
            geometry::ScreenPoint{
                .m_x_coord = CENTER_X,
                .m_y_coord = ANCHOR_Y,
            },
            LABEL_TEXT,
            theme.m_axis_label_font_pt,
            theme.m_axis_label_color,
            render::TextAlign::CENTER,
            BASELINE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

/// @brief Renders side-by-side grouped vertical columns across all categories.
[[nodiscard]] auto render_grouped_columns(std::span<const CategoricalSeriesSpec> series,
                                          std::size_t category_count,
                                          const ColumnGraphOptions &options,
                                          const ChartFrameContext &ctx,
                                          render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const std::size_t ACTIVE_SERIES = count_active_series(series);
    if (ACTIVE_SERIES == 0U) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const double FILL_RATIO = std::clamp(options.m_category_fill_ratio, 0.15, 0.95);
    const double GAP_RATIO = std::clamp(options.m_group_gap_ratio, 0.0, 0.5);
    const double SLOT_STEP = FILL_RATIO / static_cast<double>(ACTIVE_SERIES);
    const double COL_WIDTH = SLOT_STEP * (1.0 - GAP_RATIO);
    const double Z_DEPTH = ctx.m_projection.Config().m_depth_pixels * 0.78;

    for (const std::size_t CAT_IDX : std::views::iota(0UZ, category_count)) {
        const double CAT_START = static_cast<double>(CAT_IDX) - (FILL_RATIO * 0.5);
        std::size_t active_slot = 0U;

        auto visible_series = std::views::zip(std::views::iota(0UZ), series) |
                              std::views::filter([](const auto &entry) noexcept {
                                  return std::get<1>(entry).m_visible;
                              });

        for (const auto &[SER_IDX, item] : visible_series) {
            const double SAMPLE =
                (CAT_IDX < item.m_values.size()) ? item.m_values.at(CAT_IDX) : 0.0;
            const double X_LOW = CAT_START + (static_cast<double>(active_slot) * SLOT_STEP) +
                                 ((SLOT_STEP - COL_WIDTH) * 0.5);
            const double X_HIGH = X_LOW + COL_WIDTH;
            ++active_slot;

            const auto RECT_RES = project_column_rect(ctx.m_primary_transform,
                                                      X_LOW,
                                                      X_HIGH,
                                                      std::min(0.0, SAMPLE),
                                                      std::max(0.0, SAMPLE));
            if (!RECT_RES) {
                return std::unexpected(RECT_RES.error());
            }

            const ColumnBoxGeometry COL_BOX{
                .m_raw_value = SAMPLE,
                .m_front_rect = *RECT_RES,
                .m_color = resolve_series_color(item, ctx.m_theme, SER_IDX),
            };

            if (const auto DRAW_RES = emit_column_box(COL_BOX, ctx, Z_DEPTH, frame); !DRAW_RES) {
                return std::unexpected(DRAW_RES.error());
            }
            if (const auto LABEL_RES = emit_column_value_label(
                    COL_BOX, options.m_show_value_labels, ctx.m_theme, frame);
                !LABEL_RES) {
                return std::unexpected(LABEL_RES.error());
            }
        }
    }
    return {};
}

/// @brief Renders positive and negative stacked column segments for a single category slot.
[[nodiscard]] auto render_single_category_column_stack(
    std::span<const CategoricalSeriesSpec> series,
    std::size_t cat_idx,
    double x_low,
    double x_high,
    double z_depth,
    const ChartFrameContext &ctx,
    render::FrameList &frame) -> std::expected<void, ChartError> {
    double pos_cursor = 0.0;
    double neg_cursor = 0.0;

    auto active_series = std::views::zip(std::views::iota(0UZ), series) |
                         std::views::filter([cat_idx](const auto &entry) noexcept {
                             const auto &item = std::get<1>(entry);
                             return item.m_visible && (cat_idx < item.m_values.size());
                         });

    for (const auto &[SER_IDX, item] : active_series) {
        const double SAMPLE = item.m_values.at(cat_idx);
        double y_low = neg_cursor + SAMPLE;
        double y_high = neg_cursor;
        if (SAMPLE >= 0.0) {
            y_low = pos_cursor;
            y_high = pos_cursor + SAMPLE;
            pos_cursor = y_high;
        } else {
            neg_cursor = y_low;
        }

        const auto RECT_RES =
            project_column_rect(ctx.m_primary_transform, x_low, x_high, y_low, y_high);
        if (!RECT_RES) {
            return std::unexpected(RECT_RES.error());
        }

        const ColumnBoxGeometry COL_BOX{
            .m_raw_value = SAMPLE,
            .m_front_rect = *RECT_RES,
            .m_color = resolve_series_color(item, ctx.m_theme, SER_IDX),
        };
        if (const auto DRAW_RES = emit_column_box(COL_BOX, ctx, z_depth, frame); !DRAW_RES) {
            return std::unexpected(DRAW_RES.error());
        }
    }
    return {};
}

/// @brief Renders cumulative stacked vertical columns across all categories.
[[nodiscard]] auto render_stacked_columns(std::span<const CategoricalSeriesSpec> series,
                                          std::size_t category_count,
                                          const ColumnGraphOptions &options,
                                          const ChartFrameContext &ctx,
                                          render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const double FILL_RATIO = std::clamp(options.m_category_fill_ratio, 0.15, 0.95);
    const double Z_DEPTH = ctx.m_projection.Config().m_depth_pixels * 0.78;

    for (const std::size_t CAT_IDX : std::views::iota(0UZ, category_count)) {
        const double X_LOW = static_cast<double>(CAT_IDX) - (FILL_RATIO * 0.5);
        const double X_HIGH = X_LOW + FILL_RATIO;
        if (const auto STACK_RES = render_single_category_column_stack(
                series, CAT_IDX, X_LOW, X_HIGH, Z_DEPTH, ctx, frame);
            !STACK_RES) {
            return std::unexpected(STACK_RES.error());
        }
    }
    return {};
}

/// @brief Renders centered category text labels below the bottom X-axis line.
[[nodiscard]] auto render_x_category_labels(std::span<const std::string> categories,
                                            const ChartFrameContext &ctx,
                                            render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();

    auto non_empty_categories =
        std::views::zip(std::views::iota(0UZ), categories) |
        std::views::filter([](const auto &entry) noexcept { return !std::get<1>(entry).empty(); });

    for (const auto &[CAT_IDX, label] : non_empty_categories) {
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = static_cast<double>(CAT_IDX),
            .m_y = ctx.m_primary_bounds.MinY(),
        });
        if (!SCREEN_PT) {
            continue;
        }
        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = SCREEN_PT->m_x_coord,
                    .m_y_coord = PLOT_RECT.Bottom() + 14.0,
                },
                label,
                ctx.m_theme.m_axis_label_font_pt,
                ctx.m_theme.m_axis_label_color,
                render::TextAlign::CENTER,
                render::TextBaseline::TOP)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

}  // namespace

ChartColumnGraph::ChartColumnGraph(ChartConfig config, ColumnGraphOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {}

void ChartColumnGraph::SetCategories(std::span<const std::string> categories) {
    m_categories.assign(categories.begin(), categories.end());
}

auto ChartColumnGraph::AddSeries(CategoricalSeriesSpec spec)
    -> std::expected<std::size_t, ChartError> {
    if (!are_column_values_finite(std::span<const double>{spec.m_values})) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t NEW_INDEX = m_series.size();
    m_series.push_back(std::move(spec));
    RebuildLegendEntries();
    return NEW_INDEX;
}

auto ChartColumnGraph::UpdateSeriesValues(std::size_t series_idx, std::span<const double> values)
    -> std::expected<void, ChartError> {
    if (series_idx >= m_series.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (!are_column_values_finite(values)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_series.at(series_idx).m_values.assign(values.begin(), values.end());
    return {};
}

auto ChartColumnGraph::SetSeriesVisible(std::size_t series_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    if (series_idx >= m_series.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_series.at(series_idx).m_visible = visible;
    if (series_idx < m_legend_entries.size()) {
        m_legend_entries.at(series_idx).m_visible = visible;
    }
    return {};
}

void ChartColumnGraph::ClearAll() noexcept {
    m_categories.clear();
    m_series.clear();
    m_legend_entries.clear();
}

void ChartColumnGraph::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_series.size());

    for (std::size_t ser_idx = 0U; ser_idx < m_series.size(); ++ser_idx) {
        const CategoricalSeriesSpec &item = m_series.at(ser_idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = item.m_name,
            .m_color = resolve_series_color(item, THEME, ser_idx),
            .m_visible = item.m_visible,
        });
    }
}

auto ChartColumnGraph::ComputePrimaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    const std::size_t CAT_COUNT =
        infer_category_total(std::span<const std::string>{m_categories},
                             std::span<const CategoricalSeriesSpec>{m_series});
    if (CAT_COUNT == 0U ||
        count_active_series(std::span<const CategoricalSeriesSpec>{m_series}) == 0U) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const VerticalDomainRange Y_RANGE =
        (m_options.m_stack_mode == CategoricalStackMode::STACKED)
            ? compute_stacked_y_domain(std::span<const CategoricalSeriesSpec>{m_series}, CAT_COUNT)
            : compute_grouped_y_domain(std::span<const CategoricalSeriesSpec>{m_series});

    const auto BOUNDS_RES = geometry::DataBounds::Create(-0.5,
                                                         static_cast<double>(CAT_COUNT) - 0.5,
                                                         Y_RANGE.m_min_y,
                                                         Y_RANGE.m_max_y);
    if (!BOUNDS_RES) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

auto ChartColumnGraph::RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const std::size_t CAT_COUNT =
        infer_category_total(std::span<const std::string>{m_categories},
                             std::span<const CategoricalSeriesSpec>{m_series});
    if (CAT_COUNT == 0U) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const std::span<const CategoricalSeriesSpec> SERIES_SPAN{m_series};
    const auto COLS_RES =
        (m_options.m_stack_mode == CategoricalStackMode::STACKED)
            ? render_stacked_columns(SERIES_SPAN, CAT_COUNT, m_options, ctx, frame)
            : render_grouped_columns(SERIES_SPAN, CAT_COUNT, m_options, ctx, frame);
    if (!COLS_RES) {
        return std::unexpected(COLS_RES.error());
    }

    if (m_options.m_show_category_labels && !m_categories.empty()) {
        frame.PushResetClip();
        const auto LABEL_RES =
            render_x_category_labels(std::span<const std::string>{m_categories}, ctx, frame);

        if (!LABEL_RES) {
            return std::unexpected(LABEL_RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
