// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_heikin_ashi.cpp
// Purpose:     Implementation of 2D & 3D Smooth-Cylinder Heikin-Ashi kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_heikin_ashi.hpp"

#include "kernel/cylinder_3d_detail.hpp"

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

struct HaScreenMetrics {
    double m_center_x = 0.0;
    double m_half_width = 3.0;
    double m_high_y = 0.0;
    double m_low_y = 0.0;
    double m_open_y = 0.0;
    double m_close_y = 0.0;
    bool m_is_bullish = true;
};

[[nodiscard]] render::ColorRgba resolve_bullish_color(const HeikinAshiOptions &options,
                                                      const ChartTheme &theme) noexcept {
    return options.m_bullish_color_override.value_or(theme.m_bullish_color);
}

[[nodiscard]] render::ColorRgba resolve_bearish_color(const HeikinAshiOptions &options,
                                                      const ChartTheme &theme) noexcept {
    return options.m_bearish_color_override.value_or(theme.m_bearish_color);
}

[[nodiscard]] OhlcSample compute_ha_bar(const OhlcSample &raw, const OhlcSample *prev_ha) {
    const double HA_CLOSE = 0.25 * (raw.m_open + raw.m_high + raw.m_low + raw.m_close);
    const double HA_OPEN = (prev_ha != nullptr) ? (0.5 * (prev_ha->m_open + prev_ha->m_close))
                                                : (0.5 * (raw.m_open + raw.m_close));
    const double HA_HIGH = std::max({
        raw.m_high,
        HA_OPEN,
        HA_CLOSE,
    });
    const double HA_LOW = std::min({
        raw.m_low,
        HA_OPEN,
        HA_CLOSE,
    });
    return OhlcSample{
        .m_open = HA_OPEN,
        .m_high = HA_HIGH,
        .m_low = HA_LOW,
        .m_close = HA_CLOSE,
        .m_label = raw.m_label,
    };
}

[[nodiscard]] auto project_ha_metrics(const OhlcSample &candle,
                                      std::size_t sample_idx,
                                      double body_width_ratio,
                                      const geometry::CoordinateTransform &transform) noexcept
    -> std::expected<HaScreenMetrics, ChartError> {
    const auto CENTER_X_DATA = static_cast<double>(sample_idx);
    const double HALF_SPAN_DATA = std::clamp(body_width_ratio, 0.15, 0.90) * 0.5;

    const auto HIGH_PT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X_DATA,
        .m_y = candle.m_high,
    });
    const auto LOW_PT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X_DATA,
        .m_y = candle.m_low,
    });
    const auto OPEN_PT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X_DATA - HALF_SPAN_DATA,
        .m_y = candle.m_open,
    });
    const auto CLOSE_PT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = CENTER_X_DATA + HALF_SPAN_DATA,
        .m_y = candle.m_close,
    });

    if (!HIGH_PT || !LOW_PT || !OPEN_PT || !CLOSE_PT) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const double HALF_WIDTH_PX =
        std::max(1.5, std::abs(CLOSE_PT->m_x_coord - OPEN_PT->m_x_coord) * 0.5);

    return HaScreenMetrics{
        .m_center_x = HIGH_PT->m_x_coord,
        .m_half_width = HALF_WIDTH_PX,
        .m_high_y = HIGH_PT->m_y_coord,
        .m_low_y = LOW_PT->m_y_coord,
        .m_open_y = OPEN_PT->m_y_coord,
        .m_close_y = CLOSE_PT->m_y_coord,
        .m_is_bullish = candle.IsBullish(),
    };
}

