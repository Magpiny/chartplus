// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_bar_graph.cpp
// Purpose:     Implementation of 2D & 3D Horizontal Bar chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_bar_graph.hpp"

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

/// @brief Horizontal X-axis domain bounds derived from grouped or stacked bar values.
struct HorizontalDomainRange {
    double m_min_x = 0.0;
    double m_max_x = 1.0;
};

/// @brief Projected screen-space geometry and color for a single horizontal bar segment.
struct BarBoxGeometry {
    double m_raw_value = 0.0;
    geometry::RectBounds m_front_rect;
    render::ColorRgba m_color;
};

/// @brief Validates that every sample in @p values is finite (neither NaN nor Inf).
[[nodiscard]] bool are_bar_values_finite(std::span<const double> values) noexcept {
    return std::ranges::all_of(values,
                               [](double sample) noexcept { return std::isfinite(sample); });
}

/// @brief Resolves series color from custom override or cyclic theme palette.
[[nodiscard]] render::ColorRgba resolve_bar_series_color(const CategoricalSeriesSpec &spec,
                                                         const ChartTheme &theme,
                                                         std::size_t series_idx) noexcept {
    return spec.m_custom_color.value_or(theme.SeriesColor(series_idx));
}

/// @brief Determines total category slot count from explicit labels and series lengths.
[[nodiscard]] std::size_t infer_bar_category_total(
    std::span<const std::string> categories,
    std::span<const CategoricalSeriesSpec> series) noexcept {
    std::size_t max_count = categories.size();
    for (const CategoricalSeriesSpec &item : series) {
        max_count = std::max(max_count, item.m_values.size());
    }
    return max_count;
}

/// @brief Counts visible series containing at least one numeric sample.
[[nodiscard]] std::size_t count_active_bar_series(
    std::span<const CategoricalSeriesSpec> series) noexcept {
    std::size_t active_count = 0U;
    for (const CategoricalSeriesSpec &item : series) {
        if (item.m_visible && !item.m_values.empty()) {
            ++active_count;
        }
    }
    return active_count;
}

/// @brief Computes [min_x, max_x] across visible series for grouped horizontal bars.
[[nodiscard]] HorizontalDomainRange compute_grouped_x_domain(
    std::span<const CategoricalSeriesSpec> series) noexcept {
    double min_x = 0.0;
    double max_x = 0.0;
    for (const CategoricalSeriesSpec &item : series) {
        if (!item.m_visible) {
            continue;
        }
        for (const double SAMPLE : item.m_values) {
            min_x = std::min(min_x, SAMPLE);
            max_x = std::max(max_x, SAMPLE);
        }
    }
    if (min_x >= max_x) {
        max_x = min_x + 1.0;
    }
    return HorizontalDomainRange{
        .m_min_x = min_x,
        .m_max_x = max_x,
    };
}

/// @brief Computes [min_x, max_x] across cumulative positive and negative stacks per category.
[[nodiscard]] HorizontalDomainRange compute_stacked_x_domain(
    std::span<const CategoricalSeriesSpec> series, std::size_t category_count) noexcept {
    double min_x = 0.0;
    double max_x = 0.0;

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
        min_x = std::min(min_x, neg_sum);
        max_x = std::max(max_x, pos_sum);
    }

    if (min_x >= max_x) {
        max_x = min_x + 1.0;
    }
    return HorizontalDomainRange{
        .m_min_x = min_x,
        .m_max_x = max_x,
    };
}

