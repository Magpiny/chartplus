// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/decimation.cpp
// Purpose:     Implementation of zero-allocation LTTB, Min-Max & Boost stats
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-23
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/decimation.hpp"

#include "chartplus/utilities/sanitize.hpp"
#include <boost/accumulators/accumulators.hpp>
#include <boost/accumulators/statistics/count.hpp>
#include <boost/accumulators/statistics/max.hpp>
#include <boost/accumulators/statistics/mean.hpp>
#include <boost/accumulators/statistics/min.hpp>
#include <boost/accumulators/statistics/stats.hpp>
#include <boost/accumulators/statistics/variance.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace chartplus::kernel {

namespace {

using TelemetryAccumulator = boost::accumulators::accumulator_set<
    double,
    boost::accumulators::stats<boost::accumulators::tag::count,
                               boost::accumulators::tag::min,
                               boost::accumulators::tag::max,
                               boost::accumulators::tag::mean,
                               boost::accumulators::tag::variance>>;

[[nodiscard]] auto validate_source_span(std::span<const ds::DataPoint2D> source_points) noexcept
    -> std::expected<void, DecimationError> {
    if (source_points.empty()) [[unlikely]] {
        return std::unexpected(DecimationError::EMPTY_INPUT);
    }
    if (!std::ranges::all_of(source_points, &ds::DataPoint2D::IsFinite)) [[unlikely]] {
        return std::unexpected(DecimationError::NON_FINITE_SAMPLE);
    }
    return {};
}

[[nodiscard]] auto copy_all_points(std::span<const ds::DataPoint2D> source_points,
                                   std::span<ds::DataPoint2D> dest_points) noexcept
    -> std::expected<std::size_t, DecimationError> {
    if (dest_points.size() < source_points.size()) [[unlikely]] {
        return std::unexpected(DecimationError::DESTINATION_TOO_SMALL);
    }
    std::ranges::copy(source_points, dest_points.begin());
    return source_points.size();
}

[[nodiscard]] ds::DataPoint2D compute_bucket_centroid(
    std::span<const ds::DataPoint2D> bucket_span, const ds::DataPoint2D &fallback_point) noexcept {
    if (bucket_span.empty()) {
        return fallback_point;
    }
    double sum_x = 0.0;
    double sum_y = 0.0;
    for (const ds::DataPoint2D &sample : bucket_span) {
        sum_x += sample.m_x;
        sum_y += sample.m_y;
    }
    const double INV_COUNT = 1.0 / static_cast<double>(bucket_span.size());
    return ds::DataPoint2D{
        .m_x = sum_x * INV_COUNT,
        .m_y = sum_y * INV_COUNT,
    };
}

[[nodiscard]] ds::DataPoint2D select_max_triangle_point(
    std::span<const ds::DataPoint2D> bucket_span,
    const ds::DataPoint2D &prev_point,
    const ds::DataPoint2D &next_centroid) noexcept {
    ds::DataPoint2D best_point = bucket_span.front();
    double max_area = -1.0;
    const double PREV_TO_NEXT_X = prev_point.m_x - next_centroid.m_x;
    const double NEXT_TO_PREV_Y = next_centroid.m_y - prev_point.m_y;

    for (const ds::DataPoint2D &candidate : bucket_span) {
        const double TERM_ONE = PREV_TO_NEXT_X * (candidate.m_y - prev_point.m_y);
        const double TERM_TWO = (prev_point.m_x - candidate.m_x) * NEXT_TO_PREV_Y;
        const double DOUBLE_AREA = std::abs(TERM_ONE - TERM_TWO);
        if (DOUBLE_AREA > max_area) {
            max_area = DOUBLE_AREA;
            best_point = candidate;
        }
    }
    return best_point;
}

[[nodiscard]] std::size_t emit_bucket_extrema(std::span<const ds::DataPoint2D> bucket_span,
                                              std::span<ds::DataPoint2D> &write_cursor) noexcept {
    const auto [MIN_IT, MAX_IT] =
        std::ranges::minmax_element(bucket_span, {}, &ds::DataPoint2D::m_y);

    if (MIN_IT == MAX_IT) {
        write_cursor.front() = *MIN_IT;
        write_cursor = write_cursor.subspan(1U);
        return 1U;
    }

    const auto MIN_DIST = std::distance(bucket_span.begin(), MIN_IT);
    const auto MAX_DIST = std::distance(bucket_span.begin(), MAX_IT);
    if (MIN_DIST < MAX_DIST) {
        write_cursor.front() = *MIN_IT;
        write_cursor = write_cursor.subspan(1U);
        write_cursor.front() = *MAX_IT;
        write_cursor = write_cursor.subspan(1U);
    } else {
        write_cursor.front() = *MAX_IT;
        write_cursor = write_cursor.subspan(1U);
        write_cursor.front() = *MIN_IT;
        write_cursor = write_cursor.subspan(1U);
    }
    return 2U;
}

}  // namespace