[[nodiscard]] auto emit_ha_2d(const HaScreenMetrics &metrics,
                              const HeikinAshiOptions &options,
                              const ChartTheme &theme,
                              render::ColorRgba color,
                              render::FrameList &frame) -> std::expected<void, ChartError> {
    const double BODY_TOP = std::min(metrics.m_open_y, metrics.m_close_y);
    const double BODY_BOT = std::max(metrics.m_open_y, metrics.m_close_y);
    const double BODY_HEIGHT = std::max(1.5, BODY_BOT - BODY_TOP);

    const render::StrokeStyle WICK_STROKE{
        .m_color = color,
        .m_width = std::max(1.0, options.m_wick_width_px),
        .m_dash = render::LineDashStyle::SOLID,
    };

    if (metrics.m_high_y < BODY_TOP) {
        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start =
                        {
                            .m_x_coord = metrics.m_center_x,
                            .m_y_coord = metrics.m_high_y,
                        },
                    .m_end =
                        {
                            .m_x_coord = metrics.m_center_x,
                            .m_y_coord = BODY_TOP,
                        },
                },
                WICK_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (metrics.m_low_y > BODY_BOT) {
        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start =
                        {
                            .m_x_coord = metrics.m_center_x,
                            .m_y_coord = BODY_BOT,
                        },
                    .m_end =
                        {
                            .m_x_coord = metrics.m_center_x,
                            .m_y_coord = metrics.m_low_y,
                        },
                },
                WICK_STROKE)) [[unlikely]] {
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
    if (!frame.PushRect(BODY_RECT, BODY_FILL, BODY_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto emit_ha_3d_cylinder(const HaScreenMetrics &metrics,
                                       const HeikinAshiOptions &options,
                                       const Projection3D &projection,
                                       render::ColorRgba color,
                                       render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const double TOTAL_DEPTH = projection.Config().m_depth_pixels;
    const double Z_MID = TOTAL_DEPTH * 0.46;
    const double BODY_TOP = std::min(metrics.m_open_y, metrics.m_close_y);
    const double BODY_BOT = std::max(metrics.m_open_y, metrics.m_close_y);
    const double BODY_HEIGHT = std::max(2.0, BODY_BOT - BODY_TOP);

    const render::StrokeStyle WICK_STROKE{
        .m_color = ChartTheme::AdjustBrightness(color, 1.15),
        .m_width = std::max(1.0, options.m_wick_width_px),
        .m_dash = render::LineDashStyle::SOLID,
    };

    if (metrics.m_low_y > BODY_BOT) {
        const geometry::ScreenPoint START_PT = projection.ProjectPoint(
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x,
                .m_y_coord = BODY_TOP + BODY_HEIGHT,
            },
            Z_MID);
        const geometry::ScreenPoint END_PT = projection.ProjectPoint(
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x,
                .m_y_coord = metrics.m_low_y,
            },
            Z_MID);
        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start = START_PT,
                    .m_end = END_PT,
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

    if (metrics.m_high_y < BODY_TOP) {
        const geometry::ScreenPoint START_PT = projection.ProjectPoint(
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x,
                .m_y_coord = metrics.m_high_y,
            },
            Z_MID);
        const geometry::ScreenPoint END_PT = projection.ProjectPoint(
            geometry::ScreenPoint{
                .m_x_coord = metrics.m_center_x,
                .m_y_coord = BODY_TOP,
            },
            Z_MID);
        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start = START_PT,
                    .m_end = END_PT,
                },
                WICK_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    return {};
}

[[nodiscard]] auto render_ha_labels(std::span<const OhlcSample> candles,
                                    const ChartFrameContext &ctx,
                                    render::FrameList &frame) -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    constexpr std::size_t MAX_LABELS = 10U;
    const std::size_t STRIDE = std::max<std::size_t>(1U, candles.size() / MAX_LABELS);

    for (std::size_t idx = 0U; idx < candles.size(); idx += STRIDE) {
        const OhlcSample &candle = *std::next(candles.begin(), static_cast<std::ptrdiff_t>(idx));
        if (candle.m_label.empty()) {
            continue;
        }
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = static_cast<double>(idx),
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
                candle.m_label,
                ctx.m_theme.m_axis_label_font_pt,
                ctx.m_theme.m_axis_label_color,
                render::TextAlign::CENTER,
                render::TextBaseline::TOP)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

}  // namespace

