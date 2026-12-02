// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_horizon.hpp
// Purpose:     High-Density Operations Telemetry Band-Folded Horizon kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/transform.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chartplus::kernel {

/// @brief How negative deviations below baseline are folded inside each Horizon lane.
enum class HorizonNegativeMode : std::uint8_t {
    MIRROR = 0,  ///< Mirrors negative bands upward from the lane bottom (compact visual scan).
    OFFSET = 1,  ///< Draws negative bands downward from the lane top (signed direction cue).
};

/// @brief Band folding and palette options for @ref ChartHorizon.
struct HorizonOptions {
    std::size_t m_band_count = 3U;  ///< Number of folded intensity bands [1, 6].
    double m_baseline = 0.0;        ///< Reference baseline separating positive and negative bands.
    HorizonNegativeMode m_negative_mode = HorizonNegativeMode::MIRROR;
    double m_lane_gap_px = 4.0;
    bool m_show_lane_labels = true;
    std::optional<render::ColorRgba> m_positive_color_override;
    std::optional<render::ColorRgba> m_negative_color_override;
};

/// @brief Multi-lane Band-Folded Horizon chart kernel for high-density operations telemetry.
class ChartHorizon final : public IChartBase {
public:
    explicit ChartHorizon(ChartConfig config = ChartConfig{},
                          HorizonOptions options = HorizonOptions{}) noexcept;
    ~ChartHorizon() override = default;

    ChartHorizon(const ChartHorizon &) = default;
    ChartHorizon &operator=(const ChartHorizon &) = default;
    ChartHorizon(ChartHorizon &&) noexcept = default;
    ChartHorizon &operator=(ChartHorizon &&) noexcept = default;

    [[nodiscard]] auto SetOptions(HorizonOptions options) -> std::expected<void, ChartError>;
    [[nodiscard]] const HorizonOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Adds a named telemetry metric lane.
    [[nodiscard]] auto AddSeries(std::string_view name, std::span<const ds::DataPoint2D> points)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Clears all horizon metric lanes.
    void ClearSeries() noexcept;

    [[nodiscard]] std::size_t SeriesCount() const noexcept { return m_lanes.size(); }

protected:
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

    [[nodiscard]] bool ShouldRenderNumericYTicks() const noexcept override { return false; }

    [[nodiscard]] double ComputeAdditionalLeftMarginPx(
        const ChartTheme &scaled_theme) const noexcept override;

    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

private:
    struct HorizonLane {
        std::string m_name;
        std::vector<ds::DataPoint2D> m_points;
    };

    void RebuildLegendEntries();

    HorizonOptions m_options;
    std::vector<HorizonLane> m_lanes;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::vector<geometry::ScreenPoint> m_poly_scratch;
};

}  // namespace chartplus::kernel
