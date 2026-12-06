// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_contour.cpp
// Purpose:     Implementation of 2D Scientific Marching Squares Contour kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_contour.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/axis_scale.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/utilities/sanitize.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

constexpr std::size_t MIN_LEVELS = 2U;
constexpr std::size_t MAX_LEVELS = 64U;

struct ScalarRange {
    double m_min = 0.0;
    double m_max = 1.0;
};

[[nodiscard]] render::ColorRgba to_render_rgba(utilities::RgbaColor util_color) noexcept {
    return render::ColorRgba::Rgba(util_color.m_red,
                                   util_color.m_green,
                                   util_color.m_blue,
                                   util_color.m_alpha);
}

[[nodiscard]] bool is_strictly_increasing(std::span<const double> coords) noexcept {
    if (coords.size() < 2U) {
        return false;
    }
    return std::ranges::all_of(std::views::zip(coords, coords.subspan(1U)),
                               [](const auto &pair_vals) noexcept {
                                   const auto &[prev_val, next_val] = pair_vals;
                                   return std::isfinite(prev_val) && std::isfinite(next_val) &&
                                          (next_val > prev_val);
                               });
}

[[nodiscard]] auto resolve_contour_range(std::span<const double> values,
                                         const ContourOptions &options) noexcept
    -> std::expected<ScalarRange, ChartError> {
    if (values.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    const auto [MIN_IT, MAX_IT] = std::ranges::minmax_element(values);
    double min_val = options.m_min_level_override.value_or(*MIN_IT);
    double max_val = options.m_max_level_override.value_or(*MAX_IT);
    if (!std::isfinite(min_val) || !std::isfinite(max_val)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (max_val <= min_val) {
        max_val = min_val + 1.0;
    }
    return ScalarRange{
        .m_min = min_val,
        .m_max = max_val,
    };
}

}  // namespace

ChartContour::ChartContour(ChartConfig config, ContourOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {}

auto ChartContour::SetOptions(ContourOptions options) -> std::expected<void, ChartError> {
    if (options.m_level_count < MIN_LEVELS || options.m_level_count > MAX_LEVELS ||
        !std::isfinite(options.m_line_width_px) || options.m_line_width_px <= 0.0) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_options = options;
    RebuildLegendEntries();
    return {};
}

auto ChartContour::SetGrid(std::span<const double> x_coords,
                           std::span<const double> y_coords,
                           std::span<const double> row_major_values)
    -> std::expected<void, ChartError> {
    if (!is_strictly_increasing(x_coords) || !is_strictly_increasing(y_coords)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const auto TOTAL_RES = utilities::checked_mul_size(y_coords.size(), x_coords.size());
    if (!TOTAL_RES || *TOTAL_RES != row_major_values.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const bool ALL_FINITE = std::ranges::all_of(row_major_values, [](double val) noexcept {
        return std::isfinite(val);
    });
    if (!ALL_FINITE) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    m_x_coords.assign(x_coords.begin(), x_coords.end());
    m_y_coords.assign(y_coords.begin(), y_coords.end());
    m_values.assign(row_major_values.begin(), row_major_values.end());
    RebuildLegendEntries();
    return {};
}

auto ChartContour::SetUniformGrid(std::size_t rows,
                                  std::size_t cols,
                                  double x_min,
                                  double x_max,
                                  double y_min,
                                  double y_max,
                                  std::span<const double> row_major_values)
    -> std::expected<void, ChartError> {
    if (rows < 2U || cols < 2U || !std::isfinite(x_min) || !std::isfinite(x_max) ||
        !std::isfinite(y_min) || !std::isfinite(y_max) || x_max <= x_min || y_max <= y_min)
        [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const auto TOTAL_RES = utilities::checked_mul_size(rows, cols);
    if (!TOTAL_RES || *TOTAL_RES != row_major_values.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    std::vector<double> x_axis(cols, 0.0);
    std::vector<double> y_axis(rows, 0.0);
    const double STEP_X = (x_max - x_min) / static_cast<double>(cols - 1U);
    const double STEP_Y = (y_max - y_min) / static_cast<double>(rows - 1U);
    for (std::size_t col_idx = 0U; col_idx < cols; ++col_idx) {
        x_axis.at(col_idx) = x_min + (static_cast<double>(col_idx) * STEP_X);
    }
    for (std::size_t row_idx = 0U; row_idx < rows; ++row_idx) {
        y_axis.at(row_idx) = y_min + (static_cast<double>(row_idx) * STEP_Y);
    }
    return SetGrid(std::span<const double>{x_axis},
                   std::span<const double>{y_axis},
                   row_major_values);
}

void ChartContour::ClearGrid() noexcept {
    m_x_coords.clear();
    m_y_coords.clear();
    m_values.clear();
    m_legend_entries.clear();
}

void ChartContour::RebuildLegendEntries() {
    m_legend_entries.clear();
    const auto RANGE = resolve_contour_range(std::span<const double>{m_values}, m_options);
    if (!RANGE) {
        return;
    }

    const double MID_VAL = 0.5 * (RANGE->m_min + RANGE->m_max);
    const double STEP =
        (RANGE->m_max - RANGE->m_min) / static_cast<double>(m_options.m_level_count);
    m_legend_entries.reserve(3U);
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Low " + AxisScale::FormatTickValue(RANGE->m_min, STEP),
        .m_color = to_render_rgba(utilities::sample_color_ramp(m_options.m_color_ramp, 0.05)),
        .m_visible = true,
    });
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Mid " + AxisScale::FormatTickValue(MID_VAL, STEP),
        .m_color = to_render_rgba(utilities::sample_color_ramp(m_options.m_color_ramp, 0.50)),
        .m_visible = true,
    });
    m_legend_entries.push_back(LegendEntry{
        .m_label = "High " + AxisScale::FormatTickValue(RANGE->m_max, STEP),
        .m_color = to_render_rgba(utilities::sample_color_ramp(m_options.m_color_ramp, 0.95)),
        .m_visible = true,
    });
}

auto ChartContour::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    if (m_x_coords.size() < 2U || m_y_coords.size() < 2U || m_values.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    const auto BOUNDS_RES = geometry::DataBounds::Create(m_x_coords.front(),
                                                         m_x_coords.back(),
                                                         m_y_coords.front(),
                                                         m_y_coords.back());
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

[[nodiscard]] static auto emit_contour_filled_bands(
    std::span<const double> x_span,
    std::span<const double> y_span,
    std::span<const double> val_span,
    ScalarRange range,
    std::size_t level_count,
    double level_step,
    const ContourOptions &options,
    const ChartFrameContext &ctx,
    std::vector<utilities::ContourCellPolygon> &polygon_scratch,
    render::FrameList &frame) -> std::expected<void, ChartError> {
    const render::StrokeStyle NO_EDGE{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_width = 0.0,
        .m_dash = render::LineDashStyle::SOLID,
    };
    std::array<geometry::ScreenPoint, utilities::ContourCellPolygon::MAX_VERTICES> screen_poly{};

    for (std::size_t band_idx = 0U; band_idx < level_count; ++band_idx) {
        const double LOW_LVL = range.m_min + (static_cast<double>(band_idx) * level_step);
        const double HIGH_LVL = LOW_LVL + level_step;
        const double NORM_T =
            (static_cast<double>(band_idx) + 0.5) / static_cast<double>(level_count);
        const render::FillStyle BAND_FILL{
            .m_color = to_render_rgba(utilities::sample_color_ramp(options.m_color_ramp, NORM_T)),
            .m_mode = render::FillMode::SOLID,
        };

        const auto POLY_RES = utilities::extract_iso_band_polygons(
            x_span, y_span, val_span, LOW_LVL, HIGH_LVL, polygon_scratch);
        if (!POLY_RES) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }

        for (const utilities::ContourCellPolygon &cell_poly : polygon_scratch) {
            const auto VERTS = cell_poly.Vertices();
            std::size_t vtx_idx = 0U;
            for (const utilities::ContourPoint2D &vtx : VERTS) {
                const auto SCR = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
                    .m_x = vtx.m_x,
                    .m_y = vtx.m_y,
                });
                if (!SCR) [[unlikely]] {
                    return std::unexpected(ChartError::GEOMETRY_FAILURE);
                }
                screen_poly.at(vtx_idx) = *SCR;
                ++vtx_idx;
            }
            if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{screen_poly.data(),
                                                                          VERTS.size()},
                                   BAND_FILL,
                                   NO_EDGE)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }
    return {};
}

