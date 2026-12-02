// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/axis_scale.hpp
// Purpose:     Nice-number tick generator and bounds rounding for 2D/3D axes
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/transform.hpp"
#include "chartplus/geometry/viewport.hpp"

#include <cstddef>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chartplus::kernel {

/// @brief Represents a single major or minor tick mark along an axis.
struct AxisTick {
    double m_data_value{
        0.0,
    };
    std::string m_label;
    bool m_is_major{
        true,
    };
};

/// @brief Configuration parameters controlling automatic axis tick generation.
struct AxisScaleConfig {
    geometry::ScaleType m_scale_type{
        geometry::ScaleType::LINEAR,
    };
    std::size_t m_target_tick_count{
        6U,
    };
    bool m_snap_bounds_to_ticks{
        true,
    };
    bool m_anchor_zero{
        false,
    };
    double m_lower_headroom_ratio{
        0.04,
    };
    double m_upper_headroom_ratio{
        0.04,
    };
};

/// @brief Computed axis domain range and formatted tick marks for rendering.
struct ComputedAxis {
    double m_axis_min{
        0.0,
    };
    double m_axis_max{
        1.0,
    };
    double m_tick_step{
        0.2,
    };
    std::vector<AxisTick> m_ticks;
};

/// @brief Generates clean, human-readable tick intervals and rounded domain bounds.
class AxisScale {
public:
    AxisScale() = delete;

    /// @brief Computes nice rounded bounds and formatted tick marks for one axis.
    /// @param raw_min Minimum data value on the axis.
    /// @param raw_max Maximum data value on the axis.
    /// @param config  Axis scale and tick density settings.
    /// @return ComputedAxis with rounded bounds and formatted ticks, or GeometryError.
    [[nodiscard]] static auto Compute(double raw_min,
                                      double raw_max,
                                      const AxisScaleConfig &config = AxisScaleConfig{})
        -> std::expected<ComputedAxis, geometry::GeometryError>;

    /// @brief Rounds a 2D DataBounds to clean axis tick boundaries on both X and Y.
    /// @param raw_bounds Tight data bounds from DataBounds::FromPoints().
    /// @param x_config   Horizontal axis scale configuration.
    /// @param y_config   Vertical axis scale configuration.
    /// @return Expanded DataBounds aligned with nice axis ticks, or GeometryError.
    [[nodiscard]] static auto ComputeNiceBounds(const geometry::DataBounds &raw_bounds,
                                                const AxisScaleConfig &x_config = AxisScaleConfig{},
                                                const AxisScaleConfig &y_config = AxisScaleConfig{})
        -> std::expected<geometry::DataBounds, geometry::GeometryError>;

    /// @brief Formats a scalar value cleanly without "-0" artifacts or trailing noise.
    /// @param value     Numeric value to format.
    /// @param step_size Tick step size used to infer appropriate decimal places.
    /// @return Formatted UTF-8 tick label string.
    [[nodiscard]] static std::string FormatTickValue(double value, double step_size);

    /// @brief Zero-allocation stack-buffer variant of FormatTickValue.
    /// @param buffer    Caller-provided destination character span.
    /// @param value     Numeric value to format.
    /// @param step_size Tick step size used to infer appropriate decimal places.
    /// @return Formatted UTF-8 view backed by buffer.
    [[nodiscard]] static std::string_view FormatTickValueTo(std::span<char> buffer,
                                                            double value,
                                                            double step_size) noexcept;
};

}  // namespace chartplus::kernel
