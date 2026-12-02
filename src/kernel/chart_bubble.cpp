// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_bubble.cpp
// Purpose:     Implementation of 2D & 3D Glossy-Sphere 3-Variable Bubble kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_bubble.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <string_view>
#include <utility>

namespace chartplus::kernel {

namespace {

struct ResolvedBubble {
    geometry::ScreenPoint m_center;
    double m_radius_px = 5.0;
    render::ColorRgba m_color;
    std::string_view m_label;
};

[[nodiscard]] render::ColorRgba to_render_rgba(utilities::RgbaColor util_color) noexcept {
    return render::ColorRgba::Rgba(util_color.m_red,
                                   util_color.m_green,
                                   util_color.m_blue,
                                   util_color.m_alpha);
}

[[nodiscard]] render::ColorRgba resolve_series_color(const BubbleSeriesSpec &spec,
                                                     const ChartTheme &theme,
                                                     std::size_t idx) noexcept {
    return spec.m_custom_color.value_or(theme.SeriesColor(idx));
}

[[nodiscard]] auto emit_bubble_3d_sphere(const ResolvedBubble &bubble,
                                         std::uint8_t alpha,
                                         render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const render::ColorRgba BASE_SHADE = ChartTheme::AdjustBrightness(bubble.m_color, 0.78);
    const render::FillStyle OUTER_FILL{
        .m_color =
            render::ColorRgba::Rgba(BASE_SHADE.m_red, BASE_SHADE.m_green, BASE_SHADE.m_blue, alpha),
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle RIM_STROKE{
        .m_color = ChartTheme::AdjustBrightness(bubble.m_color, 1.15),
        .m_width = 1.2,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushCircle(bubble.m_center, bubble.m_radius_px, OUTER_FILL, RIM_STROKE))
        [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    const render::StrokeStyle NO_STROKE{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_width = 0.0,
        .m_dash = render::LineDashStyle::SOLID,
    };

    // Mid-lit body offset slightly toward upper-left key light
    const double MID_RAD = bubble.m_radius_px * 0.74;
    if (MID_RAD >= 2.0) {
        const geometry::ScreenPoint MID_POS{
            .m_x_coord = bubble.m_center.m_x_coord - (bubble.m_radius_px * 0.14),
            .m_y_coord = bubble.m_center.m_y_coord - (bubble.m_radius_px * 0.14),
        };
        const render::ColorRgba MID_LIT = ChartTheme::AdjustBrightness(bubble.m_color, 1.12);
        const render::FillStyle MID_FILL{
            .m_color =
                render::ColorRgba::Rgba(MID_LIT.m_red, MID_LIT.m_green, MID_LIT.m_blue, alpha),
            .m_mode = render::FillMode::SOLID,
        };
        if (!frame.PushCircle(MID_POS, MID_RAD, MID_FILL, NO_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    // Specular highlight gleam on upper-left quadrant
    const double SPEC_RAD = bubble.m_radius_px * 0.28;
    if (SPEC_RAD >= 1.1) {
        const geometry::ScreenPoint SPEC_POS{
            .m_x_coord = bubble.m_center.m_x_coord - (bubble.m_radius_px * 0.32),
            .m_y_coord = bubble.m_center.m_y_coord - (bubble.m_radius_px * 0.32),
        };
        const render::FillStyle SPEC_FILL{
            .m_color = render::ColorRgba::Rgba(255U, 255U, 255U, 128U),
            .m_mode = render::FillMode::SOLID,
        };
        if (!frame.PushCircle(SPEC_POS, SPEC_RAD, SPEC_FILL, NO_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    return {};
}

}  // namespace

ChartBubble::ChartBubble(ChartConfig config, BubbleOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {}

auto ChartBubble::SetOptions(BubbleOptions options) -> std::expected<void, ChartError> {
    if (!std::isfinite(options.m_min_radius_px) || !std::isfinite(options.m_max_radius_px) ||
        options.m_min_radius_px <= 0.0 || options.m_max_radius_px < options.m_min_radius_px)
        [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_options = options;
    return {};
}

auto ChartBubble::AddSeries(BubbleSeriesSpec spec, std::span<const BubblePoint> points)
    -> std::expected<std::size_t, ChartError> {
    if (!std::ranges::all_of(points, &BubblePoint::IsValid)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t NEW_IDX = m_series.size();
    m_series.push_back(SeriesStorage{
        .m_spec = std::move(spec),
        .m_points = std::vector<BubblePoint>(points.begin(), points.end()),
    });
    RebuildLegendEntries();
    return NEW_IDX;
}

void ChartBubble::ClearSeries() noexcept {
    m_series.clear();
    m_legend_entries.clear();
}

void ChartBubble::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_series.size());
    for (std::size_t idx = 0U; idx < m_series.size(); ++idx) {
        const SeriesStorage &storage = m_series.at(idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = storage.m_spec.m_name,
            .m_color = resolve_series_color(storage.m_spec, THEME, idx),
            .m_visible = storage.m_spec.m_visible,
        });
    }
}

auto ChartBubble::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    bool has_pt = false;
    double min_x = 0.0;
    double max_x = 0.0;
    double min_y = 0.0;
    double max_y = 0.0;

    for (const SeriesStorage &storage : m_series) {
        if (!storage.m_spec.m_visible) {
            continue;
        }
        for (const BubblePoint &bubble_pt : storage.m_points) {
            if (!has_pt) {
                min_x = bubble_pt.m_x;
                max_x = bubble_pt.m_x;
                min_y = bubble_pt.m_y;
                max_y = bubble_pt.m_y;
                has_pt = true;
            } else {
                min_x = std::min(min_x, bubble_pt.m_x);
                max_x = std::max(max_x, bubble_pt.m_x);
                min_y = std::min(min_y, bubble_pt.m_y);
                max_y = std::max(max_y, bubble_pt.m_y);
            }
        }
    }

    if (!has_pt) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const double PAD_X = (max_x > min_x) ? ((max_x - min_x) * 0.10) : 1.0;
    const double PAD_Y = (max_y > min_y) ? ((max_y - min_y) * 0.10) : 1.0;
    const auto BOUNDS_RES =
        geometry::DataBounds::Create(min_x - PAD_X, max_x + PAD_X, min_y - PAD_Y, max_y + PAD_Y);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

[[nodiscard]] static auto emit_resolved_bubble(const ResolvedBubble &bubble,
                                               const BubbleOptions &options,
                                               const ChartFrameContext &ctx,
                                               render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if (ctx.m_projection.Is3D()) {
        if (const auto RES = emit_bubble_3d_sphere(bubble, options.m_fill_alpha, frame); !RES)
            [[unlikely]] {
            return std::unexpected(RES.error());
        }
    } else {
        const render::FillStyle FILL{
            .m_color = render::ColorRgba::Rgba(bubble.m_color.m_red,
                                               bubble.m_color.m_green,
                                               bubble.m_color.m_blue,
                                               options.m_fill_alpha),
            .m_mode = render::FillMode::SOLID,
        };
        const render::StrokeStyle STROKE{
            .m_color = ChartTheme::AdjustBrightness(bubble.m_color, 1.18),
            .m_width = 1.4,
            .m_dash = render::LineDashStyle::SOLID,
        };
        if (!frame.PushCircle(bubble.m_center, bubble.m_radius_px, FILL, STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (options.m_show_labels && !bubble.m_label.empty()) {
        const utilities::RgbaColor TEXT_UTIL =
            utilities::contrasting_text_color(utilities::RgbaColor{
                .m_red = bubble.m_color.m_red,
                .m_green = bubble.m_color.m_green,
                .m_blue = bubble.m_color.m_blue,
                .m_alpha = 255U,
            });
        if (!frame.PushText(bubble.m_center,
                            bubble.m_label,
                            ctx.m_theme.m_axis_label_font_pt,
                            to_render_rgba(TEXT_UTIL),
                            render::TextAlign::CENTER,
                            render::TextBaseline::MIDDLE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

struct BubbleExtrema {
    double m_min_size = 0.0;
    double m_max_size = 0.0;
    double m_min_cval = 0.0;
    double m_max_cval = 0.0;
    std::size_t m_total_points = 0U;
    bool m_found = false;
};

static void accumulate_bubble_extrema(std::span<const BubblePoint> points,
                                      BubbleExtrema &ext) noexcept {
    ext.m_total_points += points.size();
    for (const BubblePoint &bubble_pt : points) {
        const double CVAL = bubble_pt.m_color_value.value_or(bubble_pt.m_size);
        if (!ext.m_found) {
            ext.m_min_size = bubble_pt.m_size;
            ext.m_max_size = bubble_pt.m_size;
            ext.m_min_cval = CVAL;
            ext.m_max_cval = CVAL;
            ext.m_found = true;
        } else {
            ext.m_min_size = std::min(ext.m_min_size, bubble_pt.m_size);
            ext.m_max_size = std::max(ext.m_max_size, bubble_pt.m_size);
            ext.m_min_cval = std::min(ext.m_min_cval, CVAL);
            ext.m_max_cval = std::max(ext.m_max_cval, CVAL);
        }
    }
}

[[nodiscard]] static auto append_resolved_series_bubbles(std::span<const BubblePoint> points,
                                                         render::ColorRgba series_color,
                                                         const BubbleExtrema &ext,
                                                         double sqrt_min,
                                                         double sqrt_span,
                                                         double cval_span,
                                                         const BubbleOptions &options,
                                                         const ChartFrameContext &ctx,
                                                         std::vector<ResolvedBubble> &resolved)
    -> std::expected<void, ChartError> {
    for (const BubblePoint &bubble_pt : points) {
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = bubble_pt.m_x,
            .m_y = bubble_pt.m_y,
        });
        if (!SCREEN_PT) [[unlikely]] {
            return std::unexpected(ChartError::GEOMETRY_FAILURE);
        }

        const double SIZE_RATIO =
            (sqrt_span > 1e-12)
                ? ((std::sqrt(std::max(0.0, bubble_pt.m_size)) - sqrt_min) / sqrt_span)
                : 0.5;
        const double RADIUS =
            options.m_min_radius_px + (std::clamp(SIZE_RATIO, 0.0, 1.0) *
                                       (options.m_max_radius_px - options.m_min_radius_px));

        render::ColorRgba bubble_color = series_color;
        if (options.m_color_by_size || bubble_pt.m_color_value.has_value()) {
            const double CVAL = bubble_pt.m_color_value.value_or(bubble_pt.m_size);
            const double C_RATIO =
                (cval_span > 1e-12) ? ((CVAL - ext.m_min_cval) / cval_span) : 0.5;
            bubble_color =
                to_render_rgba(utilities::sample_color_ramp(options.m_color_ramp, C_RATIO));
        }

        resolved.push_back(ResolvedBubble{
            .m_center = *SCREEN_PT,
            .m_radius_px = RADIUS,
            .m_color = bubble_color,
            .m_label = bubble_pt.m_label,
        });
    }
    return {};
}

auto ChartBubble::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    BubbleExtrema ext{};
    for (const SeriesStorage &storage : m_series) {
        if (storage.m_spec.m_visible) {
            accumulate_bubble_extrema(std::span<const BubblePoint>{storage.m_points}, ext);
        }
    }

    if (!ext.m_found) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const double SQRT_MIN = std::sqrt(std::max(0.0, ext.m_min_size));
    const double SQRT_SPAN = std::sqrt(std::max(0.0, ext.m_max_size)) - SQRT_MIN;
    const double CVAL_SPAN = ext.m_max_cval - ext.m_min_cval;

    std::vector<ResolvedBubble> resolved{};
    resolved.reserve(ext.m_total_points);

    for (std::size_t ser_idx = 0U; ser_idx < m_series.size(); ++ser_idx) {
        const SeriesStorage &storage = m_series.at(ser_idx);
        if (!storage.m_spec.m_visible) {
            continue;
        }
        const render::ColorRgba SERIES_COLOR =
            resolve_series_color(storage.m_spec, ctx.m_theme, ser_idx);
        if (const auto APP_RES =
                append_resolved_series_bubbles(std::span<const BubblePoint>{storage.m_points},
                                               SERIES_COLOR,
                                               ext,
                                               SQRT_MIN,
                                               SQRT_SPAN,
                                               CVAL_SPAN,
                                               m_options,
                                               ctx,
                                               resolved);
            !APP_RES) [[unlikely]] {
            return std::unexpected(APP_RES.error());
        }
    }

    std::ranges::stable_sort(resolved,
                             [](const ResolvedBubble &lhs, const ResolvedBubble &rhs) noexcept {
                                 return lhs.m_radius_px > rhs.m_radius_px;
                             });

    for (const ResolvedBubble &bubble : resolved) {
        if (const auto RES = emit_resolved_bubble(bubble, m_options, ctx, frame); !RES)
            [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
