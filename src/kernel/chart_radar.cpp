// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_radar.cpp
// Purpose:     Implementation of 2D & 3D Multi-Axis Radar / Spider Web kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_radar.hpp"

#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/axis_scale.hpp"
#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

constexpr std::size_t MIN_RADAR_AXES = 3U;
constexpr std::size_t MIN_RINGS = 2U;
constexpr std::size_t MAX_RINGS = 12U;
constexpr double TWO_PI = 2.0 * std::numbers::pi;
constexpr double DEG_TO_RAD = std::numbers::pi / 180.0;

[[nodiscard]] render::ColorRgba resolve_radar_color(const RadarSeriesSpec &series,
                                                    const ChartTheme &theme,
                                                    std::size_t idx) noexcept {
    return series.m_custom_color.value_or(theme.SeriesColor(idx));
}

[[nodiscard]] geometry::ScreenPoint radial_unit_point(
    const geometry::ScreenPoint &center,
    double radius,
    const geometry::ScreenPoint &unit_dir) noexcept {
    return geometry::ScreenPoint{
        .m_x_coord = center.m_x_coord + (radius * unit_dir.m_x_coord),
        .m_y_coord = center.m_y_coord + (radius * unit_dir.m_y_coord),
    };
}

[[nodiscard]] render::TextAlign select_radial_align(double cos_val) noexcept {
    if (cos_val > 0.25) {
        return render::TextAlign::LEFT;
    }
    if (cos_val < -0.25) {
        return render::TextAlign::RIGHT;
    }
    return render::TextAlign::CENTER;
}

[[nodiscard]] render::TextBaseline select_radial_baseline(double sin_val) noexcept {
    if (sin_val > 0.35) {
        return render::TextBaseline::TOP;
    }
    if (sin_val < -0.35) {
        return render::TextBaseline::BOTTOM;
    }
    return render::TextBaseline::MIDDLE;
}

