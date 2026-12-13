// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_polar.hpp
// Purpose:     Engineering Polar Coordinate (r, theta) chart kernel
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

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Unit of input angular coordinates on @ref ChartPolar.
enum class PolarAngleUnit : std::uint8_t {
    DEGREES = 0,
    RADIANS = 1,
};

/// @brief Angular rotation direction for positive angle increments.
enum class PolarDirection : std::uint8_t {
    COUNTER_CLOCKWISE = 0,  ///< Standard mathematical polar convention.
    CLOCKWISE = 1,          ///< Compass / azimuth navigation convention.
};

/// @brief Single polar sample (angle, radial magnitude).
struct PolarPoint {
    double m_angle = 0.0;
    double m_radius = 0.0;

    [[nodiscard]] bool IsValid() const noexcept {
        return std::isfinite(m_angle) && std::isfinite(m_radius);
    }
};

/// @brief Named polar curve/area/scatter series.
struct PolarSeriesSpec {
    std::string m_name;
    std::optional<render::ColorRgba> m_custom_color;
    bool m_close_loop = false;  ///< Connects last vertex back to first (e.g. antenna patterns).
    bool m_fill_area = false;
    bool m_show_markers = false;
    bool m_visible = true;
};

/// @brief Angular grid and scaling options for @ref ChartPolar.
struct PolarOptions {
    PolarAngleUnit m_angle_unit = PolarAngleUnit::DEGREES;
    PolarDirection m_direction = PolarDirection::COUNTER_CLOCKWISE;
    double m_zero_angle_deg = 0.0;  ///< 0.0 = East (math), -90.0 = North (compass).
    std::size_t m_radial_rings = 5U;
    std::size_t m_angular_sectors =
        12U;  ///< Spoke divisions around 360 deg (e.g. 12 = every 30 deg).
    std::optional<double> m_max_radius_override;
    double m_line_width_px = 2.0;
    std::uint8_t m_fill_alpha = 60U;
    bool m_show_angle_labels = true;
    bool m_show_radius_labels = true;
};

/// @brief Engineering Polar (r, theta) coordinate chart kernel.
class ChartPolar final : public IChartBase {
public:
    explicit ChartPolar(ChartConfig config = ChartConfig{},
                        PolarOptions options = PolarOptions{}) noexcept;
    ~ChartPolar() override = default;

    ChartPolar(const ChartPolar &) = default;
    ChartPolar &operator=(const ChartPolar &) = default;
    ChartPolar(ChartPolar &&) noexcept = default;
    ChartPolar &operator=(ChartPolar &&) noexcept = default;

    void SetConfig(ChartConfig config) noexcept override;

    [[nodiscard]] auto SetOptions(PolarOptions options) -> std::expected<void, ChartError>;
    [[nodiscard]] const PolarOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Adds a validated polar coordinate series.
    [[nodiscard]] auto AddSeries(PolarSeriesSpec spec, std::span<const PolarPoint> points)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Toggles visibility of a polar series by index.
    [[nodiscard]] auto SetSeriesVisible(std::size_t series_idx, bool visible) noexcept
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
        -> std::expected<void, ChartError> override {
        return SetSeriesVisible(item_idx, visible);
    }

    /// @brief Clears all polar series.
    void ClearSeries() noexcept;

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
    struct SeriesStorage {
        PolarSeriesSpec m_spec;
        std::vector<PolarPoint> m_points;
    };

    void RebuildLegendEntries();

    PolarOptions m_options;
    std::vector<SeriesStorage> m_series;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::vector<geometry::ScreenPoint> m_screen_scratch;
};

}  // namespace chartplus::kernel
