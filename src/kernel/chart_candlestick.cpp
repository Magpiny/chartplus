// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_candlestick.cpp
// Purpose:     Implementation of 2D & 3D Financial Candlestick and OHLC kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_candlestick.hpp"

#include "kernel/cylinder_3d_detail.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

/// @brief Screen-space coordinates for a single OHLC bar's wick and body.
struct CandleScreenMetrics {
    double m_center_x = 0.0;
    double m_half_width = 3.0;
    double m_high_y = 0.0;
    double m_low_y = 0.0;
    double m_open_y = 0.0;
    double m_close_y = 0.0;
    bool m_is_bullish = true;
};

/// @brief Resolves bullish candle color from override or theme token.
[[nodiscard]] render::ColorRgba resolve_bullish_color(const CandlestickOptions &options,
                                                      const ChartTheme &theme) noexcept {
    return options.m_bullish_color_override.value_or(theme.m_bullish_color);
}

/// @brief Resolves bearish candle color from override or theme token.
[[nodiscard]] render::ColorRgba resolve_bearish_color(const CandlestickOptions &options,
                                                      const ChartTheme &theme) noexcept {
    return options.m_bearish_color_override.value_or(theme.m_bearish_color);
}

/// @brief Projects a single OHLC bar from data coordinates into screen-space metrics.
[[nodiscard]] auto project_candle_metrics(const OhlcSample &sample,
                                          std::size_t sample_idx,
                                          double body_width_ratio,
                                          const geometry::CoordinateTransform &transform) noexcept
    -> std::expected<CandleScreenMetrics, ChartError> {
    const auto CENTER_X_DATA = static_cast<double>(sample_idx);
    const double HALF_SPAN_DATA = std::clamp(body_width_ratio, 0.15, 0.90) * 0.5;

    const auto HIGH_PT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X_DATA,
        .m_y = sample.m_high,
    });
    const auto LOW_PT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X_DATA,
        .m_y = sample.m_low,
    });
    const auto OPEN_PT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X_DATA - HALF_SPAN_DATA,
        .m_y = sample.m_open,
    });
    const auto CLOSE_PT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X_DATA + HALF_SPAN_DATA,
        .m_y = sample.m_close,
    });

    if (!HIGH_PT || !LOW_PT || !OPEN_PT || !CLOSE_PT) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const double HALF_WIDTH_PX =
        std::max(1.5, std::abs(CLOSE_PT->m_x_coord - OPEN_PT->m_x_coord) * 0.5);

    return CandleScreenMetrics{
        .m_center_x = HIGH_PT->m_x_coord,
        .m_half_width = HALF_WIDTH_PX,
        .m_high_y = HIGH_PT->m_y_coord,
        .m_low_y = LOW_PT->m_y_coord,
        .m_open_y = OPEN_PT->m_y_coord,
        .m_close_y = CLOSE_PT->m_y_coord,
        .m_is_bullish = sample.IsBullish(),
    };
}

