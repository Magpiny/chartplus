// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/theme.cpp
// Purpose:     Implementation of ChartTheme presets, scaling & Golden-Angle colors
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace chartplus::kernel {

namespace {

[[nodiscard]] std::uint8_t scale_channel(std::uint8_t channel, double factor) noexcept {
    const double SCALED = std::clamp(static_cast<double>(channel) * factor, 0.0, 255.0);
    return static_cast<std::uint8_t>(std::lround(SCALED));
}

[[nodiscard]] std::uint8_t unit_to_byte(double normalized) noexcept {
    const double CLAMPED = std::clamp(normalized * 255.0, 0.0, 255.0);
    return static_cast<std::uint8_t>(std::lround(CLAMPED));
}

[[nodiscard]] render::ColorRgba hsl_to_rgb(double hue_deg,
                                           double saturation,
                                           double lightness) noexcept {
    const double WRAPPED_HUE = std::fmod(std::fmod(hue_deg, 360.0) + 360.0, 360.0);
    const double CLAMPED_SAT = std::clamp(saturation, 0.0, 1.0);
    const double CLAMPED_LIGHT = std::clamp(lightness, 0.0, 1.0);

    const double CHROMA = (1.0 - std::abs((2.0 * CLAMPED_LIGHT) - 1.0)) * CLAMPED_SAT;
    const double HUE_SECTOR = WRAPPED_HUE / 60.0;
    const double SECOND_COMP = CHROMA * (1.0 - std::abs(std::fmod(HUE_SECTOR, 2.0) - 1.0));
    const double MATCH_OFFSET = CLAMPED_LIGHT - (CHROMA * 0.5);

    double red_unit = 0.0;
    double green_unit = 0.0;
    double blue_unit = 0.0;

    if (HUE_SECTOR < 1.0) {
        red_unit = CHROMA;
        green_unit = SECOND_COMP;
    } else if (HUE_SECTOR < 2.0) {
        red_unit = SECOND_COMP;
        green_unit = CHROMA;
    } else if (HUE_SECTOR < 3.0) {
        green_unit = CHROMA;
        blue_unit = SECOND_COMP;
    } else if (HUE_SECTOR < 4.0) {
        green_unit = SECOND_COMP;
        blue_unit = CHROMA;
    } else if (HUE_SECTOR < 5.0) {
        red_unit = SECOND_COMP;
        blue_unit = CHROMA;
    } else {
        red_unit = CHROMA;
        blue_unit = SECOND_COMP;
    }

    return render::ColorRgba::Rgb(unit_to_byte(red_unit + MATCH_OFFSET),
                                  unit_to_byte(green_unit + MATCH_OFFSET),
                                  unit_to_byte(blue_unit + MATCH_OFFSET));
}

[[nodiscard]] ChartTheme build_midnight_pro() noexcept {
    using render::ColorRgba;
    using render::LineDashStyle;
    using render::StrokeStyle;

    return ChartTheme{
        .m_is_dark_surface = true,
        .m_background_color = ColorRgba::Rgb(13U, 17U, 23U),
        .m_plot_background_color = ColorRgba::Rgb(20U, 26U, 36U),
        .m_plot_border_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgb(48U, 58U, 75U),
                .m_width = 1.0,
                .m_dash = LineDashStyle::SOLID,
            },
        .m_axis_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgb(100U, 116U, 139U),
                .m_width = 1.2,
                .m_dash = LineDashStyle::SOLID,
            },
        .m_major_grid_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgba(148U, 163U, 184U, 38U),
                .m_width = 1.0,
                .m_dash = LineDashStyle::DASHED,
            },
        .m_minor_grid_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgba(148U, 163U, 184U, 18U),
                .m_width = 0.75,
                .m_dash = LineDashStyle::DOTTED,
            },
        .m_title_color = ColorRgba::Rgb(241U, 245U, 249U),
        .m_subtitle_color = ColorRgba::Rgb(148U, 163U, 184U),
        .m_axis_label_color = ColorRgba::Rgb(176U, 190U, 209U),
        .m_axis_title_color = ColorRgba::Rgb(203U, 213U, 225U),
        .m_legend_text_color = ColorRgba::Rgb(226U, 232U, 240U),
        .m_tooltip_bg_color = ColorRgba::Rgba(15U, 23U, 42U, 235U),
        .m_tooltip_border_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgb(56U, 189U, 248U),
                .m_width = 1.0,
                .m_dash = LineDashStyle::SOLID,
            },
        .m_title_font_pt = 14.0,
        .m_subtitle_font_pt = 10.5,
        .m_axis_title_font_pt = 10.5,
        .m_axis_label_font_pt = 9.5,
        .m_legend_font_pt = 9.5,
        .m_series_line_width = 2.0,
        .m_marker_radius = 3.5,
        .m_area_fill_alpha = 56U,
        .m_bullish_color = ColorRgba::Rgb(16U, 185U, 129U),
        .m_bearish_color = ColorRgba::Rgb(244U, 63U, 94U),
        .m_series_palette =
            {
                ColorRgba::Rgb(56U, 189U, 248U),   // Luminous Sky Cyan
                ColorRgba::Rgb(52U, 211U, 153U),   // Emerald Mint
                ColorRgba::Rgb(251U, 191U, 36U),   // Warm Amber
                ColorRgba::Rgb(167U, 139U, 250U),  // Soft Violet
                ColorRgba::Rgb(251U, 113U, 133U),  // Coral Rose
                ColorRgba::Rgb(45U, 212U, 191U),   // Teal
                ColorRgba::Rgb(249U, 115U, 22U),   // Tangerine
                ColorRgba::Rgb(96U, 165U, 250U),   // Cobalt Blue
            },
    };
}

