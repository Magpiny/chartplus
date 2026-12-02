// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_horizon.cpp
// Purpose:     Implementation of High-Density Band-Folded Horizon chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_horizon.hpp"

#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

constexpr std::size_t MIN_HORIZON_BANDS = 1U;
constexpr std::size_t MAX_HORIZON_BANDS = 6U;

[[nodiscard]] render::ColorRgba resolve_pos_color(const HorizonOptions &options,
                                                  const ChartTheme &theme) noexcept {
    return options.m_positive_color_override.value_or(theme.m_bullish_color);
}

[[nodiscard]] render::ColorRgba resolve_neg_color(const HorizonOptions &options,
                                                  const ChartTheme &theme) noexcept {
    return options.m_negative_color_override.value_or(theme.m_bearish_color);
}

[[nodiscard]] auto emit_horizon_band(std::span<const ds::DataPoint2D> points,
                                     double lane_top,
                                     double lane_height,
                                     double baseline,
                                     double band_span,
                                     std::size_t band_idx,
                                     std::size_t band_count,
                                     bool positive_pass,
                                     HorizonNegativeMode neg_mode,
                                     render::ColorRgba base_color,
                                     const geometry::CoordinateTransform &transform,
                                     std::vector<geometry::ScreenPoint> &poly_scratch,
                                     render::FrameList &frame) -> std::expected<void, ChartError> {
    if (points.size() < 2U) {
        return {};
    }

    const double BAND_MIN = static_cast<double>(band_idx) * band_span;
    const double LANE_BOT = lane_top + lane_height;
    const bool DRAW_FROM_TOP = (!positive_pass && neg_mode == HorizonNegativeMode::OFFSET);
    const double ANCHOR_Y = DRAW_FROM_TOP ? lane_top : LANE_BOT;

    poly_scratch.clear();
    poly_scratch.reserve(points.size() + 2U);
    bool has_nonzero = false;

    for (const ds::DataPoint2D &sample : points) {
        const auto X_PT = transform.DataToScreen(ds::DataPoint2D{
            .m_x = sample.m_x,
            .m_y = 0.0,
        });
        if (!X_PT) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }

        const double DELTA = sample.m_y - baseline;
        const double MAG = positive_pass ? std::max(0.0, DELTA) : std::max(0.0, -DELTA);
        const double FOLDED_NORM = std::clamp((MAG - BAND_MIN) / band_span, 0.0, 1.0);
        if (FOLDED_NORM > 0.0) {
            has_nonzero = true;
        }
        const double PIXEL_Y = DRAW_FROM_TOP ? (lane_top + (FOLDED_NORM * lane_height))
                                             : (LANE_BOT - (FOLDED_NORM * lane_height));
        poly_scratch.push_back(geometry::ScreenPoint{
            .m_x_coord = X_PT->m_x_coord,
            .m_y_coord = PIXEL_Y,
        });
    }

    if (!has_nonzero) {
        return {};
    }

    const double FIRST_X = poly_scratch.front().m_x_coord;
    const double LAST_X = poly_scratch.back().m_x_coord;
    poly_scratch.push_back(geometry::ScreenPoint{
        .m_x_coord = LAST_X,
        .m_y_coord = ANCHOR_Y,
    });
    poly_scratch.push_back(geometry::ScreenPoint{
        .m_x_coord = FIRST_X,
        .m_y_coord = ANCHOR_Y,
    });

    // Progressive intensity per folded band: lighter outer bands -> deeper rich core bands
    const double INTENSITY = static_cast<double>(band_idx + 1U) /
                             static_cast<double>(std::max<std::size_t>(1U, band_count));
    const auto ALPHA =
        static_cast<std::uint8_t>(std::clamp(std::lround(70.0 + (165.0 * INTENSITY)), 40L, 240L));
    const render::ColorRgba BAND_RGB =
        ChartTheme::AdjustBrightness(base_color, 1.18 - (0.36 * INTENSITY));

    const render::FillStyle BAND_FILL{
        .m_color =
            render::ColorRgba::Rgba(BAND_RGB.m_red, BAND_RGB.m_green, BAND_RGB.m_blue, ALPHA),
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle NO_EDGE{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_width = 0.0,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{poly_scratch},
                           BAND_FILL,
                           NO_EDGE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

}  // namespace

ChartHorizon::ChartHorizon(ChartConfig config, HorizonOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {
    RebuildLegendEntries();
}

auto ChartHorizon::SetOptions(HorizonOptions options) -> std::expected<void, ChartError> {
    if (options.m_band_count < MIN_HORIZON_BANDS || options.m_band_count > MAX_HORIZON_BANDS ||
        !std::isfinite(options.m_baseline) || !std::isfinite(options.m_lane_gap_px) ||
        options.m_lane_gap_px < 0.0) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_options = options;
    RebuildLegendEntries();
    return {};
}

auto ChartHorizon::AddSeries(std::string_view name, std::span<const ds::DataPoint2D> points)
    -> std::expected<std::size_t, ChartError> {
    if (points.size() < 2U || !std::ranges::all_of(points, &ds::DataPoint2D::IsFinite))
        [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t NEW_IDX = m_lanes.size();
    m_lanes.push_back(HorizonLane{
        .m_name = std::string{name},
        .m_points = std::vector<ds::DataPoint2D>(points.begin(), points.end()),
    });
    return NEW_IDX;
}

void ChartHorizon::ClearSeries() noexcept {
    m_lanes.clear();
}

void ChartHorizon::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(2U);
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Above Baseline (+)",
        .m_color = resolve_pos_color(m_options, THEME),
        .m_visible = true,
    });
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Below Baseline (-)",
        .m_color = resolve_neg_color(m_options, THEME),
        .m_visible = true,
    });
}

