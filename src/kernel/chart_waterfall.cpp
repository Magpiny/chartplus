// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_waterfall.cpp
// Purpose:     Implementation of 2D & 3D Variance Bridge Waterfall kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_waterfall.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/axis_scale.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <iterator>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

struct ResolvedWaterfallBar {
    double m_start_val = 0.0;
    double m_end_val = 0.0;
    double m_display_val = 0.0;
    WaterfallStepKind m_kind = WaterfallStepKind::DELTA;
    bool m_is_positive = true;
};

[[nodiscard]] render::ColorRgba resolve_pos_color(const WaterfallOptions &options,
                                                  const ChartTheme &theme) noexcept {
    return options.m_positive_color_override.value_or(theme.m_bullish_color);
}

[[nodiscard]] render::ColorRgba resolve_neg_color(const WaterfallOptions &options,
                                                  const ChartTheme &theme) noexcept {
    return options.m_negative_color_override.value_or(theme.m_bearish_color);
}

[[nodiscard]] render::ColorRgba resolve_total_color(const WaterfallOptions &options,
                                                    const ChartTheme &theme) noexcept {
    return options.m_total_color_override.value_or(theme.SeriesColor(0U));
}

[[nodiscard]] std::vector<ResolvedWaterfallBar> resolve_waterfall_bars(
    std::span<const WaterfallStep> steps) {
    std::vector<ResolvedWaterfallBar> bars{};
    bars.reserve(steps.size());
    double running_total = 0.0;

    for (const WaterfallStep &step : steps) {
        if (step.m_kind == WaterfallStepKind::DELTA) {
            const double NEXT_TOTAL = running_total + step.m_value;
            bars.push_back(ResolvedWaterfallBar{
                .m_start_val = running_total,
                .m_end_val = NEXT_TOTAL,
                .m_display_val = step.m_value,
                .m_kind = step.m_kind,
                .m_is_positive = (step.m_value >= 0.0),
            });
            running_total = NEXT_TOTAL;
        } else {
            const double ANCHOR_TOTAL = step.m_use_explicit_total ? step.m_value : running_total;
            bars.push_back(ResolvedWaterfallBar{
                .m_start_val = 0.0,
                .m_end_val = ANCHOR_TOTAL,
                .m_display_val = ANCHOR_TOTAL,
                .m_kind = step.m_kind,
                .m_is_positive = (ANCHOR_TOTAL >= 0.0),
            });
            running_total = ANCHOR_TOTAL;
        }
    }
    return bars;
}

}  // namespace

ChartWaterfall::ChartWaterfall(ChartConfig config, WaterfallOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {
    RebuildLegendEntries();
}

void ChartWaterfall::SetOptions(WaterfallOptions options) {
    m_options = options;
    RebuildLegendEntries();
}

auto ChartWaterfall::SetSteps(std::span<const WaterfallStep> steps)
    -> std::expected<void, ChartError> {
    const bool ALL_OK = std::ranges::all_of(steps, [](const WaterfallStep &step) noexcept {
        return std::isfinite(step.m_value);
    });
    if (!ALL_OK) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_steps.assign(steps.begin(), steps.end());
    RebuildLegendEntries();
    return {};
}

auto ChartWaterfall::AddStep(WaterfallStep step) -> std::expected<std::size_t, ChartError> {
    if (!std::isfinite(step.m_value)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t NEW_IDX = m_steps.size();
    m_steps.push_back(std::move(step));
    if (m_legend_entries.empty()) {
        RebuildLegendEntries();
    }
    return NEW_IDX;
}

void ChartWaterfall::ClearSteps() noexcept {
    m_steps.clear();
}

void ChartWaterfall::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(3U);
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Increase (+)",
        .m_color = resolve_pos_color(m_options, THEME),
        .m_visible = true,
    });
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Decrease (-)",
        .m_color = resolve_neg_color(m_options, THEME),
        .m_visible = true,
    });
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Total",
        .m_color = resolve_total_color(m_options, THEME),
        .m_visible = true,
    });
}

