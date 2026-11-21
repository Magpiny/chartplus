// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ds/data_point.hpp
// Purpose:     Core 2D and OHLC data point primitives for telemetry and charts
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-21
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/sanitize.hpp"

#include <cmath>
#include <expected>

namespace chartplus::ds {

/// @brief Represents a single validated 2D coordinate or time-series sample.
///
/// Uses double precision to prevent precision loss on high-frequency Unix
/// timestamps (e.g., 1000Hz medical telemetry or Wall Street tick feeds).
struct DataPoint2D {
    double m_x{0.0};  ///< Independent variable (timestamp, index, or X coordinate).
    double m_y{0.0};  ///< Dependent variable (sensor reading, price, or Y value).

    /// @brief Checks whether both coordinates are finite numbers.
    /// @return true if neither m_x nor m_y is NaN or Infinity.
    [[nodiscard]] constexpr bool IsFinite() const noexcept {
        return std::isfinite(m_x) && std::isfinite(m_y);
    }

    /// @brief Constructs a DataPoint2D after verifying both coordinates are finite.
    /// @param x Independent coordinate value.
    /// @param y Dependent coordinate value.
    /// @return Validated DataPoint2D on success, or SanitizeError::NON_FINITE_VALUE.
    [[nodiscard]] static constexpr auto Create(double x_ic, double y_dc) noexcept
        -> std::expected<DataPoint2D, utilities::SanitizeError> {
        if (!std::isfinite(x_ic) || !std::isfinite(y_dc)) [[unlikely]] {
            return std::unexpected(utilities::SanitizeError::NON_FINITE_VALUE);
        }
        return DataPoint2D{.m_x = x_ic, .m_y = y_dc};
    }
};

/// @brief Represents a single Open-High-Low-Close candle for financial charts.
struct OhlcPoint {
    double m_timestamp{0.0};  ///< Candle interval timestamp.
    double m_open{0.0};       ///< Opening price.
    double m_high{0.0};       ///< Highest price in interval.
    double m_low{0.0};        ///< Lowest price in interval.
    double m_close{0.0};      ///< Closing price.

    /// @brief Verifies that all five fields are finite floating-point numbers.
    /// @return true if all fields are finite.
    [[nodiscard]] constexpr bool IsFinite() const noexcept {
        return std::isfinite(m_timestamp) && std::isfinite(m_open) && std::isfinite(m_high) &&
               std::isfinite(m_low) && std::isfinite(m_close);
    }

    /// @brief Verifies both finiteness and OHLC price envelope invariants.
    ///
    /// Invariant: m_high >= max(m_open, m_close) and m_low <= min(m_open, m_close).
    /// @return true if the candle is mathematically well-formed.
    [[nodiscard]] constexpr bool IsValid() const noexcept {
        if (!IsFinite()) [[unlikely]] {
            return false;
        }
        const bool HIGH_VALID = (m_high >= m_low) && (m_high >= m_open) && (m_high >= m_close);
        const bool LOW_VALID = (m_low <= m_open) && (m_low <= m_close);
        return HIGH_VALID && LOW_VALID;
    }
};

}  // namespace chartplus::ds