double ChartHorizon::ComputeAdditionalLeftMarginPx(const ChartTheme &scaled_theme) const noexcept {
    if (!m_options.m_show_lane_labels) {
        return 0.0;
    }
    std::size_t max_chars = 0U;
    for (const HorizonLane &lane : m_lanes) {
        max_chars = std::max(max_chars, lane.m_name.size());
    }
    if (max_chars == 0U) {
        return 0.0;
    }
    return std::clamp((static_cast<double>(max_chars) * scaled_theme.m_axis_label_font_pt * 0.62) +
                          12.0,
                      24.0,
                      130.0);
}

auto ChartHorizon::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    if (m_lanes.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    bool has_pt = false;
    double min_x = 0.0;
    double max_x = 0.0;
    for (const HorizonLane &lane : m_lanes) {
        for (const ds::DataPoint2D &sample : lane.m_points) {
            if (!has_pt) {
                min_x = sample.m_x;
                max_x = sample.m_x;
                has_pt = true;
            } else {
                min_x = std::min(min_x, sample.m_x);
                max_x = std::max(max_x, sample.m_x);
            }
        }
    }
    if (!has_pt || max_x <= min_x) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const auto BOUNDS_RES = geometry::DataBounds::Create(min_x, max_x, 0.0, 1.0);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

auto ChartHorizon::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_lanes.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const std::size_t LANE_COUNT = m_lanes.size();
    const double TOTAL_GAPS =
        m_options.m_lane_gap_px * static_cast<double>(LANE_COUNT > 0U ? LANE_COUNT - 1U : 0U);
    const double LANE_H =
        std::max(10.0, (PLOT_RECT.m_height - TOTAL_GAPS) / static_cast<double>(LANE_COUNT));
    const std::size_t BANDS =
        std::clamp(m_options.m_band_count, MIN_HORIZON_BANDS, MAX_HORIZON_BANDS);

    const render::ColorRgba POS_COLOR = resolve_pos_color(m_options, ctx.m_theme);
    const render::ColorRgba NEG_COLOR = resolve_neg_color(m_options, ctx.m_theme);

    for (std::size_t lane_idx = 0U; lane_idx < LANE_COUNT; ++lane_idx) {
        const HorizonLane &lane = m_lanes.at(lane_idx);
        const double LANE_TOP =
            PLOT_RECT.m_top + (static_cast<double>(lane_idx) * (LANE_H + m_options.m_lane_gap_px));

        double max_abs_dev = 0.0;
        for (const ds::DataPoint2D &sample : lane.m_points) {
            max_abs_dev = std::max(max_abs_dev, std::abs(sample.m_y - m_options.m_baseline));
        }
        const double BAND_SPAN =
            (max_abs_dev > 1e-12) ? (max_abs_dev / static_cast<double>(BANDS)) : 1.0;

        // Subtle lane track background
        const geometry::RectBounds TRACK_RECT{
            .m_left = PLOT_RECT.m_left,
            .m_top = LANE_TOP,
            .m_width = PLOT_RECT.m_width,
            .m_height = LANE_H,
        };
        const render::FillStyle TRACK_FILL{
            .m_color = ctx.m_theme.m_plot_background_color,
            .m_mode = render::FillMode::SOLID,
        };
        if (!frame.PushRect(TRACK_RECT, TRACK_FILL, ctx.m_theme.m_minor_grid_stroke)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }

        for (std::size_t band_idx = 0U; band_idx < BANDS; ++band_idx) {
            if (const auto POS_RES =
                    emit_horizon_band(std::span<const ds::DataPoint2D>{lane.m_points},
                                      LANE_TOP,
                                      LANE_H,
                                      m_options.m_baseline,
                                      BAND_SPAN,
                                      band_idx,
                                      BANDS,
                                      true,
                                      m_options.m_negative_mode,
                                      POS_COLOR,
                                      ctx.m_primary_transform,
                                      m_poly_scratch,
                                      frame);
                !POS_RES) [[unlikely]] {
                return std::unexpected(POS_RES.error());
            }
            if (const auto NEG_RES =
                    emit_horizon_band(std::span<const ds::DataPoint2D>{lane.m_points},
                                      LANE_TOP,
                                      LANE_H,
                                      m_options.m_baseline,
                                      BAND_SPAN,
                                      band_idx,
                                      BANDS,
                                      false,
                                      m_options.m_negative_mode,
                                      NEG_COLOR,
                                      ctx.m_primary_transform,
                                      m_poly_scratch,
                                      frame);
                !NEG_RES) [[unlikely]] {
                return std::unexpected(NEG_RES.error());
            }
        }

        if (m_options.m_show_lane_labels && !lane.m_name.empty()) {
            frame.PushResetClip();
            if (!frame.PushText(
                    geometry::ScreenPoint{
                        .m_x_coord = PLOT_RECT.m_left - 8.0,
                        .m_y_coord = LANE_TOP + (0.5 * LANE_H),
                    },
                    lane.m_name,
                    ctx.m_theme.m_axis_label_font_pt,
                    ctx.m_theme.m_axis_label_color,
                    render::TextAlign::RIGHT,
                    render::TextBaseline::MIDDLE)) [[unlikely]] {
                frame.PushClip(PLOT_RECT);
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
            frame.PushClip(PLOT_RECT);
        }
    }

    return {};
}

}  // namespace chartplus::kernel
