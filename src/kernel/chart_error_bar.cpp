// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_error_bar.cpp
// Purpose:     Implementation of Scientific & Engineering Error-Bar kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_error_bar.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

[[nodiscard]] render::ColorRgba resolve_err_color(const ErrorBarSeriesSpec &spec,
                                                  const ChartTheme &theme,
                                                  std::size_t idx) noexcept {
    return spec.m_custom_color.value_or(theme.SeriesColor(idx));
}

[[nodiscard]] auto emit_error_whiskers(const ErrorBarPoint &sample,
                                       const geometry::ScreenPoint &center,
                                       const ErrorBarOptions &options,
                                       render::ColorRgba color,
                                       const geometry::CoordinateTransform &transform,
                                       render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const render::StrokeStyle WHISKER_STROKE{
        .m_color = color,
        .m_width = options.m_whisker_width_px,
        .m_dash = render::LineDashStyle::SOLID,
    };
    const double CAP = options.m_cap_half_width_px;

    if (sample.m_y_err_low > 0.0 || sample.m_y_err_high > 0.0) {
        const auto Y_HI = transform.DataToScreen(ds::DataPoint2D{
            .m_x = sample.m_x,
            .m_y = sample.m_y + sample.m_y_err_high,
        });
        const auto Y_LO = transform.DataToScreen(ds::DataPoint2D{
            .m_x = sample.m_x,
            .m_y = sample.m_y - sample.m_y_err_low,
        });
        if (!Y_HI || !Y_LO) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start = *Y_HI,
                    .m_end = *Y_LO,
                },
                WHISKER_STROKE) ||
            !frame.PushLine(
                geometry::ScreenSegment{
                    .m_start =
                        {
                            .m_x_coord = center.m_x_coord - CAP,
                            .m_y_coord = Y_HI->m_y_coord,
                        },
                    .m_end =
                        {
                            .m_x_coord = center.m_x_coord + CAP,
                            .m_y_coord = Y_HI->m_y_coord,
                        },
                },
                WHISKER_STROKE) ||
            !frame.PushLine(
                geometry::ScreenSegment{
                    .m_start =
                        {
                            .m_x_coord = center.m_x_coord - CAP,
                            .m_y_coord = Y_LO->m_y_coord,
                        },
                    .m_end =
                        {
                            .m_x_coord = center.m_x_coord + CAP,
                            .m_y_coord = Y_LO->m_y_coord,
                        },
                },
                WHISKER_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (sample.m_x_err_low > 0.0 || sample.m_x_err_high > 0.0) {
        const auto X_LO = transform.DataToScreen(ds::DataPoint2D{
            .m_x = sample.m_x - sample.m_x_err_low,
            .m_y = sample.m_y,
        });
        const auto X_HI = transform.DataToScreen(ds::DataPoint2D{
            .m_x = sample.m_x + sample.m_x_err_high,
            .m_y = sample.m_y,
        });
        if (!X_LO || !X_HI) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start = *X_LO,
                    .m_end = *X_HI,
                },
                WHISKER_STROKE) ||
            !frame.PushLine(
                geometry::ScreenSegment{
                    .m_start =
                        {
                            .m_x_coord = X_LO->m_x_coord,
                            .m_y_coord = center.m_y_coord - CAP,
                        },
                    .m_end =
                        {
                            .m_x_coord = X_LO->m_x_coord,
                            .m_y_coord = center.m_y_coord + CAP,
                        },
                },
                WHISKER_STROKE) ||
            !frame.PushLine(
                geometry::ScreenSegment{
                    .m_start =
                        {
                            .m_x_coord = X_HI->m_x_coord,
                            .m_y_coord = center.m_y_coord - CAP,
                        },
                    .m_end =
                        {
                            .m_x_coord = X_HI->m_x_coord,
                            .m_y_coord = center.m_y_coord + CAP,
                        },
                },
                WHISKER_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

}  // namespace

ChartErrorBar::ChartErrorBar(ChartConfig config, ErrorBarOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {}

auto ChartErrorBar::SetOptions(ErrorBarOptions options) -> std::expected<void, ChartError> {
    if (!std::isfinite(options.m_cap_half_width_px) || options.m_cap_half_width_px < 0.0 ||
        !std::isfinite(options.m_whisker_width_px) || options.m_whisker_width_px <= 0.0 ||
        !std::isfinite(options.m_marker_radius_px) || options.m_marker_radius_px <= 0.0)
        [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_options = options;
    return {};
}

auto ChartErrorBar::AddSeries(ErrorBarSeriesSpec spec, std::span<const ErrorBarPoint> points)
    -> std::expected<std::size_t, ChartError> {
    if (!std::ranges::all_of(points, &ErrorBarPoint::IsValid)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t NEW_IDX = m_series.size();
    m_series.push_back(SeriesStorage{
        .m_spec = std::move(spec),
        .m_points = std::vector<ErrorBarPoint>(points.begin(), points.end()),
    });
    RebuildLegendEntries();
    return NEW_IDX;
}

void ChartErrorBar::ClearSeries() noexcept {
    m_series.clear();
    m_legend_entries.clear();
}

void ChartErrorBar::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_series.size());
    for (std::size_t idx = 0U; idx < m_series.size(); ++idx) {
        const SeriesStorage &storage = m_series.at(idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = storage.m_spec.m_name,
            .m_color = resolve_err_color(storage.m_spec, THEME, idx),
            .m_visible = storage.m_spec.m_visible,
        });
    }
}

