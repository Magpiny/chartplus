// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/utilities/statistics.hpp
// Purpose:     Boost.Math-backed descriptive statistics, Tukey boxes, and KDE
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

namespace chartplus::utilities {

/// @brief Error codes returned by statistical summary and density estimators.
enum class StatsError : std::uint8_t {
    EMPTY_INPUT = 0,        ///< Input sample span is empty.
    NON_FINITE_VALUE = 1,   ///< Input contains NaN or infinite values.
    INVALID_PARAMETER = 2,  ///< Bandwidth, grid size, or fence parameter is invalid.
};

/// @brief Complete Tukey five-number summary, mean, confidence notch, and outliers.
struct BoxSummaryStats {
    double m_min_sample = 0.0;
    double m_whisker_low = 0.0;
    double m_quartile_1 = 0.0;
    double m_median = 0.0;
    double m_quartile_3 = 0.0;
    double m_whisker_high = 0.0;
    double m_max_sample = 0.0;
    double m_mean = 0.0;
    double m_std_dev = 0.0;
    double m_notch_low = 0.0;
    double m_notch_high = 0.0;
    std::size_t m_sample_count = 0U;
    std::vector<double> m_outliers;
};

/// @brief Computes linear-interpolated (R-7 / NumPy default) quantile on a pre-sorted finite span.
/// @param sorted_samples Non-empty ascending finite sample span.
/// @param probability Quantile probability in [0.0, 1.0].
/// @return Interpolated quantile value. O(1) time, zero allocations.
[[nodiscard]] auto quantile_sorted(std::span<const double> sorted_samples,
                                   double probability) noexcept
    -> std::expected<double, StatsError>;

/// @brief Computes Tukey Box-and-Whisker statistics backed by Boost.Math univariate statistics.
/// @param samples Contiguous finite observation span.
/// @param whisker_iqr_factor Tukey fence multiplier (standard 1.5; must be finite and >= 0.0).
/// @return Populated @ref BoxSummaryStats or @ref StatsError.
[[nodiscard]] auto compute_box_summary(std::span<const double> samples,
                                       double whisker_iqr_factor = 1.5)
    -> std::expected<BoxSummaryStats, StatsError>;

/// @brief Computes Silverman's rule-of-thumb Gaussian KDE bandwidth using min(sigma, IQR/1.34).
/// @param samples Contiguous finite observation span.
/// @return Strictly positive finite bandwidth, or @ref StatsError.
[[nodiscard]] auto compute_silverman_bandwidth(std::span<const double> samples)
    -> std::expected<double, StatsError>;

/// @brief Evaluates a Gaussian Kernel Density Estimate across caller-provided grid coordinates.
/// @details Zero heap allocations when caller supplies pre-sized @p out_densities span.
/// @param samples Non-empty finite sample span.
/// @param grid_points Monotonic evaluation points at which density is computed.
/// @param out_densities Output span (size must match @p grid_points).
/// @param bandwidth Strictly positive bandwidth (> 0.0); pass 0.0 to auto-select Silverman rule.
/// @return Maximum density written (for normalization), or @ref StatsError.
[[nodiscard]] auto evaluate_gaussian_kde(std::span<const double> samples,
                                         std::span<const double> grid_points,
                                         std::span<double> out_densities,
                                         double bandwidth = 0.0)
    -> std::expected<double, StatsError>;

}  // namespace chartplus::utilities
