// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_polar.cpp
// Purpose:     Implementation of Engineering Polar Coordinate (r, theta) kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_polar.hpp"

#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/axis_scale.hpp"
#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <iterator>
#include <numbers>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

constexpr std::size_t MIN_POLAR_RINGS = 2U;
constexpr std::size_t MAX_POLAR_RINGS = 12U;
constexpr std::size_t MIN_POLAR_SECTORS = 4U;
constexpr std::size_t MAX_POLAR_SECTORS = 36U;
constexpr double DEG_TO_RAD = std::numbers::pi / 180.0;

[[nodiscard]] render::ColorRgba resolve_polar_color(const PolarSeriesSpec &spec,
                                                    const ChartTheme &theme,
                                                    std::size_t idx) noexcept {
    return spec.m_custom_color.value_or(theme.SeriesColor(idx));
}

[[nodiscard]] double to_screen_angle_rad(double input_angle, const PolarOptions &options) noexcept {
    const double BASE_RAD = (options.m_angle_unit == PolarAngleUnit::DEGREES)
                                ? (input_angle * DEG_TO_RAD)
                                : input_angle;
    const double ZERO_RAD = options.m_zero_angle_deg * DEG_TO_RAD;
    // Screen Y points downward, so CCW math angle subtracts from zero_rad
    return (options.m_direction == PolarDirection::CLOCKWISE) ? (ZERO_RAD + BASE_RAD)
                                                              : (ZERO_RAD - BASE_RAD);
}

[[nodiscard]] geometry::ScreenPoint polar_to_screen(const geometry::ScreenPoint &center,
                                                    double radius_px,
                                                    double screen_rad) noexcept {
    return geometry::ScreenPoint{
        .m_x_coord = center.m_x_coord + (radius_px * std::cos(screen_rad)),
        .m_y_coord = center.m_y_coord + (radius_px * std::sin(screen_rad)),
    };
}

[[nodiscard]] render::TextAlign select_polar_align(double cos_val) noexcept {
    if (cos_val > 0.25) {
        return render::TextAlign::LEFT;
    }
    if (cos_val < -0.25) {
        return render::TextAlign::RIGHT;
    }
    return render::TextAlign::CENTER;
}

