// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/material3_tokens.hpp
// Purpose:     Material 3 tonal palette and chart styling helpers for showcase
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-25
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/render/draw_commands.hpp"
#include <wx/colour.h>

#include <array>
#include <cstddef>

namespace chartplus::showcase {

/// @brief Material 3 tonal color tokens for dark and light showcase surfaces.
/// @details Provides accessible, perceptually balanced Material 3 primary,
///          secondary, tertiary, and surface container colors harmonized with
///          Chartplus ThemePreset modes.
struct Material3Tokens {
    static constexpr std::size_t ACCENT_SLOT_COUNT = 6U;

    // Material 3 Dark Tonal Accents
    static constexpr render::ColorRgba DARK_PRIMARY = render::ColorRgba::Rgb(208, 188, 255);
    static constexpr render::ColorRgba DARK_SECONDARY = render::ColorRgba::Rgb(79, 216, 235);
    static constexpr render::ColorRgba DARK_TERTIARY = render::ColorRgba::Rgb(255, 180, 171);
    static constexpr render::ColorRgba DARK_AMBER = render::ColorRgba::Rgb(245, 191, 72);
    static constexpr render::ColorRgba DARK_EMERALD = render::ColorRgba::Rgb(129, 217, 151);
    static constexpr render::ColorRgba DARK_SKY = render::ColorRgba::Rgb(168, 199, 250);

    // Material 3 Light Tonal Accents
    static constexpr render::ColorRgba LIGHT_PRIMARY = render::ColorRgba::Rgb(103, 80, 164);
    static constexpr render::ColorRgba LIGHT_SECONDARY = render::ColorRgba::Rgb(0, 106, 106);
    static constexpr render::ColorRgba LIGHT_TERTIARY = render::ColorRgba::Rgb(179, 38, 30);
    static constexpr render::ColorRgba LIGHT_AMBER = render::ColorRgba::Rgb(125, 87, 0);
    static constexpr render::ColorRgba LIGHT_EMERALD = render::ColorRgba::Rgb(27, 109, 58);
    static constexpr render::ColorRgba LIGHT_SKY = render::ColorRgba::Rgb(11, 87, 208);

    /// @brief Returns the Material 3 tonal accent color for a series slot.
    /// @param preset Active chart theme preset.
    /// @param slot_idx Zero-based series slot index (wrapped modulo 6).
    /// @return Harmonized RGBA color for the active light or dark tone.
    [[nodiscard]] static constexpr render::ColorRgba AccentColor(kernel::ThemePreset preset,
                                                                 std::size_t slot_idx) noexcept {
        constexpr std::array<render::ColorRgba, ACCENT_SLOT_COUNT> DARK_SLOTS{
            DARK_PRIMARY,
            DARK_SECONDARY,
            DARK_TERTIARY,
            DARK_AMBER,
            DARK_EMERALD,
            DARK_SKY,
        };
        constexpr std::array<render::ColorRgba, ACCENT_SLOT_COUNT> LIGHT_SLOTS{
            LIGHT_PRIMARY,
            LIGHT_SECONDARY,
            LIGHT_TERTIARY,
            LIGHT_AMBER,
            LIGHT_EMERALD,
            LIGHT_SKY,
        };
        const std::size_t SAFE_IDX = slot_idx % ACCENT_SLOT_COUNT;
        if (preset == kernel::ThemePreset::CLINICAL_LIGHT) {
            return LIGHT_SLOTS.at(SAFE_IDX);
        }
        return DARK_SLOTS.at(SAFE_IDX);
    }

    /// @brief Returns Material 3 surface container background color for wxWidgets chrome.
    /// @param preset Active chart theme preset.
    /// @return wxColour matching the tonal container elevation.
    [[nodiscard]] static wxColour ContainerBackground(kernel::ThemePreset preset) noexcept {
        if (preset == kernel::ThemePreset::CLINICAL_LIGHT) {
            return wxColour{243, 244, 249};
        }
        return wxColour{20, 22, 31};
    }

    /// @brief Returns Material 3 primary foreground text color for wxWidgets chrome.
    /// @param preset Active chart theme preset.
    /// @return High-contrast wxColour for toolbar titles and status text.
    [[nodiscard]] static wxColour OnSurfaceText(kernel::ThemePreset preset) noexcept {
        if (preset == kernel::ThemePreset::CLINICAL_LIGHT) {
            return wxColour{27, 27, 31};
        }
        return wxColour{228, 226, 234};
    }
};

}  // namespace chartplus::showcase
