// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/utilities/sanitize.hpp
// Purpose:     Overflow-safe numeric casts and floating-point input guards
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-21
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <utility>

namespace chartplus::utilities {

/// @brief Error codes returned by numeric validation and safe conversion helpers.
enum class SanitizeError : std::uint8_t {
    NON_FINITE_VALUE = 0,        ///< Input float/double was NaN or +/-Infinity.
    NEGATIVE_VALUE = 1,          ///< Input violated a non-negative domain constraint.
    INTEGER_OVERFLOW = 2,        ///< Arithmetic operation would exceed type maximum.
    NARROWING_OUT_OF_RANGE = 3,  ///< Source integer does not fit in target integer type.
};

/// @brief Validates that a floating-point sample is finite (neither NaN nor Inf).
/// @tparam T Floating-point type (float, double, long double).
/// @param value Raw numeric sample to validate.
/// @return Validated value on success, or SanitizeError::NON_FINITE_VALUE.
template<std::floating_point T>
[[nodiscard]] constexpr auto validate_finite(T value) noexcept -> std::expected<T, SanitizeError> {
    if (!std::isfinite(value)) [[unlikely]] {
        return std::unexpected(SanitizeError::NON_FINITE_VALUE);
    }
    return value;
}

/// @brief Validates that a floating-point value is finite and >= 0.
/// @tparam T Floating-point type.
/// @param value Raw numeric value to validate (e.g., viewport width or volume).
/// @return Validated value on success, or a SanitizeError explaining the rejection.
template<std::floating_point T>
[[nodiscard]] constexpr auto validate_non_negative_finite(T value) noexcept
    -> std::expected<T, SanitizeError> {
    if (!std::isfinite(value)) [[unlikely]] {
        return std::unexpected(SanitizeError::NON_FINITE_VALUE);
    }
    if (value < T{
                    0,
                }) [[unlikely]] {
        return std::unexpected(SanitizeError::NEGATIVE_VALUE);
    }
    return value;
}

/// @brief Performs a bounds-checked integer conversion without silent truncation.
/// @tparam To   Destination integral type.
/// @tparam From Source integral type.
/// @param value Integer value to convert.
/// @return Converted integer on success, or SanitizeError::NARROWING_OUT_OF_RANGE.
template<std::integral To, std::integral From>
[[nodiscard]] constexpr auto narrow_cast_checked(From value) noexcept
    -> std::expected<To, SanitizeError> {
    if (!std::in_range<To>(value)) [[unlikely]] {
        return std::unexpected(SanitizeError::NARROWING_OUT_OF_RANGE);
    }
    return static_cast<To>(value);
}

/// @brief Adds two std::size_t values with unsigned overflow protection.
/// @param lhs Left-hand operand.
/// @param rhs Right-hand operand.
/// @return Sum lhs + rhs on success, or SanitizeError::INTEGER_OVERFLOW.
[[nodiscard]] constexpr auto checked_add_size(std::size_t lhs, std::size_t rhs) noexcept
    -> std::expected<std::size_t, SanitizeError> {
    if (rhs > (std::numeric_limits<std::size_t>::max() - lhs)) [[unlikely]] {
        return std::unexpected(SanitizeError::INTEGER_OVERFLOW);
    }
    return lhs + rhs;
}

/// @brief Multiplies two std::size_t values with unsigned overflow protection.
/// @param lhs Left-hand operand.
/// @param rhs Right-hand operand.
/// @return Product lhs * rhs on success, or SanitizeError::INTEGER_OVERFLOW.
[[nodiscard]] constexpr auto checked_mul_size(std::size_t lhs, std::size_t rhs) noexcept
    -> std::expected<std::size_t, SanitizeError> {
    if (lhs != 0U && rhs > (std::numeric_limits<std::size_t>::max() / lhs)) [[unlikely]] {
        return std::unexpected(SanitizeError::INTEGER_OVERFLOW);
    }
    return lhs * rhs;
}

}  // namespace chartplus::utilities