[[nodiscard]] ChartTheme build_clinical_light() noexcept {
    using render::ColorRgba;
    using render::LineDashStyle;
    using render::StrokeStyle;

    return ChartTheme{
        .m_is_dark_surface = false,
        .m_background_color = ColorRgba::Rgb(255U, 255U, 255U),
        .m_plot_background_color = ColorRgba::Rgb(248U, 250U, 252U),
        .m_plot_border_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgb(203U, 213U, 225U),
                .m_width = 1.0,
                .m_dash = LineDashStyle::SOLID,
            },
        .m_axis_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgb(71U, 85U, 105U),
                .m_width = 1.2,
                .m_dash = LineDashStyle::SOLID,
            },
        .m_major_grid_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgba(148U, 163U, 184U, 72U),
                .m_width = 1.0,
                .m_dash = LineDashStyle::DASHED,
            },
        .m_minor_grid_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgba(203U, 213U, 225U, 56U),
                .m_width = 0.75,
                .m_dash = LineDashStyle::DOTTED,
            },
        .m_title_color = ColorRgba::Rgb(15U, 23U, 42U),
        .m_subtitle_color = ColorRgba::Rgb(100U, 116U, 139U),
        .m_axis_label_color = ColorRgba::Rgb(51U, 65U, 85U),
        .m_axis_title_color = ColorRgba::Rgb(30U, 41U, 59U),
        .m_legend_text_color = ColorRgba::Rgb(30U, 41U, 59U),
        .m_tooltip_bg_color = ColorRgba::Rgba(255U, 255U, 255U, 242U),
        .m_tooltip_border_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgb(148U, 163U, 184U),
                .m_width = 1.0,
                .m_dash = LineDashStyle::SOLID,
            },
        .m_title_font_pt = 14.0,
        .m_subtitle_font_pt = 10.5,
        .m_axis_title_font_pt = 10.5,
        .m_axis_label_font_pt = 9.5,
        .m_legend_font_pt = 9.5,
        .m_series_line_width = 2.0,
        .m_marker_radius = 3.5,
        .m_area_fill_alpha = 44U,
        .m_bullish_color = ColorRgba::Rgb(5U, 150U, 105U),
        .m_bearish_color = ColorRgba::Rgb(225U, 29U, 72U),
        .m_series_palette =
            {
                ColorRgba::Rgb(2U, 132U, 199U),   // Deep Clinical Blue
                ColorRgba::Rgb(5U, 150U, 105U),   // Medical Emerald
                ColorRgba::Rgb(217U, 119U, 6U),   // Rich Ochre
                ColorRgba::Rgb(124U, 58U, 237U),  // Royal Indigo
                ColorRgba::Rgb(225U, 29U, 72U),   // Crimson
                ColorRgba::Rgb(13U, 148U, 136U),  // Deep Teal
                ColorRgba::Rgb(234U, 88U, 12U),   // Burnt Orange
                ColorRgba::Rgb(37U, 99U, 235U),   // Sapphire
            },
    };
}

