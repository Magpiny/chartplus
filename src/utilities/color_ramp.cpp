// /////////////////////////////////////////////////////////////////////////////
// Name:        src/utilities/color_ramp.cpp
// Purpose:     Implementation of perceptual multi-stop color ramps and contrast
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/color_ramp.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace chartplus::utilities {

namespace {

constexpr std::size_t RAMP_STOP_COUNT = 5U;
using ColorStopArray = std::array<RgbaColor, RAMP_STOP_COUNT>;

[[nodiscard]] constexpr RgbaColor make_rgb(std::uint8_t red,
                                           std::uint8_t green,
                                           std::uint8_t blue) noexcept {
    return RgbaColor{
        .m_red = red,
        .m_green = green,
        .m_blue = blue,
        .m_alpha = 255U,
    };
}

[[nodiscard]] std::uint8_t lerp_channel(std::uint8_t start_val,
                                        std::uint8_t end_val,
                                        double ratio) noexcept {
    const double BLENDED =
        static_cast<double>(start_val) +
        (ratio * (static_cast<double>(end_val) - static_cast<double>(start_val)));
    return static_cast<std::uint8_t>(std::clamp(std::lround(BLENDED), 0L, 255L));
}

[[nodiscard]] constexpr ColorStopArray select_ramp_stops(ColorRampPreset preset) noexcept {
    switch (preset) {
        case ColorRampPreset::VIRIDIS:
            return ColorStopArray{
                make_rgb(68U, 1U, 84U),
                make_rgb(59U, 82U, 139U),
                make_rgb(33U, 145U, 140U),
                make_rgb(94U, 201U, 98U),
                make_rgb(253U, 231U, 37U),
            };
        case ColorRampPreset::PLASMA:
            return ColorStopArray{
                make_rgb(13U, 8U, 135U),
                make_rgb(126U, 3U, 168U),
                make_rgb(204U, 71U, 120U),
                make_rgb(248U, 149U, 64U),
                make_rgb(240U, 249U, 33U),
            };
        case ColorRampPreset::THERMAL:
            return ColorStopArray{
                make_rgb(16U, 16U, 24U),
                make_rgb(128U, 18U, 36U),
                make_rgb(220U, 78U, 24U),
                make_rgb(250U, 186U, 38U),
                make_rgb(255U, 252U, 224U),
            };
        case ColorRampPreset::DIVERGING_COOL_WARM:
            return ColorStopArray{
                make_rgb(44U, 105U, 176U),
                make_rgb(146U, 187U, 226U),
                make_rgb(244U, 244U, 242U),
                make_rgb(235U, 142U, 118U),
                make_rgb(180U, 34U, 46U),
            };
        case ColorRampPreset::CIVIDIS:
            return ColorStopArray{
                make_rgb(0U, 32U, 77U),
                make_rgb(65U, 77U, 107U),
                make_rgb(124U, 123U, 120U),
                make_rgb(188U, 175U, 111U),
                make_rgb(253U, 234U, 69U),
            };
        case ColorRampPreset::OCEAN_TEAL:
            return ColorStopArray{
                make_rgb(12U, 28U, 58U),
                make_rgb(18U, 78U, 120U),
                make_rgb(20U, 136U, 160U),
                make_rgb(72U, 196U, 188U),
                make_rgb(198U, 246U, 235U),
            };
    }
    return select_ramp_stops(ColorRampPreset::VIRIDIS);
}

}  // namespace

RgbaColor lerp_rgba(RgbaColor start_color, RgbaColor end_color, double ratio) noexcept {
    const double CLAMPED_RATIO = std::isfinite(ratio) ? std::clamp(ratio, 0.0, 1.0) : 0.0;
    return RgbaColor{
        .m_red = lerp_channel(start_color.m_red, end_color.m_red, CLAMPED_RATIO),
        .m_green = lerp_channel(start_color.m_green, end_color.m_green, CLAMPED_RATIO),
        .m_blue = lerp_channel(start_color.m_blue, end_color.m_blue, CLAMPED_RATIO),
        .m_alpha = lerp_channel(start_color.m_alpha, end_color.m_alpha, CLAMPED_RATIO),
    };
}

RgbaColor sample_color_ramp(ColorRampPreset preset, double normalized_t) noexcept {
    const double CLAMPED_T = std::isfinite(normalized_t) ? std::clamp(normalized_t, 0.0, 1.0) : 0.0;
    const ColorStopArray STOPS = select_ramp_stops(preset);
    constexpr auto MAX_SEGMENT = static_cast<double>(RAMP_STOP_COUNT - 1U);
    const double SCALED = CLAMPED_T * MAX_SEGMENT;
    const std::size_t LOWER_IDX =
        std::min(static_cast<std::size_t>(std::floor(SCALED)), RAMP_STOP_COUNT - 2U);
    const double LOCAL_T = SCALED - static_cast<double>(LOWER_IDX);
    return lerp_rgba(STOPS.at(LOWER_IDX), STOPS.at(LOWER_IDX + 1U), LOCAL_T);
}

double perceived_luminance(RgbaColor color) noexcept {
    return (0.299 * static_cast<double>(color.m_red)) +
           (0.587 * static_cast<double>(color.m_green)) +
           (0.114 * static_cast<double>(color.m_blue));
}

RgbaColor contrasting_text_color(RgbaColor bg_color) noexcept {
    constexpr double LUMINANCE_THRESHOLD = 145.0;
    return (perceived_luminance(bg_color) >= LUMINANCE_THRESHOLD) ? make_rgb(18U, 22U, 30U)
                                                                  : make_rgb(245U, 247U, 250U);
}

}  // namespace chartplus::utilities