auto ChartWaterfall::ComputePrimaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    if (m_steps.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const std::vector<ResolvedWaterfallBar> BARS =
        resolve_waterfall_bars(std::span<const WaterfallStep>{m_steps});
    double min_y = 0.0;
    double max_y = 0.0;
    for (const ResolvedWaterfallBar &bar : BARS) {
        min_y = std::min({
            min_y,
            bar.m_start_val,
            bar.m_end_val,
        });
        max_y = std::max({
            max_y,
            bar.m_start_val,
            bar.m_end_val,
        });
    }
    if (min_y >= max_y) {
        min_y -= 1.0;
        max_y += 1.0;
    }

    const double PAD_Y = (max_y - min_y) * 0.10;
    const auto BOUNDS_RES = geometry::DataBounds::Create(-0.6,
                                                         static_cast<double>(m_steps.size()) - 0.4,
                                                         min_y - PAD_Y,
                                                         max_y + PAD_Y);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

[[nodiscard]] static render::ColorRgba select_waterfall_bar_color(
    const ResolvedWaterfallBar &bar,
    const WaterfallStep &step,
    render::ColorRgba pos_col,
    render::ColorRgba neg_col,
    render::ColorRgba tot_col) noexcept {
    if (step.m_custom_color.has_value()) {
        return *step.m_custom_color;
    }
    if (bar.m_kind != WaterfallStepKind::DELTA) {
        return tot_col;
    }
    return bar.m_is_positive ? pos_col : neg_col;
}

[[nodiscard]] static auto emit_waterfall_bar_primitive(const geometry::RectBounds &bar_rect,
                                                       render::ColorRgba color,
                                                       const ChartFrameContext &ctx,
                                                       render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if (ctx.m_projection.Is3D()) {
        const double DEPTH = ctx.m_projection.Config().m_depth_pixels;
        const Prism3DFaces PRISM =
            ctx.m_projection.BuildPrismFaces(bar_rect, DEPTH * 0.14, DEPTH * 0.55, color);
        const render::StrokeStyle EDGE{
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
                               EDGE) ||
            !frame.PushPolygon(std::span<const geometry::ScreenPoint>{PRISM.m_top_quad},
                               TOP_FILL,
                               EDGE) ||
            !frame.PushRect(PRISM.m_front_rect, FRONT_FILL, EDGE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        return {};
    }

    const render::FillStyle FILL{
        .m_color = color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle STROKE{
        .m_color = ChartTheme::AdjustBrightness(color, 1.18),
        .m_width = 1.1,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushRect(bar_rect, FILL, STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] static auto emit_waterfall_value_label(const ResolvedWaterfallBar &bar,
                                                     const geometry::RectBounds &bar_rect,
                                                     const ChartFrameContext &ctx,
                                                     render::FrameList &frame)
    -> std::expected<void, ChartError> {
    std::array<char, 32> val_buf{};
    std::array<char, 40> sign_buf{};
    const std::string_view NUM_VIEW = AxisScale::FormatTickValueTo(std::span<char>{val_buf},
                                                                   bar.m_display_val,
                                                                   ctx.m_y_axis.m_tick_step);
    std::string_view final_label = NUM_VIEW;
    if (bar.m_kind == WaterfallStepKind::DELTA && bar.m_display_val > 0.0) {
        const auto FMT = std::format_to_n(sign_buf.data(), sign_buf.size(), "+{}", NUM_VIEW);
        const auto LEN = static_cast<std::size_t>(std::distance(sign_buf.data(), FMT.out));
        final_label = std::string_view{sign_buf.data(), LEN};
    }
    const double MID_X = bar_rect.m_left + (0.5 * bar_rect.m_width);
    if (!frame.PushText(
            geometry::ScreenPoint{
                .m_x_coord = MID_X,
                .m_y_coord = bar_rect.m_top - 6.0,
            },
            final_label,
            std::max(7.5, ctx.m_theme.m_axis_label_font_pt * 0.90),
            ctx.m_theme.m_legend_text_color,
            render::TextAlign::CENTER,
            render::TextBaseline::BOTTOM)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] static auto emit_waterfall_category_labels(std::span<const WaterfallStep> steps,
                                                         const ChartFrameContext &ctx,
                                                         render::FrameList &frame)
    -> std::expected<void, ChartError> {
    frame.PushResetClip();
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    std::size_t idx = 0U;
    for (const WaterfallStep &step : steps) {
        const std::size_t STEP_IDX = idx;
        ++idx;
        if (step.m_label.empty()) {
            continue;
        }
        const auto LABEL_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = static_cast<double>(STEP_IDX),
            .m_y = ctx.m_primary_bounds.MinY(),
        });
        if (!LABEL_PT) {
            continue;
        }
        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = LABEL_PT->m_x_coord,
                    .m_y_coord = PLOT_RECT.Bottom() + 14.0,
                },
                step.m_label,
                ctx.m_theme.m_axis_label_font_pt,
                ctx.m_theme.m_axis_label_color,
                render::TextAlign::CENTER,
                render::TextBaseline::TOP)) [[unlikely]] {
            frame.PushClip(PLOT_RECT);
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    frame.PushClip(PLOT_RECT);
    return {};
}

auto ChartWaterfall::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_steps.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const std::vector<ResolvedWaterfallBar> BARS =
        resolve_waterfall_bars(std::span<const WaterfallStep>{m_steps});
    const double HALF_W = std::clamp(m_options.m_bar_width_ratio, 0.20, 0.90) * 0.5;
    const render::ColorRgba POS_COL = resolve_pos_color(m_options, ctx.m_theme);
    const render::ColorRgba NEG_COL = resolve_neg_color(m_options, ctx.m_theme);
    const render::ColorRgba TOT_COL = resolve_total_color(m_options, ctx.m_theme);

    const render::StrokeStyle CONN_STROKE{
        .m_color = ctx.m_theme.m_axis_label_color,
        .m_width = 1.0,
        .m_dash = render::LineDashStyle::DASHED,
    };

    for (std::size_t idx = 0U; idx < BARS.size(); ++idx) {
        const ResolvedWaterfallBar &bar = BARS.at(idx);
        const WaterfallStep &step = m_steps.at(idx);
        const auto CENTER_X = static_cast<double>(idx);
        const auto TL_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = CENTER_X - HALF_W,
            .m_y = std::max(bar.m_start_val, bar.m_end_val),
        });
        const auto BR_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = CENTER_X + HALF_W,
            .m_y = std::min(bar.m_start_val, bar.m_end_val),
        });
        if (!TL_PT || !BR_PT) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }

        if (m_options.m_show_connectors && idx > 0U) {
            const double PREV_END = BARS.at(idx - 1U).m_end_val;
            const auto PREV_R = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
                .m_x = static_cast<double>(idx - 1U) + HALF_W,
                .m_y = PREV_END,
            });
            const auto CURR_L = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
                .m_x = CENTER_X - HALF_W,
                .m_y = PREV_END,
            });
            if (PREV_R && CURR_L &&
                !frame.PushLine(
                    geometry::ScreenSegment{
                        .m_start = *PREV_R,
                        .m_end = *CURR_L,
                    },
                    CONN_STROKE)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }

        const render::ColorRgba COLOR =
            select_waterfall_bar_color(bar, step, POS_COL, NEG_COL, TOT_COL);
        const geometry::RectBounds BAR_RECT{
            .m_left = TL_PT->m_x_coord,
            .m_top = TL_PT->m_y_coord,
            .m_width = std::max(3.0, BR_PT->m_x_coord - TL_PT->m_x_coord),
            .m_height = std::max(2.0, BR_PT->m_y_coord - TL_PT->m_y_coord),
        };
        if (const auto BAR_RES = emit_waterfall_bar_primitive(BAR_RECT, COLOR, ctx, frame);
            !BAR_RES) [[unlikely]] {
            return std::unexpected(BAR_RES.error());
        }
        if (m_options.m_show_value_labels) {
            if (const auto LBL_RES = emit_waterfall_value_label(bar, BAR_RECT, ctx, frame);
                !LBL_RES) [[unlikely]] {
                return std::unexpected(LBL_RES.error());
            }
        }
    }

    if (m_options.m_show_category_labels) {
        return emit_waterfall_category_labels(std::span<const WaterfallStep>{m_steps}, ctx, frame);
    }

    return {};
}

}  // namespace chartplus::kernel