[[nodiscard]] ChartTheme build_nordic_slate() noexcept {
    using render::ColorRgba;
    using render::LineDashStyle;
    using render::StrokeStyle;

    return ChartTheme{
        .m_is_dark_surface = true,
        .m_background_color = ColorRgba::Rgb(36U, 41U, 51U),
        .m_plot_background_color = ColorRgba::Rgb(46U, 52U, 64U),
        .m_plot_border_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgb(67U, 76U, 94U),
                .m_width = 1.0,
                .m_dash = LineDashStyle::SOLID,
            },
        .m_axis_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgb(129U, 161U, 193U),
                .m_width = 1.2,
                .m_dash = LineDashStyle::SOLID,
            },
        .m_major_grid_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgba(216U, 222U, 233U, 34U),
                .m_width = 1.0,
                .m_dash = LineDashStyle::DASHED,
            },
        .m_minor_grid_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgba(216U, 222U, 233U, 16U),
                .m_width = 0.75,
                .m_dash = LineDashStyle::DOTTED,
            },
        .m_title_color = ColorRgba::Rgb(236U, 239U, 244U),
        .m_subtitle_color = ColorRgba::Rgb(216U, 222U, 233U),
        .m_axis_label_color = ColorRgba::Rgb(216U, 222U, 233U),
        .m_axis_title_color = ColorRgba::Rgb(229U, 233U, 240U),
        .m_legend_text_color = ColorRgba::Rgb(236U, 239U, 244U),
        .m_tooltip_bg_color = ColorRgba::Rgba(46U, 52U, 64U, 240U),
        .m_tooltip_border_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgb(136U, 192U, 208U),
                .m_width = 1.0,
                .m_dash = LineDashStyle::SOLID,
            },
        .m_title_font_pt = 14.0,
        .m_subtitle_font_pt = 10.5,
        .m_axis_title_font_pt = 10.5,
        .m_axis_label_font_pt = 9.5,
        .m_legend_font_pt = 9.5,
        .m_series_line_width = 2.0,
        .m_marker_radius = 3.5,
        .m_area_fill_alpha = 54U,
        .m_bullish_color = ColorRgba::Rgb(163U, 190U, 140U),
        .m_bearish_color = ColorRgba::Rgb(191U, 97U, 106U),
        .m_series_palette =
            {
                ColorRgba::Rgb(136U, 192U, 208U),  // Frost Cyan
                ColorRgba::Rgb(163U, 190U, 140U),  // Aurora Green
                ColorRgba::Rgb(235U, 203U, 139U),  // Aurora Yellow
                ColorRgba::Rgb(180U, 142U, 173U),  // Aurora Purple
                ColorRgba::Rgb(191U, 97U, 106U),   // Aurora Red
                ColorRgba::Rgb(143U, 188U, 187U),  // Frost Teal
                ColorRgba::Rgb(208U, 135U, 112U),  // Aurora Orange
                ColorRgba::Rgb(129U, 161U, 193U),  // Frost Blue
            },
    };
}

[[nodiscard]] ChartTheme build_terminal_amber() noexcept {
    using render::ColorRgba;
    using render::LineDashStyle;
    using render::StrokeStyle;

    return ChartTheme{
        .m_is_dark_surface = true,
        .m_background_color = ColorRgba::Rgb(10U, 10U, 12U),
        .m_plot_background_color = ColorRgba::Rgb(18U, 18U, 22U),
        .m_plot_border_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgb(68U, 56U, 34U),
                .m_width = 1.0,
                .m_dash = LineDashStyle::SOLID,
            },
        .m_axis_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgb(161U, 124U, 58U),
                .m_width = 1.2,
                .m_dash = LineDashStyle::SOLID,
            },
        .m_major_grid_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgba(245U, 158U, 11U, 36U),
                .m_width = 1.0,
                .m_dash = LineDashStyle::DASHED,
            },
        .m_minor_grid_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgba(245U, 158U, 11U, 16U),
                .m_width = 0.75,
                .m_dash = LineDashStyle::DOTTED,
            },
        .m_title_color = ColorRgba::Rgb(253U, 230U, 138U),
        .m_subtitle_color = ColorRgba::Rgb(217U, 167U, 74U),
        .m_axis_label_color = ColorRgba::Rgb(245U, 198U, 102U),
        .m_axis_title_color = ColorRgba::Rgb(252U, 211U, 77U),
        .m_legend_text_color = ColorRgba::Rgb(254U, 243U, 199U),
        .m_tooltip_bg_color = ColorRgba::Rgba(18U, 16U, 12U, 240U),
        .m_tooltip_border_stroke =
            StrokeStyle{
                .m_color = ColorRgba::Rgb(245U, 158U, 11U),
                .m_width = 1.0,
                .m_dash = LineDashStyle::SOLID,
            },
        .m_title_font_pt = 14.0,
        .m_subtitle_font_pt = 10.5,
        .m_axis_title_font_pt = 10.5,
        .m_axis_label_font_pt = 9.5,
        .m_legend_font_pt = 9.5,
        .m_series_line_width = 2.0,
        .m_marker_radius = 3.5,
        .m_area_fill_alpha = 52U,
        .m_bullish_color = ColorRgba::Rgb(74U, 222U, 128U),
        .m_bearish_color = ColorRgba::Rgb(248U, 113U, 113U),
        .m_series_palette =
            {
                ColorRgba::Rgb(245U, 158U, 11U),   // Phosphor Amber
                ColorRgba::Rgb(74U, 222U, 128U),   // Phosphor Green
                ColorRgba::Rgb(56U, 189U, 248U),   // Ice Cyan
                ColorRgba::Rgb(248U, 113U, 113U),  // Signal Red
                ColorRgba::Rgb(250U, 204U, 21U),   // Gold
                ColorRgba::Rgb(192U, 132U, 252U),  // Ultraviolet
                ColorRgba::Rgb(251U, 146U, 60U),   // Blaze Orange
                ColorRgba::Rgb(45U, 212U, 191U),   // Aqua
            },
    };
}

}  // namespace

