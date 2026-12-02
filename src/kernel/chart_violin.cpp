// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_violin.cpp
// Purpose:     Implementation of 2D & 3D Statistical Violin (KDE + Box) kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_violin.hpp"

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

constexpr std::size_t MIN_KDE_GRID = 12U;
constexpr std::size_t MAX_KDE_GRID = 192U;

[[nodiscard]] render::ColorRgba resolve_violin_color(const ViolinGroup &group,
                                                     const ChartTheme &theme,
                                                     std::size_t idx) noexcept {
    return group.m_custom_color.value_or(theme.SeriesColor(idx));
}

[[nodiscard]] auto emit_inner_box_overlay(const ViolinGroup &group,
                                          std::size_t idx,
                                          render::ColorRgba color,
                                          const ViolinOptions &options,
                                          const ChartFrameContext &ctx,
                                          render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const auto CENTER_X = static_cast<double>(idx);
    const auto WHI_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X,
        .m_y = group.m_stats.m_whisker_high,
    });
    const auto WLO_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X,
        .m_y = group.m_stats.m_whisker_low,
    });
    const auto Q3_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X,
        .m_y = group.m_stats.m_quartile_3,
    });
    const auto Q1_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X,
        .m_y = group.m_stats.m_quartile_1,
    });
    const auto MED_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X,
        .m_y = group.m_stats.m_median,
    });
    if (!WHI_PT || !WLO_PT || !Q3_PT || !Q1_PT || !MED_PT) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const render::ColorRgba SPINE_COLOR = ChartTheme::AdjustBrightness(color, 1.35);
    const render::StrokeStyle SPINE_STROKE{
        .m_color = SPINE_COLOR,
        .m_width = 1.4,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushLine(
            geometry::ScreenSegment{
                .m_start = *WHI_PT,
                .m_end = *WLO_PT,
            },
            SPINE_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    const geometry::RectBounds IQR_RECT{
        .m_left = MED_PT->m_x_coord - 3.5,
        .m_top = Q3_PT->m_y_coord,
        .m_width = 7.0,
        .m_height = std::max(2.0, Q1_PT->m_y_coord - Q3_PT->m_y_coord),
    };
    const render::FillStyle IQR_FILL{
        .m_color = ChartTheme::AdjustBrightness(color, 0.55),
        .m_mode = render::FillMode::SOLID,
    };
    if (!frame.PushRect(IQR_RECT, IQR_FILL, SPINE_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    const render::FillStyle MED_DOT_FILL{
        .m_color = ctx.m_theme.m_title_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle MED_DOT_STROKE{
        .m_color = ChartTheme::AdjustBrightness(color, 0.45),
        .m_width = 1.0,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushCircle(*MED_PT, 3.0, MED_DOT_FILL, MED_DOT_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    if (options.m_show_mean_marker) {
        const auto MEAN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = CENTER_X,
            .m_y = group.m_stats.m_mean,
        });
        if (MEAN_PT) {
            constexpr double HALF_SZ = 3.5;
            const std::array<geometry::ScreenPoint, 4U> DIAMOND{
                geometry::ScreenPoint{
                    .m_x_coord = MEAN_PT->m_x_coord,
                    .m_y_coord = MEAN_PT->m_y_coord - HALF_SZ,
                },
                geometry::ScreenPoint{
                    .m_x_coord = MEAN_PT->m_x_coord + HALF_SZ,
                    .m_y_coord = MEAN_PT->m_y_coord,
                },
                geometry::ScreenPoint{
                    .m_x_coord = MEAN_PT->m_x_coord,
                    .m_y_coord = MEAN_PT->m_y_coord + HALF_SZ,
                },
                geometry::ScreenPoint{
                    .m_x_coord = MEAN_PT->m_x_coord - HALF_SZ,
                    .m_y_coord = MEAN_PT->m_y_coord,
                },
            };
            if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{DIAMOND},
                                   MED_DOT_FILL,
                                   SPINE_STROKE)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    return {};
}

}  // namespace

ChartViolin::ChartViolin(ChartConfig config, ViolinOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {}

auto ChartViolin::SetOptions(ViolinOptions options) -> std::expected<void, ChartError> {
    if (options.m_kde_grid_points < MIN_KDE_GRID || options.m_kde_grid_points > MAX_KDE_GRID ||
        !std::isfinite(options.m_bandwidth) || options.m_bandwidth < 0.0) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_options = options;
    return {};
}

auto ChartViolin::AddGroupFromSamples(std::string_view label,
                                      std::span<const double> samples,
                                      std::optional<render::ColorRgba> custom_color)
    -> std::expected<std::size_t, ChartError> {
    const auto STATS_RES = utilities::compute_box_summary(samples, 1.5);
    if (!STATS_RES) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    double active_bw = m_options.m_bandwidth;
    if (active_bw == 0.0) {
        const auto BW_RES = utilities::compute_silverman_bandwidth(samples);
        if (!BW_RES) [[unlikely]] {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        active_bw = *BW_RES;
    }

    const std::size_t GRID_COUNT =
        std::clamp(m_options.m_kde_grid_points, MIN_KDE_GRID, MAX_KDE_GRID);
    const double EXTEND = 1.6 * active_bw;
    const double GRID_MIN = STATS_RES->m_min_sample - EXTEND;
    const double GRID_MAX = STATS_RES->m_max_sample + EXTEND;
    const double STEP = (GRID_MAX - GRID_MIN) / static_cast<double>(GRID_COUNT - 1U);

    std::vector<double> grid_y(GRID_COUNT, 0.0);
    for (std::size_t idx = 0U; idx < GRID_COUNT; ++idx) {
        grid_y.at(idx) = GRID_MIN + (static_cast<double>(idx) * STEP);
    }

    std::vector<double> densities(GRID_COUNT, 0.0);
    const auto MAX_DENS_RES = utilities::evaluate_gaussian_kde(samples,
                                                               std::span<const double>{grid_y},
                                                               std::span<double>{densities},
                                                               active_bw);
    if (!MAX_DENS_RES || *MAX_DENS_RES <= 0.0) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const double INV_MAX = 1.0 / *MAX_DENS_RES;
    for (double &val : densities) {
        val *= INV_MAX;
    }

    const std::size_t NEW_IDX = m_groups.size();
    m_groups.push_back(ViolinGroup{
        .m_label = std::string{label},
        .m_stats = *STATS_RES,
        .m_grid_y = std::move(grid_y),
        .m_norm_density = std::move(densities),
        .m_custom_color = custom_color,
        .m_visible = true,
    });
    RebuildLegendEntries();
    return NEW_IDX;
}

void ChartViolin::ClearGroups() noexcept {
    m_groups.clear();
    m_legend_entries.clear();
}

void ChartViolin::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_groups.size());
    for (std::size_t idx = 0U; idx < m_groups.size(); ++idx) {
        const ViolinGroup &group = m_groups.at(idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = group.m_label,
            .m_color = resolve_violin_color(group, THEME, idx),
            .m_visible = group.m_visible,
        });
    }
}

auto ChartViolin::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    bool has_visible = false;
    double min_y = 0.0;
    double max_y = 0.0;

    for (const ViolinGroup &group : m_groups) {
        if (!group.m_visible || group.m_grid_y.empty()) {
            continue;
        }
        if (!has_visible) {
            min_y = group.m_grid_y.front();
            max_y = group.m_grid_y.back();
            has_visible = true;
        } else {
            min_y = std::min(min_y, group.m_grid_y.front());
            max_y = std::max(max_y, group.m_grid_y.back());
        }
    }

    if (!has_visible) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    if (min_y >= max_y) {
        min_y -= 1.0;
        max_y += 1.0;
    }

    const auto BOUNDS_RES = geometry::DataBounds::Create(
        -0.65, static_cast<double>(m_groups.size()) - 0.35, min_y, max_y);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

[[nodiscard]] static auto emit_single_violin(const ViolinGroup &group,
                                             std::size_t idx,
                                             double max_half,
                                             const ViolinOptions &options,
                                             const ChartFrameContext &ctx,
                                             std::vector<geometry::ScreenPoint> &poly_scratch,
                                             render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const auto CENTER_X = static_cast<double>(idx);
    const std::size_t GRID_LEN = group.m_grid_y.size();
    poly_scratch.clear();
    poly_scratch.reserve(GRID_LEN * 2U);

    for (std::size_t step_idx = 0U; step_idx < GRID_LEN; ++step_idx) {
        const double OFFSET = group.m_norm_density.at(step_idx) * max_half;
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = CENTER_X + OFFSET,
            .m_y = group.m_grid_y.at(step_idx),
        });
        if (!SCREEN_PT) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        poly_scratch.push_back(*SCREEN_PT);
    }

    for (std::size_t rev_idx = GRID_LEN; rev_idx > 0U; --rev_idx) {
        const std::size_t STEP_IDX = rev_idx - 1U;
        const double OFFSET = group.m_norm_density.at(STEP_IDX) * max_half;
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = CENTER_X - OFFSET,
            .m_y = group.m_grid_y.at(STEP_IDX),
        });
        if (!SCREEN_PT) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        poly_scratch.push_back(*SCREEN_PT);
    }

    const render::ColorRgba COLOR = resolve_violin_color(group, ctx.m_theme, idx);
    if (ctx.m_projection.Is3D()) {
        const double DEPTH = ctx.m_projection.Config().m_depth_pixels * 0.40;
        std::vector<geometry::ScreenPoint> back_poly{};
        back_poly.reserve(poly_scratch.size());
        for (const geometry::ScreenPoint &vtx_pt : poly_scratch) {
            back_poly.push_back(ctx.m_projection.ProjectPoint(vtx_pt, DEPTH));
        }
        const render::ColorRgba BACK_RGB = ChartTheme::AdjustBrightness(COLOR, 0.65);
        const render::FillStyle BACK_FILL{
            .m_color =
                render::ColorRgba::Rgba(BACK_RGB.m_red, BACK_RGB.m_green, BACK_RGB.m_blue, 120U),
            .m_mode = render::FillMode::SOLID,
        };
        const render::StrokeStyle BACK_STROKE{
            .m_color = BACK_RGB,
            .m_width = 1.0,
            .m_dash = render::LineDashStyle::SOLID,
        };
        if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{back_poly},
                               BACK_FILL,
                               BACK_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    const render::FillStyle VIOLIN_FILL{
        .m_color = render::ColorRgba::Rgba(COLOR.m_red, COLOR.m_green, COLOR.m_blue, 130U),
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle VIOLIN_STROKE{
        .m_color = COLOR,
        .m_width = 1.6,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{poly_scratch},
                           VIOLIN_FILL,
                           VIOLIN_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    if (options.m_show_inner_box) {
        return emit_inner_box_overlay(group, idx, COLOR, options, ctx, frame);
    }
    return {};
}

auto ChartViolin::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_groups.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const double MAX_HALF = std::clamp(m_options.m_max_half_width_ratio, 0.10, 0.48);

    for (std::size_t idx = 0U; idx < m_groups.size(); ++idx) {
        const ViolinGroup &group = m_groups.at(idx);
        if (!group.m_visible || group.m_grid_y.size() < 2U) {
            continue;
        }
        if (const auto RES =
                emit_single_violin(group, idx, MAX_HALF, m_options, ctx, m_poly_scratch, frame);
            !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }

    if (m_options.m_show_category_labels) {
        frame.PushResetClip();
        const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
        for (std::size_t idx = 0U; idx < m_groups.size(); ++idx) {
            const ViolinGroup &group = m_groups.at(idx);
            if (!group.m_visible || group.m_label.empty()) {
                continue;
            }
            const auto LABEL_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
                .m_x = static_cast<double>(idx),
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
