// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_heatmap.cpp
// Purpose:     Implementation of 2D & 3D Matrix Heatmap chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_heatmap.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/utilities/sanitize.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <iterator>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

constexpr std::size_t RAMP_STOP_COUNT = 5U;
using ColorStopArray = std::array<render::ColorRgba, RAMP_STOP_COUNT>;

struct ScalarRange {
    double m_min = 0.0;
    double m_max = 1.0;
};

[[nodiscard]] constexpr std::uint8_t lerp_channel(std::uint8_t start_val,
                                                  std::uint8_t end_val,
                                                  double ratio) noexcept {
    const double BLENDED =
        static_cast<double>(start_val) +
        (ratio * (static_cast<double>(end_val) - static_cast<double>(start_val)));
    return static_cast<std::uint8_t>(std::clamp(std::lround(BLENDED), 0L, 255L));
}

[[nodiscard]] constexpr render::ColorRgba lerp_rgba(render::ColorRgba start_color,
                                                    render::ColorRgba end_color,
                                                    double ratio) noexcept {
    return render::ColorRgba::Rgba(lerp_channel(start_color.m_red, end_color.m_red, ratio),
                                   lerp_channel(start_color.m_green, end_color.m_green, ratio),
                                   lerp_channel(start_color.m_blue, end_color.m_blue, ratio),
                                   lerp_channel(start_color.m_alpha, end_color.m_alpha, ratio));
}

[[nodiscard]] constexpr ColorStopArray select_ramp_stops(HeatmapColorRamp ramp) noexcept {
    switch (ramp) {
        case HeatmapColorRamp::VIRIDIS:
            return ColorStopArray{
                render::ColorRgba::Rgb(68U, 1U, 84U),
                render::ColorRgba::Rgb(59U, 82U, 139U),
                render::ColorRgba::Rgb(33U, 145U, 140U),
                render::ColorRgba::Rgb(94U, 201U, 98U),
                render::ColorRgba::Rgb(253U, 231U, 37U),
            };
        case HeatmapColorRamp::PLASMA:
            return ColorStopArray{
                render::ColorRgba::Rgb(13U, 8U, 135U),
                render::ColorRgba::Rgb(126U, 3U, 168U),
                render::ColorRgba::Rgb(204U, 71U, 120U),
                render::ColorRgba::Rgb(248U, 149U, 64U),
                render::ColorRgba::Rgb(240U, 249U, 33U),
            };
        case HeatmapColorRamp::THERMAL:
            return ColorStopArray{
                render::ColorRgba::Rgb(16U, 16U, 24U),
                render::ColorRgba::Rgb(128U, 18U, 36U),
                render::ColorRgba::Rgb(220U, 78U, 24U),
                render::ColorRgba::Rgb(250U, 186U, 38U),
                render::ColorRgba::Rgb(255U, 252U, 224U),
            };
        case HeatmapColorRamp::DIVERGING_COOL_WARM:
            return ColorStopArray{
                render::ColorRgba::Rgb(44U, 105U, 176U),
                render::ColorRgba::Rgb(146U, 187U, 226U),
                render::ColorRgba::Rgb(244U, 244U, 242U),
                render::ColorRgba::Rgb(235U, 142U, 118U),
                render::ColorRgba::Rgb(180U, 34U, 46U),
            };
    }
    return select_ramp_stops(HeatmapColorRamp::VIRIDIS);
}

[[nodiscard]] render::ColorRgba sample_color_ramp(HeatmapColorRamp ramp,
                                                  double normalized_t) noexcept {
    const double CLAMPED_T = std::clamp(normalized_t, 0.0, 1.0);
    const ColorStopArray STOPS = select_ramp_stops(ramp);
    constexpr auto MAX_SEGMENT = static_cast<double>(RAMP_STOP_COUNT - 1U);
    const double SCALED = CLAMPED_T * MAX_SEGMENT;
    const std::size_t LOWER_IDX =
        std::min(static_cast<std::size_t>(std::floor(SCALED)), RAMP_STOP_COUNT - 2U);
    const double LOCAL_T = SCALED - static_cast<double>(LOWER_IDX);
    return lerp_rgba(STOPS.at(LOWER_IDX), STOPS.at(LOWER_IDX + 1U), LOCAL_T);
}

