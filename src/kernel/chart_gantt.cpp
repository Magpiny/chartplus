// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_gantt.cpp
// Purpose:     Implementation of 2D & 3D Engineering Gantt Timeline kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_gantt.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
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

[[nodiscard]] render::ColorRgba resolve_task_color(const GanttTaskSpec &task,
                                                   const ChartTheme &theme,
                                                   std::size_t idx) noexcept {
    return task.m_custom_color.value_or(theme.SeriesColor(idx));
}

[[nodiscard]] auto emit_gantt_milestone(const geometry::ScreenPoint &center,
                                        double half_sz,
                                        render::ColorRgba color,
                                        render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const std::array<geometry::ScreenPoint, 4U> DIAMOND{
        geometry::ScreenPoint{
            .m_x_coord = center.m_x_coord,
            .m_y_coord = center.m_y_coord - half_sz,
        },
        geometry::ScreenPoint{
            .m_x_coord = center.m_x_coord + half_sz,
            .m_y_coord = center.m_y_coord,
        },
        geometry::ScreenPoint{
            .m_x_coord = center.m_x_coord,
            .m_y_coord = center.m_y_coord + half_sz,
        },
        geometry::ScreenPoint{
            .m_x_coord = center.m_x_coord - half_sz,
            .m_y_coord = center.m_y_coord,
        },
    };
    const render::FillStyle FILL{
        .m_color = color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle STROKE{
        .m_color = ChartTheme::AdjustBrightness(color, 1.32),
        .m_width = 1.4,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{DIAMOND}, FILL, STROKE))
        [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto emit_dependency_links(std::span<const GanttTaskSpec> tasks,
                                         const ChartFrameContext &ctx,
                                         render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const std::size_t COUNT = tasks.size();
    const render::StrokeStyle DEP_STROKE{
        .m_color = ctx.m_theme.m_axis_label_color,
        .m_width = 1.15,
        .m_dash = render::LineDashStyle::SOLID,
    };

    for (std::size_t task_idx = 0U; task_idx < COUNT; ++task_idx) {
        const GanttTaskSpec &task =
            *std::next(tasks.begin(), static_cast<std::ptrdiff_t>(task_idx));
        const auto ROW_Y = static_cast<double>(COUNT - 1U - task_idx);
        const auto DST_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = task.m_start,
            .m_y = ROW_Y,
        });
        if (!DST_PT) {
            continue;
        }

        for (const std::size_t PRED_IDX : task.m_depends_on) {
            if (PRED_IDX >= COUNT || PRED_IDX == task_idx) {
                continue;
            }
            const GanttTaskSpec &pred =
                *std::next(tasks.begin(), static_cast<std::ptrdiff_t>(PRED_IDX));
            const auto PRED_Y = static_cast<double>(COUNT - 1U - PRED_IDX);
            const auto SRC_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
                .m_x = pred.m_end,
                .m_y = PRED_Y,
            });
            if (!SRC_PT) {
                continue;
            }

            const double ELBOW_X =
                std::max(SRC_PT->m_x_coord + 8.0, 0.5 * (SRC_PT->m_x_coord + DST_PT->m_x_coord));
            const std::array<geometry::ScreenPoint, 4U> ELBOW{
                *SRC_PT,
                geometry::ScreenPoint{
                    .m_x_coord = ELBOW_X,
                    .m_y_coord = SRC_PT->m_y_coord,
                },
                geometry::ScreenPoint{
                    .m_x_coord = ELBOW_X,
                    .m_y_coord = DST_PT->m_y_coord,
                },
                *DST_PT,
            };
            if (!frame.PushPolyline(std::span<const geometry::ScreenPoint>{ELBOW}, DEP_STROKE))
                [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }
    return {};
}

}  // namespace

