// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_wind_rose.cpp
// Purpose:     Implementation of ChartWindRose (stacked directional compass rose)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-08
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_wind_rose.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <numbers>
#include <string_view>

namespace chartplus::kernel {

namespace {

constexpr double DEG_TO_RAD = std::numbers::pi / 180.0;
constexpr double TWO_PI = 2.0 * std::numbers::pi;
constexpr std::size_t MIN_SECTOR_COUNT = 4U;
constexpr std::size_t MAX_SECTOR_COUNT = 64U;

constexpr std::array<std::string_view, 16U> COMPASS_16_LABELS{
    "N",
    "NNE",
    "NE",
    "ENE",
    "E",
    "ESE",
    "SE",
    "SSE",
    "S",
    "SSW",
    "SW",
    "WSW",
    "W",
    "WNW",
    "NW",
    "NNW",
};

constexpr std::array<std::string_view, 8U> COMPASS_8_LABELS{
    "N",
    "NE",
    "E",
    "SE",
    "S",
    "SW",
    "W",
    "NW",
};

[[nodiscard]] std::string resolve_sector_label(std::size_t sector_idx,
                                               std::size_t sector_count,
                                               const std::vector<std::string> &custom_labels) {
    if (custom_labels.size() == sector_count) {
        return custom_labels.at(sector_idx);
    }
    if (sector_count == 16U) {
        return std::string{COMPASS_16_LABELS.at(sector_idx)};
    }
    if (sector_count == 8U) {
        return std::string{COMPASS_8_LABELS.at(sector_idx)};
    }
    const double DEG =
        (360.0 * static_cast<double>(sector_idx)) / static_cast<double>(sector_count);
    return std::format("{:.0f}°", DEG);
}

[[nodiscard]] render::ColorRgba resolve_band_color(const WindRoseBandSpec &band,
                                                   const ChartTheme &theme,
                                                   std::size_t band_idx) noexcept {
    if (band.m_custom_color.has_value()) {
        return *band.m_custom_color;
    }
    return theme.SeriesColor(band_idx);
}

}  // namespace

ChartWindRose::ChartWindRose(ChartConfig config, WindRoseOptions options)
    : ChartBase(std::move(config)), m_options(std::move(options)) {
    m_options.m_sector_count =
        std::clamp(m_options.m_sector_count, MIN_SECTOR_COUNT, MAX_SECTOR_COUNT);
    m_options.m_ring_count = std::clamp<std::size_t>(m_options.m_ring_count, 1U, 12U);
    m_options.m_calm_radius_ratio = std::clamp(m_options.m_calm_radius_ratio, 0.0, 0.45);
}

void ChartWindRose::SetConfig(ChartConfig config) noexcept {
    ChartBase::SetConfig(std::move(config));
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    for (std::size_t idx = 0U; idx < m_bands.size() && idx < m_legend_entries.size(); ++idx) {
        m_legend_entries.at(idx).m_color = resolve_band_color(m_bands.at(idx), THEME, idx);
    }
}

void ChartWindRose::SetOptions(WindRoseOptions options) noexcept {
    options.m_sector_count = std::clamp(options.m_sector_count, MIN_SECTOR_COUNT, MAX_SECTOR_COUNT);
    options.m_ring_count = std::clamp<std::size_t>(options.m_ring_count, 1U, 12U);
    options.m_calm_radius_ratio = std::clamp(options.m_calm_radius_ratio, 0.0, 0.45);
    m_options = std::move(options);
}

auto ChartWindRose::AddBand(WindRoseBandSpec band) -> std::expected<std::size_t, ChartError> {
    if (band.m_sector_values.empty()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    if (band.m_sector_values.size() != m_options.m_sector_count) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    for (const double VAL : band.m_sector_values) {
        if (!std::isfinite(VAL) || (VAL < 0.0)) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
    }
    const std::size_t BAND_IDX = m_bands.size();
    m_bands.push_back(std::move(band));
    RebuildLegendEntries();
    return BAND_IDX;
}

auto ChartWindRose::SetBandVisible(std::size_t band_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    if (band_idx >= m_bands.size()) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_bands.at(band_idx).m_visible = visible;
    if (band_idx < m_legend_entries.size()) {
        m_legend_entries.at(band_idx).m_visible = visible;
    }
    return {};
}

void ChartWindRose::ClearBands() noexcept {
    m_bands.clear();
    m_legend_entries.clear();
}

void ChartWindRose::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_bands.size());
    for (std::size_t idx = 0U; idx < m_bands.size(); ++idx) {
        const WindRoseBandSpec &band = m_bands.at(idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = band.m_name.empty() ? std::format("Band {}", idx + 1U) : band.m_name,
            .m_color = resolve_band_color(band, THEME, idx),
            .m_visible = band.m_visible,
        });
    }
}

