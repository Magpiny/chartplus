// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/live_stream_bounds.hpp
// Purpose:     Sliding X-window & non-contracting session Y envelope tracker
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/transform.hpp"
#include "chartplus/geometry/viewport.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>

namespace chartplus::kernel {

/// @brief Selects how the horizontal axis window is framed during live streaming.
enum class LiveWindowMode : std::uint8_t {
    SLIDING_DURATION = 0,      ///< Trailing N seconds / X-units: [latest_x - duration, latest_x].
    SLIDING_SAMPLE_COUNT = 1,  ///< Trailing N most recent samples across visible series.
    PAGED_SWEEP = 2,           ///< Stationary X-frame that steps forward by a fraction when filled.
};

/// @brief Configuration governing live sliding X-window and adaptive grid scaling.
struct LiveStreamConfig {
    LiveWindowMode m_window_mode{
        LiveWindowMode::SLIDING_DURATION,
    };
    double m_window_duration{
        30.0,
    };
    double m_page_advance_ratio{
        0.5,
    };  ///< Fraction of @ref m_window_duration to step forward in @ref LiveWindowMode::PAGED_SWEEP.
    std::size_t m_window_sample_count{
        250U,
    };
    double m_y_headroom_ratio{
        0.06,
    };
    bool m_include_zero_origin{
        true,
    };
    bool m_adaptive_grid_density{
        true,
    };
    double m_min_label_font_pt{
        7.25,
    };
};

/// @brief Adaptive grid tick count and label font metrics computed from stream density.
struct AdaptiveGridMetrics {
    std::size_t m_x_target_ticks{
        6U,
    };
    std::size_t m_y_target_ticks{
        6U,
    };
    double m_x_label_font_pt{
        9.5,
    };
    double m_y_label_font_pt{
        9.5,
    };
    double m_min_x_label_gap_px{
        6.0,
    };
    double m_min_y_label_gap_px{
        4.0,
    };
};

/// @brief Tracks sliding X-axis bounds and a non-contracting cumulative session Y envelope.
class LiveStreamBoundsTracker {
public:
    explicit LiveStreamBoundsTracker(LiveStreamConfig config = LiveStreamConfig{}) noexcept;

    /// @brief Updates live window and adaptive scaling parameters.
    void SetConfig(LiveStreamConfig config) noexcept { m_config = config; }

    /// @brief Returns active live stream configuration.
    [[nodiscard]] const LiveStreamConfig &GetConfig() const noexcept { return m_config; }

    /// @brief Expands the cumulative session Y envelope with a single incoming sample.
    void ObserveSample(const ds::DataPoint2D &sample) noexcept;

    /// @brief Expands the cumulative session Y envelope across a batch of incoming samples.
    void ObserveSamples(std::span<const ds::DataPoint2D> samples) noexcept;

    /// @brief Resets only the cumulative session Y floor/ceiling back to uninitialized.
    void ResetSessionYBounds() noexcept;

    /// @brief Resets both session Y envelope and observed sample counters.
    void ResetAll() noexcept;

    /// @brief Returns true if at least one valid sample has been observed.
    [[nodiscard]] bool HasObservedSamples() const noexcept { return m_has_y_envelope; }

    /// @brief Returns the current cumulative session minimum Y value.
    [[nodiscard]] std::optional<double> SessionMinY() const noexcept {
        return m_has_y_envelope ? std::optional<double>{m_session_min_y} : std::nullopt;
    }

    /// @brief Returns the current cumulative session maximum Y value.
    [[nodiscard]] std::optional<double> SessionMaxY() const noexcept {
        return m_has_y_envelope ? std::optional<double>{m_session_max_y} : std::nullopt;
    }

    /// @brief Computes sliding X domain and cumulative session Y bounds from visible series.
    [[nodiscard]] auto ComputeLiveBounds(
        std::span<const std::span<const ds::DataPoint2D>> visible_series) const noexcept
        -> std::expected<geometry::DataBounds, geometry::GeometryError>;

    /// @brief Computes adaptive grid tick counts and scaled label font sizes for live density.
    [[nodiscard]] AdaptiveGridMetrics ComputeAdaptiveMetrics(
        std::size_t active_sample_count,
        double y_domain_span,
        double base_label_font_pt,
        std::size_t base_x_ticks,
        std::size_t base_y_ticks) const noexcept;

private:
    LiveStreamConfig m_config{};
    bool m_has_y_envelope{
        false,
    };
    double m_session_min_y{
        0.0,
    };
    double m_session_max_y{
        0.0,
    };
};

}  // namespace chartplus::kernel