/// @brief Emits a 2D OHLC vertical stem with left Open tick and right Close tick.
[[nodiscard]] auto render_ohlc_bar_2d(const CandleScreenMetrics &metrics,
                                      render::ColorRgba color,
                                      double stroke_width,
                                      render::FrameList &frame) -> std::expected<void, ChartError> {
    const render::StrokeStyle BAR_STROKE{
        .m_color = color,
        .m_width = std::max(1.0, stroke_width),
        .m_dash = render::LineDashStyle::SOLID,
    };

    const geometry::ScreenSegment STEM_SEG{
        .m_start =
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x,
                .m_y_coord = metrics.m_high_y,
            },
        .m_end =
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x,
                .m_y_coord = metrics.m_low_y,
            },
    };
    const geometry::ScreenSegment OPEN_TICK{
        .m_start =
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x - metrics.m_half_width,
                .m_y_coord = metrics.m_open_y,
            },
        .m_end =
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x,
                .m_y_coord = metrics.m_open_y,
            },
    };
    const geometry::ScreenSegment CLOSE_TICK{
        .m_start =
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x,
                .m_y_coord = metrics.m_close_y,
            },
        .m_end =
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x + metrics.m_half_width,
                .m_y_coord = metrics.m_close_y,
            },
    };

    if (!frame.PushLine(STEM_SEG, BAR_STROKE) || !frame.PushLine(OPEN_TICK, BAR_STROKE) ||
        !frame.PushLine(CLOSE_TICK, BAR_STROKE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

/// @brief Emits a 2D candlestick with upper/lower wicks and solid or hollow Open-Close body.
[[nodiscard]] auto render_candlestick_2d(const CandleScreenMetrics &metrics,
                                         const CandlestickOptions &options,
                                         const ChartTheme &theme,
                                         render::ColorRgba color,
                                         render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const double BODY_TOP = std::min(metrics.m_open_y, metrics.m_close_y);
    const double BODY_BOT = std::max(metrics.m_open_y, metrics.m_close_y);
    const double BODY_HEIGHT = std::max(1.5, BODY_BOT - BODY_TOP);

    const render::StrokeStyle WICK_STROKE{
        .m_color = color,
        .m_width = std::max(1.0, options.m_wick_width_px),
        .m_dash = render::LineDashStyle::SOLID,
    };

    if (metrics.m_high_y < BODY_TOP) {
        const geometry::ScreenSegment UPPER_WICK{
            .m_start =
                geometry::ScreenPoint{
                    .m_x_coord = metrics.m_center_x,
                    .m_y_coord = metrics.m_high_y,
                },
            .m_end =
                geometry::ScreenPoint{
                    .m_x_coord = metrics.m_center_x,
                    .m_y_coord = BODY_TOP,
                },
        };
        if (!frame.PushLine(UPPER_WICK, WICK_STROKE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (metrics.m_low_y > BODY_BOT) {
        const geometry::ScreenSegment LOWER_WICK{
            .m_start =
                geometry::ScreenPoint{
                    .m_x_coord = metrics.m_center_x,
                    .m_y_coord = BODY_BOT,
                },
            .m_end =
                geometry::ScreenPoint{
                    .m_x_coord = metrics.m_center_x,
                    .m_y_coord = metrics.m_low_y,
                },
        };
        if (!frame.PushLine(LOWER_WICK, WICK_STROKE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    const bool USE_HOLLOW = metrics.m_is_bullish && options.m_hollow_bullish;
    const render::FillStyle BODY_FILL{
        .m_color = USE_HOLLOW ? theme.m_plot_background_color : color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle BODY_STROKE{
        .m_color = USE_HOLLOW ? color : ChartTheme::AdjustBrightness(color, 1.18),
        .m_width = 1.2,
        .m_dash = render::LineDashStyle::SOLID,
    };

    const geometry::RectBounds BODY_RECT{
        .m_left = metrics.m_center_x - metrics.m_half_width,
        .m_top = BODY_TOP,
        .m_width = metrics.m_half_width * 2.0,
        .m_height = BODY_HEIGHT,
    };
    if (!frame.PushRect(BODY_RECT, BODY_FILL, BODY_STROKE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

/// @brief Emits a smooth 3D shaded vertical cylinder candlestick with layered upper/lower wicks.
[[nodiscard]] auto render_candlestick_3d(const CandleScreenMetrics &metrics,
                                         const CandlestickOptions &options,
                                         const Projection3D &projection,
                                         render::ColorRgba color,
                                         render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const double TOTAL_DEPTH = projection.Config().m_depth_pixels;
    const double Z_START = TOTAL_DEPTH * 0.18;
    const double Z_DEPTH = TOTAL_DEPTH * 0.56;
    const double Z_MID = Z_START + (Z_DEPTH * 0.5);

    const double BODY_TOP = std::min(metrics.m_open_y, metrics.m_close_y);
    const double BODY_BOT = std::max(metrics.m_open_y, metrics.m_close_y);
    const double BODY_HEIGHT = std::max(2.0, BODY_BOT - BODY_TOP);

    const render::StrokeStyle WICK_STROKE{
        .m_color = ChartTheme::AdjustBrightness(color, 1.15),
        .m_width = std::max(1.0, options.m_wick_width_px),
        .m_dash = render::LineDashStyle::SOLID,
    };

    // Lower wick rendered before cylinder so the curved bottom lip overlaps its join cleanly
    if (metrics.m_low_y > BODY_BOT) {
        const geometry::ScreenPoint LOWER_START = projection.ProjectPoint(
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x,
                .m_y_coord = BODY_TOP + BODY_HEIGHT,
            },
            Z_MID);
        const geometry::ScreenPoint LOWER_END = projection.ProjectPoint(
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x,
                .m_y_coord = metrics.m_low_y,
            },
            Z_MID);
        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start = LOWER_START,
                    .m_end = LOWER_END,
                },
                WICK_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    const bool HOLLOW_GLASS = metrics.m_is_bullish && options.m_hollow_bullish;
    if (const auto CYL_RES = detail::emit_smooth_vertical_cylinder_3d(metrics.m_center_x,
                                                                      BODY_TOP,
                                                                      BODY_TOP + BODY_HEIGHT,
                                                                      metrics.m_half_width,
                                                                      Z_MID,
                                                                      projection,
                                                                      color,
                                                                      HOLLOW_GLASS,
                                                                      frame);
        !CYL_RES) [[unlikely]] {
        return std::unexpected(CYL_RES.error());
    }

    // Upper wick emerges from the exact center of the lit elliptical top cap
    if (metrics.m_high_y < BODY_TOP) {
        const geometry::ScreenPoint UPPER_START = projection.ProjectPoint(
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x,
                .m_y_coord = metrics.m_high_y,
            },
            Z_MID);
        const geometry::ScreenPoint UPPER_END = projection.ProjectPoint(
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x,
                .m_y_coord = BODY_TOP,
            },
            Z_MID);
        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start = UPPER_START,
                    .m_end = UPPER_END,
                },
                WICK_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    return {};
}

/// @brief Emits evenly strided X-axis timestamp labels below the plot area.
/// @brief Emits evenly strided X-axis timestamp labels below the plot area.
[[nodiscard]] auto render_candle_category_labels(std::span<const OhlcSample> samples,
                                                 const ChartFrameContext &ctx,
                                                 render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    constexpr std::size_t MAX_VISIBLE_LABELS = 10U;
    const std::size_t LABEL_STRIDE = std::max<std::size_t>(1U, samples.size() / MAX_VISIBLE_LABELS);

    auto strided_samples = std::views::zip(std::views::iota(0UZ), samples) |
                           std::views::stride(static_cast<std::ptrdiff_t>(LABEL_STRIDE)) |
                           std::views::filter([](const auto &entry) noexcept {
                               return !std::get<1>(entry).m_label.empty();
                           });

    for (const auto &[IDX, sample] : strided_samples) {
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = static_cast<double>(IDX),
            .m_y = ctx.m_primary_bounds.MinY(),
        });
        if (!SCREEN_PT) {
            continue;
        }
        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = SCREEN_PT->m_x_coord,
                    .m_y_coord = PLOT_RECT.Bottom() + 14.0,
                },
                sample.m_label,
                ctx.m_theme.m_axis_label_font_pt,
                ctx.m_theme.m_axis_label_color,
                render::TextAlign::CENTER,
                render::TextBaseline::TOP)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

}  // namespace

ChartCandlestick::ChartCandlestick(ChartConfig config, CandlestickOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {
    RebuildLegendEntries();
}

void ChartCandlestick::SetOptions(CandlestickOptions options) {
    m_options = options;
    RebuildLegendEntries();
}

auto ChartCandlestick::SetSamples(std::span<const OhlcSample> samples)
    -> std::expected<void, ChartError> {
    if (!std::ranges::all_of(samples, &OhlcSample::IsValid)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_samples.assign(samples.begin(), samples.end());
    RebuildLegendEntries();
    return {};
}

auto ChartCandlestick::AppendSample(OhlcSample sample) -> std::expected<void, ChartError> {
    if (!sample.IsValid()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_samples.push_back(std::move(sample));
    if (m_legend_entries.empty()) {
        RebuildLegendEntries();
    }
    return {};
}

auto ChartCandlestick::UpdateLastSample(OhlcSample sample) -> std::expected<void, ChartError> {
    if (m_samples.empty() || !sample.IsValid()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_samples.back() = std::move(sample);
    return {};
}

void ChartCandlestick::ClearSamples() noexcept {
    m_samples.clear();
}

void ChartCandlestick::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(2U);
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Bullish",
        .m_color = resolve_bullish_color(m_options, THEME),
        .m_visible = true,
    });
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Bearish",
        .m_color = resolve_bearish_color(m_options, THEME),
        .m_visible = true,
    });
}

auto ChartCandlestick::ComputePrimaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    if (m_samples.empty()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    double min_price = m_samples.front().m_low;
    double max_price = m_samples.front().m_high;

    for (const OhlcSample &candle : m_samples) {
        min_price = std::min(min_price, candle.m_low);
        max_price = std::max(max_price, candle.m_high);
    }

    if (min_price >= max_price) {
        min_price -= 1.0;
        max_price += 1.0;
    }

    const auto BOUNDS_RES = geometry::DataBounds::Create(
        -0.6, static_cast<double>(m_samples.size()) - 0.4, min_price, max_price);
    if (!BOUNDS_RES) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

auto ChartCandlestick::RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_samples.empty()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const render::ColorRgba BULL_COLOR = resolve_bullish_color(m_options, ctx.m_theme);
    const render::ColorRgba BEAR_COLOR = resolve_bearish_color(m_options, ctx.m_theme);

    for (std::size_t idx = 0U; idx < m_samples.size(); ++idx) {
        const OhlcSample &candle = m_samples.at(idx);
        const auto METRICS_RES = project_candle_metrics(candle,
                                                        idx,
                                                        m_options.m_body_width_ratio,
                                                        ctx.m_primary_transform);
        if (!METRICS_RES) {
            return std::unexpected(METRICS_RES.error());
        }

        const render::ColorRgba ACTIVE_COLOR = candle.IsBullish() ? BULL_COLOR : BEAR_COLOR;
        std::expected<void, ChartError> step_res;

        if (ctx.m_projection.Is3D()) {
            step_res = render_candlestick_3d(
                *METRICS_RES, m_options, ctx.m_projection, ACTIVE_COLOR, frame);
        } else if (m_options.m_style == CandleStyle::OHLC_BAR) {
            step_res =
                render_ohlc_bar_2d(*METRICS_RES, ACTIVE_COLOR, m_options.m_wick_width_px, frame);
        } else {
            step_res =
                render_candlestick_2d(*METRICS_RES, m_options, ctx.m_theme, ACTIVE_COLOR, frame);
        }

        if (!step_res) {
            return std::unexpected(step_res.error());
        }
    }

    if (m_options.m_show_category_labels) {
        frame.PushResetClip();
        const auto LABEL_RES =
            render_candle_category_labels(std::span<const OhlcSample>{m_samples}, ctx, frame);
        frame.PushClip(ctx.m_effective_viewport.GetPlotRect());
        if (!LABEL_RES) {
            return std::unexpected(LABEL_RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
