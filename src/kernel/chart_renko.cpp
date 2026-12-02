// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_renko.cpp
// Purpose:     Implementation of 2D & 3D Financial Renko price-brick kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_renko.hpp"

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

constexpr std::size_t MAX_RENKO_BRICKS = 100'000U;

[[nodiscard]] render::ColorRgba resolve_bullish_color(const RenkoOptions &options,
                                                      const ChartTheme &theme) noexcept {
    return options.m_bullish_color_override.value_or(theme.m_bullish_color);
}

[[nodiscard]] render::ColorRgba resolve_bearish_color(const RenkoOptions &options,
                                                      const ChartTheme &theme) noexcept {
    return options.m_bearish_color_override.value_or(theme.m_bearish_color);
}

[[nodiscard]] double compute_atr_brick_size(std::span<const OhlcSample> samples,
                                            std::size_t period) noexcept {
    if (samples.empty()) {
        return 1.0;
    }
    const std::size_t SAFE_PERIOD = std::max<std::size_t>(1U, period);
    const std::size_t START_IDX =
        (samples.size() > SAFE_PERIOD) ? (samples.size() - SAFE_PERIOD) : 0U;

    double tr_sum = 0.0;
    std::size_t count = 0U;
    for (std::size_t idx = START_IDX; idx < samples.size(); ++idx) {
        const OhlcSample &curr = *std::next(samples.begin(), static_cast<std::ptrdiff_t>(idx));
        double true_range = curr.m_high - curr.m_low;
        if (idx > 0U) {
            const double PREV_CLOSE =
                std::next(samples.begin(), static_cast<std::ptrdiff_t>(idx - 1U))->m_close;
            true_range = std::max({
                true_range,
                std::abs(curr.m_high - PREV_CLOSE),
                std::abs(curr.m_low - PREV_CLOSE),
            });
        }
        tr_sum += true_range;
        ++count;
    }

    const double ATR = (count > 0U) ? (tr_sum / static_cast<double>(count)) : 1.0;
    if (std::isfinite(ATR) && ATR > 1e-9) {
        return ATR;
    }

    double min_val = samples.front().m_low;
    double max_val = samples.front().m_high;
    for (const OhlcSample &sample : samples) {
        min_val = std::min(min_val, sample.m_low);
        max_val = std::max(max_val, sample.m_high);
    }
    const double SPAN_VAL = max_val - min_val;
    return (SPAN_VAL > 1e-9) ? (SPAN_VAL / 20.0) : 1.0;
}

