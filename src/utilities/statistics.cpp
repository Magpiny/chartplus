// /////////////////////////////////////////////////////////////////////////////
// Name:        src/utilities/statistics.cpp
// Purpose:     Boost.Math-backed descriptive statistics, Tukey boxes, and KDE
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/statistics.hpp"

#include <boost/math/statistics/univariate_statistics.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <ranges>

namespace chartplus::utilities {

namespace {

constexpr double INV_SQRT_TWO_PI = std::numbers::inv_sqrtpi / std::numbers::sqrt2;
constexpr double SILVERMAN_FACTOR = 0.9;
constexpr double IQR_TO_SIGMA = 1.34;
constexpr double NOTCH_COEFF = 1.57;
constexpr double MIN_BANDWIDTH_FLOOR = 1e-6;

[[nodiscard]] bool all_finite(std::span<const double> values) noexcept {
    return std::ranges::all_of(values, [](double val) noexcept { return std::isfinite(val); });
}

[[nodiscard]] double compute_silverman_from_sorted(std::span<const double> sorted_samples,
                                                   double std_dev) noexcept {
    const std::size_t COUNT = sorted_samples.size();
    const double SPAN_RANGE = sorted_samples.back() - sorted_samples.front();
    const auto Q1_RES = quantile_sorted(sorted_samples, 0.25);
    const auto Q3_RES = quantile_sorted(sorted_samples, 0.75);
    const double IQR = (Q1_RES.has_value() && Q3_RES.has_value()) ? (*Q3_RES - *Q1_RES) : 0.0;

    double scale = std_dev;
    if (IQR > 0.0 && std_dev > 0.0) {
        scale = std::min(std_dev, IQR / IQR_TO_SIGMA);
    } else if (IQR > 0.0) {
        scale = IQR / IQR_TO_SIGMA;
    } else if (scale <= 0.0) {
        scale = (SPAN_RANGE > 0.0) ? (SPAN_RANGE * 0.15) : 1.0;
    }

    const double BANDWIDTH = SILVERMAN_FACTOR * scale * std::pow(static_cast<double>(COUNT), -0.2);
    return (std::isfinite(BANDWIDTH) && BANDWIDTH > MIN_BANDWIDTH_FLOOR) ? BANDWIDTH
                                                                         : MIN_BANDWIDTH_FLOOR;
}

}  // namespace

auto quantile_sorted(std::span<const double> sorted_samples, double probability) noexcept
    -> std::expected<double, StatsError> {
    if (sorted_samples.empty()) [[unlikely]] {
        return std::unexpected(StatsError::EMPTY_INPUT);
    }
    if (!std::isfinite(probability) || probability < 0.0 || probability > 1.0) [[unlikely]] {
        return std::unexpected(StatsError::INVALID_PARAMETER);
    }
    if (sorted_samples.size() == 1U) {
        return sorted_samples.front();
    }

    const double POS = probability * static_cast<double>(sorted_samples.size() - 1U);
    const auto LOW_IDX = static_cast<std::size_t>(std::floor(POS));
    const std::size_t HIGH_IDX = std::min(LOW_IDX + 1U, sorted_samples.size() - 1U);
    const double FRAC = POS - static_cast<double>(LOW_IDX);

    const double LOW_VAL = *std::next(sorted_samples.begin(), static_cast<std::ptrdiff_t>(LOW_IDX));
    const double HIGH_VAL =
        *std::next(sorted_samples.begin(), static_cast<std::ptrdiff_t>(HIGH_IDX));
    return LOW_VAL + (FRAC * (HIGH_VAL - LOW_VAL));
}

auto compute_box_summary(std::span<const double> samples, double whisker_iqr_factor)
    -> std::expected<BoxSummaryStats, StatsError> {
    if (samples.empty()) [[unlikely]] {
        return std::unexpected(StatsError::EMPTY_INPUT);
    }
    if (!std::isfinite(whisker_iqr_factor) || whisker_iqr_factor < 0.0) [[unlikely]] {
        return std::unexpected(StatsError::INVALID_PARAMETER);
    }
    if (!all_finite(samples)) [[unlikely]] {
        return std::unexpected(StatsError::NON_FINITE_VALUE);
    }

    std::vector<double> sorted_vals(samples.begin(), samples.end());
    std::ranges::sort(sorted_vals);

    const std::span<const double> SORTED_SPAN{sorted_vals};
    const auto Q1_RES = quantile_sorted(SORTED_SPAN, 0.25);
    const auto MED_RES = quantile_sorted(SORTED_SPAN, 0.50);
    const auto Q3_RES = quantile_sorted(SORTED_SPAN, 0.75);
    if (!Q1_RES || !MED_RES || !Q3_RES) [[unlikely]] {
        return std::unexpected(StatsError::INVALID_PARAMETER);
    }

    const double MEAN_VAL = boost::math::statistics::mean(sorted_vals);
    const double VAR_VAL =
        (sorted_vals.size() >= 2U) ? boost::math::statistics::sample_variance(sorted_vals) : 0.0;
    const double STD_DEV = (VAR_VAL > 0.0 && std::isfinite(VAR_VAL)) ? std::sqrt(VAR_VAL) : 0.0;

    const double IQR = *Q3_RES - *Q1_RES;
    const double LOWER_FENCE = *Q1_RES - (whisker_iqr_factor * IQR);
    const double UPPER_FENCE = *Q3_RES + (whisker_iqr_factor * IQR);

    double whisker_low = *Q1_RES;
    double whisker_high = *Q3_RES;
    bool found_low = false;
    bool found_high = false;

    std::vector<double> outliers{};
    for (const double VAL : sorted_vals) {
        if (VAL < LOWER_FENCE || VAL > UPPER_FENCE) {
            outliers.push_back(VAL);
        } else {
            if (!found_low) {
                whisker_low = VAL;
                found_low = true;
            }
            whisker_high = VAL;
            found_high = true;
        }
    }

    if (!found_low) {
        whisker_low = sorted_vals.front();
    }
    if (!found_high) {
        whisker_high = sorted_vals.back();
    }

    const double NOTCH_HALF =
        (NOTCH_COEFF * IQR) / std::sqrt(static_cast<double>(sorted_vals.size()));

    return BoxSummaryStats{
        .m_min_sample = sorted_vals.front(),
        .m_whisker_low = whisker_low,
        .m_quartile_1 = *Q1_RES,
        .m_median = *MED_RES,
        .m_quartile_3 = *Q3_RES,
        .m_whisker_high = whisker_high,
        .m_max_sample = sorted_vals.back(),
        .m_mean = MEAN_VAL,
        .m_std_dev = STD_DEV,
        .m_notch_low = *MED_RES - NOTCH_HALF,
        .m_notch_high = *MED_RES + NOTCH_HALF,
        .m_sample_count = sorted_vals.size(),
        .m_outliers = std::move(outliers),
    };
}

auto compute_silverman_bandwidth(std::span<const double> samples)
    -> std::expected<double, StatsError> {
    if (samples.empty()) [[unlikely]] {
        return std::unexpected(StatsError::EMPTY_INPUT);
    }
    if (!all_finite(samples)) [[unlikely]] {
        return std::unexpected(StatsError::NON_FINITE_VALUE);
    }

    std::vector<double> sorted_vals(samples.begin(), samples.end());
    std::ranges::sort(sorted_vals);

    const double VAR_VAL =
        (sorted_vals.size() >= 2U) ? boost::math::statistics::sample_variance(sorted_vals) : 0.0;
    const double STD_DEV = (VAR_VAL > 0.0 && std::isfinite(VAR_VAL)) ? std::sqrt(VAR_VAL) : 0.0;
    return compute_silverman_from_sorted(std::span<const double>{sorted_vals}, STD_DEV);
}

auto evaluate_gaussian_kde(std::span<const double> samples,
                           std::span<const double> grid_points,
                           std::span<double> out_densities,
                           double bandwidth) -> std::expected<double, StatsError> {
    if (samples.empty() || grid_points.empty()) [[unlikely]] {
        return std::unexpected(StatsError::EMPTY_INPUT);
    }
    if (out_densities.size() != grid_points.size()) [[unlikely]] {
        return std::unexpected(StatsError::INVALID_PARAMETER);
    }
    if (!std::isfinite(bandwidth) || bandwidth < 0.0) [[unlikely]] {
        return std::unexpected(StatsError::INVALID_PARAMETER);
    }
    if (!all_finite(samples) || !all_finite(grid_points)) [[unlikely]] {
        return std::unexpected(StatsError::NON_FINITE_VALUE);
    }

    double active_bw = bandwidth;
    if (active_bw == 0.0) {
        const auto BW_RES = compute_silverman_bandwidth(samples);
        if (!BW_RES) [[unlikely]] {
            return std::unexpected(BW_RES.error());
        }
        active_bw = *BW_RES;
    }

    const double INV_BW = 1.0 / active_bw;
    const double NORM_SCALE = INV_SQRT_TWO_PI / (static_cast<double>(samples.size()) * active_bw);
    double max_density = 0.0;

    for (auto &&[grid_pos, out_val] : std::views::zip(grid_points, out_densities)) {
        double kernel_sum = 0.0;
        for (const double SAMPLE_VAL : samples) {
            const double SCALED_DIFF = (grid_pos - SAMPLE_VAL) * INV_BW;
            if (std::abs(SCALED_DIFF) <= 8.0) {
                kernel_sum += std::exp(-0.5 * SCALED_DIFF * SCALED_DIFF);
            }
        }
        const double DENSITY = kernel_sum * NORM_SCALE;
        out_val = DENSITY;
        max_density = std::max(max_density, DENSITY);
    }

    return max_density;
}

}  // namespace chartplus::utilities
