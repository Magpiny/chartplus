// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_line.hpp
// Purpose:     2D & 3D Line and Area chart kernel with LTTB & live sliding bounds
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-23
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/transform.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/kernel/decimation.hpp"
#include "chartplus/kernel/live_stream_bounds.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Visual curve style for a line series.
enum class LineSeriesMode : std::uint8_t {
    LINE_ONLY = 0,    ///< Crisp polyline stroke only.
    AREA_FILLED = 1,  ///< Polyline stroke with translucent gradient/solid area fill to baseline.
};

/// @brief Configuration metadata for a single line or area series.
struct LineSeriesSpec {
    std::string m_name;
    std::optional<render::ColorRgba> m_custom_color;
    LineSeriesMode m_mode{
        LineSeriesMode::LINE_ONLY,
    };
    render::LineDashStyle m_dash_style{
        render::LineDashStyle::SOLID,
    };
    double m_line_width{
        0.0,
    };  ///< <= 0.0 uses active ChartTheme::m_series_line_width.
    bool m_show_markers{
        false,
    };
    bool m_visible{
        true,
    };
    DecimationAlgorithm m_decimation{
        DecimationAlgorithm::LTTB,
    };
    std::size_t m_max_render_points{
        4000U,
    };
    std::size_t m_max_retained_samples{
        65536U,
    };
};

/// @brief Result of an interactive cursor nearest-point query on a LineChart.
struct LineHitResult {
    std::size_t m_series_idx{
        0U,
    };
    std::size_t m_sample_idx{
        0U,
    };
    ds::DataPoint2D m_data_point{};
    geometry::ScreenPoint m_screen_point{};
    double m_distance_sq{
        0.0,
    };
};

/// @brief Multi-series 2D and 3D Line / Area chart kernel.
class ChartLine final : public IChartBase {
public:
    explicit ChartLine(ChartConfig config = ChartConfig{}) noexcept;
    ~ChartLine() override = default;

    ChartLine(const ChartLine &) = default;
    ChartLine &operator=(const ChartLine &) = default;
    ChartLine(ChartLine &&) noexcept = default;
    ChartLine &operator=(ChartLine &&) noexcept = default;

    /// @brief Replaces chart configuration and synchronizes live stream tracker settings.
    void SetConfig(ChartConfig config) noexcept override;

    /// @brief Appends a new data series to the chart.
    [[nodiscard]] auto AddSeries(LineSeriesSpec spec, std::span<const ds::DataPoint2D> points)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Replaces sample data for an existing series without reallocating metadata.
    [[nodiscard]] auto UpdateSeriesData(std::size_t series_idx,
                                        std::span<const ds::DataPoint2D> points)
        -> std::expected<void, ChartError>;

    /// @brief Appends a single live streaming sample and expands the session Y envelope.
    [[nodiscard]] auto PushLiveSample(std::size_t series_idx, const ds::DataPoint2D &point)
        -> std::expected<void, ChartError>;

    /// @brief Appends a batch of live streaming samples and expands the session Y envelope.
    [[nodiscard]] auto PushLiveSamples(std::size_t series_idx,
                                       std::span<const ds::DataPoint2D> points)
        -> std::expected<void, ChartError>;

    /// @brief Resets the cumulative non-contracting session Y floor/ceiling.
    void ResetLiveSessionYBounds() noexcept { m_live_tracker.ResetSessionYBounds(); }

    /// @brief Toggles visibility of a series (used by interactive legend clicks).
    [[nodiscard]] auto SetSeriesVisible(std::size_t series_idx, bool visible) noexcept
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
        -> std::expected<void, ChartError> override {
        return SetSeriesVisible(item_idx, visible);
    }

    /// @brief Removes all registered series and resets live session tracking.
    void ClearSeries() noexcept;

    [[nodiscard]] std::size_t SeriesCount() const noexcept { return m_series.size(); }

    /// @brief Finds the nearest visible data sample within max_radius_px of cursor_pos.
    [[nodiscard]] std::optional<LineHitResult> FindNearestPoint(
        const geometry::Viewport &base_viewport,
        const geometry::ScreenPoint &cursor_pos,
        double max_radius_px = 16.0) const;

protected:
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    [[nodiscard]] std::size_t ActiveSampleCount() const noexcept override;

    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

private:
    struct SeriesStorage {
        LineSeriesSpec m_spec{};
        std::vector<ds::DataPoint2D> m_points;
        std::size_t m_start_offset = 0U;
        bool m_is_x_sorted = true;

        [[nodiscard]] std::span<const ds::DataPoint2D> ActiveSpan() const noexcept {
            return std::span<const ds::DataPoint2D>{m_points}.subspan(m_start_offset);
        }
    };

    void RebuildLegendEntries();

    LiveStreamBoundsTracker m_live_tracker;
    std::vector<SeriesStorage> m_series;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::vector<std::span<const ds::DataPoint2D>> m_visible_spans_scratch;
    mutable std::vector<ds::DataPoint2D> m_decimation_scratch;
    mutable std::vector<geometry::ScreenPoint> m_screen_scratch;
};

using LineChart = ChartLine;

}  // namespace chartplus::kernel
