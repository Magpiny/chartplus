// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/utilities/rf_math.hpp
// Purpose:     RF / Microwave Smith Chart impedance, admittance & Gamma math
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include <complex>
#include <cstdint>
#include <expected>

namespace chartplus::utilities {

/// @brief Error codes for RF reflection coefficient and impedance conversions.
enum class RfMathError : std::uint8_t {
    NON_FINITE_VALUE = 0,   ///< Input contains NaN or infinity.
    SINGULAR_POINT = 1,     ///< Denominator is zero (e.g. z = -1 or Gamma = +1).
    INVALID_PARAMETER = 2,  ///< Invalid VSWR (< 1.0) or negative resistance where disallowed.
};

/// @brief Complex reflection coefficient Gamma = real + j*imag in the unit Smith disk.
struct ReflectionGamma {
    double m_real = 0.0;
    double m_imag = 0.0;

    [[nodiscard]] double Magnitude() const noexcept;
};

/// @brief Converts normalized impedance z = r + jx into reflection coefficient Gamma = (z-1)/(z+1).
[[nodiscard]] auto impedance_to_gamma(double resistance_norm, double reactance_norm) noexcept
    -> std::expected<ReflectionGamma, RfMathError>;

/// @brief Converts normalized admittance y = g + jb into reflection coefficient Gamma =
/// (1-y)/(1+y).
[[nodiscard]] auto admittance_to_gamma(double conductance_norm, double susceptance_norm) noexcept
    -> std::expected<ReflectionGamma, RfMathError>;

/// @brief Converts reflection coefficient Gamma into normalized impedance z = (1+Gamma)/(1-Gamma).
[[nodiscard]] auto gamma_to_impedance(ReflectionGamma gamma) noexcept
    -> std::expected<std::complex<double>, RfMathError>;

/// @brief Computes VSWR = (1 + |Gamma|) / (1 - |Gamma|) for |Gamma| < 1.0.
[[nodiscard]] auto gamma_to_vswr(ReflectionGamma gamma) noexcept
    -> std::expected<double, RfMathError>;

/// @brief Computes reflection radius |Gamma| = (VSWR - 1) / (VSWR + 1) for VSWR >= 1.0.
[[nodiscard]] auto vswr_to_gamma_radius(double vswr) noexcept -> std::expected<double, RfMathError>;

/// @brief Computes Return Loss in dB = -20 * log10(|Gamma|) for |Gamma| in (0, 1].
[[nodiscard]] auto gamma_to_return_loss_db(ReflectionGamma gamma) noexcept
    -> std::expected<double, RfMathError>;

}  // namespace chartplus::utilities
