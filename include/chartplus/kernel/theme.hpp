// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/theme.hpp
// Purpose:     Publication-grade visual design tokens and color palettes
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/render/draw_commands.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace chartplus::kernel {

/// @brief Built-in visual themes curated for high-contrast desktop & print clarity.
enum class ThemePreset : std::uint8_t {
    MIDNIGHT_PRO = 0,    ///< Deep slate dark mode with luminous cyan/emerald/amber accents.
    CLINICAL_LIGHT = 1,  ///< Crisp daylight medical/scientific theme with high legibility.
    NORDIC_SLATE = 2,    ///< Cool muted dark-blue analytics theme with soft pastel accents.
    TERMINAL_AMBER = 3,  ///< High-contrast obsidian telemetry theme with phosphor accents.
};

/// @brief Complete set of color, stroke, and typography tokens for a chart frame.
struct ChartTheme {
    static constexpr std::size_t PALETTE_SIZE = 8U;

    bool m_is_dark_surface{
        true,
    };

    render::ColorRgba m_background_color{};
    render::ColorRgba m_plot_background_color{};
    render::StrokeStyle m_plot_border_stroke{};
    render::StrokeStyle m_axis_stroke{};
    render::StrokeStyle m_major_grid_stroke{};
    render::StrokeStyle m_minor_grid_stroke{};

    render::ColorRgba m_title_color{};
    render::ColorRgba m_subtitle_color{};
    render::ColorRgba m_axis_label_color{};
    render::ColorRgba m_axis_title_color{};
    render::ColorRgba m_legend_text_color{};
    render::ColorRgba m_tooltip_bg_color{};
    render::StrokeStyle m_tooltip_border_stroke{};

    double m_title_font_pt{
        14.0,
    };
    double m_subtitle_font_pt{
        10.5,
    };
    double m_axis_title_font_pt{
        10.5,
    };
    double m_axis_label_font_pt{
        9.5,
    };
    double m_legend_font_pt{
        9.5,
    };

    double m_series_line_width{
        2.0,
    };
    double m_marker_radius{
        3.5,
    };
    std::uint8_t m_area_fill_alpha{
        56U,
    };

    // Bullish/bearish semantic colors for OHLC/Candlestick financial charts
    render::ColorRgba m_bullish_color{};
    render::ColorRgba m_bearish_color{};

    // Curated primary 8-slot categorical/telemetry color palette
    std::array<render::ColorRgba, PALETTE_SIZE> m_series_palette{};

    /// @brief Constructs one of the built-in publication-grade chart themes.
    [[nodiscard]] static ChartTheme FromPreset(ThemePreset preset) noexcept;

    /// @brief Returns a copy of this theme with typography and strokes scaled to viewport size.
    [[nodiscard]] ChartTheme ScaledForViewport(double viewport_width_px,
                                               double viewport_height_px) const noexcept;

    /// @brief Generates a perceptually distinct Golden-Angle color for arbitrary series indices.
    [[nodiscard]] static render::ColorRgba GenerateGoldenAngleColor(std::size_t series_idx,
                                                                    bool is_dark_surface) noexcept;

    /// @brief Returns the series color (curated palette for 0..7, Golden-Angle procedural for 8+).
    [[nodiscard]] render::ColorRgba SeriesColor(std::size_t series_idx) const noexcept {
        if (series_idx < PALETTE_SIZE) {
            return m_series_palette.at(series_idx);
        }
        return GenerateGoldenAngleColor(series_idx, m_is_dark_surface);
    }

    /// @brief Returns a translucent area fill derived from the series color.
    [[nodiscard]] render::FillStyle SeriesAreaFill(std::size_t series_idx) const noexcept {
        const render::ColorRgba BASE_COLOR = SeriesColor(series_idx);
        return render::FillStyle{
            .m_color = render::ColorRgba::Rgba(
                BASE_COLOR.m_red, BASE_COLOR.m_green, BASE_COLOR.m_blue, m_area_fill_alpha),
            .m_mode = render::FillMode::SOLID,
        };
    }

    /// @brief Scales RGB brightness by factor (e.g., 1.18 for 3D top face, 0.72 for 3D side).
    [[nodiscard]] static render::ColorRgba AdjustBrightness(render::ColorRgba color,
                                                            double factor) noexcept;
};

}  // namespace chartplus::kernel