auto ChartWindRose::ComputePrimaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    if (m_bands.empty()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    bool any_visible = false;
    double max_stack = 0.0;
    for (std::size_t sec = 0U; sec < m_options.m_sector_count; ++sec) {
        double stack_total = 0.0;
        for (const WindRoseBandSpec &band : m_bands) {
            if (!band.m_visible) {
                continue;
            }
            any_visible = true;
            stack_total += band.m_sector_values.at(sec);
        }
        max_stack = std::max(max_stack, stack_total);
    }
    if (!any_visible) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    const double MAX_RAD = (m_options.m_max_radius_override.has_value() &&
                            std::isfinite(*m_options.m_max_radius_override) &&
                            (*m_options.m_max_radius_override > 0.0))
                               ? *m_options.m_max_radius_override
                               : std::max(max_stack, 1.0);
    return geometry::DataBounds::Create(-MAX_RAD, MAX_RAD, -MAX_RAD, MAX_RAD)
        .transform_error([](geometry::GeometryError) { return ChartError::GEOMETRY_FAILURE; });
}

auto ChartWindRose::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_bands.empty()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();

    // Paint clean canvas backdrop over Cartesian axis lines for radial layout
    const render::FillStyle CANVAS_FILL{
        .m_color = ctx.m_theme.m_background_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle NO_STROKE{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_width = 0.0,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushRect(PLOT_RECT, CANVAS_FILL, NO_STROKE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    const double CENTER_X = PLOT_RECT.m_left + (PLOT_RECT.m_width * 0.5);
    const double CENTER_Y = PLOT_RECT.m_top + (PLOT_RECT.m_height * 0.5);
    const double LABEL_PAD = m_options.m_show_compass_labels ? 28.0 : 12.0;
    const double OUTER_R =
        std::max(24.0, (std::min(PLOT_RECT.m_width, PLOT_RECT.m_height) * 0.5) - LABEL_PAD);
    const double CALM_R = OUTER_R * m_options.m_calm_radius_ratio;
    const double USABLE_R = std::max(1.0, OUTER_R - CALM_R);

    // Compute per-sector stacked totals to find peak radius
    std::vector<double> sector_totals(m_options.m_sector_count, 0.0);
    double max_stack = 0.0;
    bool any_visible = false;
    for (std::size_t sec = 0U; sec < m_options.m_sector_count; ++sec) {
        double total = 0.0;
        for (const WindRoseBandSpec &band : m_bands) {
            if (!band.m_visible) {
                continue;
            }
            any_visible = true;
            total += band.m_sector_values.at(sec);
        }
        sector_totals.at(sec) = total;
        max_stack = std::max(max_stack, total);
    }
    if (!any_visible) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    const double MAX_VALUE = (m_options.m_max_radius_override.has_value() &&
                              std::isfinite(*m_options.m_max_radius_override) &&
                              (*m_options.m_max_radius_override > 0.0))
                                 ? *m_options.m_max_radius_override
                                 : std::max(max_stack, 1e-6);

    const geometry::ScreenPoint CENTER_PT{.m_x_coord = CENTER_X, .m_y_coord = CENTER_Y};
    const render::FillStyle NO_FILL{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_mode = render::FillMode::NONE,
    };
    const render::StrokeStyle GRID_STROKE{
        .m_color = ctx.m_theme.m_major_grid_stroke.m_color,
        .m_width = 1.0,
        .m_dash = render::LineDashStyle::DASHED,
    };
    const render::StrokeStyle OUTER_STROKE{
        .m_color = ctx.m_theme.m_axis_stroke.m_color,
        .m_width = 1.2,
        .m_dash = render::LineDashStyle::SOLID,
    };

    // 1. Concentric frequency rings
    if (GetConfig().m_show_grid) {
        for (std::size_t ring = 1U; ring <= m_options.m_ring_count; ++ring) {
            const double FRAC =
                static_cast<double>(ring) / static_cast<double>(m_options.m_ring_count);
            const double RING_R = CALM_R + (USABLE_R * FRAC);
            const render::StrokeStyle &ring_stroke =
                (ring == m_options.m_ring_count) ? OUTER_STROKE : GRID_STROKE;
            if (!frame.PushCircle(CENTER_PT, RING_R, NO_FILL, ring_stroke)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
        if (CALM_R > 1.5) {
            if (!frame.PushCircle(CENTER_PT, CALM_R, NO_FILL, GRID_STROKE)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    // 2. Radial compass spokes & direction labels
    const double SECTOR_STEP_DEG = 360.0 / static_cast<double>(m_options.m_sector_count);
    const std::size_t SPOKE_COUNT = std::min<std::size_t>(m_options.m_sector_count, 16U);
    for (std::size_t idx = 0U; idx < SPOKE_COUNT; ++idx) {
        const double ANGLE_DEG = m_options.m_start_angle_deg + (360.0 * static_cast<double>(idx) /
                                                                static_cast<double>(SPOKE_COUNT));
        const double ANGLE_RAD = ANGLE_DEG * DEG_TO_RAD;
        const double COS_A = std::cos(ANGLE_RAD);
        const double SIN_A = std::sin(ANGLE_RAD);

        if (GetConfig().m_show_grid) {
            const geometry::ScreenSegment SPOKE{
                .m_start = {.m_x_coord = CENTER_X + (CALM_R * COS_A),
                            .m_y_coord = CENTER_Y + (CALM_R * SIN_A)},
                .m_end = {.m_x_coord = CENTER_X + (OUTER_R * COS_A),
                          .m_y_coord = CENTER_Y + (OUTER_R * SIN_A)},
            };
            if (!frame.PushLine(SPOKE, GRID_STROKE)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }

        if (m_options.m_show_compass_labels) {
            const double LABEL_R = OUTER_R + 14.0;
            const std::string LABEL =
                resolve_sector_label(idx, SPOKE_COUNT, m_options.m_sector_labels);
            if (!frame.PushText(
                    geometry::ScreenPoint{
                        .m_x_coord = CENTER_X + (LABEL_R * COS_A),
                        .m_y_coord = CENTER_Y + (LABEL_R * SIN_A),
                    },
                    LABEL,
                    ctx.m_theme.m_axis_label_font_pt,
                    ctx.m_theme.m_axis_label_color,
                    render::TextAlign::CENTER,
                    render::TextBaseline::MIDDLE)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    // 3. Stacked directional petals
    const double GAP_DEG = std::clamp(m_options.m_sector_gap_deg, 0.0, SECTOR_STEP_DEG * 0.45);
    const double PETAL_SWEEP_RAD = (SECTOR_STEP_DEG - GAP_DEG) * DEG_TO_RAD;
    const render::StrokeStyle PETAL_STROKE{
        .m_color = ctx.m_theme.m_plot_background_color,
        .m_width = 0.9,
        .m_dash = render::LineDashStyle::SOLID,
    };

    for (std::size_t sec = 0U; sec < m_options.m_sector_count; ++sec) {
        const double CENTER_ANGLE_RAD =
            (m_options.m_start_angle_deg + (static_cast<double>(sec) * SECTOR_STEP_DEG)) *
            DEG_TO_RAD;
        const double START_RAD = CENTER_ANGLE_RAD - (PETAL_SWEEP_RAD * 0.5);

        double cumulative_val = 0.0;
        for (std::size_t band_idx = 0U; band_idx < m_bands.size(); ++band_idx) {
            const WindRoseBandSpec &band = m_bands.at(band_idx);
            if (!band.m_visible) {
                continue;
            }
            const double VAL = band.m_sector_values.at(sec);
            if (VAL <= 0.0) {
                continue;
            }
            const double INNER_R =
                CALM_R + (USABLE_R * std::clamp(cumulative_val / MAX_VALUE, 0.0, 1.0));
            cumulative_val += VAL;
            const double NEXT_OUTER_R =
                CALM_R + (USABLE_R * std::clamp(cumulative_val / MAX_VALUE, 0.0, 1.0));
            if (NEXT_OUTER_R <= INNER_R + 0.25) {
                continue;
            }
            const render::ColorRgba BAND_COLOR = resolve_band_color(band, ctx.m_theme, band_idx);
            const render::FillStyle PETAL_FILL{
                .m_color = render::ColorRgba::Rgba(
                    BAND_COLOR.m_red, BAND_COLOR.m_green, BAND_COLOR.m_blue, 228U),
                .m_mode = render::FillMode::SOLID,
            };
            const render::DrawArcSectorCmd PETAL_CMD{
                .m_center = CENTER_PT,
                .m_inner_radius = INNER_R,
                .m_outer_radius = NEXT_OUTER_R,
                .m_start_angle_rad = START_RAD,
                .m_sweep_angle_rad = PETAL_SWEEP_RAD,
                .m_fill = PETAL_FILL,
                .m_stroke = PETAL_STROKE,
            };
            if (!frame.PushArcSector(PETAL_CMD)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    // 4. Ring value labels along the NNE radial line (clean & legible over petals)
    if (m_options.m_show_ring_labels) {
        const double RING_LABEL_ANGLE = (m_options.m_start_angle_deg + 22.5) * DEG_TO_RAD;
        const double COS_L = std::cos(RING_LABEL_ANGLE);
        const double SIN_L = std::sin(RING_LABEL_ANGLE);
        for (std::size_t ring = 1U; ring <= m_options.m_ring_count; ++ring) {
            const double FRAC =
                static_cast<double>(ring) / static_cast<double>(m_options.m_ring_count);
            const double RING_R = CALM_R + (USABLE_R * FRAC);
            const double RING_VAL = MAX_VALUE * FRAC;
            const std::string LABEL = std::format("{:.1f}", RING_VAL);
            if (!frame.PushText(
                    geometry::ScreenPoint{
                        .m_x_coord = CENTER_X + (RING_R * COS_L),
                        .m_y_coord = CENTER_Y + (RING_R * SIN_L),
                    },
                    LABEL,
                    std::max(7.5, ctx.m_theme.m_axis_label_font_pt - 1.0),
                    ctx.m_theme.m_axis_label_color,
                    render::TextAlign::LEFT,
                    render::TextBaseline::MIDDLE)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    static_cast<void>(TWO_PI);
    return {};
}

}  // namespace chartplus::kernel