[[nodiscard]] static auto emit_contour_level_label(
    std::span<const utilities::ContourSegment2D> segments,
    double iso_val,
    double level_step,
    double norm_t,
    render::ColorRgba line_color,
    const ContourOptions &options,
    const ChartFrameContext &ctx,
    render::FrameList &frame) -> std::expected<void, ChartError> {
    const utilities::ContourSegment2D &mid_seg = segments.subspan(segments.size() / 2U, 1U).front();
    const auto LABEL_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = 0.5 * (mid_seg.m_start.m_x + mid_seg.m_end.m_x),
        .m_y = 0.5 * (mid_seg.m_start.m_y + mid_seg.m_end.m_y),
    });
    if (!LABEL_PT) {
        return {};
    }
    std::array<char, 32> label_buf{};
    const std::string_view LABEL_VIEW =
        AxisScale::FormatTickValueTo(std::span<char>{label_buf}, iso_val, level_step);
    const render::ColorRgba TEXT_COL =
        (options.m_render_mode == ContourRenderMode::LINES_ONLY)
            ? line_color
            : to_render_rgba(utilities::contrasting_text_color(
                  utilities::sample_color_ramp(options.m_color_ramp, norm_t)));
    if (!frame.PushText(*LABEL_PT,
                        LABEL_VIEW,
                        std::max(7.5, ctx.m_theme.m_axis_label_font_pt * 0.85),
                        TEXT_COL,
                        render::TextAlign::CENTER,
                        render::TextBaseline::MIDDLE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] static auto emit_contour_iso_lines(
    std::span<const double> x_span,
    std::span<const double> y_span,
    std::span<const double> val_span,
    ScalarRange range,
    std::size_t level_count,
    double level_step,
    const ContourOptions &options,
    const ChartFrameContext &ctx,
    std::vector<utilities::ContourSegment2D> &segment_scratch,
    render::FrameList &frame) -> std::expected<void, ChartError> {
    for (std::size_t lvl_idx = 1U; lvl_idx < level_count; ++lvl_idx) {
        const double ISO_VAL = range.m_min + (static_cast<double>(lvl_idx) * level_step);
        const double NORM_T = static_cast<double>(lvl_idx) / static_cast<double>(level_count);

        const auto SEG_RES =
            utilities::extract_iso_segments(x_span, y_span, val_span, ISO_VAL, segment_scratch);
        if (!SEG_RES) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        if (segment_scratch.empty()) {
            continue;
        }

        const render::ColorRgba LINE_COLOR =
            (options.m_render_mode == ContourRenderMode::LINES_ONLY)
                ? to_render_rgba(utilities::sample_color_ramp(options.m_color_ramp, NORM_T))
                : render::ColorRgba::Rgba(18U, 24U, 34U, 155U);
        const render::StrokeStyle LINE_STROKE{
            .m_color = LINE_COLOR,
            .m_width =
                ((lvl_idx % 2U) == 0U) ? (options.m_line_width_px * 1.25) : options.m_line_width_px,
            .m_dash = render::LineDashStyle::SOLID,
        };

        for (const utilities::ContourSegment2D &seg : segment_scratch) {
            const auto START_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
                .m_x = seg.m_start.m_x,
                .m_y = seg.m_start.m_y,
            });
            const auto END_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
                .m_x = seg.m_end.m_x,
                .m_y = seg.m_end.m_y,
            });
            if (!START_PT || !END_PT) [[unlikely]] {
                return std::unexpected(ChartError::GEOMETRY_FAILURE);
            }
            if (!frame.PushLine(
                    geometry::ScreenSegment{
                        .m_start = *START_PT,
                        .m_end = *END_PT,
                    },
                    LINE_STROKE)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }

        if (options.m_show_level_labels && ((lvl_idx % 2U) == 0U)) {
            if (const auto LBL_RES = emit_contour_level_label(
                    std::span<const utilities::ContourSegment2D>{segment_scratch},
                    ISO_VAL,
                    level_step,
                    NORM_T,
                    LINE_COLOR,
                    options,
                    ctx,
                    frame);
                !LBL_RES) [[unlikely]] {
                return std::unexpected(LBL_RES.error());
            }
        }
    }
    return {};
}

