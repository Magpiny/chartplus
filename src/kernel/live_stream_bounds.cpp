// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/live_stream_bounds.cpp
// Purpose:     Implementation of sliding X-window & cumulative session Y tracker
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/live_stream_bounds.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace chartplus::kernel {

namespace {

constexpr double DEGENERATE_Y_HALF_PAD = 0.5;
constexpr double MIN_DURATION_SPAN = 1e-6;

[[nodiscard]] double compute_window_start_for_samples(
    std::span<const std::span<const ds::DataPoint2D>> visible_series,
    std::size_t window_sample_count,
    double latest_x) noexcept {
    const std::size_t SAFE_COUNT = std::max<std::size_t>(window_sample_count, 2U);
    double earliest_window_x = latest_x;
    bool found_any = false;

    for (const std::span<const ds::DataPoint2D> SERIES_SPAN : visible_series) {
        if (SERIES_SPAN.empty()) {
            continue;
        }
        const std::size_t START_IDX =
            (SERIES_SPAN.size() > SAFE_COUNT) ? (SERIES_SPAN.size() - SAFE_COUNT) : 0U;
        const double CANDIDATE_X = SERIES_SPAN.subspan(START_IDX).front().m_x;
        if (!found_any || CANDIDATE_X < earliest_window_x) {
            earliest_window_x = CANDIDATE_X;
            found_any = true;
        }
    }

    if (!found_any || earliest_window_x >= latest_x) {
        return latest_x - 1.0;
    }
    return earliest_window_x;
}

}  // namespace

LiveStreamBoundsTracker::LiveStreamBoundsTracker(LiveStreamConfig config) noexcept
    : m_config(config) {}

void LiveStreamBoundsTracker::ObserveSample(const ds::DataPoint2D &sample) noexcept {
    if (!sample.IsFinite()) [[unlikely]] {
        return;
    }

    if (!m_has_y_envelope) {
        m_session_min_y = sample.m_y;
        m_session_max_y = sample.m_y;
        if (m_config.m_include_zero_origin) {
            m_session_min_y = std::min(m_session_min_y, 0.0);
            m_session_max_y = std::max(m_session_max_y, 0.0);
        }
        m_has_y_envelope = true;
        return;
    }

    m_session_min_y = std::min(m_session_min_y, sample.m_y);
    m_session_max_y = std::max(m_session_max_y, sample.m_y);
}

void LiveStreamBoundsTracker::ObserveSamples(std::span<const ds::DataPoint2D> samples) noexcept {
    for (const ds::DataPoint2D &sample : samples) {
        ObserveSample(sample);
    }
}

void LiveStreamBoundsTracker::ResetSessionYBounds() noexcept {
    m_has_y_envelope = false;
    m_session_min_y = 0.0;
    m_session_max_y = 0.0;
}

void LiveStreamBoundsTracker::ResetAll() noexcept {
    ResetSessionYBounds();
}

auto LiveStreamBoundsTracker::ComputeLiveBounds(
    std::span<const std::span<const ds::DataPoint2D>> visible_series) const noexcept
    -> std::expected<geometry::DataBounds, geometry::GeometryError> {
    double earliest_x = std::numeric_limits<double>::max();
    double latest_x = std::numeric_limits<double>::lowest();
    double scanned_min_y = std::numeric_limits<double>::max();
    double scanned_max_y = std::numeric_limits<double>::lowest();
    bool has_points = false;

    for (const std::span<const ds::DataPoint2D> SERIES_SPAN : visible_series) {
        if (SERIES_SPAN.empty()) {
            continue;
        }
        earliest_x = std::min(earliest_x, SERIES_SPAN.front().m_x);
        latest_x = std::max(latest_x, SERIES_SPAN.back().m_x);
        for (const ds::DataPoint2D &sample : SERIES_SPAN) {
            if (!sample.IsFinite()) [[unlikely]] {
                return std::unexpected(geometry::GeometryError::NON_FINITE_COORDINATE);
            }
            scanned_min_y = std::min(scanned_min_y, sample.m_y);
            scanned_max_y = std::max(scanned_max_y, sample.m_y);
            has_points = true;
        }
    }

    if (!has_points) {
        return std::unexpected(geometry::GeometryError::EMPTY_DATA_RANGE);
    }

    const double DURATION = std::max(m_config.m_window_duration, MIN_DURATION_SPAN);
    double window_min_x = 0.0;
    double window_max_x = 0.0;
    if (m_config.m_window_mode == LiveWindowMode::PAGED_SWEEP) {
        const double ELAPSED = std::max(0.0, latest_x - earliest_x);
        if (ELAPSED < DURATION) {
            window_min_x = earliest_x;
            window_max_x = earliest_x + DURATION;
        } else {
            const double RATIO = std::clamp(m_config.m_page_advance_ratio, 0.1, 1.0);
            const double STEP = std::max(DURATION * RATIO, MIN_DURATION_SPAN);
            const double PAGES = std::floor((ELAPSED - DURATION) / STEP) + 1.0;
            window_min_x = earliest_x + (PAGES * STEP);
            window_max_x = window_min_x + DURATION;
        }
    } else if (m_config.m_window_mode == LiveWindowMode::SLIDING_DURATION) {
        if ((latest_x - earliest_x) < DURATION) {
            // Keep the chart frame stationary while the trace draws progressively left-to-right.
            window_min_x = earliest_x;
            window_max_x = earliest_x + DURATION;
        } else {
            window_min_x = latest_x - DURATION;
            window_max_x = latest_x;
        }
    } else {
        window_min_x = compute_window_start_for_samples(visible_series,
                                                        m_config.m_window_sample_count,
                                                        latest_x);
        window_max_x = latest_x;
    }

    double cumulative_min_y =
        m_has_y_envelope ? std::min(m_session_min_y, scanned_min_y) : scanned_min_y;
    double cumulative_max_y =
        m_has_y_envelope ? std::max(m_session_max_y, scanned_max_y) : scanned_max_y;

    if (m_config.m_include_zero_origin) {
        cumulative_min_y = std::min(cumulative_min_y, 0.0);
        cumulative_max_y = std::max(cumulative_max_y, 0.0);
    }

    if (cumulative_min_y >= cumulative_max_y) {
        cumulative_min_y -= DEGENERATE_Y_HALF_PAD;
        cumulative_max_y += DEGENERATE_Y_HALF_PAD;
    }

    const double RAW_Y_SPAN = cumulative_max_y - cumulative_min_y;
    const double HEADROOM = RAW_Y_SPAN * std::max(0.0, m_config.m_y_headroom_ratio);

    return geometry::DataBounds::Create(window_min_x,
                                        window_max_x,
                                        cumulative_min_y - HEADROOM,
                                        cumulative_max_y + HEADROOM);
}

AdaptiveGridMetrics LiveStreamBoundsTracker::ComputeAdaptiveMetrics(
    std::size_t active_sample_count,
    double y_domain_span,
    double base_label_font_pt,
    std::size_t base_x_ticks,
    std::size_t base_y_ticks) const noexcept {
    AdaptiveGridMetrics metrics{
        .m_x_target_ticks = std::max<std::size_t>(base_x_ticks, 2U),
        .m_y_target_ticks = std::max<std::size_t>(base_y_ticks, 2U),
        .m_x_label_font_pt = base_label_font_pt,
        .m_y_label_font_pt = base_label_font_pt,
        .m_min_x_label_gap_px = 6.0,
        .m_min_y_label_gap_px = 4.0,
    };

    if (!m_config.m_adaptive_grid_density) {
        return metrics;
    }

    const double SAMPLE_RATIO =
        std::clamp(static_cast<double>(active_sample_count) / 600.0, 0.0, 1.0);
    const auto EXTRA_X_TICKS = static_cast<std::size_t>(std::lround(SAMPLE_RATIO * 8.0));
    metrics.m_x_target_ticks += EXTRA_X_TICKS;

    const double SAFE_SPAN = std::max(std::abs(y_domain_span), 1.0);
    const double LOG_MAGNITUDE = std::clamp(std::log10(SAFE_SPAN) / 3.0, 0.0, 1.0);
    const auto EXTRA_Y_TICKS = static_cast<std::size_t>(std::lround(LOG_MAGNITUDE * 6.0));
    metrics.m_y_target_ticks += EXTRA_Y_TICKS;

    const double FONT_FLOOR = std::min(m_config.m_min_label_font_pt, base_label_font_pt);
    const double X_FONT_SCALE = 1.0 - (0.22 * SAMPLE_RATIO);
    const double Y_FONT_SCALE = 1.0 - (0.18 * LOG_MAGNITUDE);

    metrics.m_x_label_font_pt = std::max(FONT_FLOOR, base_label_font_pt * X_FONT_SCALE);
    metrics.m_y_label_font_pt = std::max(FONT_FLOOR, base_label_font_pt * Y_FONT_SCALE);
    return metrics;
}

}  // namespace chartplus::kernel