ChartTheme ChartTheme::FromPreset(ThemePreset preset) noexcept {
    switch (preset) {
        case ThemePreset::MIDNIGHT_PRO:
            return build_midnight_pro();
        case ThemePreset::CLINICAL_LIGHT:
            return build_clinical_light();
        case ThemePreset::NORDIC_SLATE:
            return build_nordic_slate();
        case ThemePreset::TERMINAL_AMBER:
            return build_terminal_amber();
    }
    return build_midnight_pro();
}

ChartTheme ChartTheme::ScaledForViewport(double viewport_width_px,
                                         double viewport_height_px) const noexcept {
    constexpr double BASELINE_AREA_PX = 960.0 * 600.0;
    constexpr double MIN_VIEWPORT_WIDTH = 240.0;
    constexpr double MIN_VIEWPORT_HEIGHT = 180.0;

    const double SAFE_WIDTH = std::max(viewport_width_px, MIN_VIEWPORT_WIDTH);
    const double SAFE_HEIGHT = std::max(viewport_height_px, MIN_VIEWPORT_HEIGHT);
    const double VIEWPORT_RATIO = std::sqrt((SAFE_WIDTH * SAFE_HEIGHT) / BASELINE_AREA_PX);

    const double FONT_SCALE = std::clamp(VIEWPORT_RATIO, 0.84, 1.42);
    const double GEOM_SCALE = std::clamp(VIEWPORT_RATIO, 0.88, 1.30);

    ChartTheme scaled = *this;
    scaled.m_title_font_pt = std::max(10.5, m_title_font_pt * FONT_SCALE);
    scaled.m_subtitle_font_pt = std::max(8.5, m_subtitle_font_pt * FONT_SCALE);
    scaled.m_axis_title_font_pt = std::max(8.5, m_axis_title_font_pt * FONT_SCALE);
    scaled.m_axis_label_font_pt = std::max(8.0, m_axis_label_font_pt * FONT_SCALE);
    scaled.m_legend_font_pt = std::max(8.0, m_legend_font_pt * FONT_SCALE);
    scaled.m_marker_radius = std::max(2.5, m_marker_radius * GEOM_SCALE);
    scaled.m_series_line_width = std::max(1.4, m_series_line_width * GEOM_SCALE);
    return scaled;
}

render::ColorRgba ChartTheme::GenerateGoldenAngleColor(std::size_t series_idx,
                                                       bool is_dark_surface) noexcept {
    constexpr double GOLDEN_ANGLE_DEG = 137.50776405003785;
    constexpr double INITIAL_OFFSET_DEG = 24.0;
    constexpr std::array<double, 3> DARK_LIGHTNESS_BANDS{
        0.64,
        0.74,
        0.56,
    };
    constexpr std::array<double, 3> DARK_SATURATION_BANDS{
        0.82,
        0.72,
        0.88,
    };
    constexpr std::array<double, 3> LIGHT_LIGHTNESS_BANDS{
        0.42,
        0.34,
        0.48,
    };
    constexpr std::array<double, 3> LIGHT_SATURATION_BANDS{
        0.84,
        0.76,
        0.90,
    };

    const double HUE_DEG =
        INITIAL_OFFSET_DEG + (static_cast<double>(series_idx) * GOLDEN_ANGLE_DEG);
    const std::size_t BAND_IDX = (series_idx / 12U) % 3U;

    const double SATURATION =
        is_dark_surface ? DARK_SATURATION_BANDS.at(BAND_IDX) : LIGHT_SATURATION_BANDS.at(BAND_IDX);
    const double LIGHTNESS =
        is_dark_surface ? DARK_LIGHTNESS_BANDS.at(BAND_IDX) : LIGHT_LIGHTNESS_BANDS.at(BAND_IDX);

    return hsl_to_rgb(HUE_DEG, SATURATION, LIGHTNESS);
}

render::ColorRgba ChartTheme::AdjustBrightness(render::ColorRgba color, double factor) noexcept {
    return render::ColorRgba::Rgba(scale_channel(color.m_red, factor),
                                   scale_channel(color.m_green, factor),
                                   scale_channel(color.m_blue, factor),
                                   color.m_alpha);
}

}  // namespace chartplus::kernel
