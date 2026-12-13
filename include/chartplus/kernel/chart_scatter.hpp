// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/scatter_chart.hpp
// Purpose:     2D & 3D Scatter plot chart kernel with depth stems & LTTB support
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

/// @brief Visual styling parameters for a scatter plot point cloud series.
struct ScatterSeriesSpec {
    std::string m_name;
    std::optional<render::ColorRgba> m_custom_color;
    double m_point_radius{
        4.0,
    };
    std::uint8_t m_fill_alpha{
        205U,
    };
    bool m_show_drop_stems_in_3d{
        true,
    };
    bool m_visible{
        true,
    };
    DecimationAlgorithm m_decimation{
        DecimationAlgorithm::NONE,
    };
    std::size_t m_max_render_points{
        10000U,
    };
};

/// @brief Multi-series 2D and 3D Scatter chart kernel.
class ChartScatter final : public IChartBase {
public:
    explicit ChartScatter(ChartConfig config = ChartConfig{}) noexcept;
    ~ChartScatter() override = default;

    ChartScatter(const ChartScatter &) = default;
    ChartScatter &operator=(const ChartScatter &) = default;
    ChartScatter(ChartScatter &&) noexcept = default;
    ChartScatter &operator=(ChartScatter &&) noexcept = default;

    /// @brief Adds a scatter point series to the chart.
    [[nodiscard]] auto AddSeries(ScatterSeriesSpec spec, std::span<const ds::DataPoint2D> points)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Replaces sample points for an existing scatter series.
    [[nodiscard]] auto UpdateSeriesData(std::size_t series_idx,
                                        std::span<const ds::DataPoint2D> points)
        -> std::expected<void, ChartError>;

    /// @brief Toggles visibility of a scatter series.
    [[nodiscard]] auto SetSeriesVisible(std::size_t series_idx, bool visible) noexcept
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
        -> std::expected<void, ChartError> override {
        return SetSeriesVisible(item_idx, visible);
    }

    void ClearSeries() noexcept;

    [[nodiscard]] std::size_t SeriesCount() const noexcept { return m_series.size(); }

protected:
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

private:
    struct SeriesStorage {
        ScatterSeriesSpec m_spec{};
        std::vector<ds::DataPoint2D> m_points;
    };

    void RebuildLegendEntries();

    std::vector<SeriesStorage> m_series;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::vector<ds::DataPoint2D> m_decimation_scratch;
    mutable std::vector<geometry::ScreenPoint> m_screen_scratch;
};

}  // namespace chartplus::kernel