[[nodiscard]] auto emit_radar_spokes_and_ticks(const geometry::ScreenPoint &center,
                                               double outer_radius,
                                               std::size_t rings,
                                               std::span<const geometry::ScreenPoint> unit_spokes,
                                               std::span<const RadarAxisSpec> axes,
                                               const RadarOptions &options,
                                               const ChartTheme &theme,
                                               render::FrameList &frame)
    -> std::expected<void, ChartError> {
    for (std::size_t axis_idx = 0U; axis_idx < axes.size(); ++axis_idx) {
        const RadarAxisSpec &axis = axes[axis_idx];
        const geometry::ScreenPoint &UNIT_DIR = unit_spokes[axis_idx];
        const geometry::ScreenPoint SPOKE_END = radial_unit_point(center, outer_radius, UNIT_DIR);
        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start = center,
                    .m_end = SPOKE_END,
                },
                theme.m_axis_stroke)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }

        if (options.m_show_axis_labels && !axis.m_label.empty()) {
            const geometry::ScreenPoint LABEL_POS =
                radial_unit_point(center, outer_radius + 15.0, UNIT_DIR);
            if (!frame.PushText(LABEL_POS,
                                axis.m_label,
                                theme.m_axis_label_font_pt,
                                theme.m_axis_title_color,
                                select_radial_align(UNIT_DIR.m_x_coord),
                                select_radial_baseline(UNIT_DIR.m_y_coord))) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    if (!options.m_show_ring_values || axes.empty() || unit_spokes.empty()) {
        return {};
    }

    std::array<char, 32> tick_buf{};
    const RadarAxisSpec &first_axis = axes.front();
    const geometry::ScreenPoint &FIRST_UNIT = unit_spokes.front();
    const double AXIS_SPAN = first_axis.m_max_value - first_axis.m_min_value;
    const double STEP = AXIS_SPAN / static_cast<double>(rings);
    const double RING_FONT_PT = std::max(7.5, theme.m_axis_label_font_pt * 0.85);
    if (std::abs(first_axis.m_min_value) > 1e-12) {
        const std::string_view ORIGIN_STR =
            AxisScale::FormatTickValueTo(std::span<char>{tick_buf}, first_axis.m_min_value, STEP);
        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = center.m_x_coord + 6.0,
                    .m_y_coord = center.m_y_coord,
                },
                ORIGIN_STR,
                RING_FONT_PT,
                theme.m_axis_label_color,
                render::TextAlign::LEFT,
                render::TextBaseline::MIDDLE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    for (std::size_t ring_idx = 1U; ring_idx <= rings; ++ring_idx) {
        const double FRAC = static_cast<double>(ring_idx) / static_cast<double>(rings);
        const double VAL = first_axis.m_min_value + (FRAC * AXIS_SPAN);
        const geometry::ScreenPoint TICK_POS =
            radial_unit_point(center, outer_radius * FRAC, FIRST_UNIT);
        const std::string_view TICK_STR =
            AxisScale::FormatTickValueTo(std::span<char>{tick_buf}, VAL, STEP);
        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = TICK_POS.m_x_coord + 6.0,
                    .m_y_coord = TICK_POS.m_y_coord,
                },
                TICK_STR,
                RING_FONT_PT,
                theme.m_axis_label_color,
                render::TextAlign::LEFT,
                render::TextBaseline::MIDDLE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

[[nodiscard]] auto emit_radar_web_grid(const geometry::ScreenPoint &center,
                                       double outer_radius,
                                       std::span<const geometry::ScreenPoint> unit_spokes,
                                       std::span<const RadarAxisSpec> axes,
                                       const RadarOptions &options,
                                       const ChartTheme &theme,
                                       std::vector<geometry::ScreenPoint> &ring_scratch,
                                       render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const std::size_t AXIS_COUNT = axes.size();
    const std::size_t RINGS = std::clamp(options.m_ring_count, MIN_RINGS, MAX_RINGS);

    const render::FillStyle RING_TRANSPARENT{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_mode = render::FillMode::NONE,
    };
    const render::FillStyle BAND_TINT{
        .m_color = render::ColorRgba::Rgba(theme.m_major_grid_stroke.m_color.m_red,
                                           theme.m_major_grid_stroke.m_color.m_green,
                                           theme.m_major_grid_stroke.m_color.m_blue,
                                           22U),
        .m_mode = render::FillMode::SOLID,
    };

    for (std::size_t rev = RINGS; rev > 0U; --rev) {
        const double FRAC = static_cast<double>(rev) / static_cast<double>(RINGS);
        const double RING_RAD = outer_radius * FRAC;
        const render::FillStyle RING_FILL = ((rev % 2U) == 0U) ? BAND_TINT : RING_TRANSPARENT;

        if (options.m_grid_shape == RadarGridShape::CIRCLE) {
            if (!frame.PushCircle(center, RING_RAD, RING_FILL, theme.m_major_grid_stroke))
                [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        } else {
            ring_scratch.clear();
            ring_scratch.reserve(AXIS_COUNT);
            for (std::size_t axis_idx = 0U; axis_idx < AXIS_COUNT; ++axis_idx) {
                ring_scratch.push_back(radial_unit_point(center, RING_RAD, unit_spokes[axis_idx]));
            }
            if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{ring_scratch},
                                   RING_FILL,
                                   theme.m_major_grid_stroke)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    return emit_radar_spokes_and_ticks(
        center, outer_radius, RINGS, unit_spokes, axes, options, theme, frame);
}

}  // namespace

ChartRadar::ChartRadar(ChartConfig config, RadarOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {
    ChartConfig adjusted = GetConfig();
    adjusted.m_show_grid = false;
    ChartBase::SetConfig(std::move(adjusted));
}

void ChartRadar::SetConfig(ChartConfig config) noexcept {
    config.m_show_grid = false;
    ChartBase::SetConfig(std::move(config));
    RebuildLegendEntries();
}

auto ChartRadar::SetOptions(RadarOptions options) -> std::expected<void, ChartError> {
    if (options.m_ring_count < MIN_RINGS || options.m_ring_count > MAX_RINGS ||
        !std::isfinite(options.m_start_angle_deg) || !std::isfinite(options.m_line_width_px) ||
        options.m_line_width_px <= 0.0) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_options = options;
    return {};
}

auto ChartRadar::SetAxes(std::span<const RadarAxisSpec> axes) -> std::expected<void, ChartError> {
    if (axes.size() < MIN_RADAR_AXES) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const bool AXES_OK = std::ranges::all_of(axes, [](const RadarAxisSpec &axis) noexcept {
        return std::isfinite(axis.m_min_value) && std::isfinite(axis.m_max_value) &&
               (axis.m_max_value > axis.m_min_value);
    });
    if (!AXES_OK) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_axes.assign(axes.begin(), axes.end());
    m_series.clear();
    m_legend_entries.clear();
    return {};
}

auto ChartRadar::AddSeries(RadarSeriesSpec series) -> std::expected<std::size_t, ChartError> {
    if (m_axes.size() < MIN_RADAR_AXES || series.m_values.size() != m_axes.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const bool VALS_OK = std::ranges::all_of(series.m_values, [](double val) noexcept {
        return std::isfinite(val);
    });
    if (!VALS_OK) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    const std::size_t NEW_IDX = m_series.size();
    m_series.push_back(std::move(series));
    RebuildLegendEntries();
    return NEW_IDX;
}

auto ChartRadar::SetSeriesVisible(std::size_t series_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    if (series_idx >= m_series.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_series.at(series_idx).m_visible = visible;
    if (series_idx < m_legend_entries.size()) {
        m_legend_entries.at(series_idx).m_visible = visible;
    }
    return {};
}

void ChartRadar::ClearSeries() noexcept {
    m_series.clear();
    m_legend_entries.clear();
}

void ChartRadar::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_series.size());
    for (std::size_t idx = 0U; idx < m_series.size(); ++idx) {
        const RadarSeriesSpec &ser = m_series.at(idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = ser.m_name,
            .m_color = resolve_radar_color(ser, THEME, idx),
            .m_visible = ser.m_visible,
        });
    }
}

auto ChartRadar::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    const bool HAS_VIS = std::ranges::any_of(m_series, [](const RadarSeriesSpec &ser) noexcept {
        return ser.m_visible;
    });
    if (m_axes.size() < MIN_RADAR_AXES || !HAS_VIS) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    const auto BOUNDS_RES = geometry::DataBounds::Create(-1.0, 1.0, -1.0, 1.0);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

auto ChartRadar::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_axes.size() < MIN_RADAR_AXES || m_series.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const bool IS_3D = ctx.m_projection.Is3D();
    const double DEPTH_Y =
        IS_3D ? std::clamp(ctx.m_projection.Config().m_depth_pixels * 0.45, 4.0, 16.0) : 0.0;

    const double LABEL_PAD_X = m_options.m_show_axis_labels ? 56.0 : 18.0;
    const double LABEL_PAD_Y = (m_options.m_show_axis_labels ? 34.0 : 18.0) + (0.5 * DEPTH_Y);
    const double OUTER_RADIUS = std::max(24.0,
                                         std::min((PLOT_RECT.m_width * 0.5) - LABEL_PAD_X,
                                                  (PLOT_RECT.m_height * 0.5) - LABEL_PAD_Y));
    const geometry::ScreenPoint CENTER{
        .m_x_coord = PLOT_RECT.m_left + (PLOT_RECT.m_width * 0.5),
        .m_y_coord = PLOT_RECT.m_top + (PLOT_RECT.m_height * 0.5) - (0.35 * DEPTH_Y),
    };

    const double START_RAD = m_options.m_start_angle_deg * DEG_TO_RAD;
    const double ANGLE_STEP = TWO_PI / static_cast<double>(m_axes.size());
    m_unit_spokes_scratch.clear();
    m_unit_spokes_scratch.reserve(m_axes.size());
    for (std::size_t axis_idx = 0U; axis_idx < m_axes.size(); ++axis_idx) {
        const double ANG = START_RAD + (static_cast<double>(axis_idx) * ANGLE_STEP);
        m_unit_spokes_scratch.push_back(geometry::ScreenPoint{
            .m_x_coord = std::cos(ANG),
            .m_y_coord = std::sin(ANG),
        });
    }

    if (const auto GRID_RES =
            emit_radar_web_grid(CENTER,
                                OUTER_RADIUS,
                                std::span<const geometry::ScreenPoint>{m_unit_spokes_scratch},
                                std::span<const RadarAxisSpec>{m_axes},
                                m_options,
                                ctx.m_theme,
                                m_ring_scratch,
                                frame);
        !GRID_RES) [[unlikely]] {
        return std::unexpected(GRID_RES.error());
    }

    for (std::size_t ser_idx = 0U; ser_idx < m_series.size(); ++ser_idx) {
        const RadarSeriesSpec &ser = m_series.at(ser_idx);
        if (!ser.m_visible) {
            continue;
        }
        const render::ColorRgba COLOR = resolve_radar_color(ser, ctx.m_theme, ser_idx);

        m_ring_scratch.clear();
        m_ring_scratch.reserve(m_axes.size());
        for (std::size_t axis_idx = 0U; axis_idx < m_axes.size(); ++axis_idx) {
            const RadarAxisSpec &axis = m_axes.at(axis_idx);
            const double NORM_R = std::clamp((ser.m_values.at(axis_idx) - axis.m_min_value) /
                                                 (axis.m_max_value - axis.m_min_value),
                                             0.0,
                                             1.0);
            m_ring_scratch.push_back(
                radial_unit_point(CENTER, OUTER_RADIUS * NORM_R, m_unit_spokes_scratch[axis_idx]));
        }

        if (IS_3D && m_ring_scratch.size() >= 3U) {
            const render::FillStyle EXTRUDE_FILL{
                .m_color = ChartTheme::AdjustBrightness(
                    render::ColorRgba::Rgba(COLOR.m_red, COLOR.m_green, COLOR.m_blue, 120U), 0.65),
                .m_mode = render::FillMode::SOLID,
            };
            const render::StrokeStyle EXTRUDE_EDGE{
                .m_color = ChartTheme::AdjustBrightness(COLOR, 0.55),
                .m_width = 1.0,
                .m_dash = render::LineDashStyle::SOLID,
            };
            for (std::size_t v_idx = 0U; v_idx < m_ring_scratch.size(); ++v_idx) {
                const geometry::ScreenPoint &P0 = m_ring_scratch[v_idx];
                const geometry::ScreenPoint &P1 =
                    m_ring_scratch[(v_idx + 1U) % m_ring_scratch.size()];
                const std::array<geometry::ScreenPoint, 4U> RIBBON_QUAD{
                    P0,
                    P1,
                    geometry::ScreenPoint{.m_x_coord = P1.m_x_coord,
                                          .m_y_coord = P1.m_y_coord + DEPTH_Y},
                    geometry::ScreenPoint{.m_x_coord = P0.m_x_coord,
                                          .m_y_coord = P0.m_y_coord + DEPTH_Y},
                };
                if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{RIBBON_QUAD},
                                       EXTRUDE_FILL,
                                       EXTRUDE_EDGE)) [[unlikely]] {
                    return std::unexpected(ChartError::RENDER_FAILURE);
                }
            }
        }

        const render::FillStyle POLY_FILL{
            .m_color = ser.m_fill_area ? render::ColorRgba::Rgba(COLOR.m_red,
                                                                 COLOR.m_green,
                                                                 COLOR.m_blue,
                                                                 m_options.m_fill_alpha)
                                       : render::ColorRgba::TRANSPARENT,
            .m_mode = ser.m_fill_area ? render::FillMode::SOLID : render::FillMode::NONE,
        };
        const render::StrokeStyle POLY_STROKE{
            .m_color = COLOR,
            .m_width = m_options.m_line_width_px,
            .m_dash = render::LineDashStyle::SOLID,
        };
        if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{m_ring_scratch},
                               POLY_FILL,
                               POLY_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }

        if (ser.m_show_markers) {
            const render::FillStyle DOT_FILL{
                .m_color = ctx.m_theme.m_background_color,
                .m_mode = render::FillMode::SOLID,
            };
            const render::StrokeStyle DOT_STROKE{
                .m_color = COLOR,
                .m_width = 1.6,
                .m_dash = render::LineDashStyle::SOLID,
            };
            for (const geometry::ScreenPoint &vtx : m_ring_scratch) {
                if (!frame.PushCircle(vtx, 3.3, DOT_FILL, DOT_STROKE)) [[unlikely]] {
                    return std::unexpected(ChartError::RENDER_FAILURE);
                }
            }
        }
    }

    return {};
}

}  // namespace chartplus::kernel