[[nodiscard]] auto emit_polar_spokes(const geometry::ScreenPoint &center,
                                     double outer_radius,
                                     std::size_t sectors,
                                     const PolarOptions &options,
                                     const ChartTheme &theme,
                                     render::FrameList &frame) -> std::expected<void, ChartError> {
    std::array<char, 32> label_buf{};
    const double DEG_STEP = 360.0 / static_cast<double>(sectors);
    for (std::size_t sec_idx = 0U; sec_idx < sectors; ++sec_idx) {
        const double ANG_DEG = static_cast<double>(sec_idx) * DEG_STEP;
        const double INPUT_VAL =
            (options.m_angle_unit == PolarAngleUnit::DEGREES) ? ANG_DEG : (ANG_DEG * DEG_TO_RAD);
        const double SCR_RAD = to_screen_angle_rad(INPUT_VAL, options);
        const geometry::ScreenPoint RIM_PT = polar_to_screen(center, outer_radius, SCR_RAD);

        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start = center,
                    .m_end = RIM_PT,
                },
                theme.m_major_grid_stroke)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        if (!options.m_show_angle_labels) {
            continue;
        }
        const geometry::ScreenPoint TEXT_PT = polar_to_screen(center, outer_radius + 14.0, SCR_RAD);
        const auto FMT =
            (options.m_angle_unit == PolarAngleUnit::DEGREES)
                ? std::format_to_n(label_buf.data(), label_buf.size(), "{:.0f} deg", ANG_DEG)
                : std::format_to_n(label_buf.data(),
                                   label_buf.size(),
                                   "{:.2f}",
                                   ANG_DEG * DEG_TO_RAD);
        const auto LEN = static_cast<std::size_t>(std::distance(label_buf.data(), FMT.out));
        if (!frame.PushText(TEXT_PT,
                            std::string_view{label_buf.data(), LEN},
                            std::max(7.5, theme.m_axis_label_font_pt * 0.90),
                            theme.m_axis_label_color,
                            select_polar_align(std::cos(SCR_RAD)),
                            render::TextBaseline::MIDDLE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

[[nodiscard]] auto emit_polar_grid(const geometry::ScreenPoint &center,
                                   double outer_radius,
                                   double max_r_data,
                                   const PolarOptions &options,
                                   const ChartTheme &theme,
                                   render::FrameList &frame) -> std::expected<void, ChartError> {
    const std::size_t RINGS = std::clamp(options.m_radial_rings, MIN_POLAR_RINGS, MAX_POLAR_RINGS);
    const std::size_t SECTORS =
        std::clamp(options.m_angular_sectors, MIN_POLAR_SECTORS, MAX_POLAR_SECTORS);

    const render::FillStyle NO_FILL{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_mode = render::FillMode::NONE,
    };
    const render::FillStyle RING_TINT{
        .m_color = render::ColorRgba::Rgba(theme.m_major_grid_stroke.m_color.m_red,
                                           theme.m_major_grid_stroke.m_color.m_green,
                                           theme.m_major_grid_stroke.m_color.m_blue,
                                           20U),
        .m_mode = render::FillMode::SOLID,
    };

    std::array<char, 32> label_buf{};
    const double RING_STEP = max_r_data / static_cast<double>(RINGS);

    for (std::size_t rev = RINGS; rev > 0U; --rev) {
        const double FRAC = static_cast<double>(rev) / static_cast<double>(RINGS);
        const double RAD_PX = outer_radius * FRAC;
        const render::FillStyle FILL = ((rev % 2U) == 0U) ? RING_TINT : NO_FILL;
        const render::StrokeStyle STROKE =
            (rev == RINGS) ? theme.m_axis_stroke : theme.m_major_grid_stroke;
        if (!frame.PushCircle(center, RAD_PX, FILL, STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }

        if (options.m_show_radius_labels) {
            const double VAL = max_r_data * FRAC;
            const std::string_view VAL_STR =
                AxisScale::FormatTickValueTo(std::span<char>{label_buf}, VAL, RING_STEP);
            if (!frame.PushText(
                    geometry::ScreenPoint{
                        .m_x_coord = center.m_x_coord + RAD_PX + 3.0,
                        .m_y_coord = center.m_y_coord - 3.0,
                    },
                    VAL_STR,
                    std::max(7.5, theme.m_axis_label_font_pt * 0.85),
                    theme.m_axis_label_color,
                    render::TextAlign::LEFT,
                    render::TextBaseline::BOTTOM)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    return emit_polar_spokes(center, outer_radius, SECTORS, options, theme, frame);
}

}  // namespace

ChartPolar::ChartPolar(ChartConfig config, PolarOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {
    ChartConfig adjusted = GetConfig();
    adjusted.m_show_grid = false;
    SetConfig(std::move(adjusted));
}

auto ChartPolar::SetOptions(PolarOptions options) -> std::expected<void, ChartError> {
    if (options.m_radial_rings < MIN_POLAR_RINGS || options.m_radial_rings > MAX_POLAR_RINGS ||
        options.m_angular_sectors < MIN_POLAR_SECTORS ||
        options.m_angular_sectors > MAX_POLAR_SECTORS || !std::isfinite(options.m_zero_angle_deg) ||
        !std::isfinite(options.m_line_width_px) || options.m_line_width_px <= 0.0) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (options.m_max_radius_override.has_value() &&
        (!std::isfinite(*options.m_max_radius_override) || *options.m_max_radius_override <= 0.0))
        [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_options = options;
    return {};
}

auto ChartPolar::AddSeries(PolarSeriesSpec spec, std::span<const PolarPoint> points)
    -> std::expected<std::size_t, ChartError> {
    if (!std::ranges::all_of(points, &PolarPoint::IsValid)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t NEW_IDX = m_series.size();
    m_series.push_back(SeriesStorage{
        .m_spec = std::move(spec),
        .m_points = std::vector<PolarPoint>(points.begin(), points.end()),
    });
    RebuildLegendEntries();
    return NEW_IDX;
}

void ChartPolar::ClearSeries() noexcept {
    m_series.clear();
    m_legend_entries.clear();
}

void ChartPolar::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_series.size());
    for (std::size_t idx = 0U; idx < m_series.size(); ++idx) {
        const SeriesStorage &storage = m_series.at(idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = storage.m_spec.m_name,
            .m_color = resolve_polar_color(storage.m_spec, THEME, idx),
            .m_visible = storage.m_spec.m_visible,
        });
    }
}

auto ChartPolar::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    const bool HAS_DATA = std::ranges::any_of(m_series, [](const SeriesStorage &storage) noexcept {
        return storage.m_spec.m_visible && !storage.m_points.empty();
    });
    if (!HAS_DATA) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    const auto BOUNDS_RES = geometry::DataBounds::Create(-1.0, 1.0, -1.0, 1.0);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

[[nodiscard]] static auto emit_polar_series(const PolarSeriesSpec &spec,
                                            std::span<const PolarPoint> points,
                                            render::ColorRgba color,
                                            const geometry::ScreenPoint &center,
                                            double outer_radius,
                                            double inv_max_r,
                                            const PolarOptions &options,
                                            const ChartTheme &theme,
                                            std::vector<geometry::ScreenPoint> &screen_scratch,
                                            render::FrameList &frame)
    -> std::expected<void, ChartError> {
    screen_scratch.clear();
    screen_scratch.reserve(points.size() + 1U);
    for (const PolarPoint &sample : points) {
        double eff_angle = sample.m_angle;
        double eff_r = sample.m_radius;
        if (eff_r < 0.0) {
            eff_r = -eff_r;
            eff_angle +=
                (options.m_angle_unit == PolarAngleUnit::DEGREES) ? 180.0 : std::numbers::pi;
        }
        const double NORM_R = std::clamp(eff_r * inv_max_r, 0.0, 1.0);
        const double SCR_RAD = to_screen_angle_rad(eff_angle, options);
        screen_scratch.push_back(polar_to_screen(center, outer_radius * NORM_R, SCR_RAD));
    }

    const render::StrokeStyle LINE_STROKE{
        .m_color = color,
        .m_width = options.m_line_width_px,
        .m_dash = render::LineDashStyle::SOLID,
    };

    if (spec.m_fill_area && screen_scratch.size() >= 3U) {
        const render::FillStyle AREA_FILL{
            .m_color = render::ColorRgba::Rgba(
                color.m_red, color.m_green, color.m_blue, options.m_fill_alpha),
            .m_mode = render::FillMode::SOLID,
        };
        if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{screen_scratch},
                               AREA_FILL,
                               LINE_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    } else if (screen_scratch.size() >= 2U) {
        if (spec.m_close_loop) {
            screen_scratch.push_back(screen_scratch.front());
        }
        if (!frame.PushPolyline(std::span<const geometry::ScreenPoint>{screen_scratch},
                                LINE_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (spec.m_show_markers) {
        const render::FillStyle DOT_FILL{
            .m_color = theme.m_background_color,
            .m_mode = render::FillMode::SOLID,
        };
        const render::StrokeStyle DOT_STROKE{
            .m_color = color,
            .m_width = 1.5,
            .m_dash = render::LineDashStyle::SOLID,
        };
        for (const geometry::ScreenPoint &vtx_pt : screen_scratch) {
            if (!frame.PushCircle(vtx_pt, 3.0, DOT_FILL, DOT_STROKE)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }
    return {};
}

auto ChartPolar::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    double max_r_data = 0.0;
    bool has_any = false;
    for (const SeriesStorage &storage : m_series) {
        if (!storage.m_spec.m_visible) {
            continue;
        }
        for (const PolarPoint &sample : storage.m_points) {
            max_r_data = std::max(max_r_data, std::abs(sample.m_radius));
            has_any = true;
        }
    }
    if (!has_any) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    if (m_options.m_max_radius_override.has_value()) {
        max_r_data = *m_options.m_max_radius_override;
    } else if (max_r_data <= 1e-12) {
        max_r_data = 1.0;
    } else {
        max_r_data *= 1.08;
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const render::FillStyle CANVAS_FILL{
        .m_color = ctx.m_theme.m_background_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle NO_STROKE{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_width = 0.0,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushRect(PLOT_RECT, CANVAS_FILL, NO_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    const double LABEL_PAD = m_options.m_show_angle_labels ? 44.0 : 16.0;
    const double OUTER_RADIUS = std::max(24.0,
                                         std::min((PLOT_RECT.m_width * 0.5) - LABEL_PAD,
                                                  (PLOT_RECT.m_height * 0.5) - 28.0));
    const geometry::ScreenPoint CENTER{
        .m_x_coord = PLOT_RECT.m_left + (PLOT_RECT.m_width * 0.5),
        .m_y_coord = PLOT_RECT.m_top + (PLOT_RECT.m_height * 0.5),
    };

    if (const auto GRID_RES =
            emit_polar_grid(CENTER, OUTER_RADIUS, max_r_data, m_options, ctx.m_theme, frame);
        !GRID_RES) [[unlikely]] {
        return std::unexpected(GRID_RES.error());
    }

    const double INV_MAX_R = 1.0 / max_r_data;
    for (std::size_t ser_idx = 0U; ser_idx < m_series.size(); ++ser_idx) {
        const SeriesStorage &storage = m_series.at(ser_idx);
        if (!storage.m_spec.m_visible || storage.m_points.empty()) {
            continue;
        }
        const render::ColorRgba COLOR = resolve_polar_color(storage.m_spec, ctx.m_theme, ser_idx);
        if (const auto RES = emit_polar_series(storage.m_spec,
                                               std::span<const PolarPoint>{storage.m_points},
                                               COLOR,
                                               CENTER,
                                               OUTER_RADIUS,
                                               INV_MAX_R,
                                               m_options,
                                               ctx.m_theme,
                                               m_screen_scratch,
                                               frame);
            !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
