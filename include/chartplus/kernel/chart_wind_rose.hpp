// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_wind_rose.hpp
// Purpose:     Meteorological & directional stacked Wind Rose chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-08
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

/// @brief Named radial speed/intensity band stacked across compass sectors on @ref ChartWindRose.
struct WindRoseBandSpec {
    std::string m_name{};
    std::vector<double> m_sector_values{};  ///< Non-negative frequency or magnitude per direction.
    std::optional<render::ColorRgba> m_custom_color = std::nullopt;
    bool m_visible = true;
};

/// @brief Compass divisions, ring layout, and petal gap options for @ref ChartWindRose.
struct WindRoseOptions {
    std::size_t m_sector_count = 16U;   ///< Compass bins around 360 deg (e.g. 8, 12, 16, 32).
    std::size_t m_ring_count = 5U;      ///< Concentric percentage/frequency reference rings.
    double m_calm_radius_ratio = 0.08;  ///< Inner calm-center hole ratio in [0.0, 0.45].
    double m_sector_gap_deg = 2.0;      ///< Angular breathing space between adjacent petals.
    double m_start_angle_deg = -90.0;   ///< Center angle of sector 0 (-90.0 = North).
    bool m_show_compass_labels = true;  ///< Draws N, NE, E, SE, S, SW, W, NW labels.
    bool m_show_ring_labels = true;     ///< Draws numeric frequency/value labels on rings.
    std::optional<double> m_max_radius_override = std::nullopt;
    std::vector<std::string>
        m_sector_labels{};  ///< Optional custom labels (length == m_sector_count).
};

/// @brief Directional stacked-petal Wind Rose chart kernel.
///
/// Renders concentric compass rings and radially stacked speed/intensity petals
/// starting from North (-90 deg) clockwise. Each @ref WindRoseBandSpec represents
/// one speed or intensity class (e.g., "0-5 kt", "5-10 kt", "10-20 kt", "20+ kt")
/// stacked outward from the calm center.
class ChartWindRose final : public ChartBase {
public:
    explicit ChartWindRose(ChartConfig config = {}, WindRoseOptions options = {});

    void SetConfig(ChartConfig config) noexcept override;
    void SetOptions(WindRoseOptions options) noexcept;
    [[nodiscard]] const WindRoseOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Adds a stacked speed/intensity band across all compass sectors.
    [[nodiscard]] auto AddBand(WindRoseBandSpec band) -> std::expected<std::size_t, ChartError>;

    /// @brief Toggles visibility of a band by index (for interactive legend clicks).
    [[nodiscard]] auto SetBandVisible(std::size_t band_idx, bool visible) noexcept
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
        -> std::expected<void, ChartError> override {
        return SetBandVisible(item_idx, visible);
    }

    void ClearBands() noexcept;

    [[nodiscard]] std::size_t BandCount() const noexcept { return m_bands.size(); }

    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

protected:
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

    [[nodiscard]] bool ShouldRenderCartesianPlane() const noexcept override { return false; }
    [[nodiscard]] bool ShouldRenderNumericXTicks() const noexcept override { return false; }
    [[nodiscard]] bool ShouldRenderNumericYTicks() const noexcept override { return false; }

private:
    void RebuildLegendEntries();

    WindRoseOptions m_options;
    std::vector<WindRoseBandSpec> m_bands;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
