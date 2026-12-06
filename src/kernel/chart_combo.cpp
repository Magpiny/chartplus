// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_combo.cpp
// Purpose:     Implementation of 2D & 3D Mixed Column + Line Combo chart
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_combo.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

constexpr double COMBO_CATEGORY_FILL_RATIO = 0.68;
constexpr double COMBO_GROUP_GAP_RATIO = 0.12;

/// @brief Validates that every sample in @p values is finite (neither NaN nor Inf).
[[nodiscard]] bool are_combo_values_finite(std::span<const double> values) noexcept {
    return std::ranges::all_of(values,
                               [](double sample) noexcept { return std::isfinite(sample); });
}

/// @brief Determines total category slot count across labels, column series, and line series.
[[nodiscard]] std::size_t infer_combo_category_count(
    std::span<const std::string> categories,
    std::span<const CategoricalSeriesSpec> col_series,
    std::span<const ComboLineSeriesSpec> line_series) noexcept {
    std::size_t count = categories.size();
    for (const CategoricalSeriesSpec &col_item : col_series) {
        count = std::max(count, col_item.m_values.size());
    }
    for (const ComboLineSeriesSpec &line_item : line_series) {
        count = std::max(count, line_item.m_values.size());
    }
    return count;
}

/// @brief Projects a data-space vertical column rectangle into screen-space pixel bounds.
[[nodiscard]] auto project_vertical_column(const geometry::CoordinateTransform &transform,
                                           double cat_low,
                                           double cat_high,
                                           double val_low,
                                           double val_high) noexcept
    -> std::expected<geometry::RectBounds, ChartError> {
    const auto TOP_LEFT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = cat_low,
        .m_y = val_high,
    });
    const auto BOT_RIGHT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = cat_high,
        .m_y = val_low,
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

