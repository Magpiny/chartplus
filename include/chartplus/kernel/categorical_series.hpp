// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/categorical_series.hpp
// Purpose:     Shared categorical series and stacking types for column/bar charts
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/render/draw_commands.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Multi-series layout arrangement within each category slot.
enum class CategoricalStackMode : std::uint8_t {
    GROUPED = 0,  ///< Side-by-side clustered bars or columns per category.
    STACKED = 1,  ///< Cumulative positive and negative stacks per category.
};

/// @brief Data values and visual styling specification for a single categorical series.
/// @details Each element in @ref m_values corresponds 1-to-1 with the ordered category
///          labels configured on the owning categorical chart kernel.
struct CategoricalSeriesSpec {
    std::string m_name;  ///< Display name shown in the chart legend.
    std::optional<render::ColorRgba>
        m_custom_color;            ///< Optional color overriding the theme palette.
    bool m_visible = true;         ///< Visibility toggle controlled by legend state.
    std::vector<double> m_values;  ///< Ordered numeric magnitudes per category index.
};

}  // namespace chartplus::kernel