auto ChartContour::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const auto RANGE_RES = resolve_contour_range(std::span<const double>{m_values}, m_options);
    if (!RANGE_RES) [[unlikely]] {
        return std::unexpected(RANGE_RES.error());
    }

    const std::size_t LEVEL_COUNT = std::clamp(m_options.m_level_count, MIN_LEVELS, MAX_LEVELS);
    const double LEVEL_STEP =
        (RANGE_RES->m_max - RANGE_RES->m_min) / static_cast<double>(LEVEL_COUNT);
    const std::span<const double> X_SPAN{m_x_coords};
    const std::span<const double> Y_SPAN{m_y_coords};
    const std::span<const double> VAL_SPAN{m_values};

    if (m_options.m_render_mode != ContourRenderMode::LINES_ONLY) {
        if (const auto BAND_RES = emit_contour_filled_bands(X_SPAN,
                                                            Y_SPAN,
                                                            VAL_SPAN,
                                                            *RANGE_RES,
                                                            LEVEL_COUNT,
                                                            LEVEL_STEP,
                                                            m_options,
                                                            ctx,
                                                            m_polygon_scratch,
                                                            frame);
            !BAND_RES) [[unlikely]] {
            return std::unexpected(BAND_RES.error());
        }
    }

    if (m_options.m_render_mode != ContourRenderMode::FILLED_ONLY) {
        if (const auto LINE_RES = emit_contour_iso_lines(X_SPAN,
                                                         Y_SPAN,
                                                         VAL_SPAN,
                                                         *RANGE_RES,
                                                         LEVEL_COUNT,
                                                         LEVEL_STEP,
                                                         m_options,
                                                         ctx,
                                                         m_segment_scratch,
                                                         frame);
            !LINE_RES) [[unlikely]] {
            return std::unexpected(LINE_RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
