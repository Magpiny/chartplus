// /////////////////////////////////////////////////////////////////////////////
// Name:        src/utilities/rf_math.cpp
// Purpose:     Implementation of RF / Microwave Smith Chart transforms
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/rf_math.hpp"

#include <cmath>

namespace chartplus::utilities {

namespace {

constexpr double SINGULARITY_EPSILON = 1e-12;

[[nodiscard]] bool is_gamma_finite(ReflectionGamma gamma) noexcept {
    return std::isfinite(gamma.m_real) && std::isfinite(gamma.m_imag);
}

}  // namespace

double ReflectionGamma::Magnitude() const noexcept {
    return std::hypot(m_real, m_imag);
}

auto impedance_to_gamma(double resistance_norm, double reactance_norm) noexcept
    -> std::expected<ReflectionGamma, RfMathError> {
    if (!std::isfinite(resistance_norm) || !std::isfinite(reactance_norm)) [[unlikely]] {
        return std::unexpected(RfMathError::NON_FINITE_VALUE);
    }
    const std::complex<double> IMPEDANCE{resistance_norm, reactance_norm};
    const std::complex<double> DENOM = IMPEDANCE + std::complex<double>{1.0, 0.0};
    if (std::abs(DENOM) <= SINGULARITY_EPSILON) [[unlikely]] {
        return std::unexpected(RfMathError::SINGULAR_POINT);
    }
    const std::complex<double> GAMMA = (IMPEDANCE - std::complex<double>{1.0, 0.0}) / DENOM;
    if (!std::isfinite(GAMMA.real()) || !std::isfinite(GAMMA.imag())) [[unlikely]] {
        return std::unexpected(RfMathError::NON_FINITE_VALUE);
    }
    return ReflectionGamma{
        .m_real = GAMMA.real(),
        .m_imag = GAMMA.imag(),
    };
}

auto admittance_to_gamma(double conductance_norm, double susceptance_norm) noexcept
    -> std::expected<ReflectionGamma, RfMathError> {
    if (!std::isfinite(conductance_norm) || !std::isfinite(susceptance_norm)) [[unlikely]] {
        return std::unexpected(RfMathError::NON_FINITE_VALUE);
    }
    const std::complex<double> ADMITTANCE{conductance_norm, susceptance_norm};
    const std::complex<double> DENOM = std::complex<double>{1.0, 0.0} + ADMITTANCE;
    if (std::abs(DENOM) <= SINGULARITY_EPSILON) [[unlikely]] {
        return std::unexpected(RfMathError::SINGULAR_POINT);
    }
    const std::complex<double> GAMMA = (std::complex<double>{1.0, 0.0} - ADMITTANCE) / DENOM;
    if (!std::isfinite(GAMMA.real()) || !std::isfinite(GAMMA.imag())) [[unlikely]] {
        return std::unexpected(RfMathError::NON_FINITE_VALUE);
    }
    return ReflectionGamma{
        .m_real = GAMMA.real(),
        .m_imag = GAMMA.imag(),
    };
}

auto gamma_to_impedance(ReflectionGamma gamma) noexcept
    -> std::expected<std::complex<double>, RfMathError> {
    if (!is_gamma_finite(gamma)) [[unlikely]] {
        return std::unexpected(RfMathError::NON_FINITE_VALUE);
    }
    const std::complex<double> GAMMA_C{gamma.m_real, gamma.m_imag};
    const std::complex<double> DENOM = std::complex<double>{1.0, 0.0} - GAMMA_C;
    if (std::abs(DENOM) <= SINGULARITY_EPSILON) [[unlikely]] {
        return std::unexpected(RfMathError::SINGULAR_POINT);
    }
    const std::complex<double> IMPEDANCE = (std::complex<double>{1.0, 0.0} + GAMMA_C) / DENOM;
    if (!std::isfinite(IMPEDANCE.real()) || !std::isfinite(IMPEDANCE.imag())) [[unlikely]] {
        return std::unexpected(RfMathError::NON_FINITE_VALUE);
    }
    return IMPEDANCE;
}

auto gamma_to_vswr(ReflectionGamma gamma) noexcept -> std::expected<double, RfMathError> {
    if (!is_gamma_finite(gamma)) [[unlikely]] {
        return std::unexpected(RfMathError::NON_FINITE_VALUE);
    }
    const double MAG = gamma.Magnitude();
    if (MAG >= (1.0 - SINGULARITY_EPSILON)) [[unlikely]] {
        return std::unexpected(RfMathError::SINGULAR_POINT);
    }
    return (1.0 + MAG) / (1.0 - MAG);
}

auto vswr_to_gamma_radius(double vswr) noexcept -> std::expected<double, RfMathError> {
    if (!std::isfinite(vswr)) [[unlikely]] {
        return std::unexpected(RfMathError::NON_FINITE_VALUE);
    }
    if (vswr < 1.0) [[unlikely]] {
        return std::unexpected(RfMathError::INVALID_PARAMETER);
    }
    return (vswr - 1.0) / (vswr + 1.0);
}

auto gamma_to_return_loss_db(ReflectionGamma gamma) noexcept -> std::expected<double, RfMathError> {
    if (!is_gamma_finite(gamma)) [[unlikely]] {
        return std::unexpected(RfMathError::NON_FINITE_VALUE);
    }
    const double MAG = gamma.Magnitude();
    if (MAG <= SINGULARITY_EPSILON) [[unlikely]] {
        return std::unexpected(RfMathError::SINGULAR_POINT);
    }
    return -20.0 * std::log10(MAG);
}

}  // namespace chartplus::utilities