ChartHeikinAshi::ChartHeikinAshi(ChartConfig config, HeikinAshiOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {
    RebuildLegendEntries();
}

void ChartHeikinAshi::SetOptions(HeikinAshiOptions options) {
    m_options = options;
    RebuildLegendEntries();
}

auto ChartHeikinAshi::SetSamples(std::span<const OhlcSample> raw_samples)
    -> std::expected<void, ChartError> {
    if (!std::ranges::all_of(raw_samples, &OhlcSample::IsValid)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    m_raw_samples.assign(raw_samples.begin(), raw_samples.end());
    m_ha_candles.clear();
    m_ha_candles.reserve(m_raw_samples.size());

    for (const OhlcSample &raw : m_raw_samples) {
        const OhlcSample *prev_ptr = m_ha_candles.empty() ? nullptr : &m_ha_candles.back();
        m_ha_candles.push_back(compute_ha_bar(raw, prev_ptr));
    }

    RebuildLegendEntries();
    return {};
}

auto ChartHeikinAshi::AppendSample(OhlcSample raw_sample) -> std::expected<void, ChartError> {
    if (!raw_sample.IsValid()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const OhlcSample *prev_ptr = m_ha_candles.empty() ? nullptr : &m_ha_candles.back();
    m_ha_candles.push_back(compute_ha_bar(raw_sample, prev_ptr));
    m_raw_samples.push_back(std::move(raw_sample));
    if (m_legend_entries.empty()) {
        RebuildLegendEntries();
    }
    return {};
}

auto ChartHeikinAshi::UpdateLastSample(OhlcSample raw_sample) -> std::expected<void, ChartError> {
    if (m_raw_samples.empty() || !raw_sample.IsValid()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const OhlcSample *prev_ptr =
        (m_ha_candles.size() >= 2U) ? &m_ha_candles.at(m_ha_candles.size() - 2U) : nullptr;
    m_ha_candles.back() = compute_ha_bar(raw_sample, prev_ptr);
    m_raw_samples.back() = std::move(raw_sample);
    return {};
}

void ChartHeikinAshi::ClearSamples() noexcept {
    m_raw_samples.clear();
    m_ha_candles.clear();
}

void ChartHeikinAshi::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(2U);
    m_legend_entries.push_back(LegendEntry{
        .m_label = "HA Bullish",
        .m_color = resolve_bullish_color(m_options, THEME),
        .m_visible = true,
    });
    m_legend_entries.push_back(LegendEntry{
        .m_label = "HA Bearish",
        .m_color = resolve_bearish_color(m_options, THEME),
        .m_visible = true,
    });
}

auto ChartHeikinAshi::ComputePrimaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    if (m_ha_candles.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    double min_price = m_ha_candles.front().m_low;
    double max_price = m_ha_candles.front().m_high;
    for (const OhlcSample &candle : m_ha_candles) {
        min_price = std::min(min_price, candle.m_low);
        max_price = std::max(max_price, candle.m_high);
    }

    if (min_price >= max_price) {
        min_price -= 1.0;
        max_price += 1.0;
    }

    const auto BOUNDS_RES = geometry::DataBounds::Create(
        -0.6, static_cast<double>(m_ha_candles.size()) - 0.4, min_price, max_price);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

auto ChartHeikinAshi::RenderPlotContent(const ChartFrameContext &ctx,
                                        render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_ha_candles.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const render::ColorRgba BULL_COLOR = resolve_bullish_color(m_options, ctx.m_theme);
    const render::ColorRgba BEAR_COLOR = resolve_bearish_color(m_options, ctx.m_theme);

    for (std::size_t idx = 0U; idx < m_ha_candles.size(); ++idx) {
        const OhlcSample &candle = m_ha_candles.at(idx);
        const auto METRICS =
            project_ha_metrics(candle, idx, m_options.m_body_width_ratio, ctx.m_primary_transform);
        if (!METRICS) [[unlikely]] {
            return std::unexpected(METRICS.error());
        }

        const render::ColorRgba ACTIVE_COLOR = candle.IsBullish() ? BULL_COLOR : BEAR_COLOR;
        const auto STEP_RES =
            ctx.m_projection.Is3D()
                ? emit_ha_3d_cylinder(*METRICS, m_options, ctx.m_projection, ACTIVE_COLOR, frame)
                : emit_ha_2d(*METRICS, m_options, ctx.m_theme, ACTIVE_COLOR, frame);
        if (!STEP_RES) [[unlikely]] {
            return std::unexpected(STEP_RES.error());
        }
    }

    if (m_options.m_show_category_labels) {
        frame.PushResetClip();
        const auto LABEL_RES =
            render_ha_labels(std::span<const OhlcSample>{m_ha_candles}, ctx, frame);
        frame.PushClip(ctx.m_effective_viewport.GetPlotRect());
        if (!LABEL_RES) [[unlikely]] {
            return std::unexpected(LABEL_RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