auto ChartErrorBar::ComputePrimaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    bool has_pt = false;
    double min_x = 0.0;
    double max_x = 0.0;
    double min_y = 0.0;
    double max_y = 0.0;

    for (const SeriesStorage &storage : m_series) {
        if (!storage.m_spec.m_visible) {
            continue;
        }
        for (const ErrorBarPoint &sample : storage.m_points) {
            const double PT_MIN_X = sample.m_x - sample.m_x_err_low;
            const double PT_MAX_X = sample.m_x + sample.m_x_err_high;
            const double PT_MIN_Y = sample.m_y - sample.m_y_err_low;
            const double PT_MAX_Y = sample.m_y + sample.m_y_err_high;
            if (!has_pt) {
                min_x = PT_MIN_X;
                max_x = PT_MAX_X;
                min_y = PT_MIN_Y;
                max_y = PT_MAX_Y;
                has_pt = true;
            } else {
                min_x = std::min(min_x, PT_MIN_X);
                max_x = std::max(max_x, PT_MAX_X);
                min_y = std::min(min_y, PT_MIN_Y);
                max_y = std::max(max_y, PT_MAX_Y);
            }
        }
    }

    if (!has_pt) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const double PAD_X = (max_x > min_x) ? ((max_x - min_x) * 0.06) : 1.0;
    const double PAD_Y = (max_y > min_y) ? ((max_y - min_y) * 0.08) : 1.0;
    const auto BOUNDS_RES =
        geometry::DataBounds::Create(min_x - PAD_X, max_x + PAD_X, min_y - PAD_Y, max_y + PAD_Y);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

[[nodiscard]] static auto emit_confidence_band(std::span<const ErrorBarPoint> points,
                                               render::ColorRgba color,
                                               const geometry::CoordinateTransform &transform,
                                               std::vector<geometry::ScreenPoint> &poly_scratch,
                                               render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if (points.size() < 2U) {
        return {};
    }
    poly_scratch.clear();
    poly_scratch.reserve(points.size() * 2U);
    for (const ErrorBarPoint &sample : points) {
        const auto HI_PT = transform.DataToScreen(ds::DataPoint2D{
            .m_x = sample.m_x,
            .m_y = sample.m_y + sample.m_y_err_high,
        });
        if (!HI_PT) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        poly_scratch.push_back(*HI_PT);
    }
    for (const ErrorBarPoint &sample : points | std::views::reverse) {
        const auto LO_PT = transform.DataToScreen(ds::DataPoint2D{
            .m_x = sample.m_x,
            .m_y = sample.m_y - sample.m_y_err_low,
        });
        if (!LO_PT) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        poly_scratch.push_back(*LO_PT);
    }
    const render::FillStyle BAND_FILL{
        .m_color = render::ColorRgba::Rgba(color.m_red, color.m_green, color.m_blue, 44U),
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

[[nodiscard]] static auto emit_error_series(const ErrorBarSeriesSpec &spec,
                                            std::span<const ErrorBarPoint> points,
                                            render::ColorRgba color,
                                            const ErrorBarOptions &options,
                                            const ChartFrameContext &ctx,
                                            std::vector<geometry::ScreenPoint> &poly_scratch,
                                            render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if (spec.m_show_confidence_band) {
        if (const auto BAND_RES =
                emit_confidence_band(points, color, ctx.m_primary_transform, poly_scratch, frame);
            !BAND_RES) [[unlikely]] {
            return std::unexpected(BAND_RES.error());
        }
    }

    poly_scratch.clear();
    poly_scratch.reserve(points.size());
    for (const ErrorBarPoint &sample : points) {
        const auto SCR_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = sample.m_x,
            .m_y = sample.m_y,
        });
        if (!SCR_PT) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }
        poly_scratch.push_back(*SCR_PT);
    }

    if (spec.m_connect_line && poly_scratch.size() >= 2U) {
        const render::StrokeStyle LINE_STROKE{
            .m_color = color,
            .m_width = options.m_line_width_px,
            .m_dash = render::LineDashStyle::SOLID,
        };
        if (!frame.PushPolyline(std::span<const geometry::ScreenPoint>{poly_scratch}, LINE_STROKE))
            [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    const render::FillStyle DOT_FILL{
        .m_color = ctx.m_theme.m_plot_background_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle DOT_STROKE{
        .m_color = color,
        .m_width = 1.6,
        .m_dash = render::LineDashStyle::SOLID,
    };
    for (const auto &[sample, center] : std::views::zip(points, poly_scratch)) {
        if (const auto WH_RES =
                emit_error_whiskers(sample, center, options, color, ctx.m_primary_transform, frame);
            !WH_RES) [[unlikely]] {
            return std::unexpected(WH_RES.error());
        }
        if (!frame.PushCircle(center, options.m_marker_radius_px, DOT_FILL, DOT_STROKE))
            [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

auto ChartErrorBar::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_series.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    for (std::size_t ser_idx = 0U; ser_idx < m_series.size(); ++ser_idx) {
        const SeriesStorage &storage = m_series.at(ser_idx);
        if (!storage.m_spec.m_visible || storage.m_points.empty()) {
            continue;
        }
        const render::ColorRgba COLOR = resolve_err_color(storage.m_spec, ctx.m_theme, ser_idx);
        if (const auto RES = emit_error_series(storage.m_spec,
                                               std::span<const ErrorBarPoint>{storage.m_points},
                                               COLOR,
                                               m_options,
                                               ctx,
                                               m_poly_scratch,
                                               frame);
            !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
