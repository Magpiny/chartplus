// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/axis_scale.cpp
// Purpose:     Implementation of Wilkinson/Heckbert nice-number axis scale
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/axis_scale.hpp"

#include <algorithm>
#include <cmath>
#include <format>

namespace chartplus::kernel {

namespace {

constexpr std::size_t MAX_GENERATED_TICKS = 96U;
constexpr double ZERO_BOUND_EPSILON = 1e-12;
constexpr double TERMINAL_TICK_GAP_RATIO = 0.35;

/// @brief Heckbert nice-number rounding to {1, 2, 5, 10} * 10^exponent.
[[nodiscard]] double compute_nice_step(double raw_range, std::size_t target_ticks) noexcept {
    const std::size_t SAFE_TICKS = std::max<std::size_t>(target_ticks, 2U);
    const double ROUGH_STEP = raw_range / static_cast<double>(SAFE_TICKS - 1U);
    const double EXPONENT = std::floor(std::log10(ROUGH_STEP));
    const double MAGNITUDE = std::pow(10.0, EXPONENT);
    const double FRACTION = ROUGH_STEP / MAGNITUDE;

    double nice_fraction = 10.0;
    if (FRACTION <= 1.5) {
        nice_fraction = 1.0;
    } else if (FRACTION <= 3.0) {
        nice_fraction = 2.0;
    } else if (FRACTION <= 7.0) {
        nice_fraction = 5.0;
    }
    return nice_fraction * MAGNITUDE;
}

[[nodiscard]] int infer_decimal_places(double step_size) noexcept {
    if (step_size <= 0.0 || !std::isfinite(step_size)) {
        return 2;
    }
    const double LOG_STEP = std::log10(step_size);
    if (LOG_STEP >= 0.0) {
        return 0;
    }
    const int PLACES = static_cast<int>(std::ceil(-LOG_STEP - 1e-9));
    return std::clamp(PLACES, 0, 6);
}

[[nodiscard]] auto compute_linear_axis(double raw_min,
                                       double raw_max,
                                       const AxisScaleConfig &config)
    -> std::expected<ComputedAxis, geometry::GeometryError> {
    double effective_min = raw_min;
    double effective_max = raw_max;
    if (config.m_anchor_zero) {
        effective_min = std::min(effective_min, 0.0);
        effective_max = std::max(effective_max, 0.0);
    }

    const double RAW_SPAN = effective_max - effective_min;
    const bool PIN_LOWER_ZERO = (std::abs(effective_min) <= ZERO_BOUND_EPSILON) ||
                                (config.m_anchor_zero && effective_min >= 0.0);
    const bool PIN_UPPER_ZERO = (std::abs(effective_max) <= ZERO_BOUND_EPSILON) ||
                                (config.m_anchor_zero && effective_max <= 0.0);

    const double LOWER_HEADROOM =
        PIN_LOWER_ZERO ? 0.0 : (RAW_SPAN * std::max(0.0, config.m_lower_headroom_ratio));
    const double UPPER_HEADROOM =
        PIN_UPPER_ZERO ? 0.0 : (RAW_SPAN * std::max(0.0, config.m_upper_headroom_ratio));

    const double PADDED_MIN = effective_min - LOWER_HEADROOM;
    const double PADDED_MAX = effective_max + UPPER_HEADROOM;

    const double TICK_STEP =
        compute_nice_step(config.m_snap_bounds_to_ticks ? (PADDED_MAX - PADDED_MIN) : RAW_SPAN,
                          config.m_target_tick_count);
    const double NICE_MIN = std::floor(PADDED_MIN / TICK_STEP) * TICK_STEP;
    const double NICE_MAX = std::ceil(PADDED_MAX / TICK_STEP) * TICK_STEP;

    const double AXIS_MIN = config.m_snap_bounds_to_ticks ? NICE_MIN : effective_min;
    const double AXIS_MAX = config.m_snap_bounds_to_ticks ? NICE_MAX : effective_max;

    ComputedAxis result{
        .m_axis_min = AXIS_MIN,
        .m_axis_max = AXIS_MAX,
        .m_tick_step = TICK_STEP,
        .m_ticks = {},
    };

    const double FIRST_TICK = std::ceil((AXIS_MIN - (TICK_STEP * 1e-9)) / TICK_STEP) * TICK_STEP;
    const double LAST_TICK_LIMIT = AXIS_MAX + (TICK_STEP * 1e-9);

    if (!config.m_snap_bounds_to_ticks &&
        (FIRST_TICK - AXIS_MIN) > (TICK_STEP * TERMINAL_TICK_GAP_RATIO)) {
        result.m_ticks.push_back(AxisTick{
            .m_data_value = AXIS_MIN,
            .m_label = AxisScale::FormatTickValue(AXIS_MIN, TICK_STEP),
            .m_is_major = true,
        });
    }

    for (std::size_t tick_idx = 0U; tick_idx < MAX_GENERATED_TICKS; ++tick_idx) {
        const double TICK_VAL = FIRST_TICK + (static_cast<double>(tick_idx) * TICK_STEP);
        if (TICK_VAL > LAST_TICK_LIMIT) {
            break;
        }
        result.m_ticks.push_back(AxisTick{
            .m_data_value = TICK_VAL,
            .m_label = AxisScale::FormatTickValue(TICK_VAL, TICK_STEP),
            .m_is_major = true,
        });
    }

    if (!config.m_snap_bounds_to_ticks) {
        const double LAST_GENERATED =
            result.m_ticks.empty() ? AXIS_MIN : result.m_ticks.back().m_data_value;
        if ((AXIS_MAX - LAST_GENERATED) > (TICK_STEP * TERMINAL_TICK_GAP_RATIO)) {
            result.m_ticks.push_back(AxisTick{
                .m_data_value = AXIS_MAX,
                .m_label = AxisScale::FormatTickValue(AXIS_MAX, TICK_STEP),
                .m_is_major = true,
            });
        }
    }

    return result;
}

[[nodiscard]] auto compute_log_axis(double raw_min, double raw_max, const AxisScaleConfig &config)
    -> std::expected<ComputedAxis, geometry::GeometryError> {
    if (raw_min <= 0.0 || raw_max <= 0.0) [[unlikely]] {
        return std::unexpected(geometry::GeometryError::INVALID_LOG_DOMAIN);
    }

    const double LOWER_FACTOR = 1.0 + std::max(0.0, config.m_lower_headroom_ratio);
    const double UPPER_FACTOR = 1.0 + std::max(0.0, config.m_upper_headroom_ratio);
    const double PADDED_MIN = config.m_snap_bounds_to_ticks ? (raw_min / LOWER_FACTOR) : raw_min;
    const double PADDED_MAX = config.m_snap_bounds_to_ticks ? (raw_max * UPPER_FACTOR) : raw_max;

    const double MIN_EXP = std::floor(std::log10(PADDED_MIN));
    const double MAX_EXP = std::ceil(std::log10(PADDED_MAX));
    const double AXIS_MIN = config.m_snap_bounds_to_ticks ? std::pow(10.0, MIN_EXP) : raw_min;
    const double AXIS_MAX = config.m_snap_bounds_to_ticks ? std::pow(10.0, MAX_EXP) : raw_max;

    ComputedAxis result{
        .m_axis_min = AXIS_MIN,
        .m_axis_max = AXIS_MAX,
        .m_tick_step = 1.0,
        .m_ticks = {},
    };

    const int START_DECADE = static_cast<int>(MIN_EXP);
    const int END_DECADE = static_cast<int>(MAX_EXP);
    for (int decade = START_DECADE; decade <= END_DECADE; ++decade) {
        const double TICK_VAL = std::pow(10.0, static_cast<double>(decade));
        if (TICK_VAL >= AXIS_MIN && TICK_VAL <= AXIS_MAX) {
            result.m_ticks.push_back(AxisTick{
                .m_data_value = TICK_VAL,
                .m_label = AxisScale::FormatTickValue(TICK_VAL, TICK_VAL),
                .m_is_major = true,
            });
        }
    }

    return result;
}

}  // namespace

auto AxisScale::Compute(double raw_min, double raw_max, const AxisScaleConfig &config)
    -> std::expected<ComputedAxis, geometry::GeometryError> {
    if (!std::isfinite(raw_min) || !std::isfinite(raw_max)) [[unlikely]] {
        return std::unexpected(geometry::GeometryError::NON_FINITE_COORDINATE);
    }
    if (raw_min >= raw_max) [[unlikely]] {
        return std::unexpected(geometry::GeometryError::INVALID_DATA_BOUNDS);
    }

    switch (config.m_scale_type) {
        case geometry::ScaleType::LINEAR:
            return compute_linear_axis(raw_min, raw_max, config);
        case geometry::ScaleType::LOGARITHMIC:
            return compute_log_axis(raw_min, raw_max, config);
    }
    return std::unexpected(geometry::GeometryError::INVALID_DATA_BOUNDS);
}

auto AxisScale::ComputeNiceBounds(const geometry::DataBounds &raw_bounds,
                                  const AxisScaleConfig &x_config,
                                  const AxisScaleConfig &y_config)
    -> std::expected<geometry::DataBounds, geometry::GeometryError> {
    const auto X_AXIS = Compute(raw_bounds.MinX(), raw_bounds.MaxX(), x_config);
    if (!X_AXIS) [[unlikely]] {
        return std::unexpected(X_AXIS.error());
    }
    const auto Y_AXIS = Compute(raw_bounds.MinY(), raw_bounds.MaxY(), y_config);
    if (!Y_AXIS) [[unlikely]] {
        return std::unexpected(Y_AXIS.error());
    }
    return geometry::DataBounds::Create(X_AXIS->m_axis_min,
                                        X_AXIS->m_axis_max,
                                        Y_AXIS->m_axis_min,
                                        Y_AXIS->m_axis_max);
}

std::string AxisScale::FormatTickValue(double value, double step_size) {
    constexpr double ZERO_EPSILON = 1e-12;
    const double CLEAN_VAL = (std::abs(value) < ZERO_EPSILON) ? 0.0 : value;
    const double ABS_VAL = std::abs(CLEAN_VAL);

    constexpr double COMPACT_SCI_UPPER = 1e6;
    constexpr double COMPACT_SCI_LOWER = 1e-4;
    if (ABS_VAL > 0.0 && (ABS_VAL >= COMPACT_SCI_UPPER || ABS_VAL < COMPACT_SCI_LOWER)) {
        return std::format("{:.2e}", CLEAN_VAL);
    }

    const int DECIMALS = infer_decimal_places(step_size);
    return std::format("{:.{}f}", CLEAN_VAL, DECIMALS);
}

}  // namespace chartplus::kernel