auto Decimator::DecimateLttb(std::span<const ds::DataPoint2D> source_points,
                             std::span<ds::DataPoint2D> dest_points,
                             std::size_t target_count) noexcept
    -> std::expected<std::size_t, DecimationError> {
    constexpr std::size_t MIN_LTTB_POINTS = 3U;
    if (target_count < MIN_LTTB_POINTS) [[unlikely]] {
        return std::unexpected(DecimationError::INVALID_TARGET_COUNT);
    }
    if (const auto VALID_RES = validate_source_span(source_points); !VALID_RES) [[unlikely]] {
        return std::unexpected(VALID_RES.error());
    }
    if (source_points.size() <= target_count) {
        return copy_all_points(source_points, dest_points);
    }
    if (dest_points.size() < target_count) [[unlikely]] {
        return std::unexpected(DecimationError::DESTINATION_TOO_SMALL);
    }

    std::span<ds::DataPoint2D> write_cursor = dest_points;
    write_cursor.front() = source_points.front();
    write_cursor = write_cursor.subspan(1U);

    ds::DataPoint2D selected_prev = source_points.front();
    const std::size_t TOTAL_SAMPLES = source_points.size();
    const std::size_t INNER_BUCKETS = target_count - 2U;
    const double BUCKET_WIDTH =
        static_cast<double>(TOTAL_SAMPLES - 2U) / static_cast<double>(INNER_BUCKETS);

    for (std::size_t bucket_idx = 0U; bucket_idx < INNER_BUCKETS; ++bucket_idx) {
        const std::size_t CURR_START =
            1U +
            static_cast<std::size_t>(std::floor(static_cast<double>(bucket_idx) * BUCKET_WIDTH));
        const std::size_t CURR_END_RAW =
            1U + static_cast<std::size_t>(
                     std::floor(static_cast<double>(bucket_idx + 1U) * BUCKET_WIDTH));
        const std::size_t CURR_END =
            std::min(std::max(CURR_END_RAW, CURR_START + 1U), TOTAL_SAMPLES - 1U);

        const std::size_t NEXT_START = CURR_END;
        const std::size_t NEXT_END_RAW =
            1U + static_cast<std::size_t>(
                     std::floor(static_cast<double>(bucket_idx + 2U) * BUCKET_WIDTH));
        const std::size_t NEXT_END = std::min(NEXT_END_RAW, TOTAL_SAMPLES);

        const std::span<const ds::DataPoint2D> NEXT_SPAN =
            source_points.subspan(NEXT_START, NEXT_END - NEXT_START);
        const ds::DataPoint2D NEXT_CENTROID =
            compute_bucket_centroid(NEXT_SPAN, source_points.back());

        const std::span<const ds::DataPoint2D> CURR_SPAN =
            source_points.subspan(CURR_START, CURR_END - CURR_START);
        selected_prev = select_max_triangle_point(CURR_SPAN, selected_prev, NEXT_CENTROID);

        write_cursor.front() = selected_prev;
        write_cursor = write_cursor.subspan(1U);
    }

    write_cursor.front() = source_points.back();
    return target_count;
}

auto Decimator::DecimateMinMax(std::span<const ds::DataPoint2D> source_points,
                               std::span<ds::DataPoint2D> dest_points,
                               std::size_t bucket_count) noexcept
    -> std::expected<std::size_t, DecimationError> {
    if (bucket_count == 0U) [[unlikely]] {
        return std::unexpected(DecimationError::INVALID_TARGET_COUNT);
    }
    if (const auto VALID_RES = validate_source_span(source_points); !VALID_RES) [[unlikely]] {
        return std::unexpected(VALID_RES.error());
    }

    const auto MAX_OUTPUT_RES = utilities::checked_mul_size(bucket_count, 2U);
    if (!MAX_OUTPUT_RES) [[unlikely]] {
        return std::unexpected(DecimationError::INVALID_TARGET_COUNT);
    }
    const std::size_t MAX_OUTPUT = *MAX_OUTPUT_RES;
    if (source_points.size() <= MAX_OUTPUT) {
        return copy_all_points(source_points, dest_points);
    }
    if (dest_points.size() < MAX_OUTPUT) [[unlikely]] {
        return std::unexpected(DecimationError::DESTINATION_TOO_SMALL);
    }

    std::span<ds::DataPoint2D> write_cursor = dest_points;
    std::size_t emitted_count = 0U;
    const std::size_t TOTAL_SAMPLES = source_points.size();
    const double BUCKET_WIDTH =
        static_cast<double>(TOTAL_SAMPLES) / static_cast<double>(bucket_count);

    for (std::size_t bucket_idx = 0U; bucket_idx < bucket_count; ++bucket_idx) {
        const auto START_IDX =
            static_cast<std::size_t>(std::floor(static_cast<double>(bucket_idx) * BUCKET_WIDTH));
        const auto END_RAW = static_cast<std::size_t>(
            std::floor(static_cast<double>(bucket_idx + 1U) * BUCKET_WIDTH));
        const std::size_t END_IDX = std::min(std::max(END_RAW, START_IDX + 1U), TOTAL_SAMPLES);

        const std::span<const ds::DataPoint2D> BUCKET_SPAN =
            source_points.subspan(START_IDX, END_IDX - START_IDX);
        emitted_count += emit_bucket_extrema(BUCKET_SPAN, write_cursor);
    }

    return emitted_count;
}

auto Decimator::ComputeSeriesStats(std::span<const ds::DataPoint2D> source_points) noexcept
    -> std::expected<SeriesSummaryStats, DecimationError> {
    if (const auto VALID_RES = validate_source_span(source_points); !VALID_RES) [[unlikely]] {
        return std::unexpected(VALID_RES.error());
    }

    TelemetryAccumulator acc{};
    for (const ds::DataPoint2D &sample : source_points) {
        acc(sample.m_y);
    }

    const double VARIANCE_VAL = std::max(0.0, boost::accumulators::variance(acc));
    return SeriesSummaryStats{
        .m_count = boost::accumulators::count(acc),
        .m_min_y = boost::accumulators::min(acc),
        .m_max_y = boost::accumulators::max(acc),
        .m_mean_y = boost::accumulators::mean(acc),
        .m_variance_y = VARIANCE_VAL,
        .m_std_dev_y = std::sqrt(VARIANCE_VAL),
    };
}

}  // namespace chartplus::kernel