[[nodiscard]] render::ColorRgba contrasting_label_color(render::ColorRgba bg_color) noexcept {
    const double LUMINANCE = (0.299 * static_cast<double>(bg_color.m_red)) +
                             (0.587 * static_cast<double>(bg_color.m_green)) +
                             (0.114 * static_cast<double>(bg_color.m_blue));
    return (LUMINANCE >= 145.0) ? render::ColorRgba::Rgb(18U, 22U, 30U)
                                : render::ColorRgba::Rgb(245U, 247U, 250U);
}

[[nodiscard]] bool are_matrix_values_finite(std::span<const double> values) noexcept {
    return std::ranges::all_of(values, [](double val) noexcept { return std::isfinite(val); });
}

[[nodiscard]] auto resolve_scalar_range(std::span<const double> values,
                                        const HeatmapOptions &options) noexcept
    -> std::expected<ScalarRange, ChartError> {
    if (values.empty()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    const auto [MIN_IT, MAX_IT] = std::ranges::minmax_element(values);
    const double MIN_VAL = options.m_min_value_override.value_or(*MIN_IT);
    const double MAX_VAL = options.m_max_value_override.value_or(*MAX_IT);
    if (!std::isfinite(MIN_VAL) || !std::isfinite(MAX_VAL) || (MIN_VAL > MAX_VAL)) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    return ScalarRange{
        .m_min = MIN_VAL,
        .m_max = MAX_VAL,
    };
}

[[nodiscard]] auto project_cell_rect(const geometry::CoordinateTransform &transform,
                                     std::size_t row,
                                     std::size_t col,
                                     double cell_gap_px) noexcept
    -> std::expected<geometry::RectBounds, ChartError> {
    const auto COL_CENTER = static_cast<double>(col);
    const auto ROW_CENTER = static_cast<double>(row);
    const auto TOP_LEFT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = COL_CENTER - 0.5,
        .m_y = ROW_CENTER + 0.5,
    });
    const auto BOT_RIGHT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = COL_CENTER + 0.5,
        .m_y = ROW_CENTER - 0.5,
    });
    if (!TOP_LEFT || !BOT_RIGHT) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const double RAW_LEFT = std::min(TOP_LEFT->m_x_coord, BOT_RIGHT->m_x_coord);
    const double RAW_TOP = std::min(TOP_LEFT->m_y_coord, BOT_RIGHT->m_y_coord);
    const double RAW_WIDTH = std::abs(BOT_RIGHT->m_x_coord - TOP_LEFT->m_x_coord);
    const double RAW_HEIGHT = std::abs(BOT_RIGHT->m_y_coord - TOP_LEFT->m_y_coord);

    const double HALF_GAP = std::clamp(cell_gap_px, 0.0, 6.0) * 0.5;
    return geometry::RectBounds{
        .m_left = RAW_LEFT + HALF_GAP,
        .m_top = RAW_TOP + HALF_GAP,
        .m_width = std::max(1.0, RAW_WIDTH - (HALF_GAP * 2.0)),
        .m_height = std::max(1.0, RAW_HEIGHT - (HALF_GAP * 2.0)),
    };
}

