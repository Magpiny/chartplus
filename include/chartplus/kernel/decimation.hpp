// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/decimation.hpp
// Purpose:     Zero-allocation LTTB/Min-Max decimation & Boost series statistics
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-23
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/data_point.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

namespace chartplus::kernel {

/// @brief Decimation strategy applied to high-density time-series or telemetry spans.
enum class DecimationAlgorithm : std::uint8_t {
    NONE = 0,     ///< Render all samples verbatim without downsampling.
    LTTB = 1,     ///< Largest-Triangle-Three-Buckets perceptual shape preservation.
    MIN_MAX = 2,  ///< Exact vertical min/max extrema preservation per horizontal bucket.
};

/// @brief Error states returned by decimation and statistical summary routines.
enum class DecimationError : std::uint8_t {
    EMPTY_INPUT = 0,            ///< Input sample span contained zero elements.
    NON_FINITE_SAMPLE = 1,      ///< Input sample span contained NaN or Infinity values.
    DESTINATION_TOO_SMALL = 2,  ///< Pre-allocated output span cannot hold decimated points.
    INVALID_TARGET_COUNT = 3,   ///< Requested target point or bucket count was too small.
};

/// @brief Single-pass summary statistics computed via Boost.Accumulators.
struct SeriesSummaryStats {
    std::size_t m_count{
        0U,
    };
    double m_min_y{
        0.0,
    };
    double m_max_y{
        0.0,
    };
    double m_mean_y{
        0.0,
    };
    double m_variance_y{
        0.0,
    };
    double m_std_dev_y{
        0.0,
    };
};

/// @brief High-speed, zero-allocation downsampling and statistical summarization utilities.
class Decimator {
public:
    Decimator() = delete;

    /// @brief Downsamples a contiguous 2D series using Largest-Triangle-Three-Buckets (LTTB).
    ///
    /// Preserves the exact first and last points alongside visually dominant peaks and
    /// valleys without performing any dynamic heap allocations.
    ///
    /// @param source_points Input sample span.
    /// @param dest_points   Pre-allocated destination buffer (size >= target_count).
    /// @param target_count  Desired output sample count (must be >= 3).
    /// @return Actual number of points written to dest_points, or DecimationError.
    [[nodiscard]] static auto DecimateLttb(std::span<const ds::DataPoint2D> source_points,
                                           std::span<ds::DataPoint2D> dest_points,
                                           std::size_t target_count) noexcept
        -> std::expected<std::size_t, DecimationError>;

    /// @brief Downsamples a contiguous 2D series by retaining min and max Y per bucket.
    ///
    /// Ideal for high-frequency ECG, oscilloscope, and financial tick streams where
    /// transient spikes must never be smoothed away. Writes up to (2 * bucket_count)
    /// points in chronological X order without dynamic allocations.
    ///
    /// @param source_points Input sample span.
    /// @param dest_points   Pre-allocated destination buffer (size >= 2 * bucket_count).
    /// @param bucket_count  Number of horizontal buckets (must be >= 1).
    /// @return Actual number of points written to dest_points, or DecimationError.
    [[nodiscard]] static auto DecimateMinMax(std::span<const ds::DataPoint2D> source_points,
                                             std::span<ds::DataPoint2D> dest_points,
                                             std::size_t bucket_count) noexcept
        -> std::expected<std::size_t, DecimationError>;

    /// @brief Computes single-pass count, min, max, mean, variance, and std-dev via Boost.
    /// @param source_points Input sample span.
    /// @return Populated SeriesSummaryStats on success, or DecimationError.
    [[nodiscard]] static auto ComputeSeriesStats(
        std::span<const ds::DataPoint2D> source_points) noexcept
        -> std::expected<SeriesSummaryStats, DecimationError>;
};

}  // namespace chartplus::kernel