[[nodiscard]] auto emit_brick_2d(const RenkoBrick &brick,
                                 std::size_t idx,
                                 const RenkoOptions &options,
                                 const ChartTheme &theme,
                                 const geometry::CoordinateTransform &transform,
                                 render::ColorRgba color,
                                 render::FrameList &frame) -> std::expected<void, ChartError> {
    const auto CENTER_X = static_cast<double>(idx);
    const double HALF_W = std::clamp(options.m_brick_width_ratio, 0.25, 0.98) * 0.5;
    const double TOP_DATA = std::max(brick.m_open, brick.m_close);
    const double BOT_DATA = std::min(brick.m_open, brick.m_close);

    const auto TL_PT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X - HALF_W,
        .m_y = TOP_DATA,
    });
    const auto BR_PT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X + HALF_W,
        .m_y = BOT_DATA,
    });
    if (!TL_PT || !BR_PT) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    if (options.m_show_wicks) {
        const auto WICK_PT = transform.DataToScreen(ds::DataPoint2D{
            .m_x = CENTER_X,
            .m_y = brick.m_wick_extreme,
        });
        if (WICK_PT) {
            const double MID_X = 0.5 * (TL_PT->m_x_coord + BR_PT->m_x_coord);
            const double ANCHOR_Y = brick.m_is_bullish ? BR_PT->m_y_coord : TL_PT->m_y_coord;
            if (std::abs(WICK_PT->m_y_coord - ANCHOR_Y) > 1.0) {
                const render::StrokeStyle WICK_STROKE{
                    .m_color = color,
                    .m_width = 1.4,
                    .m_dash = render::LineDashStyle::SOLID,
                };
                if (!frame.PushLine(
                        geometry::ScreenSegment{
                            .m_start =
                                {
                                    .m_x_coord = MID_X,
                                    .m_y_coord = ANCHOR_Y,
                                },
                            .m_end =
                                {
                                    .m_x_coord = MID_X,
                                    .m_y_coord = WICK_PT->m_y_coord,
                                },
                        },
                        WICK_STROKE)) [[unlikely]] {
                    return std::unexpected(ChartError::RENDER_FAILURE);
                }
            }
        }
    }

    const bool USE_HOLLOW = brick.m_is_bullish && options.m_hollow_bullish;
    const render::FillStyle BRICK_FILL{
        .m_color = USE_HOLLOW ? theme.m_plot_background_color : color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle BRICK_STROKE{
        .m_color = USE_HOLLOW ? color : ChartTheme::AdjustBrightness(color, 1.18),
        .m_width = 1.2,
        .m_dash = render::LineDashStyle::SOLID,
    };
    const geometry::RectBounds RECT{
        .m_left = TL_PT->m_x_coord,
        .m_top = TL_PT->m_y_coord,
        .m_width = std::max(2.0, BR_PT->m_x_coord - TL_PT->m_x_coord),
        .m_height = std::max(2.0, BR_PT->m_y_coord - TL_PT->m_y_coord),
    };
    if (!frame.PushRect(RECT, BRICK_FILL, BRICK_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto emit_brick_3d(const RenkoBrick &brick,
                                 std::size_t idx,
                                 const RenkoOptions &options,
                                 const ChartFrameContext &ctx,
                                 render::ColorRgba color,
                                 render::FrameList &frame) -> std::expected<void, ChartError> {
    const auto CENTER_X = static_cast<double>(idx);
    const double HALF_W = std::clamp(options.m_brick_width_ratio, 0.25, 0.98) * 0.5;
    const double TOP_DATA = std::max(brick.m_open, brick.m_close);
    const double BOT_DATA = std::min(brick.m_open, brick.m_close);

    const auto TL_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X - HALF_W,
        .m_y = TOP_DATA,
    });
    const auto BR_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X + HALF_W,
        .m_y = BOT_DATA,
    });
    if (!TL_PT || !BR_PT) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const geometry::RectBounds FRONT_RECT{
        .m_left = TL_PT->m_x_coord,
        .m_top = TL_PT->m_y_coord,
        .m_width = std::max(2.0, BR_PT->m_x_coord - TL_PT->m_x_coord),
        .m_height = std::max(2.0, BR_PT->m_y_coord - TL_PT->m_y_coord),
    };
    const double TOTAL_DEPTH = ctx.m_projection.Config().m_depth_pixels;
    const Prism3DFaces PRISM =
        ctx.m_projection.BuildPrismFaces(FRONT_RECT, TOTAL_DEPTH * 0.16, TOTAL_DEPTH * 0.60, color);

    const render::StrokeStyle EDGE_STROKE{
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
                           EDGE_STROKE) ||
        !frame.PushPolygon(std::span<const geometry::ScreenPoint>{PRISM.m_top_quad},
                           TOP_FILL,
                           EDGE_STROKE) ||
        !frame.PushRect(PRISM.m_front_rect, FRONT_FILL, EDGE_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

struct RenkoBuildState {
    double m_anchor_price = 0.0;
    int m_last_dir = 0;
    double m_pending_low = 0.0;
    double m_pending_high = 0.0;
};

[[nodiscard]] auto append_renko_step(const OhlcSample &sample,
                                     double brick_size,
                                     RenkoBuildState &state,
                                     std::vector<RenkoBrick> &bricks)
    -> std::expected<void, ChartError> {
    state.m_pending_low = std::min(state.m_pending_low, sample.m_low);
    state.m_pending_high = std::max(state.m_pending_high, sample.m_high);

    while ((sample.m_close - state.m_anchor_price) >=
           ((state.m_last_dir == -1) ? (2.0 * brick_size) : brick_size)) {
        if (bricks.size() >= MAX_RENKO_BRICKS) [[unlikely]] {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        const double NEW_OPEN =
            (state.m_last_dir == -1) ? (state.m_anchor_price + brick_size) : state.m_anchor_price;
        const double NEW_CLOSE = NEW_OPEN + brick_size;
        bricks.push_back(RenkoBrick{
            .m_open = NEW_OPEN,
            .m_close = NEW_CLOSE,
            .m_wick_extreme = std::min(NEW_OPEN, state.m_pending_low),
            .m_is_bullish = true,
            .m_label = sample.m_label,
        });
        state.m_anchor_price = NEW_CLOSE;
        state.m_last_dir = 1;
        state.m_pending_low = NEW_CLOSE;
        state.m_pending_high = NEW_CLOSE;
    }

    while ((state.m_anchor_price - sample.m_close) >=
           ((state.m_last_dir == 1) ? (2.0 * brick_size) : brick_size)) {
        if (bricks.size() >= MAX_RENKO_BRICKS) [[unlikely]] {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        const double NEW_OPEN =
            (state.m_last_dir == 1) ? (state.m_anchor_price - brick_size) : state.m_anchor_price;
        const double NEW_CLOSE = NEW_OPEN - brick_size;
        bricks.push_back(RenkoBrick{
            .m_open = NEW_OPEN,
            .m_close = NEW_CLOSE,
            .m_wick_extreme = std::max(NEW_OPEN, state.m_pending_high),
            .m_is_bullish = false,
            .m_label = sample.m_label,
        });
        state.m_anchor_price = NEW_CLOSE;
        state.m_last_dir = -1;
        state.m_pending_low = NEW_CLOSE;
        state.m_pending_high = NEW_CLOSE;
    }

    return {};
}

}  // namespace

ChartRenko::ChartRenko(ChartConfig config, RenkoOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {
    RebuildLegendEntries();
}

auto ChartRenko::SetOptions(RenkoOptions options) -> std::expected<void, ChartError> {
    if (options.m_sizing_mode == RenkoSizingMode::FIXED_BRICK_SIZE &&
        (!std::isfinite(options.m_brick_size) || options.m_brick_size <= 0.0)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (options.m_sizing_mode == RenkoSizingMode::ATR_PERIOD && options.m_atr_period == 0U)
        [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_options = options;
    RebuildLegendEntries();
    if (!m_source_samples.empty()) {
        return RebuildBricks();
    }
    return {};
}

auto ChartRenko::SetPrices(std::span<const double> close_prices)
    -> std::expected<void, ChartError> {
    if (!std::ranges::all_of(close_prices, [](double val) noexcept { return std::isfinite(val); }))
        [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_source_samples.clear();
    m_source_samples.reserve(close_prices.size());
    for (const double PRICE : close_prices) {
        m_source_samples.push_back(OhlcSample{
            .m_open = PRICE,
            .m_high = PRICE,
            .m_low = PRICE,
            .m_close = PRICE,
            .m_label = {},
        });
    }
    return RebuildBricks();
}

auto ChartRenko::SetSamples(std::span<const OhlcSample> samples)
    -> std::expected<void, ChartError> {
    if (!std::ranges::all_of(samples, &OhlcSample::IsValid)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_source_samples.assign(samples.begin(), samples.end());
    return RebuildBricks();
}

void ChartRenko::ClearData() noexcept {
    m_source_samples.clear();
    m_bricks.clear();
}

auto ChartRenko::RebuildBricks() -> std::expected<void, ChartError> {
    m_bricks.clear();
    if (m_source_samples.empty()) {
        return {};
    }

    const double BRICK_SZ =
        (m_options.m_sizing_mode == RenkoSizingMode::ATR_PERIOD)
            ? compute_atr_brick_size(std::span<const OhlcSample>{m_source_samples},
                                     m_options.m_atr_period)
            : m_options.m_brick_size;
    if (!std::isfinite(BRICK_SZ) || BRICK_SZ <= 0.0) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_effective_brick_size = BRICK_SZ;

    RenkoBuildState state{
        .m_anchor_price = std::floor(m_source_samples.front().m_close / BRICK_SZ) * BRICK_SZ,
        .m_last_dir = 0,
        .m_pending_low = m_source_samples.front().m_low,
        .m_pending_high = m_source_samples.front().m_high,
    };
    for (const OhlcSample &sample : m_source_samples) {
        if (const auto RES = append_renko_step(sample, BRICK_SZ, state, m_bricks); !RES)
            [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }

    return {};
}

void ChartRenko::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(2U);
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Renko Up",
        .m_color = resolve_bullish_color(m_options, THEME),
        .m_visible = true,
    });
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Renko Down",
        .m_color = resolve_bearish_color(m_options, THEME),
        .m_visible = true,
    });
}

auto ChartRenko::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    if (m_bricks.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    double min_price = std::min(m_bricks.front().m_open, m_bricks.front().m_close);
    double max_price = std::max(m_bricks.front().m_open, m_bricks.front().m_close);
    for (const RenkoBrick &brick : m_bricks) {
        min_price = std::min({
            min_price,
            brick.m_open,
            brick.m_close,
        });
        max_price = std::max({
            max_price,
            brick.m_open,
            brick.m_close,
        });
        if (m_options.m_show_wicks) {
            min_price = std::min(min_price, brick.m_wick_extreme);
            max_price = std::max(max_price, brick.m_wick_extreme);
        }
    }

    if (min_price >= max_price) {
        min_price -= 1.0;
        max_price += 1.0;
    }

    const auto BOUNDS_RES = geometry::DataBounds::Create(-0.6,
                                                         static_cast<double>(m_bricks.size()) - 0.4,
                                                         min_price,
                                                         max_price);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

auto ChartRenko::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_bricks.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const render::ColorRgba BULL_COLOR = resolve_bullish_color(m_options, ctx.m_theme);
    const render::ColorRgba BEAR_COLOR = resolve_bearish_color(m_options, ctx.m_theme);

    for (std::size_t idx = 0U; idx < m_bricks.size(); ++idx) {
        const RenkoBrick &brick = m_bricks.at(idx);
        const render::ColorRgba COLOR = brick.m_is_bullish ? BULL_COLOR : BEAR_COLOR;
        const auto RES =
            ctx.m_projection.Is3D()
                ? emit_brick_3d(brick, idx, m_options, ctx, COLOR, frame)
                : emit_brick_2d(
                      brick, idx, m_options, ctx.m_theme, ctx.m_primary_transform, COLOR, frame);
        if (!RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
