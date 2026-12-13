// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_base.cpp
// Purpose:     Base chart orchestrator for layout, axes, 2D/3D chrome & legends
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_base.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace chartplus::kernel {

namespace {

constexpr double PT_TO_DIP = 96.0 / 72.0;
constexpr double CHAR_WIDTH_FACTOR = 0.56;
constexpr double HEADER_TOP_PAD_PX = 10.0;
constexpr double HEADER_SECTION_GAP_PX = 4.0;
constexpr double HEADER_BOTTOM_PAD_PX = 8.0;
constexpr double LEGEND_SWATCH_SIZE_PX = 10.0;
constexpr double LEGEND_SWATCH_GAP_PX = 6.0;
constexpr double LEGEND_ITEM_GAP_PX = 14.0;
constexpr double LEGEND_ROW_GAP_PX = 5.0;
constexpr std::size_t MAX_LEGEND_ROWS = 3U;

constexpr double TICK_MARK_LEN_PX = 5.0;
constexpr double TICK_LABEL_GAP_PX = 4.0;
constexpr double AXIS_TITLE_PAD_PX = 6.0;

[[nodiscard]] double estimate_text_width_px(std::string_view text, double font_pt) noexcept {
    return static_cast<double>(text.size()) * font_pt * PT_TO_DIP * CHAR_WIDTH_FACTOR;
}

[[nodiscard]] double estimate_line_height_px(double font_pt) noexcept {
    return font_pt * PT_TO_DIP * 1.25;
}

[[nodiscard]] std::string truncate_legend_label(std::string_view label,
                                                double max_width_px,
                                                double font_pt) {
    if (label.empty() || max_width_px <= 16.0) {
        return std::string{label};
    }
    const double FULL_WIDTH = estimate_text_width_px(label, font_pt);
    if (FULL_WIDTH <= max_width_px) {
        return std::string{label};
    }
    const double CHAR_WIDTH = std::max(1.0, font_pt * PT_TO_DIP * CHAR_WIDTH_FACTOR);
    const auto MAX_CHARS = static_cast<std::size_t>(std::floor(max_width_px / CHAR_WIDTH));
    if (MAX_CHARS <= 3U) {
        return "...";
    }
    std::string truncated{label.substr(0U, MAX_CHARS - 3U)};
    truncated += "...";
    return truncated;
}

struct TooltipMetrics {
    std::size_t m_line_count = 0U;
    double m_max_width_px = 0.0;
};

[[nodiscard]] TooltipMetrics measure_tooltip_text(std::string_view text, double font_pt) noexcept {
    TooltipMetrics metrics{};
    std::size_t start = 0U;
    while (start <= text.size()) {
        const std::size_t NEWLINE_POS = text.find('\n', start);
        if (NEWLINE_POS == std::string_view::npos) {
            const std::string_view LINE_VIEW = text.substr(start);
            metrics.m_max_width_px =
                std::max(metrics.m_max_width_px, estimate_text_width_px(LINE_VIEW, font_pt));
            ++metrics.m_line_count;
            break;
        }
        const std::string_view LINE_VIEW = text.substr(start, NEWLINE_POS - start);
        metrics.m_max_width_px =
            std::max(metrics.m_max_width_px, estimate_text_width_px(LINE_VIEW, font_pt));
        ++metrics.m_line_count;
        start = NEWLINE_POS + 1U;
    }
    return metrics;
}

[[nodiscard]] auto emit_tooltip_text_lines(std::string_view text,
                                           double text_x,
                                           double start_y,
                                           double line_h,
                                           double font_pt,
                                           render::ColorRgba text_color,
                                           render::FrameList &frame)
    -> std::expected<void, ChartError> {
    std::size_t start = 0U;
    double cursor_y = start_y;
    while (start <= text.size()) {
        const std::size_t NEWLINE_POS = text.find('\n', start);
        const std::string_view LINE_VIEW = (NEWLINE_POS == std::string_view::npos)
                                               ? text.substr(start)
                                               : text.substr(start, NEWLINE_POS - start);
        const geometry::ScreenPoint LINE_ANCHOR{
            .m_x_coord = text_x,
            .m_y_coord = cursor_y,
        };
        if (const auto RES = frame.PushText(LINE_ANCHOR,
                                            LINE_VIEW,
                                            font_pt,
                                            text_color,
                                            render::TextAlign::LEFT,
                                            render::TextBaseline::MIDDLE);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        if (NEWLINE_POS == std::string_view::npos) {
            break;
        }
        cursor_y += line_h;
        start = NEWLINE_POS + 1U;
    }
    return {};
}

[[nodiscard]] bool is_viewport_usable(const geometry::Viewport &viewport) noexcept {
    const geometry::RectBounds PLOT_RECT = viewport.GetPlotRect();
    return std::isfinite(viewport.TotalWidth()) && std::isfinite(viewport.TotalHeight()) &&
           (PLOT_RECT.m_width >= 1.0) && (PLOT_RECT.m_height >= 1.0);
}

[[nodiscard]] auto emit_3d_stage_box(const ChartFrameContext &ctx, render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const double TOTAL_DEPTH = ctx.m_projection.Config().m_depth_pixels;

    const geometry::ScreenPoint FTL{
        .m_x_coord = PLOT_RECT.m_left,
        .m_y_coord = PLOT_RECT.m_top,
    };
    const geometry::ScreenPoint FTR{
        .m_x_coord = PLOT_RECT.Right(),
        .m_y_coord = PLOT_RECT.m_top,
    };
    const geometry::ScreenPoint FBR{
        .m_x_coord = PLOT_RECT.Right(),
        .m_y_coord = PLOT_RECT.Bottom(),
    };
    const geometry::ScreenPoint FBL{
        .m_x_coord = PLOT_RECT.m_left,
        .m_y_coord = PLOT_RECT.Bottom(),
    };

    const geometry::ScreenPoint BTL = ctx.m_projection.ProjectPoint(FTL, TOTAL_DEPTH);
    const geometry::ScreenPoint BTR = ctx.m_projection.ProjectPoint(FTR, TOTAL_DEPTH);
    const geometry::ScreenPoint BBR = ctx.m_projection.ProjectPoint(FBR, TOTAL_DEPTH);
    const geometry::ScreenPoint BBL = ctx.m_projection.ProjectPoint(FBL, TOTAL_DEPTH);

    const std::array<geometry::ScreenPoint, 4U> BACK_WALL{
        BTL,
        BTR,
        BBR,
        BBL,
    };
    const std::array<geometry::ScreenPoint, 4U> LEFT_WALL{
        FTL,
        BTL,
        BBL,
        FBL,
    };
    const std::array<geometry::ScreenPoint, 4U> FLOOR_WALL{
        FBL,
        FBR,
        BBR,
        BBL,
    };

    const render::FillStyle BACK_FILL{
        .m_color = ChartTheme::AdjustBrightness(ctx.m_theme.m_plot_background_color, 0.92),
        .m_mode = render::FillMode::SOLID,
    };
    const render::FillStyle LEFT_FILL{
        .m_color = ChartTheme::AdjustBrightness(ctx.m_theme.m_plot_background_color, 0.88),
        .m_mode = render::FillMode::SOLID,
    };
    const render::FillStyle FLOOR_FILL{
        .m_color = ChartTheme::AdjustBrightness(ctx.m_theme.m_plot_background_color, 0.84),
        .m_mode = render::FillMode::SOLID,
    };

    const render::StrokeStyle &border_stroke = ctx.m_theme.m_plot_border_stroke;
    if (const auto RES = frame.PushPolygon(BACK_WALL, BACK_FILL, border_stroke); !RES)
        [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    if (const auto RES = frame.PushPolygon(LEFT_WALL, LEFT_FILL, border_stroke); !RES)
        [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    if (const auto RES = frame.PushPolygon(FLOOR_WALL, FLOOR_FILL, border_stroke); !RES)
        [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto emit_vertical_grid_lines(const ChartFrameContext &ctx, render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const double TOTAL_DEPTH = ctx.m_projection.Config().m_depth_pixels;
    const double MID_Y = 0.5 * (ctx.m_primary_bounds.MinY() + ctx.m_primary_bounds.MaxY());

    for (const AxisTick &tick : ctx.m_x_axis.m_ticks) {
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = tick.m_data_value,
            .m_y = MID_Y,
        });
        if (!SCREEN_PT) {
            continue;
        }
        const double X_PX = SCREEN_PT->m_x_coord;
        if ((X_PX < PLOT_RECT.m_left - 0.5) || (X_PX > PLOT_RECT.Right() + 0.5)) {
            continue;
        }

        const render::StrokeStyle &grid_stroke =
            tick.m_is_major ? ctx.m_theme.m_major_grid_stroke : ctx.m_theme.m_minor_grid_stroke;

        geometry::ScreenPoint top_pt{
            .m_x_coord = X_PX,
            .m_y_coord = PLOT_RECT.m_top,
        };
        geometry::ScreenPoint bot_pt{
            .m_x_coord = X_PX,
            .m_y_coord = PLOT_RECT.Bottom(),
        };
        if (ctx.m_projection.Is3D()) {
            top_pt = ctx.m_projection.ProjectPoint(top_pt, TOTAL_DEPTH);
            bot_pt = ctx.m_projection.ProjectPoint(bot_pt, TOTAL_DEPTH);
        }

        const geometry::ScreenSegment GRID_SEG{
            .m_start = top_pt,
            .m_end = bot_pt,
        };
        if (const auto RES = frame.PushLine(GRID_SEG, grid_stroke); !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

[[nodiscard]] auto emit_horizontal_grid_lines(const ChartFrameContext &ctx,
                                              render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const double TOTAL_DEPTH = ctx.m_projection.Config().m_depth_pixels;
    const double MID_X = 0.5 * (ctx.m_primary_bounds.MinX() + ctx.m_primary_bounds.MaxX());

    for (const AxisTick &tick : ctx.m_y_axis.m_ticks) {
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = MID_X,
            .m_y = tick.m_data_value,
        });
        if (!SCREEN_PT) {
            continue;
        }
        const double Y_PX = SCREEN_PT->m_y_coord;
        if ((Y_PX < PLOT_RECT.m_top - 0.5) || (Y_PX > PLOT_RECT.Bottom() + 0.5)) {
            continue;
        }

        const render::StrokeStyle &grid_stroke =
            tick.m_is_major ? ctx.m_theme.m_major_grid_stroke : ctx.m_theme.m_minor_grid_stroke;

        geometry::ScreenPoint left_pt{
            .m_x_coord = PLOT_RECT.m_left,
            .m_y_coord = Y_PX,
        };
        geometry::ScreenPoint right_pt{
            .m_x_coord = PLOT_RECT.Right(),
            .m_y_coord = Y_PX,
        };
        if (ctx.m_projection.Is3D()) {
            left_pt = ctx.m_projection.ProjectPoint(left_pt, TOTAL_DEPTH);
            right_pt = ctx.m_projection.ProjectPoint(right_pt, TOTAL_DEPTH);
        }

        const geometry::ScreenSegment GRID_SEG{
            .m_start = left_pt,
            .m_end = right_pt,
        };
        if (const auto RES = frame.PushLine(GRID_SEG, grid_stroke); !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

[[nodiscard]] auto emit_zero_origin_line(const ChartFrameContext &ctx, render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if ((ctx.m_primary_bounds.MinY() >= 0.0) || (ctx.m_primary_bounds.MaxY() <= 0.0)) {
        return {};
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const double MID_X = 0.5 * (ctx.m_primary_bounds.MinX() + ctx.m_primary_bounds.MaxX());
    const auto ZERO_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = MID_X,
        .m_y = 0.0,
    });
    if (!ZERO_PT) {
        return {};
    }

    const double ZERO_Y = ZERO_PT->m_y_coord;
    if ((ZERO_Y <= PLOT_RECT.m_top) || (ZERO_Y >= PLOT_RECT.Bottom())) {
        return {};
    }

    const render::StrokeStyle ZERO_STROKE{
        .m_color = ctx.m_theme.m_axis_stroke.m_color,
        .m_width = std::max(1.0, ctx.m_theme.m_axis_stroke.m_width * 0.85),
        .m_dash = render::LineDashStyle::DASHED,
    };
    const geometry::ScreenSegment ZERO_SEG{
        .m_start =
            geometry::ScreenPoint{
                .m_x_coord = PLOT_RECT.m_left,
                .m_y_coord = ZERO_Y,
            },
        .m_end =
            geometry::ScreenPoint{
                .m_x_coord = PLOT_RECT.Right(),
                .m_y_coord = ZERO_Y,
            },
    };
    if (const auto RES = frame.PushLine(ZERO_SEG, ZERO_STROKE); !RES) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto emit_x_axis(const ChartFrameContext &ctx,
                               bool render_numeric_ticks,
                               render::FrameList &frame) -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const double BASELINE_Y = PLOT_RECT.Bottom();
    const geometry::ScreenSegment X_BASELINE{
        .m_start =
            geometry::ScreenPoint{
                .m_x_coord = PLOT_RECT.m_left,
                .m_y_coord = BASELINE_Y,
            },
        .m_end =
            geometry::ScreenPoint{
                .m_x_coord = PLOT_RECT.Right(),
                .m_y_coord = BASELINE_Y,
            },
    };
    if (const auto RES = frame.PushLine(X_BASELINE, ctx.m_theme.m_axis_stroke); !RES) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    if (!render_numeric_ticks) {
        return {};
    }

    const double MID_Y = 0.5 * (ctx.m_primary_bounds.MinY() + ctx.m_primary_bounds.MaxY());
    const double LABEL_FONT_PT = ctx.m_grid_metrics.m_x_label_font_pt;
    const double MIN_GAP_PX = ctx.m_grid_metrics.m_min_x_label_gap_px;
    double last_label_right_px = PLOT_RECT.m_left - 100.0;

    for (const AxisTick &tick : ctx.m_x_axis.m_ticks) {
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = tick.m_data_value,
            .m_y = MID_Y,
        });
        if (!SCREEN_PT) {
            continue;
        }
        const double X_PX = SCREEN_PT->m_x_coord;
        if ((X_PX < PLOT_RECT.m_left - 0.5) || (X_PX > PLOT_RECT.Right() + 0.5)) {
            continue;
        }

        const geometry::ScreenSegment TICK_SEG{
            .m_start =
                geometry::ScreenPoint{
                    .m_x_coord = X_PX,
                    .m_y_coord = BASELINE_Y,
                },
            .m_end =
                geometry::ScreenPoint{
                    .m_x_coord = X_PX,
                    .m_y_coord = BASELINE_Y + TICK_MARK_LEN_PX,
                },
        };
        if (const auto RES = frame.PushLine(TICK_SEG, ctx.m_theme.m_axis_stroke); !RES)
            [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }

        if (tick.m_label.empty()) {
            continue;
        }
        const double LABEL_HALF_W = 0.5 * estimate_text_width_px(tick.m_label, LABEL_FONT_PT);
        if ((X_PX - LABEL_HALF_W) < (last_label_right_px + MIN_GAP_PX)) {
            continue;
        }

        const geometry::ScreenPoint LABEL_ANCHOR{
            .m_x_coord = X_PX,
            .m_y_coord = BASELINE_Y + TICK_MARK_LEN_PX + TICK_LABEL_GAP_PX,
        };
        if (const auto RES = frame.PushText(LABEL_ANCHOR,
                                            tick.m_label,
                                            LABEL_FONT_PT,
                                            ctx.m_theme.m_axis_label_color,
                                            render::TextAlign::CENTER,
                                            render::TextBaseline::TOP);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        last_label_right_px = X_PX + LABEL_HALF_W;
    }

    return {};
}

[[nodiscard]] auto emit_primary_y_axis(const ChartFrameContext &ctx,
                                       bool render_numeric_ticks,
                                       render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const double AXIS_X = PLOT_RECT.m_left;
    const geometry::ScreenSegment Y_BASELINE{
        .m_start =
            geometry::ScreenPoint{
                .m_x_coord = AXIS_X,
                .m_y_coord = PLOT_RECT.m_top,
            },
        .m_end =
            geometry::ScreenPoint{
                .m_x_coord = AXIS_X,
                .m_y_coord = PLOT_RECT.Bottom(),
            },
    };
    if (const auto RES = frame.PushLine(Y_BASELINE, ctx.m_theme.m_axis_stroke); !RES) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    if (!render_numeric_ticks) {
        return {};
    }

    const double MID_X = 0.5 * (ctx.m_primary_bounds.MinX() + ctx.m_primary_bounds.MaxX());
    const double LABEL_FONT_PT = ctx.m_grid_metrics.m_y_label_font_pt;
    const double LABEL_HALF_H = 0.5 * estimate_line_height_px(LABEL_FONT_PT);
    const double MIN_GAP_PX = ctx.m_grid_metrics.m_min_y_label_gap_px;
    double last_label_top_px = PLOT_RECT.Bottom() + 100.0;

    for (const AxisTick &tick : ctx.m_y_axis.m_ticks) {
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = MID_X,
            .m_y = tick.m_data_value,
        });
        if (!SCREEN_PT) {
            continue;
        }
        const double Y_PX = SCREEN_PT->m_y_coord;
        if ((Y_PX < PLOT_RECT.m_top - 0.5) || (Y_PX > PLOT_RECT.Bottom() + 0.5)) {
            continue;
        }

        const geometry::ScreenSegment TICK_SEG{
            .m_start =
                geometry::ScreenPoint{
                    .m_x_coord = AXIS_X - TICK_MARK_LEN_PX,
                    .m_y_coord = Y_PX,
                },
            .m_end =
                geometry::ScreenPoint{
                    .m_x_coord = AXIS_X,
                    .m_y_coord = Y_PX,
                },
        };
        if (const auto RES = frame.PushLine(TICK_SEG, ctx.m_theme.m_axis_stroke); !RES)
            [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }

        if (tick.m_label.empty()) {
            continue;
        }
        if ((Y_PX + LABEL_HALF_H) > (last_label_top_px - MIN_GAP_PX)) {
            continue;
        }

        const geometry::ScreenPoint LABEL_ANCHOR{
            .m_x_coord = AXIS_X - TICK_MARK_LEN_PX - TICK_LABEL_GAP_PX,
            .m_y_coord = Y_PX,
        };
        if (const auto RES = frame.PushText(LABEL_ANCHOR,
                                            tick.m_label,
                                            LABEL_FONT_PT,
                                            ctx.m_theme.m_axis_label_color,
                                            render::TextAlign::RIGHT,
                                            render::TextBaseline::MIDDLE);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        last_label_top_px = Y_PX - LABEL_HALF_H;
    }

    return {};
}

[[nodiscard]] auto emit_secondary_y_axis(const ChartFrameContext &ctx, render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const double AXIS_X = PLOT_RECT.Right();
    const geometry::ScreenSegment SEC_BASELINE{
        .m_start =
            geometry::ScreenPoint{
                .m_x_coord = AXIS_X,
                .m_y_coord = PLOT_RECT.m_top,
            },
        .m_end =
            geometry::ScreenPoint{
                .m_x_coord = AXIS_X,
                .m_y_coord = PLOT_RECT.Bottom(),
            },
    };
    if (const auto RES = frame.PushLine(SEC_BASELINE, ctx.m_theme.m_axis_stroke); !RES)
        [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    const double MID_X = 0.5 * (ctx.m_secondary_bounds.MinX() + ctx.m_secondary_bounds.MaxX());
    const double LABEL_FONT_PT = ctx.m_grid_metrics.m_y_label_font_pt;
    const double LABEL_HALF_H = 0.5 * estimate_line_height_px(LABEL_FONT_PT);
    const double MIN_GAP_PX = ctx.m_grid_metrics.m_min_y_label_gap_px;
    double last_label_top_px = PLOT_RECT.Bottom() + 100.0;

    for (const AxisTick &tick : ctx.m_secondary_y_axis.m_ticks) {
        const auto SCREEN_PT = ctx.m_secondary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = MID_X,
            .m_y = tick.m_data_value,
        });
        if (!SCREEN_PT) {
            continue;
        }
        const double Y_PX = SCREEN_PT->m_y_coord;
        if ((Y_PX < PLOT_RECT.m_top - 0.5) || (Y_PX > PLOT_RECT.Bottom() + 0.5)) {
            continue;
        }

        const geometry::ScreenSegment TICK_SEG{
            .m_start =
                geometry::ScreenPoint{
                    .m_x_coord = AXIS_X,
                    .m_y_coord = Y_PX,
                },
            .m_end =
                geometry::ScreenPoint{
                    .m_x_coord = AXIS_X + TICK_MARK_LEN_PX,
                    .m_y_coord = Y_PX,
                },
        };
        if (const auto RES = frame.PushLine(TICK_SEG, ctx.m_theme.m_axis_stroke); !RES)
            [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }

        if (tick.m_label.empty()) {
            continue;
        }
        if ((Y_PX + LABEL_HALF_H) > (last_label_top_px - MIN_GAP_PX)) {
            continue;
        }

        const geometry::ScreenPoint LABEL_ANCHOR{
            .m_x_coord = AXIS_X + TICK_MARK_LEN_PX + TICK_LABEL_GAP_PX,
            .m_y_coord = Y_PX,
        };
        if (const auto RES = frame.PushText(LABEL_ANCHOR,
                                            tick.m_label,
                                            LABEL_FONT_PT,
                                            ctx.m_theme.m_axis_label_color,
                                            render::TextAlign::LEFT,
                                            render::TextBaseline::MIDDLE);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        last_label_top_px = Y_PX - LABEL_HALF_H;
    }

    return {};
}

[[nodiscard]] auto emit_axis_titles(const ChartConfig &config,
                                    const ChartFrameContext &ctx,
                                    render::FrameList &frame) -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const double TITLE_FONT_PT = ctx.m_theme.m_axis_title_font_pt;
    const double TITLE_LINE_H = estimate_line_height_px(TITLE_FONT_PT);

    if (!config.m_x_axis_title.empty()) {
        const double X_TICK_H = estimate_line_height_px(ctx.m_grid_metrics.m_x_label_font_pt);
        const geometry::ScreenPoint X_TITLE_ANCHOR{
            .m_x_coord = PLOT_RECT.m_left + (0.5 * PLOT_RECT.m_width),
            .m_y_coord = PLOT_RECT.Bottom() + TICK_MARK_LEN_PX + TICK_LABEL_GAP_PX + X_TICK_H +
                         AXIS_TITLE_PAD_PX,
        };
        if (const auto RES = frame.PushText(X_TITLE_ANCHOR,
                                            config.m_x_axis_title,
                                            TITLE_FONT_PT,
                                            ctx.m_theme.m_axis_title_color,
                                            render::TextAlign::CENTER,
                                            render::TextBaseline::TOP);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (!config.m_y_axis_title.empty()) {
        const geometry::ScreenPoint Y_TITLE_ANCHOR{
            .m_x_coord = std::max(8.0, 0.5 * TITLE_LINE_H + 4.0),
            .m_y_coord = PLOT_RECT.m_top + (0.5 * PLOT_RECT.m_height),
        };
        if (const auto RES = frame.PushText(Y_TITLE_ANCHOR,
                                            config.m_y_axis_title,
                                            TITLE_FONT_PT,
                                            ctx.m_theme.m_axis_title_color,
                                            render::TextAlign::CENTER,
                                            render::TextBaseline::MIDDLE,
                                            -90.0);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (config.m_has_secondary_y_axis && !config.m_secondary_y_axis_title.empty()) {
        const geometry::ScreenPoint SEC_TITLE_ANCHOR{
            .m_x_coord =
                std::max(PLOT_RECT.Right() + 28.0,
                         ctx.m_effective_viewport.TotalWidth() - (0.5 * TITLE_LINE_H) - 4.0),
            .m_y_coord = PLOT_RECT.m_top + (0.5 * PLOT_RECT.m_height),
        };
        if (const auto RES = frame.PushText(SEC_TITLE_ANCHOR,
                                            config.m_secondary_y_axis_title,
                                            TITLE_FONT_PT,
                                            ctx.m_theme.m_axis_title_color,
                                            render::TextAlign::CENTER,
                                            render::TextBaseline::MIDDLE,
                                            90.0);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    return {};
}

}  // namespace

ChartBase::ChartBase(ChartConfig config) noexcept : m_config(std::move(config)) {}

auto ChartBase::ComputeSecondaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    const auto DEFAULT_BOUNDS = geometry::DataBounds::Create(0.0, 1.0, 0.0, 1.0);
    if (!DEFAULT_BOUNDS) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *DEFAULT_BOUNDS;
}

LegendLayout ChartBase::ComputeLegendLayout(const geometry::Viewport &base_viewport,
                                            const ChartConfig &config,
                                            const ChartTheme &scaled_theme,
                                            std::span<const LegendEntry> entries,
                                            bool has_cartesian_axes) {
    const geometry::Margins BASE_MARGINS = base_viewport.GetMargins();
    const double CONTENT_LEFT =
        has_cartesian_axes ? BASE_MARGINS.m_left : std::min(BASE_MARGINS.m_left, 16.0);
    const double CONTENT_RIGHT_PAD =
        has_cartesian_axes ? BASE_MARGINS.m_right : std::min(BASE_MARGINS.m_right, 16.0);
    const double CONTENT_RIGHT =
        std::max(CONTENT_LEFT + 60.0, base_viewport.TotalWidth() - CONTENT_RIGHT_PAD);
    const double AVAILABLE_WIDTH = CONTENT_RIGHT - CONTENT_LEFT;

    LegendLayout layout{};
    double cursor_y = HEADER_TOP_PAD_PX;

    if (!config.m_title.empty()) {
        const double TITLE_H = estimate_line_height_px(scaled_theme.m_title_font_pt);
        layout.m_has_title = true;
        layout.m_title_anchor = geometry::ScreenPoint{
            .m_x_coord = CONTENT_LEFT,
            .m_y_coord = cursor_y + (0.5 * TITLE_H),
        };
        cursor_y += TITLE_H + HEADER_SECTION_GAP_PX;
    }

    if (!config.m_subtitle.empty()) {
        const double SUBTITLE_H = estimate_line_height_px(scaled_theme.m_subtitle_font_pt);
        layout.m_has_subtitle = true;
        layout.m_subtitle_anchor = geometry::ScreenPoint{
            .m_x_coord = CONTENT_LEFT,
            .m_y_coord = cursor_y + (0.5 * SUBTITLE_H),
        };
        cursor_y += SUBTITLE_H + HEADER_SECTION_GAP_PX;
    }

    if (config.m_show_legend && !entries.empty()) {
        layout.m_items.reserve(std::min<std::size_t>(entries.size(), 24U));
        const double ROW_H =
            std::max(LEGEND_SWATCH_SIZE_PX, estimate_line_height_px(scaled_theme.m_legend_font_pt));
        const double MAX_ITEM_LABEL_W = std::max(48.0, (AVAILABLE_WIDTH * 0.45) - 24.0);
        const double OVERFLOW_RESERVE_W =
            estimate_text_width_px("+99 more", scaled_theme.m_legend_font_pt) + 8.0;

        double cursor_x = CONTENT_LEFT;
        std::size_t row_idx = 0U;

        for (const auto &[ENTRY_IDX, entry] : std::views::zip(std::views::iota(0UZ), entries)) {
            const std::string DISPLAY_LABEL = truncate_legend_label(entry.m_label,
                                                                    MAX_ITEM_LABEL_W,
                                                                    scaled_theme.m_legend_font_pt);
            const double LABEL_W =
                estimate_text_width_px(DISPLAY_LABEL, scaled_theme.m_legend_font_pt);
            const double ITEM_W = LEGEND_SWATCH_SIZE_PX + LEGEND_SWATCH_GAP_PX + LABEL_W;

            const bool IS_LAST_ROW = (row_idx + 1U) >= MAX_LEGEND_ROWS;
            const double ROW_LIMIT =
                IS_LAST_ROW ? (CONTENT_RIGHT - OVERFLOW_RESERVE_W) : CONTENT_RIGHT;

            if ((cursor_x > CONTENT_LEFT) && ((cursor_x + ITEM_W) > ROW_LIMIT)) {
                ++row_idx;
                if (row_idx >= MAX_LEGEND_ROWS) {
                    layout.m_overflow_count = entries.size() - ENTRY_IDX;
                    layout.m_overflow_anchor = geometry::ScreenPoint{
                        .m_x_coord = cursor_x,
                        .m_y_coord = cursor_y + (0.5 * ROW_H),
                    };
                    break;
                }
                cursor_x = CONTENT_LEFT;
                cursor_y += ROW_H + LEGEND_ROW_GAP_PX;
            }

            const double CENTER_Y = cursor_y + (0.5 * ROW_H);
            layout.m_items.push_back(LegendItemLayout{
                .m_series_idx = ENTRY_IDX,
                .m_swatch_rect =
                    geometry::RectBounds{
                        .m_left = cursor_x,
                        .m_top = CENTER_Y - (0.5 * LEGEND_SWATCH_SIZE_PX),
                        .m_width = LEGEND_SWATCH_SIZE_PX,
                        .m_height = LEGEND_SWATCH_SIZE_PX,
                    },
                .m_label_anchor =
                    geometry::ScreenPoint{
                        .m_x_coord = cursor_x + LEGEND_SWATCH_SIZE_PX + LEGEND_SWATCH_GAP_PX,
                        .m_y_coord = CENTER_Y,
                    },
                .m_hit_rect =
                    geometry::RectBounds{
                        .m_left = cursor_x,
                        .m_top = cursor_y,
                        .m_width = ITEM_W,
                        .m_height = ROW_H,
                    },
                .m_display_label = DISPLAY_LABEL,
                .m_color = entry.m_color,
                .m_visible = entry.m_visible,
            });

            cursor_x += ITEM_W + LEGEND_ITEM_GAP_PX;
        }

        cursor_y += ROW_H + HEADER_BOTTOM_PAD_PX;
    } else if (layout.m_has_title || layout.m_has_subtitle) {
        cursor_y += HEADER_BOTTOM_PAD_PX;
    }

    layout.m_reserved_top_px = std::max(BASE_MARGINS.m_top, cursor_y);
    return layout;
}

auto ChartBase::BuildFrame(const geometry::Viewport &base_viewport, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (!is_viewport_usable(base_viewport)) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const ChartTheme BASE_THEME = ChartTheme::FromPreset(m_config.m_theme_preset);
    const ChartTheme SCALED_THEME =
        BASE_THEME.ScaledForViewport(base_viewport.TotalWidth(), base_viewport.TotalHeight());
    const Projection3D PROJECTION{m_config.m_projection_3d};

    frame.Reset(base_viewport);
    frame.PushClear(SCALED_THEME.m_background_color);

    const bool HAS_CARTESIAN_AXES = ShouldRenderCartesianPlane();
    const LegendLayout LEGEND_LAYOUT = ComputeLegendLayout(
        base_viewport, m_config, SCALED_THEME, GetLegendEntries(), HAS_CARTESIAN_AXES);

    const auto EFF_VIEWPORT_RES = ComputeEffectiveViewport(base_viewport,
                                                           PROJECTION,
                                                           SCALED_THEME,
                                                           LEGEND_LAYOUT.m_reserved_top_px);
    if (!EFF_VIEWPORT_RES) [[unlikely]] {
        return std::unexpected(EFF_VIEWPORT_RES.error());
    }

    const auto PRIMARY_BOUNDS_RES = ComputePrimaryBounds();
    if (!PRIMARY_BOUNDS_RES) [[unlikely]] {
        return std::unexpected(PRIMARY_BOUNDS_RES.error());
    }

    const auto SECONDARY_BOUNDS_RES = HAS_CARTESIAN_AXES
                                          ? ComputeSecondaryBounds()
                                          : std::expected<geometry::DataBounds, ChartError>{
                                                *PRIMARY_BOUNDS_RES,
                                            };
    if (!SECONDARY_BOUNDS_RES) [[unlikely]] {
        return std::unexpected(SECONDARY_BOUNDS_RES.error());
    }

    AdaptiveGridMetrics grid_metrics{
        .m_x_target_ticks = m_config.m_x_axis_config.m_target_tick_count,
        .m_y_target_ticks = m_config.m_y_axis_config.m_target_tick_count,
        .m_x_label_font_pt = SCALED_THEME.m_axis_label_font_pt,
        .m_y_label_font_pt = SCALED_THEME.m_axis_label_font_pt,
        .m_min_x_label_gap_px = 6.0,
        .m_min_y_label_gap_px = 4.0,
    };

    ComputedAxis resolved_x_axis{};
    ComputedAxis resolved_y_axis{};
    ComputedAxis resolved_sec_y_axis{};
    geometry::DataBounds snapped_primary = *PRIMARY_BOUNDS_RES;
    geometry::DataBounds resolved_sec_bounds = *SECONDARY_BOUNDS_RES;
    geometry::ScaleType eff_x_scale = geometry::ScaleType::LINEAR;
    geometry::ScaleType eff_y_scale = geometry::ScaleType::LINEAR;
    geometry::ScaleType eff_sec_y_scale = geometry::ScaleType::LINEAR;

    if (HAS_CARTESIAN_AXES) {
        if (IsLiveSlidingMode()) {
            const LiveStreamBoundsTracker TRACKER{m_config.m_live_stream_config};
            grid_metrics =
                TRACKER.ComputeAdaptiveMetrics(ActiveSampleCount(),
                                               PRIMARY_BOUNDS_RES->SpanY(),
                                               SCALED_THEME.m_axis_label_font_pt,
                                               m_config.m_x_axis_config.m_target_tick_count,
                                               m_config.m_y_axis_config.m_target_tick_count);
        }

        AxisScaleConfig x_cfg = m_config.m_x_axis_config;
        x_cfg.m_target_tick_count = grid_metrics.m_x_target_ticks;
        if (IsLiveSlidingMode()) {
            x_cfg.m_snap_bounds_to_ticks = false;
        }

        AxisScaleConfig y_cfg = m_config.m_y_axis_config;
        y_cfg.m_target_tick_count = grid_metrics.m_y_target_ticks;

        AxisScaleConfig sec_y_cfg = m_config.m_secondary_y_axis_config;
        sec_y_cfg.m_target_tick_count = grid_metrics.m_y_target_ticks;

        const auto X_AXIS_RES =
            AxisScale::Compute(PRIMARY_BOUNDS_RES->MinX(), PRIMARY_BOUNDS_RES->MaxX(), x_cfg);
        const auto Y_AXIS_RES =
            AxisScale::Compute(PRIMARY_BOUNDS_RES->MinY(), PRIMARY_BOUNDS_RES->MaxY(), y_cfg);
        if (!X_AXIS_RES || !Y_AXIS_RES) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        resolved_x_axis = *X_AXIS_RES;
        resolved_y_axis = *Y_AXIS_RES;

        const auto SNAPPED_PRIMARY_RES = geometry::DataBounds::Create(resolved_x_axis.m_axis_min,
                                                                      resolved_x_axis.m_axis_max,
                                                                      resolved_y_axis.m_axis_min,
                                                                      resolved_y_axis.m_axis_max);
        if (!SNAPPED_PRIMARY_RES) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        snapped_primary = *SNAPPED_PRIMARY_RES;

        if (m_config.m_has_secondary_y_axis) {
            const auto SEC_AXIS_RES = AxisScale::Compute(SECONDARY_BOUNDS_RES->MinY(),
                                                         SECONDARY_BOUNDS_RES->MaxY(),
                                                         sec_y_cfg);
            if (!SEC_AXIS_RES) [[unlikely]] {
                return std::unexpected(ChartError::GEOMETRY_FAILURE);
            }
            resolved_sec_y_axis = *SEC_AXIS_RES;
            const auto SNAPPED_SEC_RES =
                geometry::DataBounds::Create(resolved_x_axis.m_axis_min,
                                             resolved_x_axis.m_axis_max,
                                             resolved_sec_y_axis.m_axis_min,
                                             resolved_sec_y_axis.m_axis_max);
            if (!SNAPPED_SEC_RES) [[unlikely]] {
                return std::unexpected(ChartError::GEOMETRY_FAILURE);
            }
            resolved_sec_bounds = *SNAPPED_SEC_RES;
        }

        eff_x_scale = x_cfg.m_scale_type;
        eff_y_scale = y_cfg.m_scale_type;
        eff_sec_y_scale = sec_y_cfg.m_scale_type;
    }

    const auto PRIMARY_TRANSFORM_RES = geometry::CoordinateTransform::Create(*EFF_VIEWPORT_RES,
                                                                             snapped_primary,
                                                                             eff_x_scale,
                                                                             eff_y_scale);
    if (!PRIMARY_TRANSFORM_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    const auto SECONDARY_TRANSFORM_RES =
        (HAS_CARTESIAN_AXES && m_config.m_has_secondary_y_axis)
            ? geometry::CoordinateTransform::Create(*EFF_VIEWPORT_RES,
                                                    resolved_sec_bounds,
                                                    eff_x_scale,
                                                    eff_sec_y_scale)
            : PRIMARY_TRANSFORM_RES;
    if (!SECONDARY_TRANSFORM_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const ChartFrameContext CTX{
        .m_effective_viewport = *EFF_VIEWPORT_RES,
        .m_primary_bounds = snapped_primary,
        .m_secondary_bounds = resolved_sec_bounds,
        .m_primary_transform = *PRIMARY_TRANSFORM_RES,
        .m_secondary_transform = *SECONDARY_TRANSFORM_RES,
        .m_x_axis = std::move(resolved_x_axis),
        .m_y_axis = std::move(resolved_y_axis),
        .m_secondary_y_axis = std::move(resolved_sec_y_axis),
        .m_grid_metrics = grid_metrics,
        .m_theme = SCALED_THEME,
        .m_projection = PROJECTION,
    };

    if (HAS_CARTESIAN_AXES) {
        if (const auto RES = RenderStageAndGrid(CTX, frame); !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }

    frame.PushClip(CTX.m_effective_viewport.GetPlotRect());
    const auto PLOT_RES = RenderPlotContent(CTX, frame);
    frame.PushResetClip();
    if (!PLOT_RES) [[unlikely]] {
        return std::unexpected(PLOT_RES.error());
    }

    if (HAS_CARTESIAN_AXES) {
        if (const auto RES = RenderAxesAndTicks(CTX, frame); !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }
    if (const auto RES = RenderHeaderAndLegend(LEGEND_LAYOUT, SCALED_THEME, frame); !RES)
        [[unlikely]] {
        return std::unexpected(RES.error());
    }
    if (const auto RES = RenderHoverOverlay(CTX, frame); !RES) [[unlikely]] {
        return std::unexpected(RES.error());
    }

    return {};
}

auto ChartBase::ComputeEffectiveViewport(const geometry::Viewport &base_viewport,
                                         const Projection3D &projection,
                                         const ChartTheme &scaled_theme,
                                         double reserved_top_px) const noexcept
    -> std::expected<geometry::Viewport, ChartError> {
    geometry::Margins margins = base_viewport.GetMargins();
    const bool HAS_CARTESIAN = ShouldRenderCartesianPlane();
    if (!HAS_CARTESIAN) {
        margins.m_left = std::min(margins.m_left, 16.0);
        margins.m_right = std::min(margins.m_right, 16.0);
        margins.m_bottom = std::min(margins.m_bottom, 16.0);
    }
    margins.m_top = std::max(margins.m_top, reserved_top_px);

    if (HAS_CARTESIAN) {
        margins.m_left += std::max(0.0, ComputeAdditionalLeftMarginPx(scaled_theme));

        if (!m_config.m_y_axis_title.empty()) {
            margins.m_left += estimate_line_height_px(scaled_theme.m_axis_title_font_pt) + 6.0;
        }
        if (!m_config.m_x_axis_title.empty()) {
            margins.m_bottom += estimate_line_height_px(scaled_theme.m_axis_title_font_pt) + 6.0;
        }
        if (m_config.m_has_secondary_y_axis) {
            margins.m_right = std::max(margins.m_right, 54.0);
            if (!m_config.m_secondary_y_axis_title.empty()) {
                margins.m_right += estimate_line_height_px(scaled_theme.m_axis_title_font_pt) + 6.0;
            }
        }

        if (projection.Is3D()) {
            const geometry::ScreenPoint DEPTH_SHIFT = projection.TotalDepthShift();
            margins.m_right += std::max(0.0, DEPTH_SHIFT.m_x_coord);
            margins.m_top += std::max(0.0, DEPTH_SHIFT.m_y_coord);
        }
    }

    const auto VIEWPORT_RES = geometry::Viewport::Create(base_viewport.TotalWidth(),
                                                         base_viewport.TotalHeight(),
                                                         margins);
    if (!VIEWPORT_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *VIEWPORT_RES;
}

auto ChartBase::RenderStageAndGrid(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (ctx.m_projection.Is3D()) {
        if (const auto RES = emit_3d_stage_box(ctx, frame); !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
    } else {
        const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
        const render::FillStyle PLOT_FILL{
            .m_color = ctx.m_theme.m_plot_background_color,
            .m_mode = render::FillMode::SOLID,
        };
        if (const auto RES = frame.PushRect(PLOT_RECT, PLOT_FILL, ctx.m_theme.m_plot_border_stroke);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (m_config.m_show_grid) {
        if (const auto RES = emit_vertical_grid_lines(ctx, frame); !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
        if (const auto RES = emit_horizontal_grid_lines(ctx, frame); !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }

    if (m_config.m_highlight_zero_origin) {
        if (const auto RES = emit_zero_origin_line(ctx, frame); !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }

    return {};
}

auto ChartBase::RenderAxesAndTicks(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (const auto RES = emit_x_axis(ctx, ShouldRenderNumericXTicks(), frame); !RES) [[unlikely]] {
        return std::unexpected(RES.error());
    }
    if (const auto RES = emit_primary_y_axis(ctx, ShouldRenderNumericYTicks(), frame); !RES)
        [[unlikely]] {
        return std::unexpected(RES.error());
    }
    if (m_config.m_has_secondary_y_axis) {
        if (const auto RES = emit_secondary_y_axis(ctx, frame); !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }
    return emit_axis_titles(m_config, ctx, frame);
}

auto ChartBase::RenderHeaderAndLegend(const LegendLayout &legend_layout,
                                      const ChartTheme &scaled_theme,
                                      render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (legend_layout.m_has_title) {
        if (const auto RES = frame.PushText(legend_layout.m_title_anchor,
                                            m_config.m_title,
                                            scaled_theme.m_title_font_pt,
                                            scaled_theme.m_title_color,
                                            render::TextAlign::LEFT,
                                            render::TextBaseline::MIDDLE);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (legend_layout.m_has_subtitle) {
        if (const auto RES = frame.PushText(legend_layout.m_subtitle_anchor,
                                            m_config.m_subtitle,
                                            scaled_theme.m_subtitle_font_pt,
                                            scaled_theme.m_subtitle_color,
                                            render::TextAlign::LEFT,
                                            render::TextBaseline::MIDDLE);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    for (const LegendItemLayout &item : legend_layout.m_items) {
        const render::ColorRgba SWATCH_COLOR = item.m_visible
                                                   ? item.m_color
                                                   : render::ColorRgba::Rgba(item.m_color.m_red,
                                                                             item.m_color.m_green,
                                                                             item.m_color.m_blue,
                                                                             72U);
        const render::FillStyle SWATCH_FILL{
            .m_color = SWATCH_COLOR,
            .m_mode = item.m_visible ? render::FillMode::SOLID : render::FillMode::NONE,
        };
        const render::StrokeStyle SWATCH_STROKE{
            .m_color = item.m_color,
            .m_width = 1.2,
            .m_dash = render::LineDashStyle::SOLID,
        };
        if (const auto RES = frame.PushRect(item.m_swatch_rect, SWATCH_FILL, SWATCH_STROKE); !RES)
            [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }

        const render::ColorRgba TEXT_COLOR =
            item.m_visible ? scaled_theme.m_legend_text_color : scaled_theme.m_subtitle_color;
        if (const auto RES = frame.PushText(item.m_label_anchor,
                                            item.m_display_label,
                                            scaled_theme.m_legend_font_pt,
                                            TEXT_COLOR,
                                            render::TextAlign::LEFT,
                                            render::TextBaseline::MIDDLE);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (legend_layout.m_overflow_count > 0U) {
        std::array<char, 32> overflow_buf{};
        const auto FMT_RES = std::format_to_n(overflow_buf.data(),
                                              overflow_buf.size(),
                                              "+{} more",
                                              legend_layout.m_overflow_count);
        const auto WRITTEN =
            static_cast<std::size_t>(std::distance(overflow_buf.data(), FMT_RES.out));
        const std::string_view OVERFLOW_LABEL{overflow_buf.data(), WRITTEN};
        if (const auto RES = frame.PushText(legend_layout.m_overflow_anchor,
                                            OVERFLOW_LABEL,
                                            scaled_theme.m_legend_font_pt,
                                            scaled_theme.m_subtitle_color,
                                            render::TextAlign::LEFT,
                                            render::TextBaseline::MIDDLE);
            !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    return {};
}

auto ChartBase::RenderHoverOverlay(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (!m_hover.m_active || !m_hover.m_cursor_pos.IsFinite()) {
        return {};
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    if (!PLOT_RECT.Contains(m_hover.m_cursor_pos)) {
        return {};
    }

    if (ShouldRenderCartesianPlane()) {
        const render::StrokeStyle CROSSHAIR_STROKE{
            .m_color = ctx.m_theme.m_tooltip_border_stroke.m_color,
            .m_width = 1.0,
            .m_dash = render::LineDashStyle::DASHED,
        };
        const geometry::ScreenSegment V_LINE{
            .m_start =
                geometry::ScreenPoint{
                    .m_x_coord = m_hover.m_cursor_pos.m_x_coord,
                    .m_y_coord = PLOT_RECT.m_top,
                },
            .m_end =
                geometry::ScreenPoint{
                    .m_x_coord = m_hover.m_cursor_pos.m_x_coord,
                    .m_y_coord = PLOT_RECT.Bottom(),
                },
        };
        const geometry::ScreenSegment H_LINE{
            .m_start =
                geometry::ScreenPoint{
                    .m_x_coord = PLOT_RECT.m_left,
                    .m_y_coord = m_hover.m_cursor_pos.m_y_coord,
                },
            .m_end =
                geometry::ScreenPoint{
                    .m_x_coord = PLOT_RECT.Right(),
                    .m_y_coord = m_hover.m_cursor_pos.m_y_coord,
                },
        };
        if (const auto RES = frame.PushLine(V_LINE, CROSSHAIR_STROKE); !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        if (const auto RES = frame.PushLine(H_LINE, CROSSHAIR_STROKE); !RES) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (m_hover.m_readout_text.empty()) {
        return {};
    }

    const double FONT_PT = ctx.m_theme.m_legend_font_pt;
    const double LINE_H = estimate_line_height_px(FONT_PT);
    const TooltipMetrics METRICS = measure_tooltip_text(m_hover.m_readout_text, FONT_PT);
    constexpr double PAD_X = 8.0;
    constexpr double PAD_Y = 6.0;
    constexpr double CURSOR_OFFSET = 12.0;

    const double BOX_W = METRICS.m_max_width_px + (2.0 * PAD_X);
    const double BOX_H = (static_cast<double>(METRICS.m_line_count) * LINE_H) + (2.0 * PAD_Y);

    double box_left = m_hover.m_cursor_pos.m_x_coord + CURSOR_OFFSET;
    if ((box_left + BOX_W) > PLOT_RECT.Right()) {
        box_left =
            std::max(PLOT_RECT.m_left, m_hover.m_cursor_pos.m_x_coord - BOX_W - CURSOR_OFFSET);
    }
    double box_top = m_hover.m_cursor_pos.m_y_coord - BOX_H - CURSOR_OFFSET;
    if (box_top < PLOT_RECT.m_top) {
        box_top =
            std::min(PLOT_RECT.Bottom() - BOX_H, m_hover.m_cursor_pos.m_y_coord + CURSOR_OFFSET);
    }

    const geometry::RectBounds TOOLTIP_RECT{
        .m_left = box_left,
        .m_top = box_top,
        .m_width = BOX_W,
        .m_height = BOX_H,
    };
    const render::FillStyle TOOLTIP_FILL{
        .m_color = ctx.m_theme.m_tooltip_bg_color,
        .m_mode = render::FillMode::SOLID,
    };
    if (const auto RES =
            frame.PushRect(TOOLTIP_RECT, TOOLTIP_FILL, ctx.m_theme.m_tooltip_border_stroke);
        !RES) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    const double START_TEXT_Y = box_top + PAD_Y + (0.5 * LINE_H);
    return emit_tooltip_text_lines(m_hover.m_readout_text,
                                   box_left + PAD_X,
                                   START_TEXT_Y,
                                   LINE_H,
                                   FONT_PT,
                                   ctx.m_theme.m_legend_text_color,
                                   frame);
}

}  // namespace chartplus::kernel