/// @brief Projects a data-space horizontal bar rectangle into screen-space pixel bounds.
[[nodiscard]] auto project_horizontal_bar_rect(const geometry::CoordinateTransform &transform,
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

/// @brief Emits a flat 2D horizontal bar rectangle with highlight border.
[[nodiscard]] auto emit_horizontal_bar_2d(const BarBoxGeometry &bar, render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const render::FillStyle FILL{
        .m_color = bar.m_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle STROKE{
        .m_color = ChartTheme::AdjustBrightness(bar.m_color, 1.22),
        .m_width = 1.0,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushRect(bar.m_front_rect, FILL, STROKE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

/// @brief Emits a shaded 3D horizontal bar prism (right face, top cap, and front rectangle).
[[nodiscard]] auto emit_horizontal_bar_3d(const BarBoxGeometry &bar,
                                          const Projection3D &projection,
                                          double z_start,
                                          double z_depth,
                                          render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const Prism3DFaces PRISM =
        projection.BuildPrismFaces(bar.m_front_rect, z_start, z_depth, bar.m_color);
    const render::StrokeStyle EDGE_STROKE{
        .m_color = ChartTheme::AdjustBrightness(bar.m_color, 0.58),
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

/// @brief Dispatches either 2D or 3D horizontal bar rendering based on active projection mode.
[[nodiscard]] auto emit_horizontal_bar_box(const BarBoxGeometry &bar,
                                           const ChartFrameContext &ctx,
                                           double z_depth,
                                           render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if (ctx.m_projection.Is3D()) {
        return emit_horizontal_bar_3d(bar, ctx.m_projection, 0.0, z_depth, frame);
    }
    return emit_horizontal_bar_2d(bar, frame);
}

/// @brief Emits an optional formatted numeric label at the right or left tip of a horizontal bar.
[[nodiscard]] auto emit_horizontal_bar_value_label(const BarBoxGeometry &bar,
                                                   bool show_labels,
                                                   const ChartTheme &theme,
                                                   render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if (!show_labels) {
        return {};
    }

    std::array<char, 64> label_buf{};
    const std::string_view LABEL_TEXT =
        AxisScale::FormatTickValueTo(std::span<char>{label_buf}, bar.m_raw_value, 0.1);
    const double ANCHOR_X = (bar.m_raw_value >= 0.0) ? (bar.m_front_rect.Right() + 5.0)
                                                     : (bar.m_front_rect.m_left - 5.0);
    const double CENTER_Y = bar.m_front_rect.m_top + (bar.m_front_rect.m_height * 0.5);
    const render::TextAlign ALIGN =
        (bar.m_raw_value >= 0.0) ? render::TextAlign::LEFT : render::TextAlign::RIGHT;

    if (!frame.PushText(
            geometry::ScreenPoint{
                .m_x_coord = ANCHOR_X,
                .m_y_coord = CENTER_Y,
            },
            LABEL_TEXT,
            theme.m_axis_label_font_pt,
            theme.m_axis_label_color,
            ALIGN,
            render::TextBaseline::MIDDLE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

/// @brief Renders grouped horizontal bars across all categories.
[[nodiscard]] auto render_grouped_horizontal_bars(std::span<const CategoricalSeriesSpec> series,
                                                  std::size_t category_count,
                                                  const BarGraphOptions &options,
                                                  const ChartFrameContext &ctx,
                                                  render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const std::size_t ACTIVE_SERIES = count_active_bar_series(series);
    if (ACTIVE_SERIES == 0U) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const double FILL_RATIO = std::clamp(options.m_category_fill_ratio, 0.15, 0.95);
    const double GAP_RATIO = std::clamp(options.m_group_gap_ratio, 0.0, 0.5);
    const double SLOT_STEP = FILL_RATIO / static_cast<double>(ACTIVE_SERIES);
    const double BAR_HEIGHT = SLOT_STEP * (1.0 - GAP_RATIO);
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
            const double Y_LOW = CAT_START + (static_cast<double>(active_slot) * SLOT_STEP) +
                                 ((SLOT_STEP - BAR_HEIGHT) * 0.5);
            const double Y_HIGH = Y_LOW + BAR_HEIGHT;
            ++active_slot;

            const auto RECT_RES = project_horizontal_bar_rect(ctx.m_primary_transform,
                                                              std::min(0.0, SAMPLE),
                                                              std::max(0.0, SAMPLE),
                                                              Y_LOW,
                                                              Y_HIGH);
            if (!RECT_RES) {
                return std::unexpected(RECT_RES.error());
            }

            const BarBoxGeometry BAR_BOX{
                .m_raw_value = SAMPLE,
                .m_front_rect = *RECT_RES,
                .m_color = resolve_bar_series_color(item, ctx.m_theme, SER_IDX),
            };

            if (const auto DRAW_RES = emit_horizontal_bar_box(BAR_BOX, ctx, Z_DEPTH, frame);
                !DRAW_RES) {
                return std::unexpected(DRAW_RES.error());
            }
            if (const auto LABEL_RES = emit_horizontal_bar_value_label(
                    BAR_BOX, options.m_show_value_labels, ctx.m_theme, frame);
                !LABEL_RES) {
                return std::unexpected(LABEL_RES.error());
            }
        }
    }
    return {};
}

/// @brief Renders positive and negative stacked horizontal bar segments for a single category slot.
[[nodiscard]] auto render_single_category_horizontal_stack(
    std::span<const CategoricalSeriesSpec> series,
    std::size_t cat_idx,
    double y_low,
    double y_high,
    double z_depth,
    const ChartFrameContext &ctx,
    render::FrameList &frame) -> std::expected<void, ChartError> {
    double pos_cursor = 0.0;
    double neg_cursor = 0.0;

    auto active_series = std::views::zip(std::views::iota(0UZ), series) |
                         std::views::filter([cat_idx](const auto &entry) noexcept {
                             const auto &[idx, item] = entry;
                             return item.m_visible && (cat_idx < item.m_values.size());
                         });

    for (const auto &[SER_IDX, item] : active_series) {
        const double SAMPLE = item.m_values.at(cat_idx);
        double x_low = neg_cursor + SAMPLE;
        double x_high = neg_cursor;
        if (SAMPLE >= 0.0) {
            x_low = pos_cursor;
            x_high = pos_cursor + SAMPLE;
            pos_cursor = x_high;
        } else {
            neg_cursor = x_low;
        }

        const auto RECT_RES =
            project_horizontal_bar_rect(ctx.m_primary_transform, x_low, x_high, y_low, y_high);
        if (!RECT_RES) {
            return std::unexpected(RECT_RES.error());
        }

        const BarBoxGeometry BAR_BOX{
            .m_raw_value = SAMPLE,
            .m_front_rect = *RECT_RES,
            .m_color = resolve_bar_series_color(item, ctx.m_theme, SER_IDX),
        };
        if (const auto DRAW_RES = emit_horizontal_bar_box(BAR_BOX, ctx, z_depth, frame);
            !DRAW_RES) {
            return std::unexpected(DRAW_RES.error());
        }
    }
    return {};
}

/// @brief Renders cumulative stacked horizontal bars across all categories.
[[nodiscard]] auto render_stacked_horizontal_bars(std::span<const CategoricalSeriesSpec> series,
                                                  std::size_t category_count,
                                                  const BarGraphOptions &options,
                                                  const ChartFrameContext &ctx,
                                                  render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const double FILL_RATIO = std::clamp(options.m_category_fill_ratio, 0.15, 0.95);
    const double Z_DEPTH = ctx.m_projection.Config().m_depth_pixels * 0.78;

    for (std::size_t cat_idx = 0U; cat_idx < category_count; ++cat_idx) {
        const double Y_LOW = static_cast<double>(cat_idx) - (FILL_RATIO * 0.5);
        const double Y_HIGH = Y_LOW + FILL_RATIO;
        if (const auto STACK_RES = render_single_category_horizontal_stack(
                series, cat_idx, Y_LOW, Y_HIGH, Z_DEPTH, ctx, frame);
            !STACK_RES) {
            return std::unexpected(STACK_RES.error());
        }
    }
    return {};
}

/// @brief Renders right-aligned category text labels to the left of the Y-axis line.
[[nodiscard]] auto render_y_category_labels(std::span<const std::string> categories,
                                            const ChartFrameContext &ctx,
                                            render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();

    auto non_empty_categories =
        std::views::zip(std::views::iota(0UZ), categories) |
        std::views::filter([](const auto &entry) noexcept { return !std::get<1>(entry).empty(); });

    for (const auto &[CAT_IDX, label] : non_empty_categories) {
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = ctx.m_primary_bounds.MinX(),
            .m_y = static_cast<double>(CAT_IDX),
        });
        if (!SCREEN_PT) {
            continue;
        }
        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = PLOT_RECT.m_left - 8.0,
                    .m_y_coord = SCREEN_PT->m_y_coord,
                },
                label,
                ctx.m_theme.m_axis_label_font_pt,
                ctx.m_theme.m_axis_label_color,
                render::TextAlign::RIGHT,
                render::TextBaseline::MIDDLE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

}  // namespace

ChartBarGraph::ChartBarGraph(ChartConfig config, BarGraphOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {}

void ChartBarGraph::SetCategories(std::span<const std::string> categories) {
    m_categories.assign(categories.begin(), categories.end());
}

auto ChartBarGraph::AddSeries(CategoricalSeriesSpec spec)
    -> std::expected<std::size_t, ChartError> {
    if (!are_bar_values_finite(std::span<const double>{spec.m_values})) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t NEW_INDEX = m_series.size();
    m_series.push_back(std::move(spec));
    RebuildLegendEntries();
    return NEW_INDEX;
}

auto ChartBarGraph::UpdateSeriesValues(std::size_t series_idx, std::span<const double> values)
    -> std::expected<void, ChartError> {
    if (series_idx >= m_series.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (!are_bar_values_finite(values)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_series.at(series_idx).m_values.assign(values.begin(), values.end());
    return {};
}

auto ChartBarGraph::SetSeriesVisible(std::size_t series_idx, bool visible) noexcept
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

void ChartBarGraph::ClearAll() noexcept {
    m_categories.clear();
    m_series.clear();
    m_legend_entries.clear();
}

void ChartBarGraph::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_series.size());

    for (std::size_t ser_idx = 0U; ser_idx < m_series.size(); ++ser_idx) {
        const CategoricalSeriesSpec &item = m_series.at(ser_idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = item.m_name,
            .m_color = resolve_bar_series_color(item, THEME, ser_idx),
            .m_visible = item.m_visible,
        });
    }
}

auto ChartBarGraph::ComputePrimaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    const std::size_t CAT_COUNT =
        infer_bar_category_total(std::span<const std::string>{m_categories},
                                 std::span<const CategoricalSeriesSpec>{m_series});
    if (CAT_COUNT == 0U ||
        count_active_bar_series(std::span<const CategoricalSeriesSpec>{m_series}) == 0U) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const HorizontalDomainRange X_RANGE =
        (m_options.m_stack_mode == CategoricalStackMode::STACKED)
            ? compute_stacked_x_domain(std::span<const CategoricalSeriesSpec>{m_series}, CAT_COUNT)
            : compute_grouped_x_domain(std::span<const CategoricalSeriesSpec>{m_series});

    const auto BOUNDS_RES = geometry::DataBounds::Create(X_RANGE.m_min_x,
                                                         X_RANGE.m_max_x,
                                                         -0.5,
                                                         static_cast<double>(CAT_COUNT) - 0.5);
    if (!BOUNDS_RES) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

double ChartBarGraph::ComputeAdditionalLeftMarginPx(const ChartTheme &scaled_theme) const noexcept {
    if (!m_options.m_show_category_labels || m_categories.empty()) {
        return 0.0;
    }
    constexpr double PT_TO_DIP = 96.0 / 72.0;
    constexpr double CHAR_WIDTH_FACTOR = 0.58;
    std::size_t max_chars = 0U;
    for (const std::string &label : m_categories) {
        max_chars = std::max(max_chars, label.size());
    }
    const double MAX_LABEL_W = static_cast<double>(max_chars) * scaled_theme.m_axis_label_font_pt *
                               PT_TO_DIP * CHAR_WIDTH_FACTOR;
    return std::max(0.0, MAX_LABEL_W - 28.0);
}

auto ChartBarGraph::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const std::size_t CAT_COUNT =
        infer_bar_category_total(std::span<const std::string>{m_categories},
                                 std::span<const CategoricalSeriesSpec>{m_series});
    if (CAT_COUNT == 0U) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const std::span<const CategoricalSeriesSpec> SERIES_SPAN{m_series};
    const auto BARS_RES =
        (m_options.m_stack_mode == CategoricalStackMode::STACKED)
            ? render_stacked_horizontal_bars(SERIES_SPAN, CAT_COUNT, m_options, ctx, frame)
            : render_grouped_horizontal_bars(SERIES_SPAN, CAT_COUNT, m_options, ctx, frame);
    if (!BARS_RES) {
        return std::unexpected(BARS_RES.error());
    }

    if (m_options.m_show_category_labels && !m_categories.empty()) {
        frame.PushResetClip();
        const auto LABEL_RES =
            render_y_category_labels(std::span<const std::string>{m_categories}, ctx, frame);
        if (!LABEL_RES) {
            return std::unexpected(LABEL_RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
