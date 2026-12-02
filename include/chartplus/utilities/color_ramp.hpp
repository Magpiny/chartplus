// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/utilities/color_ramp.hpp
// Purpose:     Perceptually uniform multi-stop color ramps and contrast helpers
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include <cstdint>

namespace chartplus::utilities {

/// @brief Compact, dependency-free 32-bit RGBA color tuple.
struct RgbaColor {
    std::uint8_t m_red = 0U;
    std::uint8_t m_green = 0U;
    std::uint8_t m_blue = 0U;
    std::uint8_t m_alpha = 255U;
};

/// @brief Perceptually uniform and diverging multi-stop color ramp presets.
enum class ColorRampPreset : std::uint8_t {
    VIRIDIS = 0,              ///< Dark violet -> teal -> emerald -> bright yellow.
    PLASMA = 1,               ///< Deep indigo -> magenta -> coral -> gold.
    THERMAL = 2,              ///< Obsidian -> crimson -> amber -> white-hot.
    DIVERGING_COOL_WARM = 3,  ///< Cool sapphire -> neutral ivory -> warm crimson.
    CIVIDIS = 4,              ///< Colorblind-safe navy -> slate -> warm gold.
    OCEAN_TEAL = 5,           ///< Midnight navy -> deep cyan -> seafoam.
};

/// @brief Linearly interpolates two RGBA colors for ratio in [0.0, 1.0].
/// @details O(1) time, zero heap allocations, noexcept.
[[nodiscard]] RgbaColor lerp_rgba(RgbaColor start_color,
                                  RgbaColor end_color,
                                  double ratio) noexcept;

/// @brief Samples a 5-stop perceptual color ramp at normalized_t in [0.0, 1.0].
/// @details Non-finite or out-of-range inputs are safely clamped to [0.0, 1.0].
///          O(1) time, zero heap allocations.
[[nodiscard]] RgbaColor sample_color_ramp(ColorRampPreset preset, double normalized_t) noexcept;

/// @brief Computes ITU-R BT.601 perceived luminance in [0.0, 255.0].
[[nodiscard]] double perceived_luminance(RgbaColor color) noexcept;

/// @brief Selects a high-contrast dark or light foreground color for text over bg_color.
[[nodiscard]] RgbaColor contrasting_text_color(RgbaColor bg_color) noexcept;

}  // namespace chartplus::utilities
