// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_box_whisker.cpp
// Purpose:     Implementation of 2D & 3D Statistical Box-and-Whisker kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_box_whisker.hpp"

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

[[nodiscard]] render::ColorRgba resolve_group_color(const BoxWhiskerGroup &group,
                                                    const ChartTheme &theme,
                                                    std::size_t idx) noexcept {
    return group.m_custom_color.value_or(theme.SeriesColor(idx));
}

[[nodiscard]] bool is_summary_valid(const utilities::BoxSummaryStats &stats) noexcept {
    return (stats.m_sample_count > 0U) && std::isfinite(stats.m_min_sample) &&
           std::isfinite(stats.m_whisker_low) && std::isfinite(stats.m_quartile_1) &&
           std::isfinite(stats.m_median) && std::isfinite(stats.m_quartile_3) &&
           std::isfinite(stats.m_whisker_high) && std::isfinite(stats.m_max_sample) &&
           std::isfinite(stats.m_mean) && (stats.m_quartile_1 <= stats.m_median) &&
           (stats.m_median <= stats.m_quartile_3) &&
           std::ranges::all_of(stats.m_outliers,
                               [](double val) noexcept { return std::isfinite(val); });
}

[[nodiscard]] auto emit_mean_diamond(const geometry::ScreenPoint &center,
                                     double half_size,
                                     render::ColorRgba fill_color,
                                     render::ColorRgba stroke_color,
                                     render::FrameList &frame) -> std::expected<void, ChartError> {
    const std::array<geometry::ScreenPoint, 4U> DIAMOND{
        geometry::ScreenPoint{
            .m_x_coord = center.m_x_coord,
            .m_y_coord = center.m_y_coord - half_size,
        },
        geometry::ScreenPoint{
            .m_x_coord = center.m_x_coord + half_size,
            .m_y_coord = center.m_y_coord,
        },
        geometry::ScreenPoint{
            .m_x_coord = center.m_x_coord,
            .m_y_coord = center.m_y_coord + half_size,
        },
        geometry::ScreenPoint{
            .m_x_coord = center.m_x_coord - half_size,
            .m_y_coord = center.m_y_coord,
        },
    };
    const render::FillStyle FILL{
        .m_color = fill_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle STROKE{
        .m_color = stroke_color,
        .m_width = 1.2,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{DIAMOND}, FILL, STROKE))
        [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto emit_box_body_2d(double center_x,
                                    double half_w,
                                    double y_q3,
                                    double y_med,
                                    double y_q1,
                                    double y_notch_hi,
                                    double y_notch_lo,
                                    bool notched,
                                    render::ColorRgba color,
                                    render::FrameList &frame) -> std::expected<void, ChartError> {
    const render::FillStyle BOX_FILL{
        .m_color = render::ColorRgba::Rgba(color.m_red, color.m_green, color.m_blue, 140U),
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle BOX_STROKE{
        .m_color = color,
        .m_width = 1.6,
        .m_dash = render::LineDashStyle::SOLID,
    };

    if (notched && (y_q1 - y_q3) > 8.0) {
        const double CLAMP_NHI = std::clamp(y_notch_hi, y_q3, y_med);
        const double CLAMP_NLO = std::clamp(y_notch_lo, y_med, y_q1);
        const double PINCH_W = half_w * 0.58;
        const std::array<geometry::ScreenPoint, 10U> NOTCH_POLY{
            geometry::ScreenPoint{
                .m_x_coord = center_x - half_w,
                .m_y_coord = y_q3,
            },
            geometry::ScreenPoint{
                .m_x_coord = center_x + half_w,
                .m_y_coord = y_q3,
            },
            geometry::ScreenPoint{
                .m_x_coord = center_x + half_w,
                .m_y_coord = CLAMP_NHI,
            },
            geometry::ScreenPoint{
                .m_x_coord = center_x + PINCH_W,
                .m_y_coord = y_med,
            },
            geometry::ScreenPoint{
                .m_x_coord = center_x + half_w,
                .m_y_coord = CLAMP_NLO,
            },
            geometry::ScreenPoint{
                .m_x_coord = center_x + half_w,
                .m_y_coord = y_q1,
            },
            geometry::ScreenPoint{
                .m_x_coord = center_x - half_w,
                .m_y_coord = y_q1,
            },
            geometry::ScreenPoint{
                .m_x_coord = center_x - half_w,
                .m_y_coord = CLAMP_NLO,
            },
            geometry::ScreenPoint{
                .m_x_coord = center_x - PINCH_W,
                .m_y_coord = y_med,
            },
            geometry::ScreenPoint{
                .m_x_coord = center_x - half_w,
                .m_y_coord = CLAMP_NHI,
            },
        };
        if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{NOTCH_POLY},
                               BOX_FILL,
                               BOX_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        const render::StrokeStyle MED_STROKE{
            .m_color = ChartTheme::AdjustBrightness(color, 1.38),
            .m_width = 2.4,
            .m_dash = render::LineDashStyle::SOLID,
        };
        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start =
                        {
                            .m_x_coord = center_x - PINCH_W,
                            .m_y_coord = y_med,
                        },
                    .m_end =
                        {
                            .m_x_coord = center_x + PINCH_W,
                            .m_y_coord = y_med,
                        },
                },
                MED_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        return {};
    }

    const geometry::RectBounds BOX_RECT{
        .m_left = center_x - half_w,
        .m_top = y_q3,
        .m_width = half_w * 2.0,
        .m_height = std::max(2.0, y_q1 - y_q3),
    };
    if (!frame.PushRect(BOX_RECT, BOX_FILL, BOX_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    const render::StrokeStyle MED_STROKE{
        .m_color = ChartTheme::AdjustBrightness(color, 1.38),
        .m_width = 2.4,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushLine(
            geometry::ScreenSegment{
                .m_start =
                    {
                        .m_x_coord = center_x - half_w,
                        .m_y_coord = y_med,
                    },
                .m_end =
                    {
                        .m_x_coord = center_x + half_w,
                        .m_y_coord = y_med,
                    },
            },
            MED_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto emit_single_box_group(const BoxWhiskerGroup &group,
                                         std::size_t idx,
                                         const BoxWhiskerOptions &options,
                                         const ChartFrameContext &ctx,
                                         render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const auto CENTER_X_DATA = static_cast<double>(idx);
    const double HALF_SLOT = std::clamp(options.m_box_width_ratio, 0.15, 0.85) * 0.5;
    const utilities::BoxSummaryStats &stats = group.m_stats;

    auto project_y = [&](double y_val) {
        return ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = CENTER_X_DATA,
            .m_y = y_val,
        });
    };

    const auto LEFT_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X_DATA - HALF_SLOT,
        .m_y = stats.m_median,
    });
    const auto RIGHT_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X_DATA + HALF_SLOT,
        .m_y = stats.m_median,
    });
    const auto W_HI = project_y(stats.m_whisker_high);
    const auto W_LO = project_y(stats.m_whisker_low);
    const auto Q3_PT = project_y(stats.m_quartile_3);
    const auto MED_PT = project_y(stats.m_median);
    const auto Q1_PT = project_y(stats.m_quartile_1);
    const auto NHI_PT = project_y(stats.m_notch_high);
    const auto NLO_PT = project_y(stats.m_notch_low);
    const auto MEAN_PT = project_y(stats.m_mean);

    if (!LEFT_PT || !RIGHT_PT || !W_HI || !W_LO || !Q3_PT || !MED_PT || !Q1_PT || !NHI_PT ||
        !NLO_PT || !MEAN_PT) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const render::ColorRgba COLOR = resolve_group_color(group, ctx.m_theme, idx);
    const double CENTER_X = MED_PT->m_x_coord;
    const double HALF_W = std::max(3.0, 0.5 * std::abs(RIGHT_PT->m_x_coord - LEFT_PT->m_x_coord));
    const double CAP_HALF = HALF_W * std::clamp(options.m_cap_width_ratio, 0.2, 1.0);

    const render::StrokeStyle WHISKER_STROKE{
        .m_color = COLOR,
        .m_width = 1.5,
        .m_dash = render::LineDashStyle::SOLID,
    };

    // Upper & lower whisker stems + T-caps
    const std::array<geometry::ScreenSegment, 4U> WHISKERS{
        geometry::ScreenSegment{
            .m_start =
                {
                    .m_x_coord = CENTER_X,
                    .m_y_coord = W_HI->m_y_coord,
                },
            .m_end =
                {
                    .m_x_coord = CENTER_X,
                    .m_y_coord = Q3_PT->m_y_coord,
                },
        },
        geometry::ScreenSegment{
            .m_start =
                {
                    .m_x_coord = CENTER_X - CAP_HALF,
                    .m_y_coord = W_HI->m_y_coord,
                },
            .m_end =
                {
                    .m_x_coord = CENTER_X + CAP_HALF,
                    .m_y_coord = W_HI->m_y_coord,
                },
        },
        geometry::ScreenSegment{
            .m_start =
                {
                    .m_x_coord = CENTER_X,
                    .m_y_coord = Q1_PT->m_y_coord,
                },
            .m_end =
                {
                    .m_x_coord = CENTER_X,
                    .m_y_coord = W_LO->m_y_coord,
                },
        },
        geometry::ScreenSegment{
            .m_start =
                {
                    .m_x_coord = CENTER_X - CAP_HALF,
                    .m_y_coord = W_LO->m_y_coord,
                },
            .m_end =
                {
                    .m_x_coord = CENTER_X + CAP_HALF,
                    .m_y_coord = W_LO->m_y_coord,
                },
        },
    };
    for (const geometry::ScreenSegment &seg : WHISKERS) {
        if (!frame.PushLine(seg, WHISKER_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (ctx.m_projection.Is3D()) {
        const geometry::RectBounds FRONT_RECT{
            .m_left = CENTER_X - HALF_W,
            .m_top = Q3_PT->m_y_coord,
            .m_width = HALF_W * 2.0,
            .m_height = std::max(2.0, Q1_PT->m_y_coord - Q3_PT->m_y_coord),
        };
        const double DEPTH = ctx.m_projection.Config().m_depth_pixels;
        const Prism3DFaces PRISM =
            ctx.m_projection.BuildPrismFaces(FRONT_RECT, DEPTH * 0.14, DEPTH * 0.52, COLOR);
        const render::StrokeStyle EDGE{
            .m_color = ChartTheme::AdjustBrightness(COLOR, 0.55),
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
        if (const auto BODY_RES = emit_box_body_2d(CENTER_X,
                                                   HALF_W,
                                                   Q3_PT->m_y_coord,
                                                   MED_PT->m_y_coord,
                                                   Q1_PT->m_y_coord,
                                                   NHI_PT->m_y_coord,
                                                   NLO_PT->m_y_coord,
                                                   options.m_notched,
                                                   COLOR,
                                                   frame);
            !BODY_RES) [[unlikely]] {
            return std::unexpected(BODY_RES.error());
        }
    }

    if (options.m_show_mean_marker) {
        if (const auto MEAN_RES = emit_mean_diamond(*MEAN_PT,
                                                    4.2,
                                                    ctx.m_theme.m_plot_background_color,
                                                    ChartTheme::AdjustBrightness(COLOR, 1.35),
                                                    frame);
            !MEAN_RES) [[unlikely]] {
            return std::unexpected(MEAN_RES.error());
        }
    }

    if (options.m_show_outliers) {
        const render::FillStyle OUT_FILL{
            .m_color = render::ColorRgba::Rgba(COLOR.m_red, COLOR.m_green, COLOR.m_blue, 90U),
            .m_mode = render::FillMode::SOLID,
        };
        const render::StrokeStyle OUT_STROKE{
            .m_color = COLOR,
            .m_width = 1.2,
            .m_dash = render::LineDashStyle::SOLID,
        };
        for (const double OUT_VAL : stats.m_outliers) {
            const auto OUT_PT = project_y(OUT_VAL);
            if (!OUT_PT) {
                continue;
            }
            if (!frame.PushCircle(*OUT_PT, 3.2, OUT_FILL, OUT_STROKE)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    return {};
}

}  // namespace

ChartBoxWhisker::ChartBoxWhisker(ChartConfig config, BoxWhiskerOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {}

auto ChartBoxWhisker::SetOptions(BoxWhiskerOptions options) -> std::expected<void, ChartError> {
    if (!std::isfinite(options.m_whisker_iqr_factor) || options.m_whisker_iqr_factor < 0.0)
        [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_options = options;
    return {};
}

auto ChartBoxWhisker::AddGroupFromSamples(std::string_view label,
                                          std::span<const double> samples,
                                          std::optional<render::ColorRgba> custom_color)
    -> std::expected<std::size_t, ChartError> {
    const auto STATS_RES = utilities::compute_box_summary(samples, m_options.m_whisker_iqr_factor);
    if (!STATS_RES) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    return AddGroupSummary(BoxWhiskerGroup{
        .m_label = std::string{label},
        .m_stats = *STATS_RES,
        .m_custom_color = custom_color,
        .m_visible = true,
    });
}

auto ChartBoxWhisker::AddGroupSummary(BoxWhiskerGroup group)
    -> std::expected<std::size_t, ChartError> {
    if (!is_summary_valid(group.m_stats)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t NEW_IDX = m_groups.size();
    m_groups.push_back(std::move(group));
    RebuildLegendEntries();
    return NEW_IDX;
}

void ChartBoxWhisker::ClearGroups() noexcept {
    m_groups.clear();
    m_legend_entries.clear();
}

void ChartBoxWhisker::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_groups.size());
    for (std::size_t idx = 0U; idx < m_groups.size(); ++idx) {
        const BoxWhiskerGroup &group = m_groups.at(idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = group.m_label,
            .m_color = resolve_group_color(group, THEME, idx),
            .m_visible = group.m_visible,
        });
    }
}

auto ChartBoxWhisker::ComputePrimaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    bool has_visible = false;
    double min_y = 0.0;
    double max_y = 0.0;

    for (const BoxWhiskerGroup &group : m_groups) {
        if (!group.m_visible) {
            continue;
        }
        const double GROUP_LO =
            m_options.m_show_outliers ? group.m_stats.m_min_sample : group.m_stats.m_whisker_low;
        const double GROUP_HI =
            m_options.m_show_outliers ? group.m_stats.m_max_sample : group.m_stats.m_whisker_high;
        if (!has_visible) {
            min_y = GROUP_LO;
            max_y = GROUP_HI;
            has_visible = true;
        } else {
            min_y = std::min(min_y, GROUP_LO);
            max_y = std::max(max_y, GROUP_HI);
        }
    }

    if (!has_visible) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    if (min_y >= max_y) {
        min_y -= 1.0;
        max_y += 1.0;
    }

    const double PAD = (max_y - min_y) * 0.06;
    const auto BOUNDS_RES = geometry::DataBounds::Create(-0.6,
                                                         static_cast<double>(m_groups.size()) - 0.4,
                                                         min_y - PAD,
                                                         max_y + PAD);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

auto ChartBoxWhisker::RenderPlotContent(const ChartFrameContext &ctx,
                                        render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_groups.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    for (std::size_t idx = 0U; idx < m_groups.size(); ++idx) {
        const BoxWhiskerGroup &group = m_groups.at(idx);
        if (!group.m_visible) {
            continue;
        }
        if (const auto RES = emit_single_box_group(group, idx, m_options, ctx, frame); !RES)
            [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }

    if (m_options.m_show_category_labels) {
        frame.PushResetClip();
        const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
        for (std::size_t idx = 0U; idx < m_groups.size(); ++idx) {
            const BoxWhiskerGroup &group = m_groups.at(idx);
            if (!group.m_visible || group.m_label.empty()) {
                continue;
            }
            const auto LABEL_X = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
                .m_x = static_cast<double>(idx),
                .m_y = ctx.m_primary_bounds.MinY(),
            });
            if (!LABEL_X) {
                continue;
            }
            if (!frame.PushText(
                    geometry::ScreenPoint{
                        .m_x_coord = LABEL_X->m_x_coord,
                        .m_y_coord = PLOT_RECT.Bottom() + 14.0,
                    },
                    group.m_label,
                    ctx.m_theme.m_axis_label_font_pt,
                    ctx.m_theme.m_axis_label_color,
                    render::TextAlign::CENTER,
                    render::TextBaseline::TOP)) [[unlikely]] {
                frame.PushClip(PLOT_RECT);
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
        frame.PushClip(PLOT_RECT);
    }

    return {};
}

}  // namespace chartplus::kernel
