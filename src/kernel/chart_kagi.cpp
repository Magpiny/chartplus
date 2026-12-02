// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_kagi.cpp
// Purpose:     Implementation of 2D & 3D Financial Kagi Yang/Yin chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_kagi.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

[[nodiscard]] render::ColorRgba resolve_yang_color(const KagiOptions &options,
                                                   const ChartTheme &theme) noexcept {
    return options.m_yang_color_override.value_or(theme.m_bullish_color);
}

[[nodiscard]] render::ColorRgba resolve_yin_color(const KagiOptions &options,
                                                  const ChartTheme &theme) noexcept {
    return options.m_yin_color_override.value_or(theme.m_bearish_color);
}

[[nodiscard]] double compute_reversal_threshold(double pivot_price,
                                                const KagiOptions &options) noexcept {
    if (options.m_reversal_mode == KagiReversalMode::FIXED_AMOUNT) {
        return options.m_reversal_value;
    }
    return std::max(1e-9, std::abs(pivot_price) * (options.m_reversal_value * 0.01));
}

[[nodiscard]] auto emit_kagi_stroke_segment(const geometry::ScreenPoint &start_pt,
                                            const geometry::ScreenPoint &end_pt,
                                            bool is_yang,
                                            const KagiOptions &options,
                                            render::ColorRgba yang_color,
                                            render::ColorRgba yin_color,
                                            const ChartFrameContext &ctx,
                                            render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const render::ColorRgba COLOR = is_yang ? yang_color : yin_color;
    const double WIDTH = is_yang ? std::max(1.5, options.m_yang_line_width_px)
                                 : std::max(1.0, options.m_yin_line_width_px);

    if (ctx.m_projection.Is3D()) {
        const double TOTAL_DEPTH = ctx.m_projection.Config().m_depth_pixels;
        const double RIBBON_D = TOTAL_DEPTH * (is_yang ? 0.36 : 0.20);
        const Ribbon3DQuad RIBBON =
            ctx.m_projection.BuildRibbonQuad(start_pt, end_pt, TOTAL_DEPTH * 0.25, RIBBON_D, COLOR);
        const render::FillStyle FILL{
            .m_color = RIBBON.m_surface_color,
            .m_mode = render::FillMode::SOLID,
        };
        const render::StrokeStyle EDGE{
            .m_color = ChartTheme::AdjustBrightness(COLOR, 1.20),
            .m_width = 0.9,
            .m_dash = render::LineDashStyle::SOLID,
        };
        if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{RIBBON.m_quad}, FILL, EDGE))
            [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        return {};
    }

    const render::StrokeStyle STROKE{
        .m_color = COLOR,
        .m_width = WIDTH,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushLine(
            geometry::ScreenSegment{
                .m_start = start_pt,
                .m_end = end_pt,
            },
            STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

struct KagiState {
    KagiSegment m_current;
    bool m_is_yang = true;
    double m_prior_shoulder = 0.0;
    double m_prior_waist = 0.0;
};

void advance_rising_kagi(double price,
                         double threshold,
                         KagiState &state,
                         std::vector<KagiSegment> &segments) {
    if (price >= state.m_current.m_end_price) {
        state.m_current.m_end_price = price;
        if (!state.m_current.m_end_is_yang && price > state.m_prior_shoulder) {
            state.m_current.m_flipped = true;
            state.m_current.m_switch_price = state.m_prior_shoulder;
            state.m_current.m_end_is_yang = true;
            state.m_is_yang = true;
        }
        return;
    }
    if ((state.m_current.m_end_price - price) < threshold) {
        return;
    }
    state.m_prior_shoulder = state.m_current.m_end_price;
    segments.push_back(state.m_current);

    const bool CROSSES_WAIST = state.m_is_yang && (price < state.m_prior_waist);
    state.m_current = KagiSegment{
        .m_column_idx = segments.size(),
        .m_start_price = state.m_prior_shoulder,
        .m_end_price = price,
        .m_switch_price = CROSSES_WAIST ? state.m_prior_waist : state.m_prior_shoulder,
        .m_start_is_yang = state.m_is_yang,
        .m_end_is_yang = CROSSES_WAIST ? false : state.m_is_yang,
        .m_flipped = CROSSES_WAIST,
        .m_is_rising = false,
    };
    if (CROSSES_WAIST) {
        state.m_is_yang = false;
    }
}

void advance_falling_kagi(double price,
                          double threshold,
                          KagiState &state,
                          std::vector<KagiSegment> &segments) {
    if (price <= state.m_current.m_end_price) {
        state.m_current.m_end_price = price;
        if (state.m_current.m_end_is_yang && price < state.m_prior_waist) {
            state.m_current.m_flipped = true;
            state.m_current.m_switch_price = state.m_prior_waist;
            state.m_current.m_end_is_yang = false;
            state.m_is_yang = false;
        }
        return;
    }
    if ((price - state.m_current.m_end_price) < threshold) {
        return;
    }
    state.m_prior_waist = state.m_current.m_end_price;
    segments.push_back(state.m_current);

    const bool CROSSES_SHOULDER = !state.m_is_yang && (price > state.m_prior_shoulder);
    state.m_current = KagiSegment{
        .m_column_idx = segments.size(),
        .m_start_price = state.m_prior_waist,
        .m_end_price = price,
        .m_switch_price = CROSSES_SHOULDER ? state.m_prior_shoulder : state.m_prior_waist,
        .m_start_is_yang = state.m_is_yang,
        .m_end_is_yang = CROSSES_SHOULDER ? true : state.m_is_yang,
        .m_flipped = CROSSES_SHOULDER,
        .m_is_rising = true,
    };
    if (CROSSES_SHOULDER) {
        state.m_is_yang = true;
    }
}

[[nodiscard]] auto emit_kagi_vertical_leg(const KagiSegment &seg,
                                          const geometry::ScreenPoint &start_pt,
                                          const geometry::ScreenPoint &end_pt,
                                          const KagiOptions &options,
                                          render::ColorRgba yang_color,
                                          render::ColorRgba yin_color,
                                          const ChartFrameContext &ctx,
                                          render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if (!seg.m_flipped) {
        return emit_kagi_stroke_segment(
            start_pt, end_pt, seg.m_end_is_yang, options, yang_color, yin_color, ctx, frame);
    }

    const auto SWITCH_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = static_cast<double>(seg.m_column_idx),
        .m_y = seg.m_switch_price,
    });
    if (!SWITCH_PT) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    if (const auto PART_A = emit_kagi_stroke_segment(
            start_pt, *SWITCH_PT, seg.m_start_is_yang, options, yang_color, yin_color, ctx, frame);
        !PART_A) [[unlikely]] {
        return std::unexpected(PART_A.error());
    }
    if (const auto PART_B = emit_kagi_stroke_segment(
            *SWITCH_PT, end_pt, seg.m_end_is_yang, options, yang_color, yin_color, ctx, frame);
        !PART_B) [[unlikely]] {
        return std::unexpected(PART_B.error());
    }
    if (options.m_show_inflection_markers && !ctx.m_projection.Is3D()) {
        const render::ColorRgba MARK_COLOR = seg.m_end_is_yang ? yang_color : yin_color;
        const render::FillStyle MARK_FILL{
            .m_color = ctx.m_theme.m_plot_background_color,
            .m_mode = render::FillMode::SOLID,
        };
        const render::StrokeStyle MARK_STROKE{
            .m_color = MARK_COLOR,
            .m_width = 1.6,
            .m_dash = render::LineDashStyle::SOLID,
        };
        if (!frame.PushCircle(*SWITCH_PT, 3.8, MARK_FILL, MARK_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

}  // namespace

ChartKagi::ChartKagi(ChartConfig config, KagiOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {
    RebuildLegendEntries();
}

auto ChartKagi::SetOptions(KagiOptions options) -> std::expected<void, ChartError> {
    if (!std::isfinite(options.m_reversal_value) || options.m_reversal_value <= 0.0) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_options = options;
    RebuildLegendEntries();
    if (!m_prices.empty()) {
        return RebuildSegments();
    }
    return {};
}

auto ChartKagi::SetPrices(std::span<const double> prices) -> std::expected<void, ChartError> {
    if (!std::ranges::all_of(prices, [](double val) noexcept { return std::isfinite(val); }))
        [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_prices.assign(prices.begin(), prices.end());
    return RebuildSegments();
}

void ChartKagi::ClearData() noexcept {
    m_prices.clear();
    m_segments.clear();
}

auto ChartKagi::RebuildSegments() -> std::expected<void, ChartError> {
    m_segments.clear();
    if (m_prices.size() < 2U) {
        return {};
    }

    double base_price = m_prices.front();
    std::size_t idx = 1U;
    int direction = 0;

    // Locate first move exceeding the reversal threshold to establish initial direction
    while (idx < m_prices.size() && direction == 0) {
        const double THRESHOLD = compute_reversal_threshold(base_price, m_options);
        if ((m_prices.at(idx) - base_price) >= THRESHOLD) {
            direction = 1;
        } else if ((base_price - m_prices.at(idx)) >= THRESHOLD) {
            direction = -1;
        } else {
            ++idx;
        }
    }

    if (direction == 0) {
        // Price never crossed reversal threshold; emit single flat/gentle initial leg
        m_segments.push_back(KagiSegment{
            .m_column_idx = 0U,
            .m_start_price = base_price,
            .m_end_price = m_prices.back(),
            .m_switch_price = base_price,
            .m_start_is_yang = (m_prices.back() >= base_price),
            .m_end_is_yang = (m_prices.back() >= base_price),
            .m_flipped = false,
            .m_is_rising = (m_prices.back() >= base_price),
        });
        return {};
    }

    const bool INIT_YANG = (direction > 0);
    KagiState state{
        .m_current =
            KagiSegment{
                .m_column_idx = 0U,
                .m_start_price = base_price,
                .m_end_price = m_prices.at(idx),
                .m_switch_price = base_price,
                .m_start_is_yang = INIT_YANG,
                .m_end_is_yang = INIT_YANG,
                .m_flipped = false,
                .m_is_rising = INIT_YANG,
            },
        .m_is_yang = INIT_YANG,
        .m_prior_shoulder = std::max(base_price, m_prices.at(idx)),
        .m_prior_waist = std::min(base_price, m_prices.at(idx)),
    };

    for (std::size_t step_idx = idx + 1U; step_idx < m_prices.size(); ++step_idx) {
        const double PRICE = m_prices.at(step_idx);
        const double THRESHOLD = compute_reversal_threshold(state.m_current.m_end_price, m_options);
        if (state.m_current.m_is_rising) {
            advance_rising_kagi(PRICE, THRESHOLD, state, m_segments);
        } else {
            advance_falling_kagi(PRICE, THRESHOLD, state, m_segments);
        }
    }

    m_segments.push_back(state.m_current);
    return {};
}

void ChartKagi::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(2U);
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Yang (Bullish)",
        .m_color = resolve_yang_color(m_options, THEME),
        .m_visible = true,
    });
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Yin (Bearish)",
        .m_color = resolve_yin_color(m_options, THEME),
        .m_visible = true,
    });
}