/// @brief Emits either a 2D rectangle or a 3D shaded prism for a combo column.
[[nodiscard]] auto emit_combo_column_box(const geometry::RectBounds &front_rect,
                                         render::ColorRgba color,
                                         const ChartFrameContext &ctx,
                                         double z_start,
                                         double z_depth,
                                         render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if (!ctx.m_projection.Is3D()) {
        const render::FillStyle FILL{
            .m_color = color,
            .m_mode = render::FillMode::SOLID,
        };
        const render::StrokeStyle STROKE{
            .m_color = ChartTheme::AdjustBrightness(color, 1.22),
            .m_width = 1.0,
            .m_dash = render::LineDashStyle::SOLID,
        };
        if (!frame.PushRect(front_rect, FILL, STROKE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        return {};
    }

    const Prism3DFaces PRISM =
        ctx.m_projection.BuildPrismFaces(front_rect, z_start, z_depth, color);
    const render::StrokeStyle EDGE_STROKE{
        .m_color = ChartTheme::AdjustBrightness(color, 0.58),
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

/// @brief Renders grouped or stacked columns for a single category slot in a combo chart.
[[nodiscard]] auto render_combo_category_columns(std::span<const CategoricalSeriesSpec> col_series,
                                                 std::size_t cat_idx,
                                                 CategoricalStackMode stack_mode,
                                                 double slot_step,
                                                 double bar_width,
                                                 double col_z_start,
                                                 double col_z_depth,
                                                 const ChartFrameContext &ctx,
                                                 render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const double CAT_START = static_cast<double>(cat_idx) - (COMBO_CATEGORY_FILL_RATIO * 0.5);
    std::size_t vis_slot = 0U;
    double pos_stack = 0.0;
    double neg_stack = 0.0;

    auto active_series = std::views::zip(std::views::iota(0UZ), col_series) |
                         std::views::filter([cat_idx](const auto &entry) noexcept {
                             const auto &item = std::get<1>(entry);
                             return item.m_visible && (cat_idx < item.m_values.size());
                         });

    for (const auto &[SER_IDX, item] : active_series) {
        const double SAMPLE = item.m_values.at(cat_idx);
        double x_low = CAT_START;
        double x_high = CAT_START + COMBO_CATEGORY_FILL_RATIO;
        double y_low = std::min(0.0, SAMPLE);
        double y_high = std::max(0.0, SAMPLE);

        if (stack_mode == CategoricalStackMode::GROUPED) {
            x_low = CAT_START + (static_cast<double>(vis_slot) * slot_step) +
                    ((slot_step - bar_width) * 0.5);
            x_high = x_low + bar_width;
            ++vis_slot;
        } else if (SAMPLE >= 0.0) {
            y_low = pos_stack;
            y_high = pos_stack + SAMPLE;
            pos_stack = y_high;
        } else {
            y_low = neg_stack + SAMPLE;
            y_high = neg_stack;
            neg_stack = y_low;
        }

        const auto RECT_RES =
            project_vertical_column(ctx.m_primary_transform, x_low, x_high, y_low, y_high);
        if (!RECT_RES) {
            return std::unexpected(RECT_RES.error());
        }

        const render::ColorRgba COLOR =
            item.m_custom_color.value_or(ctx.m_theme.SeriesColor(SER_IDX));
        if (const auto EMIT_RES =
                emit_combo_column_box(*RECT_RES, COLOR, ctx, col_z_start, col_z_depth, frame);
            !EMIT_RES) {
            return std::unexpected(EMIT_RES.error());
        }
    }
    return {};
}

/// @brief Renders all visible column series across every category in a combo chart.
[[nodiscard]] auto render_combo_columns(std::span<const CategoricalSeriesSpec> col_series,
                                        std::size_t category_count,
                                        CategoricalStackMode stack_mode,
                                        const ChartFrameContext &ctx,
                                        render::FrameList &frame)
    -> std::expected<void, ChartError> {
    std::size_t visible_cols = 0U;
    for (const CategoricalSeriesSpec &item : col_series) {
        if (item.m_visible && !item.m_values.empty()) {
            ++visible_cols;
        }
    }
    if (visible_cols == 0U) {
        return {};
    }

    const double TOTAL_DEPTH = ctx.m_projection.Config().m_depth_pixels;
    const double COL_Z_START = TOTAL_DEPTH * 0.28;
    const double COL_Z_DEPTH = TOTAL_DEPTH * 0.68;
    const double SLOT_STEP = COMBO_CATEGORY_FILL_RATIO / static_cast<double>(visible_cols);
    const double BAR_WIDTH = SLOT_STEP * (1.0 - COMBO_GROUP_GAP_RATIO);

    for (std::size_t cat_idx = 0U; cat_idx < category_count; ++cat_idx) {
        if (const auto CAT_RES = render_combo_category_columns(col_series,
                                                               cat_idx,
                                                               stack_mode,
                                                               SLOT_STEP,
                                                               BAR_WIDTH,
                                                               COL_Z_START,
                                                               COL_Z_DEPTH,
                                                               ctx,
                                                               frame);
            !CAT_RES) {
            return std::unexpected(CAT_RES.error());
        }
    }
    return {};
}

/// @brief Emits a translucent 2D area polygon between a combo line and the Y baseline.
[[nodiscard]] auto emit_combo_area_2d(std::vector<geometry::ScreenPoint> &screen_scratch,
                                      double base_y,
                                      render::ColorRgba color,
                                      std::uint8_t fill_alpha,
                                      render::FrameList &frame) -> std::expected<void, ChartError> {
    if (screen_scratch.size() < 2U) {
        return {};
    }

    const std::size_t ORIG_SIZE = screen_scratch.size();
    const double FIRST_X = screen_scratch.front().m_x_coord;
    const double LAST_X = screen_scratch.back().m_x_coord;
    screen_scratch.push_back(geometry::ScreenPoint{
        .m_x_coord = LAST_X,
        .m_y_coord = base_y,
    });
    screen_scratch.push_back(geometry::ScreenPoint{
        .m_x_coord = FIRST_X,
        .m_y_coord = base_y,
    });

    const render::FillStyle AREA_FILL{
        .m_color = render::ColorRgba::Rgba(color.m_red, color.m_green, color.m_blue, fill_alpha),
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
    if (!RES) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

/// @brief Emits translucent 3D curtain quads dropping from the foreground ribbon to the baseline.
[[nodiscard]] auto emit_combo_area_3d(std::span<const geometry::ScreenPoint> screen_pts,
                                      double base_y,
                                      render::ColorRgba color,
                                      const ChartFrameContext &ctx,
                                      render::FrameList &frame) -> std::expected<void, ChartError> {
    if (screen_pts.size() < 2U) {
        return {};
    }

    const render::FillStyle CURTAIN_FILL{
        .m_color = render::ColorRgba::Rgba(
            color.m_red, color.m_green, color.m_blue, ctx.m_theme.m_area_fill_alpha),
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle NO_STROKE{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_width = 0.0,
        .m_dash = render::LineDashStyle::SOLID,
    };

    if (screen_pts.size() < 2U) {
        return {};
    }
    for (const auto &[start_pt, end_pt] : std::views::zip(screen_pts, screen_pts.subspan(1U))) {
        const geometry::ScreenPoint F_0 = ctx.m_projection.ProjectPoint(start_pt, 0.0);
        const geometry::ScreenPoint F_1 = ctx.m_projection.ProjectPoint(end_pt, 0.0);
        const geometry::ScreenPoint B_1 = ctx.m_projection.ProjectPoint(
            geometry::ScreenPoint{
                .m_x_coord = end_pt.m_x_coord,
                .m_y_coord = base_y,
            },
            0.0);
        const geometry::ScreenPoint B_0 = ctx.m_projection.ProjectPoint(
            geometry::ScreenPoint{
                .m_x_coord = start_pt.m_x_coord,
                .m_y_coord = base_y,
            },
            0.0);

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
    return {};
}

/// @brief Emits circular vertex markers for a 2D combo overlay line series.
[[nodiscard]] auto emit_combo_markers(std::span<const geometry::ScreenPoint> screen_pts,
                                      render::ColorRgba color,
                                      const ChartTheme &theme,
                                      render::FrameList &frame) -> std::expected<void, ChartError> {
    const render::FillStyle MARKER_FILL{
        .m_color = color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle MARKER_RIM{
        .m_color = theme.m_plot_background_color,
        .m_width = 1.5,
        .m_dash = render::LineDashStyle::SOLID,
    };

    for (const geometry::ScreenPoint &vertex : screen_pts) {
        if (!frame.PushCircle(vertex, theme.m_marker_radius + 0.75, MARKER_FILL, MARKER_RIM)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

/// @brief Emits a 3D foreground ribbon strip for a combo overlay line series.
[[nodiscard]] auto emit_combo_line_3d(std::span<const geometry::ScreenPoint> screen_pts,
                                      LineSeriesMode mode,
                                      double base_y,
                                      render::ColorRgba color,
                                      const ChartFrameContext &ctx,
                                      render::FrameList &frame) -> std::expected<void, ChartError> {
    if (mode == LineSeriesMode::AREA_FILLED) {
        if (const auto AREA_RES = emit_combo_area_3d(screen_pts, base_y, color, ctx, frame);
            !AREA_RES) {
            return std::unexpected(AREA_RES.error());
        }
    }

    const double RIBBON_DEPTH = ctx.m_projection.Config().m_depth_pixels * 0.22;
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
            ctx.m_projection.BuildRibbonQuad(start_pt, end_pt, 0.0, RIBBON_DEPTH, color);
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
    return {};
}

/// @brief Renders a single line/area overlay series in either 2D or 3D mode.
[[nodiscard]] auto render_single_combo_line(const ComboLineSeriesSpec &spec,
                                            std::size_t palette_idx,
                                            bool has_secondary_axis,
                                            const ChartFrameContext &ctx,
                                            std::vector<geometry::ScreenPoint> &screen_scratch,
                                            render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if (!spec.m_visible || spec.m_values.empty()) {
        return {};
    }

    const bool USE_SEC = spec.m_use_secondary_y_axis && has_secondary_axis;
    const geometry::CoordinateTransform &xform =
        USE_SEC ? ctx.m_secondary_transform : ctx.m_primary_transform;
    const geometry::DataBounds &active_bounds =
        USE_SEC ? ctx.m_secondary_bounds : ctx.m_primary_bounds;

    screen_scratch.clear();
    screen_scratch.reserve(spec.m_values.size() + 2U);

    for (const auto &[CAT_IDX, val] : std::views::zip(std::views::iota(0UZ), spec.m_values)) {
        const auto SCREEN_PT = xform.DataToScreen(ds::DataPoint2D{
            .m_x = static_cast<double>(CAT_IDX),
            .m_y = val,
        });
        if (!SCREEN_PT) {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        screen_scratch.push_back(*SCREEN_PT);
    }

    const double CLAMPED_ZERO_Y = std::clamp(0.0, active_bounds.MinY(), active_bounds.MaxY());
    const auto BASELINE_PT = xform.DataToScreen(ds::DataPoint2D{
        .m_x = active_bounds.MinX(),
        .m_y = CLAMPED_ZERO_Y,
    });
    if (!BASELINE_PT) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    const double BASE_Y = BASELINE_PT->m_y_coord;

    const render::ColorRgba COLOR =
        spec.m_custom_color.value_or(ctx.m_theme.SeriesColor(palette_idx));

    if (ctx.m_projection.Is3D()) {
        return emit_combo_line_3d(std::span<const geometry::ScreenPoint>{screen_scratch},
                                  spec.m_mode,
                                  BASE_Y,
                                  COLOR,
                                  ctx,
                                  frame);
    }

    if (spec.m_mode == LineSeriesMode::AREA_FILLED) {
        if (const auto AREA_RES = emit_combo_area_2d(
                screen_scratch, BASE_Y, COLOR, ctx.m_theme.m_area_fill_alpha, frame);
            !AREA_RES) {
            return std::unexpected(AREA_RES.error());
        }
    }

    const std::span<const geometry::ScreenPoint> PTS_SPAN{screen_scratch};

    if (PTS_SPAN.size() >= 2U) {
        const double STROKE_W =
            (spec.m_line_width > 0.0) ? spec.m_line_width : (ctx.m_theme.m_series_line_width + 0.5);
        const render::StrokeStyle LINE_STROKE{
            .m_color = COLOR,
            .m_width = STROKE_W,
            .m_dash = spec.m_dash_style,
        };
        if (!frame.PushPolyline(PTS_SPAN, LINE_STROKE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (spec.m_show_markers) {
        return emit_combo_markers(PTS_SPAN, COLOR, ctx.m_theme, frame);
    }
    return {};
}

/// @brief Renders centered category text labels below the bottom X-axis line.
[[nodiscard]] auto render_combo_category_labels(std::span<const std::string> categories,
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

ChartCombo::ChartCombo(ChartConfig config, CategoricalStackMode column_stack_mode) noexcept
    : IChartBase(std::move(config)), m_stack_mode(column_stack_mode) {}

void ChartCombo::SetCategories(std::span<const std::string> categories) {
    m_categories.assign(categories.begin(), categories.end());
}

auto ChartCombo::AddColumnSeries(CategoricalSeriesSpec spec)
    -> std::expected<std::size_t, ChartError> {
    if (!are_combo_values_finite(std::span<const double>{spec.m_values})) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t NEW_INDEX = m_column_series.size();
    m_column_series.push_back(std::move(spec));
    RebuildLegendEntries();
    return NEW_INDEX;
}

auto ChartCombo::AddLineSeries(ComboLineSeriesSpec spec) -> std::expected<std::size_t, ChartError> {
    if (!are_combo_values_finite(std::span<const double>{spec.m_values})) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t NEW_INDEX = m_line_series.size();
    m_line_series.push_back(std::move(spec));
    RebuildLegendEntries();
    return NEW_INDEX;
}

void ChartCombo::ClearAll() noexcept {
    m_categories.clear();
    m_column_series.clear();
    m_line_series.clear();
    m_legend_entries.clear();
}

void ChartCombo::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_column_series.size() + m_line_series.size());

    for (std::size_t col_idx = 0U; col_idx < m_column_series.size(); ++col_idx) {
        const CategoricalSeriesSpec &col_item = m_column_series.at(col_idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = col_item.m_name,
            .m_color = col_item.m_custom_color.value_or(THEME.SeriesColor(col_idx)),
            .m_visible = col_item.m_visible,
        });
    }

    const std::size_t LINE_COLOR_OFFSET = m_column_series.size();
    for (std::size_t line_idx = 0U; line_idx < m_line_series.size(); ++line_idx) {
        const ComboLineSeriesSpec &line_item = m_line_series.at(line_idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = line_item.m_name,
            .m_color =
                line_item.m_custom_color.value_or(THEME.SeriesColor(LINE_COLOR_OFFSET + line_idx)),
            .m_visible = line_item.m_visible,
        });
    }
}

namespace {

/// @brief Minimum and maximum Y-axis bounds accumulated across primary series.
struct YDomainBounds {
    double m_min = 0.0;
    double m_max = 0.0;
};

/// @brief Computes cumulative positive and negative column heights for one category slot.
[[nodiscard]] YDomainBounds compute_category_stack_bounds(
    std::span<const CategoricalSeriesSpec> col_series, std::size_t cat_idx) noexcept {
    double pos_sum = 0.0;
    double neg_sum = 0.0;

    auto active_series =
        col_series | std::views::filter([cat_idx](const CategoricalSeriesSpec &item) noexcept {
            return item.m_visible && (cat_idx < item.m_values.size());
        });

    for (const CategoricalSeriesSpec &item : active_series) {
        const double VAL = item.m_values.at(cat_idx);
        if (VAL >= 0.0) {
            pos_sum += VAL;
        } else {
            neg_sum += VAL;
        }
    }
    return YDomainBounds{
        .m_min = neg_sum,
        .m_max = pos_sum,
    };
}

/// @brief Computes Y-axis bounds across all categories when columns are stacked.
[[nodiscard]] YDomainBounds compute_stacked_column_bounds(
    std::span<const CategoricalSeriesSpec> col_series, std::size_t category_count) noexcept {
    YDomainBounds bounds;
    for (const std::size_t CAT_IDX : std::views::iota(0UZ, category_count)) {
        const YDomainBounds CAT_BOUNDS = compute_category_stack_bounds(col_series, CAT_IDX);
        bounds.m_min = std::min(bounds.m_min, CAT_BOUNDS.m_min);
        bounds.m_max = std::max(bounds.m_max, CAT_BOUNDS.m_max);
    }
    return bounds;
}

/// @brief Computes Y-axis bounds across all visible column series when grouped.
[[nodiscard]] YDomainBounds compute_grouped_column_bounds(
    std::span<const CategoricalSeriesSpec> col_series) noexcept {
    YDomainBounds bounds;
    auto visible_values = col_series | std::views::filter(&CategoricalSeriesSpec::m_visible) |
                          std::views::transform(&CategoricalSeriesSpec::m_values) |
                          std::views::join;

    for (const double VAL : visible_values) {
        bounds.m_min = std::min(bounds.m_min, VAL);
        bounds.m_max = std::max(bounds.m_max, VAL);
    }
    return bounds;
}

/// @brief Expands primary Y-axis bounds with visible line series when no secondary axis exists.
[[nodiscard]] YDomainBounds merge_primary_line_bounds(
    YDomainBounds current, std::span<const ComboLineSeriesSpec> line_series) noexcept {
    auto visible_values = line_series | std::views::filter(&ComboLineSeriesSpec::m_visible) |
                          std::views::transform(&ComboLineSeriesSpec::m_values) | std::views::join;

    for (const double VAL : visible_values) {
        current.m_min = std::min(current.m_min, VAL);
        current.m_max = std::max(current.m_max, VAL);
    }
    return current;
}

}  // namespace

auto ChartCombo::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    const std::size_t CAT_COUNT =
        infer_combo_category_count(std::span<const std::string>{m_categories},
                                   std::span<const CategoricalSeriesSpec>{m_column_series},
                                   std::span<const ComboLineSeriesSpec>{m_line_series});

    if (CAT_COUNT == 0U || (m_column_series.empty() && m_line_series.empty())) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const std::span<const CategoricalSeriesSpec> COL_SPAN{m_column_series};
    YDomainBounds y_range = (m_stack_mode == CategoricalStackMode::STACKED)
                                ? compute_stacked_column_bounds(COL_SPAN, CAT_COUNT)
                                : compute_grouped_column_bounds(COL_SPAN);

    if (!GetConfig().m_has_secondary_y_axis) {
        y_range =
            merge_primary_line_bounds(y_range, std::span<const ComboLineSeriesSpec>{m_line_series});
    }

    if (y_range.m_min >= y_range.m_max) {
        y_range.m_max = y_range.m_min + 1.0;
    }

    const auto BOUNDS_RES = geometry::DataBounds::Create(-0.5,
                                                         static_cast<double>(CAT_COUNT) - 0.5,
                                                         y_range.m_min,
                                                         y_range.m_max);
    if (!BOUNDS_RES) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

auto ChartCombo::ComputeSecondaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    if (!GetConfig().m_has_secondary_y_axis || m_line_series.empty()) {
        return IChartBase::ComputeSecondaryBounds();
    }

    bool found_sample = false;
    double min_y = 0.0;
    double max_y = 1.0;

    for (const ComboLineSeriesSpec &line_item : m_line_series) {
        if (!line_item.m_visible || !line_item.m_use_secondary_y_axis) {
            continue;
        }
        for (const double VAL : line_item.m_values) {
            if (!found_sample) {
                min_y = VAL;
                max_y = VAL;
                found_sample = true;
            } else {
                min_y = std::min(min_y, VAL);
                max_y = std::max(max_y, VAL);
            }
        }
    }

    if (!found_sample) {
        return IChartBase::ComputeSecondaryBounds();
    }
    if (min_y >= max_y) {
        min_y -= 1.0;
        max_y += 1.0;
    }

    const std::size_t CAT_COUNT =
        infer_combo_category_count(std::span<const std::string>{m_categories},
                                   std::span<const CategoricalSeriesSpec>{m_column_series},
                                   std::span<const ComboLineSeriesSpec>{m_line_series});
    const double X_MAX = (CAT_COUNT > 0U) ? (static_cast<double>(CAT_COUNT) - 0.5) : 1.0;

    const auto SEC_BOUNDS = geometry::DataBounds::Create(-0.5, X_MAX, min_y, max_y);
    if (!SEC_BOUNDS) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *SEC_BOUNDS;
}

auto ChartCombo::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const std::size_t CAT_COUNT =
        infer_combo_category_count(std::span<const std::string>{m_categories},
                                   std::span<const CategoricalSeriesSpec>{m_column_series},
                                   std::span<const ComboLineSeriesSpec>{m_line_series});
    if (CAT_COUNT == 0U) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    if (const auto COL_RES =
            render_combo_columns(std::span<const CategoricalSeriesSpec>{m_column_series},
                                 CAT_COUNT,
                                 m_stack_mode,
                                 ctx,
                                 frame);
        !COL_RES) {
        return std::unexpected(COL_RES.error());
    }

    const std::size_t PALETTE_OFFSET = m_column_series.size();
    const bool HAS_SEC_AXIS = GetConfig().m_has_secondary_y_axis;

    for (std::size_t line_idx = 0U; line_idx < m_line_series.size(); ++line_idx) {
        if (const auto LINE_RES = render_single_combo_line(m_line_series.at(line_idx),
                                                           PALETTE_OFFSET + line_idx,
                                                           HAS_SEC_AXIS,
                                                           ctx,
                                                           m_screen_scratch,
                                                           frame);
            !LINE_RES) {
            return std::unexpected(LINE_RES.error());
        }
    }

    if (!m_categories.empty()) {
        frame.PushResetClip();
        const auto LABEL_RES =
            render_combo_category_labels(std::span<const std::string>{m_categories}, ctx, frame);
        frame.PushClip(ctx.m_effective_viewport.GetPlotRect());
        if (!LABEL_RES) {
            return std::unexpected(LABEL_RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