[[nodiscard]] auto emit_heatmap_cell_box(const geometry::RectBounds &cell_rect,
                                         render::ColorRgba cell_color,
                                         double normalized_t,
                                         double max_extrude_depth_px,
                                         const ChartFrameContext &ctx,
                                         render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const render::StrokeStyle BORDER_STROKE{
        .m_color = ChartTheme::AdjustBrightness(cell_color, 0.85),
        .m_width = 0.8,
        .m_dash = render::LineDashStyle::SOLID,
    };

    if (!ctx.m_projection.Is3D()) {
        const render::FillStyle FILL{
            .m_color = cell_color,
            .m_mode = render::FillMode::SOLID,
        };
        if (!frame.PushRect(cell_rect, FILL, BORDER_STROKE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        return {};
    }

    const double SAFE_MAX_DEPTH = std::clamp(max_extrude_depth_px, 2.0, 96.0);
    const double CELL_DEPTH = std::max(2.0, normalized_t * SAFE_MAX_DEPTH);
    const Prism3DFaces PRISM =
        ctx.m_projection.BuildPrismFaces(cell_rect, 0.0, CELL_DEPTH, cell_color);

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

    if (!frame.PushPolygon(PRISM.m_right_quad, RIGHT_FILL, BORDER_STROKE) ||
        !frame.PushPolygon(PRISM.m_top_quad, TOP_FILL, BORDER_STROKE) ||
        !frame.PushRect(PRISM.m_front_rect, FRONT_FILL, BORDER_STROKE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto emit_cell_value_annotation(const geometry::RectBounds &cell_rect,
                                              double raw_value,
                                              render::ColorRgba cell_color,
                                              const ChartTheme &theme,
                                              render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if ((cell_rect.m_width < 22.0) || (cell_rect.m_height < 14.0)) {
        return {};
    }
    std::array<char, 48> label_buf{};
    const auto FMT_RES = std::format_to_n(label_buf.data(), label_buf.size(), "{:.2g}", raw_value);
    const auto WRITTEN = static_cast<std::size_t>(std::distance(label_buf.data(), FMT_RES.out));
    const std::string_view LABEL{label_buf.data(), WRITTEN};
    const geometry::ScreenPoint CENTER_PT{
        .m_x_coord = cell_rect.m_left + (cell_rect.m_width * 0.5),
        .m_y_coord = cell_rect.m_top + (cell_rect.m_height * 0.5),
    };
    if (!frame.PushText(CENTER_PT,
                        LABEL,
                        std::max(7.5, theme.m_axis_label_font_pt - 1.0),
                        contrasting_label_color(cell_color),
                        render::TextAlign::CENTER,
                        render::TextBaseline::MIDDLE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto render_heatmap_axis_labels(std::span<const std::string> x_labels,
                                              std::span<const std::string> y_labels,
                                              std::size_t cols,
                                              std::size_t rows,
                                              const ChartFrameContext &ctx,
                                              render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();

    auto valid_x = std::views::zip(std::views::iota(0UZ), x_labels) |
                   std::views::filter([cols](const auto &entry) noexcept {
                       const auto &[col_idx, label] = entry;
                       return (col_idx < cols) && !label.empty();
                   });

    for (const auto &[COL_IDX, label] : valid_x) {
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = static_cast<double>(COL_IDX),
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

    auto valid_y = std::views::zip(std::views::iota(0UZ), y_labels) |
                   std::views::filter([rows](const auto &entry) noexcept {
                       const auto &[row_idx, label] = entry;
                       return (row_idx < rows) && !label.empty();
                   });

    for (const auto &[ROW_IDX, label] : valid_y) {
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = ctx.m_primary_bounds.MinX(),
            .m_y = static_cast<double>(ROW_IDX),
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

ChartHeatmap::ChartHeatmap(ChartConfig config, HeatmapOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {
    RebuildLegendEntries();
}

void ChartHeatmap::SetOptions(HeatmapOptions options) {
    m_options = options;
    RebuildLegendEntries();
}

void ChartHeatmap::SetXLabels(std::span<const std::string> labels) {
    m_x_labels.assign(labels.begin(), labels.end());
}

void ChartHeatmap::SetYLabels(std::span<const std::string> labels) {
    m_y_labels.assign(labels.begin(), labels.end());
}

auto ChartHeatmap::SetMatrix(std::size_t rows,
                             std::size_t cols,
                             std::span<const double> row_major_values)
    -> std::expected<void, ChartError> {
    if ((rows == 0U) || (cols == 0U)) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const auto TOTAL_CELLS = utilities::checked_mul_size(rows, cols);
    if (!TOTAL_CELLS || !utilities::checked_mul_size(*TOTAL_CELLS, sizeof(double)) ||
        (row_major_values.size() != *TOTAL_CELLS) || !are_matrix_values_finite(row_major_values)) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    m_rows = rows;
    m_cols = cols;
    m_values.assign(row_major_values.begin(), row_major_values.end());
    RebuildLegendEntries();
    return {};
}

auto ChartHeatmap::UpdateCell(std::size_t row, std::size_t col, double value)
    -> std::expected<void, ChartError> {
    if ((row >= m_rows) || (col >= m_cols) || !std::isfinite(value)) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_values.at((row * m_cols) + col) = value;
    return {};
}

void ChartHeatmap::ClearMatrix() noexcept {
    m_rows = 0U;
    m_cols = 0U;
    m_values.clear();
    m_x_labels.clear();
    m_y_labels.clear();
}

void ChartHeatmap::RebuildLegendEntries() {
    m_legend_entries.clear();
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Low Intensity",
        .m_color = sample_color_ramp(m_options.m_color_ramp, 0.05),
        .m_visible = true,
    });
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Mid Intensity",
        .m_color = sample_color_ramp(m_options.m_color_ramp, 0.50),
        .m_visible = true,
    });
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Peak Intensity",
        .m_color = sample_color_ramp(m_options.m_color_ramp, 0.95),
        .m_visible = true,
    });
}

auto ChartHeatmap::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    if ((m_rows == 0U) || (m_cols == 0U) || m_values.empty()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    const auto BOUNDS_RES = geometry::DataBounds::Create(-0.5,
                                                         static_cast<double>(m_cols) - 0.5,
                                                         -0.5,
                                                         static_cast<double>(m_rows) - 0.5);
    if (!BOUNDS_RES) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

auto ChartHeatmap::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const auto RANGE_RES = resolve_scalar_range(m_values, m_options);
    if (!RANGE_RES) {
        return std::unexpected(RANGE_RES.error());
    }
    const double VALUE_SPAN = RANGE_RES->m_max - RANGE_RES->m_min;

    // Iterate top-to-bottom in row space so 3D oblique extrusions (+X, -Y) draw back-to-front.
    for (const std::size_t ROW_IDX : std::views::iota(0UZ, m_rows) | std::views::reverse) {
        for (const std::size_t COL_IDX : std::views::iota(0UZ, m_cols)) {
            const double RAW_VALUE = m_values.at((ROW_IDX * m_cols) + COL_IDX);
            const double NORMALIZED_T =
                (VALUE_SPAN > 0.0) ? ((RAW_VALUE - RANGE_RES->m_min) / VALUE_SPAN) : 0.5;
            const render::ColorRgba CELL_COLOR =
                sample_color_ramp(m_options.m_color_ramp, NORMALIZED_T);

            const auto RECT_RES = project_cell_rect(ctx.m_primary_transform,
                                                    ROW_IDX,
                                                    COL_IDX,
                                                    m_options.m_cell_gap_px);
            if (!RECT_RES) {
                return std::unexpected(RECT_RES.error());
            }

            if (const auto BOX_RES = emit_heatmap_cell_box(*RECT_RES,
                                                           CELL_COLOR,
                                                           NORMALIZED_T,
                                                           m_options.m_max_extrude_depth_px,
                                                           ctx,
                                                           frame);
                !BOX_RES) {
                return std::unexpected(BOX_RES.error());
            }

            if (m_options.m_show_cell_values) {
                if (const auto TEXT_RES = emit_cell_value_annotation(
                        *RECT_RES, RAW_VALUE, CELL_COLOR, ctx.m_theme, frame);
                    !TEXT_RES) {
                    return std::unexpected(TEXT_RES.error());
                }
            }
        }
    }

    if (m_options.m_show_axis_labels) {
        if (const auto AXIS_RES =
                render_heatmap_axis_labels(m_x_labels, m_y_labels, m_cols, m_rows, ctx, frame);
            !AXIS_RES) {
            return std::unexpected(AXIS_RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