auto ChartKagi::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    if (m_segments.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    double min_price = std::min(m_segments.front().m_start_price, m_segments.front().m_end_price);
    double max_price = std::max(m_segments.front().m_start_price, m_segments.front().m_end_price);
    for (const KagiSegment &seg : m_segments) {
        min_price = std::min({
            min_price,
            seg.m_start_price,
            seg.m_end_price,
        });
        max_price = std::max({
            max_price,
            seg.m_start_price,
            seg.m_end_price,
        });
    }

    if (min_price >= max_price) {
        min_price -= 1.0;
        max_price += 1.0;
    }

    const auto BOUNDS_RES = geometry::DataBounds::Create(
        -0.5, static_cast<double>(m_segments.size()) - 0.5, min_price, max_price);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

auto ChartKagi::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_segments.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const render::ColorRgba YANG_COLOR = resolve_yang_color(m_options, ctx.m_theme);
    const render::ColorRgba YIN_COLOR = resolve_yin_color(m_options, ctx.m_theme);

    for (std::size_t idx = 0U; idx < m_segments.size(); ++idx) {
        const KagiSegment &seg = m_segments.at(idx);
        const auto COL_X = static_cast<double>(seg.m_column_idx);

        const auto START_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = COL_X,
            .m_y = seg.m_start_price,
        });
        const auto END_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = COL_X,
            .m_y = seg.m_end_price,
        });
        if (!START_PT || !END_PT) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }

        // Horizontal connector from previous column's pivot
        if (idx > 0U) {
            const auto PREV_PIVOT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
                .m_x = static_cast<double>(m_segments.at(idx - 1U).m_column_idx),
                .m_y = seg.m_start_price,
            });
            if (PREV_PIVOT) {
                if (const auto CONN_RES = emit_kagi_stroke_segment(*PREV_PIVOT,
                                                                   *START_PT,
                                                                   seg.m_start_is_yang,
                                                                   m_options,
                                                                   YANG_COLOR,
                                                                   YIN_COLOR,
                                                                   ctx,
                                                                   frame);
                    !CONN_RES) [[unlikely]] {
                    return std::unexpected(CONN_RES.error());
                }
            }
        }

        // Vertical leg (split at Yin <-> Yang inflection price when flipped mid-column)
        if (const auto LEG_RES = emit_kagi_vertical_leg(
                seg, *START_PT, *END_PT, m_options, YANG_COLOR, YIN_COLOR, ctx, frame);
            !LEG_RES) [[unlikely]] {
            return std::unexpected(LEG_RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