ChartGantt::ChartGantt(ChartConfig config, GanttOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {}

auto ChartGantt::SetOptions(GanttOptions options) -> std::expected<void, ChartError> {
    if (!std::isfinite(options.m_bar_height_ratio) || options.m_bar_height_ratio < 0.25 ||
        options.m_bar_height_ratio > 0.90) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (options.m_now_marker_x.has_value() && !std::isfinite(*options.m_now_marker_x))
        [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_options = options;
    return {};
}

auto ChartGantt::AddTask(GanttTaskSpec task) -> std::expected<std::size_t, ChartError> {
    if (!task.IsValid()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t NEW_IDX = m_tasks.size();
    m_tasks.push_back(std::move(task));
    RebuildLegendEntries();
    return NEW_IDX;
}

auto ChartGantt::SetTasks(std::span<const GanttTaskSpec> tasks) -> std::expected<void, ChartError> {
    if (!std::ranges::all_of(tasks, &GanttTaskSpec::IsValid)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_tasks.assign(tasks.begin(), tasks.end());
    RebuildLegendEntries();
    return {};
}

void ChartGantt::ClearTasks() noexcept {
    m_tasks.clear();
    m_legend_entries.clear();
}

void ChartGantt::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(std::min<std::size_t>(m_tasks.size(), 8U));
    for (std::size_t idx = 0U; idx < m_tasks.size(); ++idx) {
        const GanttTaskSpec &task = m_tasks.at(idx);
        const std::string &legend_key = task.m_group.empty() ? task.m_label : task.m_group;
        const bool ALREADY_SEEN =
            std::ranges::any_of(m_legend_entries, [&](const LegendEntry &entry) noexcept {
                return entry.m_label == legend_key;
            });
        if (!ALREADY_SEEN && !legend_key.empty()) {
            m_legend_entries.push_back(LegendEntry{
                .m_label = legend_key,
                .m_color = resolve_task_color(task, THEME, idx),
                .m_visible = true,
            });
        }
    }
}

double ChartGantt::ComputeAdditionalLeftMarginPx(const ChartTheme &scaled_theme) const noexcept {
    std::size_t max_chars = 0U;
    for (const GanttTaskSpec &task : m_tasks) {
        max_chars = std::max(max_chars, task.m_label.size());
    }
    if (max_chars == 0U) {
        return 0.0;
    }
    const double CHAR_W = scaled_theme.m_axis_label_font_pt * 0.62;
    return std::clamp((static_cast<double>(max_chars) * CHAR_W) + 12.0, 24.0, 140.0);
}

auto ChartGantt::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    if (m_tasks.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    double min_t = m_tasks.front().m_start;
    double max_t = m_tasks.front().m_end;
    for (const GanttTaskSpec &task : m_tasks) {
        min_t = std::min(min_t, task.m_start);
        max_t = std::max(max_t, task.m_end);
    }
    if (m_options.m_now_marker_x.has_value()) {
        min_t = std::min(min_t, *m_options.m_now_marker_x);
        max_t = std::max(max_t, *m_options.m_now_marker_x);
    }

    const double PAD_T = (max_t > min_t) ? ((max_t - min_t) * 0.05) : 1.0;
    const auto BOUNDS_RES = geometry::DataBounds::Create(min_t - PAD_T,
                                                         max_t + PAD_T,
                                                         -0.6,
                                                         static_cast<double>(m_tasks.size()) - 0.4);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

[[nodiscard]] static auto emit_gantt_task_bar(const GanttTaskSpec &task,
                                              std::size_t idx,
                                              std::size_t total_count,
                                              double bar_h_px,
                                              const GanttOptions &options,
                                              const ChartFrameContext &ctx,
                                              render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const auto ROW_Y = static_cast<double>(total_count - 1U - idx);
    const auto START_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = task.m_start,
        .m_y = ROW_Y,
    });
    const auto END_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = task.m_end,
        .m_y = ROW_Y,
    });
    if (!START_PT || !END_PT) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const render::ColorRgba COLOR = resolve_task_color(task, ctx.m_theme, idx);
    if (task.m_is_milestone) {
        return emit_gantt_milestone(*START_PT, std::min(8.0, bar_h_px * 0.45), COLOR, frame);
    }

    const double BAR_W = std::max(3.0, END_PT->m_x_coord - START_PT->m_x_coord);
    const geometry::RectBounds BAR_RECT{
        .m_left = START_PT->m_x_coord,
        .m_top = START_PT->m_y_coord - (0.5 * bar_h_px),
        .m_width = BAR_W,
        .m_height = bar_h_px,
    };

    if (ctx.m_projection.Is3D()) {
        const double DEPTH = ctx.m_projection.Config().m_depth_pixels;
        const Prism3DFaces PRISM =
            ctx.m_projection.BuildPrismFaces(BAR_RECT, DEPTH * 0.14, DEPTH * 0.50, COLOR);
        const render::StrokeStyle EDGE{
            .m_color = ChartTheme::AdjustBrightness(COLOR, 0.58),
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
    } else {
        const render::FillStyle PLAN_FILL{
            .m_color = render::ColorRgba::Rgba(COLOR.m_red, COLOR.m_green, COLOR.m_blue, 95U),
            .m_mode = render::FillMode::SOLID,
        };
        const render::StrokeStyle BAR_STROKE{
            .m_color = COLOR,
            .m_width = 1.3,
            .m_dash = render::LineDashStyle::SOLID,
        };
        if (!frame.PushRect(BAR_RECT, PLAN_FILL, BAR_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        if (options.m_show_progress_fill && task.m_progress > 0.0) {
            const geometry::RectBounds PROG_RECT{
                .m_left = BAR_RECT.m_left,
                .m_top = BAR_RECT.m_top,
                .m_width = BAR_W * std::clamp(task.m_progress, 0.0, 1.0),
                .m_height = BAR_RECT.m_height,
            };
            const render::FillStyle PROG_FILL{
                .m_color = COLOR,
                .m_mode = render::FillMode::SOLID,
            };
            if (!frame.PushRect(PROG_RECT, PROG_FILL, BAR_STROKE)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    if (options.m_show_progress_labels && BAR_W >= 28.0) {
        std::array<char, 16> pct_buf{};
        const auto FMT =
            std::format_to_n(pct_buf.data(), pct_buf.size(), "{:.0f}%", task.m_progress * 100.0);
        const auto LEN = static_cast<std::size_t>(std::distance(pct_buf.data(), FMT.out));
        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = BAR_RECT.Right() + 5.0,
                    .m_y_coord = START_PT->m_y_coord,
                },
                std::string_view{pct_buf.data(), LEN},
                std::max(7.5, ctx.m_theme.m_axis_label_font_pt * 0.85),
                ctx.m_theme.m_axis_label_color,
                render::TextAlign::LEFT,
                render::TextBaseline::MIDDLE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

[[nodiscard]] static auto emit_gantt_zebra_rows(std::size_t count,
                                                double row_h_px,
                                                const geometry::RectBounds &plot_rect,
                                                const ChartFrameContext &ctx,
                                                render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const render::FillStyle ZEBRA_FILL{
        .m_color = render::ColorRgba::Rgba(ctx.m_theme.m_major_grid_stroke.m_color.m_red,
                                           ctx.m_theme.m_major_grid_stroke.m_color.m_green,
                                           ctx.m_theme.m_major_grid_stroke.m_color.m_blue,
                                           24U),
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle NO_STROKE{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_width = 0.0,
        .m_dash = render::LineDashStyle::SOLID,
    };
    for (std::size_t idx = 0U; idx < count; idx += 2U) {
        const auto ROW_Y = static_cast<double>(count - 1U - idx);
        const auto ROW_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = ctx.m_primary_bounds.MinX(),
            .m_y = ROW_Y,
        });
        if (!ROW_PT) {
            continue;
        }
        const geometry::RectBounds BAND{
            .m_left = plot_rect.m_left,
            .m_top = ROW_PT->m_y_coord - (0.5 * row_h_px),
            .m_width = plot_rect.m_width,
            .m_height = row_h_px,
        };
        if (!frame.PushRect(BAND, ZEBRA_FILL, NO_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

[[nodiscard]] static auto emit_gantt_row_labels(std::span<const GanttTaskSpec> tasks,
                                                const geometry::RectBounds &plot_rect,
                                                const ChartFrameContext &ctx,
                                                render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const std::size_t COUNT = tasks.size();
    frame.PushResetClip();
    std::size_t idx = 0U;
    for (const GanttTaskSpec &task : tasks) {
        const std::size_t ROW_IDX = idx;
        ++idx;
        if (task.m_label.empty()) {
            continue;
        }
        const auto ROW_Y = static_cast<double>(COUNT - 1U - ROW_IDX);
        const auto ROW_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = ctx.m_primary_bounds.MinX(),
            .m_y = ROW_Y,
        });
        if (!ROW_PT) {
            continue;
        }
        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = plot_rect.m_left - 8.0,
                    .m_y_coord = ROW_PT->m_y_coord,
                },
                task.m_label,
                ctx.m_theme.m_axis_label_font_pt,
                ctx.m_theme.m_axis_label_color,
                render::TextAlign::RIGHT,
                render::TextBaseline::MIDDLE)) [[unlikely]] {
            frame.PushClip(plot_rect);
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    frame.PushClip(plot_rect);
    return {};
}

auto ChartGantt::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_tasks.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const std::size_t COUNT = m_tasks.size();
    const double ROW_H_PX = PLOT_RECT.m_height / static_cast<double>(COUNT);
    const double BAR_H_PX = std::max(4.0, ROW_H_PX * m_options.m_bar_height_ratio);

    if (m_options.m_show_zebra_rows) {
        if (const auto ZEBRA_RES = emit_gantt_zebra_rows(COUNT, ROW_H_PX, PLOT_RECT, ctx, frame);
            !ZEBRA_RES) [[unlikely]] {
            return std::unexpected(ZEBRA_RES.error());
        }
    }

    if (m_options.m_show_dependencies) {
        if (const auto DEP_RES =
                emit_dependency_links(std::span<const GanttTaskSpec>{m_tasks}, ctx, frame);
            !DEP_RES) [[unlikely]] {
            return std::unexpected(DEP_RES.error());
        }
    }

    for (std::size_t idx = 0U; idx < COUNT; ++idx) {
        if (const auto BAR_RES =
                emit_gantt_task_bar(m_tasks.at(idx), idx, COUNT, BAR_H_PX, m_options, ctx, frame);
            !BAR_RES) [[unlikely]] {
            return std::unexpected(BAR_RES.error());
        }
    }

    // Optional "Today / Now" vertical dashed marker
    if (m_options.m_now_marker_x.has_value()) {
        const auto NOW_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = *m_options.m_now_marker_x,
            .m_y = 0.0,
        });
        if (NOW_PT) {
            const render::StrokeStyle NOW_STROKE{
                .m_color = ctx.m_theme.m_bearish_color,
                .m_width = 1.6,
                .m_dash = render::LineDashStyle::DASHED,
            };
            if (!frame.PushLine(
                    geometry::ScreenSegment{
                        .m_start =
                            {
                                .m_x_coord = NOW_PT->m_x_coord,
                                .m_y_coord = PLOT_RECT.m_top,
                            },
                        .m_end =
                            {
                                .m_x_coord = NOW_PT->m_x_coord,
                                .m_y_coord = PLOT_RECT.Bottom(),
                            },
                    },
                    NOW_STROKE)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    return emit_gantt_row_labels(std::span<const GanttTaskSpec>{m_tasks}, PLOT_RECT, ctx, frame);
}

}  // namespace chartplus::kernel
