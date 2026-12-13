// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_pie.cpp
// Purpose:     Implementation of 2D & 3D Pie and Annular Doughnut chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_pie.hpp"

#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <iterator>
#include <numbers>
#include <ranges>
#include <string_view>
#include <utility>

namespace chartplus::kernel {

namespace {

constexpr double TWO_PI = 2.0 * std::numbers::pi;
constexpr double DEG_TO_RAD = std::numbers::pi / 180.0;
constexpr std::size_t EXTRUDE_ARC_STEPS = 24U;

struct ResolvedPieSlice {
    std::string_view m_label;
    double m_fraction = 0.0;
    double m_start_rad = 0.0;
    double m_sweep_rad = 0.0;
    geometry::ScreenPoint m_center;
    render::ColorRgba m_color;
};

[[nodiscard]] bool is_slice_valid(const PieSliceSpec &slice) noexcept {
    return std::isfinite(slice.m_value) && (slice.m_value >= 0.0);
}

[[nodiscard]] render::ColorRgba resolve_slice_color(const PieSliceSpec &slice,
                                                    const ChartTheme &theme,
                                                    std::size_t slice_idx) noexcept {
    return slice.m_custom_color.value_or(theme.SeriesColor(slice_idx));
}

[[nodiscard]] double sum_visible_slice_values(std::span<const PieSliceSpec> slices) noexcept {
    double total = 0.0;
    for (const PieSliceSpec &slice : slices) {
        if (slice.m_visible && slice.m_value > 0.0) {
            total += slice.m_value;
        }
    }
    return total;
}

[[nodiscard]] geometry::ScreenPoint polar_offset(const geometry::ScreenPoint &origin,
                                                 double radius,
                                                 double angle_rad) noexcept {
    return geometry::ScreenPoint{
        .m_x_coord = origin.m_x_coord + (radius * std::cos(angle_rad)),
        .m_y_coord = origin.m_y_coord + (radius * std::sin(angle_rad)),
    };
}

[[nodiscard]] auto emit_3d_arc_wall(const geometry::ScreenPoint &top_center,
                                    double depth_px,
                                    double radius,
                                    double start_rad,
                                    double sweep_rad,
                                    render::ColorRgba wall_color,
                                    const render::StrokeStyle &edge_stroke,
                                    render::FrameList &frame) -> std::expected<void, ChartError> {
    const std::size_t STEPS = std::max<std::size_t>(4U,
                                                    static_cast<std::size_t>(std::ceil(
                                                        (std::abs(sweep_rad) / TWO_PI) *
                                                        static_cast<double>(EXTRUDE_ARC_STEPS))));
    const double ANGLE_STEP = sweep_rad / static_cast<double>(STEPS);

    geometry::ScreenPoint prev_top = polar_offset(top_center, radius, start_rad);
    for (std::size_t step_idx = 0U; step_idx < STEPS; ++step_idx) {
        const double ANG_1 = start_rad + (static_cast<double>(step_idx + 1U) * ANGLE_STEP);
        const double MID_ANG = ANG_1 - (0.5 * ANGLE_STEP);
        const double CYL_LIGHT = 0.84 + (0.20 * std::cos(MID_ANG - (0.35 * std::numbers::pi)));
        const render::FillStyle SHADED_WALL_FILL{
            .m_color = ChartTheme::AdjustBrightness(wall_color, CYL_LIGHT),
            .m_mode = render::FillMode::SOLID,
        };

        const geometry::ScreenPoint NEXT_TOP = polar_offset(top_center, radius, ANG_1);
        const std::array<geometry::ScreenPoint, 4> WALL_QUAD{
            prev_top,
            NEXT_TOP,
            geometry::ScreenPoint{
                .m_x_coord = NEXT_TOP.m_x_coord,
                .m_y_coord = NEXT_TOP.m_y_coord + depth_px,
            },
            geometry::ScreenPoint{
                .m_x_coord = prev_top.m_x_coord,
                .m_y_coord = prev_top.m_y_coord + depth_px,
            },
        };
        if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{WALL_QUAD},
                               SHADED_WALL_FILL,
                               edge_stroke)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        prev_top = NEXT_TOP;
    }
    return {};
}

[[nodiscard]] auto emit_3d_radial_cut(const geometry::ScreenPoint &top_center,
                                      double depth_px,
                                      double inner_radius,
                                      double outer_radius,
                                      double angle_rad,
                                      render::ColorRgba cut_color,
                                      const render::StrokeStyle &edge_stroke,
                                      render::FrameList &frame) -> std::expected<void, ChartError> {
    const double COS_A = std::cos(angle_rad);
    const double SIN_A = std::sin(angle_rad);
    const geometry::ScreenPoint TOP_IN{
        .m_x_coord = top_center.m_x_coord + (inner_radius * COS_A),
        .m_y_coord = top_center.m_y_coord + (inner_radius * SIN_A),
    };
    const geometry::ScreenPoint TOP_OUT{
        .m_x_coord = top_center.m_x_coord + (outer_radius * COS_A),
        .m_y_coord = top_center.m_y_coord + (outer_radius * SIN_A),
    };
    const std::array<geometry::ScreenPoint, 4> CUT_QUAD{
        TOP_IN,
        TOP_OUT,
        geometry::ScreenPoint{.m_x_coord = TOP_OUT.m_x_coord,
                              .m_y_coord = TOP_OUT.m_y_coord + depth_px},
        geometry::ScreenPoint{.m_x_coord = TOP_IN.m_x_coord,
                              .m_y_coord = TOP_IN.m_y_coord + depth_px},
    };
    const render::FillStyle CUT_FILL{
        .m_color = cut_color,
        .m_mode = render::FillMode::SOLID,
    };
    if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{CUT_QUAD},
                           CUT_FILL,
                           edge_stroke)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto emit_slice_3d_extrusion(const auto &slice,
                                           double inner_radius,
                                           double outer_radius,
                                           double depth_px,
                                           render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::ScreenPoint TOP_CENTER = slice.m_center;

    const render::StrokeStyle NO_EDGE{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_width = 0.0,
        .m_dash = render::LineDashStyle::SOLID,
    };
    const render::StrokeStyle CUT_EDGE{
        .m_color = ChartTheme::AdjustBrightness(slice.m_color, 0.55),
        .m_width = 0.85,
        .m_dash = render::LineDashStyle::SOLID,
    };

    const render::ColorRgba OUTER_SHADE = ChartTheme::AdjustBrightness(slice.m_color, 0.70);
    const render::ColorRgba INNER_SHADE = ChartTheme::AdjustBrightness(slice.m_color, 0.60);
    const render::ColorRgba CUT_SHADE = ChartTheme::AdjustBrightness(slice.m_color, 0.82);

    const double END_RAD = slice.m_start_rad + slice.m_sweep_rad;
    const double SIN_START = std::sin(slice.m_start_rad);
    const double SIN_END = std::sin(END_RAD);
    const double SIN_MID = std::sin(slice.m_start_rad + (0.5 * slice.m_sweep_rad));
    const auto DRAW_INNER = [&]() -> std::expected<void, ChartError> {
        if (inner_radius <= 0.0) {
            return {};
        }
        return emit_3d_arc_wall(TOP_CENTER,
                                depth_px,
                                inner_radius,
                                slice.m_start_rad,
                                slice.m_sweep_rad,
                                INNER_SHADE,
                                NO_EDGE,
                                frame);
    };
    const auto DRAW_OUTER = [&]() -> std::expected<void, ChartError> {
        return emit_3d_arc_wall(TOP_CENTER,
                                depth_px,
                                outer_radius,
                                slice.m_start_rad,
                                slice.m_sweep_rad,
                                OUTER_SHADE,
                                NO_EDGE,
                                frame);
    };

    // Painter's order within slice: draw whichever curved wall is farther back (smaller Y) first
    if (SIN_MID >= 0.0) {
        if (const auto RES = DRAW_INNER(); !RES) {
            return std::unexpected(RES.error());
        }
    } else {
        if (const auto RES = DRAW_OUTER(); !RES) {
            return std::unexpected(RES.error());
        }
    }

    // Draw radial cut walls in back-to-front vertical Y order
    const double FIRST_CUT_RAD = (SIN_START <= SIN_END) ? slice.m_start_rad : END_RAD;
    const double SECOND_CUT_RAD = (SIN_START <= SIN_END) ? END_RAD : slice.m_start_rad;
    if (slice.m_sweep_rad < (TWO_PI - 1e-6)) {
        if (const auto CUT1 = emit_3d_radial_cut(TOP_CENTER,
                                                 depth_px,
                                                 inner_radius,
                                                 outer_radius,
                                                 FIRST_CUT_RAD,
                                                 CUT_SHADE,
                                                 CUT_EDGE,
                                                 frame);
            !CUT1) {
            return std::unexpected(CUT1.error());
        }
        if (const auto CUT2 = emit_3d_radial_cut(TOP_CENTER,
                                                 depth_px,
                                                 inner_radius,
                                                 outer_radius,
                                                 SECOND_CUT_RAD,
                                                 CUT_SHADE,
                                                 CUT_EDGE,
                                                 frame);
            !CUT2) {
            return std::unexpected(CUT2.error());
        }
    }

    return (SIN_MID >= 0.0) ? DRAW_OUTER() : DRAW_INNER();
}

[[nodiscard]] auto emit_slice_callout(const auto &slice,
                                      double outer_radius,
                                      const PieChartOptions &options,
                                      const ChartTheme &theme,
                                      render::FrameList &frame) -> std::expected<void, ChartError> {
    if ((!options.m_show_slice_labels && !options.m_show_percentages) || slice.m_fraction < 0.03) {
        return {};
    }

    const double MID_ANGLE = slice.m_start_rad + (slice.m_sweep_rad * 0.5);
    const geometry::ScreenPoint RIM_PT =
        polar_offset(slice.m_center, outer_radius + 4.0, MID_ANGLE);
    const geometry::ScreenPoint ELBOW_PT =
        polar_offset(slice.m_center, outer_radius + 18.0, MID_ANGLE);
    const bool IS_RIGHT_HALF = std::cos(MID_ANGLE) >= 0.0;
    const double TEXT_X = ELBOW_PT.m_x_coord + (IS_RIGHT_HALF ? 6.0 : -6.0);

    const render::StrokeStyle LEADER_STROKE{
        .m_color = theme.m_axis_label_color,
        .m_width = 1.0,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushLine(
            geometry::ScreenSegment{
                .m_start = RIM_PT,
                .m_end = ELBOW_PT,
            },
            LEADER_STROKE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    const double PCT_VALUE = slice.m_fraction * 100.0;
    std::array<char, 128> stack_callout{};
    std::string heap_callout{};
    std::string_view callout_view{};
    if (options.m_show_slice_labels && !slice.m_label.empty() && options.m_show_percentages) {
        if (slice.m_label.size() <= 96U) {
            const auto FMT_RES = std::format_to_n(stack_callout.data(),
                                                  stack_callout.size(),
                                                  "{} ({:.1f}%)",
                                                  slice.m_label,
                                                  PCT_VALUE);
            const auto WRITTEN =
                static_cast<std::size_t>(std::distance(stack_callout.data(), FMT_RES.out));
            callout_view = std::string_view{stack_callout.data(), WRITTEN};
        } else {
            heap_callout = std::format("{} ({:.1f}%)", slice.m_label, PCT_VALUE);
            callout_view = heap_callout;
        }
    } else if (options.m_show_percentages) {
        const auto FMT_RES =
            std::format_to_n(stack_callout.data(), stack_callout.size(), "{:.1f}%", PCT_VALUE);
        const auto WRITTEN =
            static_cast<std::size_t>(std::distance(stack_callout.data(), FMT_RES.out));
        callout_view = std::string_view{stack_callout.data(), WRITTEN};
    } else {
        callout_view = slice.m_label;
    }

    const render::TextAlign ALIGN =
        IS_RIGHT_HALF ? render::TextAlign::LEFT : render::TextAlign::RIGHT;
    if (!frame.PushText(
            geometry::ScreenPoint{
                .m_x_coord = TEXT_X,
                .m_y_coord = ELBOW_PT.m_y_coord,
            },
            callout_view,
            theme.m_axis_label_font_pt,
            theme.m_legend_text_color,
            ALIGN,
            render::TextBaseline::MIDDLE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto emit_doughnut_center_labels(const geometry::ScreenPoint &center,
                                               double inner_radius,
                                               std::string_view center_label,
                                               std::string_view center_sublabel,
                                               const ChartTheme &theme,
                                               render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if (inner_radius < 20.0 || (center_label.empty() && center_sublabel.empty())) {
        return {};
    }
    const bool HAS_BOTH = !center_label.empty() && !center_sublabel.empty();
    if (!center_label.empty()) {
        const geometry::ScreenPoint LABEL_POS{
            .m_x_coord = center.m_x_coord,
            .m_y_coord = center.m_y_coord - (HAS_BOTH ? 7.0 : 0.0),
        };
        if (!frame.PushText(LABEL_POS,
                            center_label,
                            theme.m_title_font_pt,
                            theme.m_title_color,
                            render::TextAlign::CENTER,
                            render::TextBaseline::MIDDLE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    if (!center_sublabel.empty()) {
        const geometry::ScreenPoint SUB_POS{
            .m_x_coord = center.m_x_coord,
            .m_y_coord = center.m_y_coord + (HAS_BOTH ? 9.0 : 0.0),
        };
        if (!frame.PushText(SUB_POS,
                            center_sublabel,
                            theme.m_axis_label_font_pt,
                            theme.m_subtitle_color,
                            render::TextAlign::CENTER,
                            render::TextBaseline::MIDDLE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

}  // namespace

ChartPie::ChartPie(ChartConfig config, PieChartOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {
    ChartConfig adjusted = GetConfig();
    adjusted.m_show_grid = false;
    ChartBase::SetConfig(std::move(adjusted));
}

void ChartPie::SetConfig(ChartConfig config) noexcept {
    config.m_show_grid = false;
    ChartBase::SetConfig(std::move(config));
    RebuildLegendEntries();
}

auto ChartPie::AddSlice(PieSliceSpec slice) -> std::expected<std::size_t, ChartError> {
    if (!is_slice_valid(slice)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t NEW_INDEX = m_slices.size();
    m_slices.push_back(std::move(slice));
    RebuildLegendEntries();
    return NEW_INDEX;
}

auto ChartPie::SetSlices(std::span<const PieSliceSpec> slices) -> std::expected<void, ChartError> {
    if (!std::ranges::all_of(slices, is_slice_valid)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_slices.assign(slices.begin(), slices.end());
    RebuildLegendEntries();
    return {};
}

auto ChartPie::SetSliceVisible(std::size_t slice_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    if (slice_idx >= m_slices.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_slices.at(slice_idx).m_visible = visible;
    if (slice_idx < m_legend_entries.size()) {
        m_legend_entries.at(slice_idx).m_visible = visible;
    }
    return {};
}

void ChartPie::ClearSlices() noexcept {
    m_slices.clear();
    m_legend_entries.clear();
}

void ChartPie::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_slices.size());

    for (std::size_t idx = 0U; idx < m_slices.size(); ++idx) {
        const PieSliceSpec &slice = m_slices.at(idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = slice.m_label,
            .m_color = resolve_slice_color(slice, THEME, idx),
            .m_visible = slice.m_visible,
        });
    }
}

auto ChartPie::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    const double TOTAL_VALUE = sum_visible_slice_values(std::span<const PieSliceSpec>{m_slices});
    if (!std::isfinite(TOTAL_VALUE) || TOTAL_VALUE <= 0.0) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    const auto UNIT_BOUNDS = geometry::DataBounds::Create(-1.0, 1.0, -1.0, 1.0);
    if (!UNIT_BOUNDS) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *UNIT_BOUNDS;
}

auto ChartPie::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const double TOTAL_VALUE = sum_visible_slice_values(std::span<const PieSliceSpec>{m_slices});
    if (!std::isfinite(TOTAL_VALUE) || TOTAL_VALUE <= 0.0) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();

    const bool IS_3D = ctx.m_projection.Is3D();
    const double DEPTH_PX = IS_3D ? std::max(6.0, m_options.m_extrude_depth_px) : 0.0;
    const bool HAS_EXPLODED = std::ranges::any_of(m_slices, [](const PieSliceSpec &slice) noexcept {
        return slice.m_visible && (slice.m_value > 0.0) && slice.m_exploded;
    });
    const double MAX_EXPLODE_PX = HAS_EXPLODED ? std::max(0.0, m_options.m_explode_offset_px) : 0.0;
    const bool HAS_CALLOUTS = m_options.m_show_slice_labels || m_options.m_show_percentages;
    const double LABEL_MARGIN_X = (HAS_CALLOUTS ? 72.0 : 16.0) + MAX_EXPLODE_PX;
    const double LABEL_MARGIN_Y = (HAS_CALLOUTS ? 40.0 : 16.0) + MAX_EXPLODE_PX;
    const double AVAIL_HALF_W = std::max(24.0, (PLOT_RECT.m_width * 0.5) - LABEL_MARGIN_X);
    const double AVAIL_HALF_H =
        std::max(24.0, ((PLOT_RECT.m_height - DEPTH_PX) * 0.5) - LABEL_MARGIN_Y);
    const double OUTER_RADIUS = std::min(AVAIL_HALF_W, AVAIL_HALF_H);
    const double INNER_RATIO = std::clamp(m_options.m_inner_radius_ratio, 0.0, 0.85);
    const double INNER_RADIUS = OUTER_RADIUS * INNER_RATIO;

    const geometry::ScreenPoint BASE_CENTER{
        .m_x_coord = PLOT_RECT.m_left + (PLOT_RECT.m_width * 0.5),
        .m_y_coord = PLOT_RECT.m_top + ((PLOT_RECT.m_height - DEPTH_PX) * 0.5),
    };

    m_resolved_scratch.clear();
    m_resolved_scratch.reserve(m_slices.size());
    double cursor_rad = m_options.m_start_angle_deg * DEG_TO_RAD;

    for (std::size_t idx = 0U; idx < m_slices.size(); ++idx) {
        const PieSliceSpec &slice = m_slices.at(idx);
        if (!slice.m_visible || slice.m_value <= 0.0) {
            continue;
        }
        const double FRACTION = slice.m_value / TOTAL_VALUE;
        const double SWEEP_RAD = FRACTION * TWO_PI;
        const double MID_RAD = cursor_rad + (SWEEP_RAD * 0.5);
        const geometry::ScreenPoint SLICE_CENTER =
            slice.m_exploded ? polar_offset(BASE_CENTER, m_options.m_explode_offset_px, MID_RAD)
                             : BASE_CENTER;

        m_resolved_scratch.push_back(ResolvedSliceScratch{
            .m_label = slice.m_label,
            .m_fraction = FRACTION,
            .m_start_rad = cursor_rad,
            .m_sweep_rad = SWEEP_RAD,
            .m_center = SLICE_CENTER,
            .m_color = resolve_slice_color(slice, ctx.m_theme, idx),
        });
        cursor_rad += SWEEP_RAD;
    }

    if (IS_3D) {
        // Back-to-front painter's order across slices (top/smaller Y drawn first, front/larger Y
        // drawn last) to prevent left-hemisphere radial wall Z-overlap.
        m_depth_order_scratch.resize(m_resolved_scratch.size());
        for (std::size_t idx = 0U; idx < m_resolved_scratch.size(); ++idx) {
            m_depth_order_scratch[idx] = idx;
        }
        std::ranges::sort(m_depth_order_scratch, [&](std::size_t lhs, std::size_t rhs) noexcept {
            const ResolvedSliceScratch &sl_a = m_resolved_scratch[lhs];
            const ResolvedSliceScratch &sl_b = m_resolved_scratch[rhs];
            const double Y_A =
                sl_a.m_center.m_y_coord +
                (OUTER_RADIUS * std::sin(sl_a.m_start_rad + (0.5 * sl_a.m_sweep_rad)));
            const double Y_B =
                sl_b.m_center.m_y_coord +
                (OUTER_RADIUS * std::sin(sl_b.m_start_rad + (0.5 * sl_b.m_sweep_rad)));
            return Y_A < Y_B;
        });
        for (const std::size_t ORDERED_IDX : m_depth_order_scratch) {
            const ResolvedSliceScratch &slice = m_resolved_scratch[ORDERED_IDX];
            if (const auto EXT_RES =
                    emit_slice_3d_extrusion(slice, INNER_RADIUS, OUTER_RADIUS, DEPTH_PX, frame);
                !EXT_RES) {
                return std::unexpected(EXT_RES.error());
            }
        }
    }

    const render::StrokeStyle SECTOR_RIM{
        .m_color = (m_resolved_scratch.size() > 1U) ? ctx.m_theme.m_background_color
                                                    : render::ColorRgba::TRANSPARENT,
        .m_width = (m_resolved_scratch.size() > 1U) ? 1.5 : 0.0,
        .m_dash = render::LineDashStyle::SOLID,
    };

    for (const ResolvedSliceScratch &slice : m_resolved_scratch) {
        const render::FillStyle SECTOR_FILL{
            .m_color = slice.m_color,
            .m_mode = render::FillMode::SOLID,
        };
        const render::DrawArcSectorCmd SECTOR_CMD{
            .m_center = slice.m_center,
            .m_inner_radius = INNER_RADIUS,
            .m_outer_radius = OUTER_RADIUS,
            .m_start_angle_rad = slice.m_start_rad,
            .m_sweep_angle_rad = slice.m_sweep_rad,
            .m_fill = SECTOR_FILL,
            .m_stroke = SECTOR_RIM,
        };
        if (!frame.PushArcSector(SECTOR_CMD)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        if (const auto CALLOUT_RES =
                emit_slice_callout(slice, OUTER_RADIUS, m_options, ctx.m_theme, frame);
            !CALLOUT_RES) {
            return std::unexpected(CALLOUT_RES.error());
        }
    }

    return emit_doughnut_center_labels(
        BASE_CENTER, INNER_RADIUS, m_center_label, m_center_sublabel, ctx.m_theme, frame);
}

}  // namespace chartplus::kernel
