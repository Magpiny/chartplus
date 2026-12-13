// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_radar.hpp
// Purpose:     2D & 3D Multi-Axis Radar / Spider Web comparison chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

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
#include <vector>

namespace chartplus::kernel {

/// @brief Shape of concentric reference rings on the Radar web.
enum class RadarGridShape : std::uint8_t {
    POLYGON = 0,  ///< Classic spider-web concentric polygons connecting spoke axes.
    CIRCLE = 1,   ///< Concentric circular range rings.
};

/// @brief Descriptor for a single radial spoke axis on @ref ChartRadar.
struct RadarAxisSpec {
    std::string m_label;
    double m_min_value = 0.0;
    double m_max_value = 100.0;
};

/// @brief Single named multivariate series plotted across radar spokes.
struct RadarSeriesSpec {
    std::string m_name;
    std::vector<double> m_values;
    std::optional<render::ColorRgba> m_custom_color;
    bool m_fill_area = true;
    bool m_show_markers = true;
    bool m_visible = true;
};

/// @brief Web geometry and visual options for @ref ChartRadar.
struct RadarOptions {
    RadarGridShape m_grid_shape = RadarGridShape::POLYGON;
    std::size_t m_ring_count = 5U;     ///< Concentric web grid levels [2, 12].
    double m_start_angle_deg = -90.0;  ///< -90.0 places first spoke at 12 o'clock.
    std::uint8_t m_fill_alpha = 68U;   ///< Translucent polygon fill opacity.
    double m_line_width_px = 2.0;
    bool m_show_axis_labels = true;
    bool m_show_ring_values = true;
};

/// @brief 2D and 3D Multi-Axis Radar / Spider chart kernel.
class ChartRadar final : public IChartBase {
public:
    explicit ChartRadar(ChartConfig config = ChartConfig{},
                        RadarOptions options = RadarOptions{}) noexcept;
    ~ChartRadar() override = default;

    ChartRadar(const ChartRadar &) = default;
    ChartRadar &operator=(const ChartRadar &) = default;
    ChartRadar(ChartRadar &&) noexcept = default;
    ChartRadar &operator=(ChartRadar &&) noexcept = default;

    void SetConfig(ChartConfig config) noexcept override;

    /// @brief Updates spider-web ring shape, count, and series fill styling.
    [[nodiscard]] auto SetOptions(RadarOptions options) -> std::expected<void, ChartError>;

    [[nodiscard]] const RadarOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Defines radial spoke axes (minimum 3 axes required).
    [[nodiscard]] auto SetAxes(std::span<const RadarAxisSpec> axes)
        -> std::expected<void, ChartError>;

    /// @brief Adds a validated series whose value count matches @ref AxisCount.
    [[nodiscard]] auto AddSeries(RadarSeriesSpec series) -> std::expected<std::size_t, ChartError>;

    /// @brief Toggles visibility of a radar series by index.
    [[nodiscard]] auto SetSeriesVisible(std::size_t series_idx, bool visible) noexcept
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
        -> std::expected<void, ChartError> override {
        return SetSeriesVisible(item_idx, visible);
    }

    /// @brief Removes all radar series while keeping axis definitions.
    void ClearSeries() noexcept;

    [[nodiscard]] std::size_t AxisCount() const noexcept { return m_axes.size(); }
    [[nodiscard]] std::size_t SeriesCount() const noexcept { return m_series.size(); }

    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

protected:
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    [[nodiscard]] bool ShouldRenderCartesianPlane() const noexcept override { return false; }
    [[nodiscard]] bool ShouldRenderNumericXTicks() const noexcept override { return false; }
    [[nodiscard]] bool ShouldRenderNumericYTicks() const noexcept override { return false; }

    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

private:
    void RebuildLegendEntries();

    RadarOptions m_options;
    std::vector<RadarAxisSpec> m_axes;
    std::vector<RadarSeriesSpec> m_series;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::vector<geometry::ScreenPoint> m_ring_scratch;
    mutable std::vector<geometry::ScreenPoint> m_unit_spokes_scratch;
};

}  // namespace chartplus::kernel
