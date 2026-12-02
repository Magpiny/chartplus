// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_bubble.hpp
// Purpose:     2D & 3D 3-Variable (X, Y, Z-Size) Bubble chart kernel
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
#include "chartplus/utilities/color_ramp.hpp"

#include <cmath>
#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Single 3-variable (X, Y, Size) bubble sample with optional 4th color scalar and label.
struct BubblePoint {
    double m_x = 0.0;
    double m_y = 0.0;
    double m_size = 1.0;  ///< Non-negative 3rd variable mapped perceptually to bubble area.
    std::optional<double> m_color_value;  ///< Optional 4th variable mapped through color ramp.
    std::string m_label;

    [[nodiscard]] bool IsValid() const noexcept {
        const bool BASE_OK =
            std::isfinite(m_x) && std::isfinite(m_y) && std::isfinite(m_size) && (m_size >= 0.0);
        const bool COLOR_OK = !m_color_value.has_value() || std::isfinite(*m_color_value);
        return BASE_OK && COLOR_OK;
    }
};

/// @brief Named bubble series with optional color override.
struct BubbleSeriesSpec {
    std::string m_name;
    std::optional<render::ColorRgba> m_custom_color;
    bool m_visible = true;
};

/// @brief Sizing, translucency, color-ramp, and label options for @ref ChartBubble.
struct BubbleOptions {
    double m_min_radius_px = 4.5;
    double m_max_radius_px = 30.0;
    std::uint8_t m_fill_alpha = 165U;  ///< Translucent fill to reveal overlapping bubbles.
    bool m_show_labels = false;
    bool m_color_by_size = false;  ///< Maps Z-size (or m_color_value) onto @ref m_color_ramp.
    utilities::ColorRampPreset m_color_ramp = utilities::ColorRampPreset::VIRIDIS;
};

/// @brief 2D and 3D glossy-sphere 3-variable Bubble chart kernel.
/// @details Uses area-proportional radius scaling (r ~ sqrt(z)) and sorts bubbles back-to-front
///          by descending radius so smaller bubbles remain clearly visible on top.
class ChartBubble final : public IChartBase {
public:
    explicit ChartBubble(ChartConfig config = ChartConfig{},
                         BubbleOptions options = BubbleOptions{}) noexcept;
    ~ChartBubble() override = default;

    ChartBubble(const ChartBubble &) = default;
    ChartBubble &operator=(const ChartBubble &) = default;
    ChartBubble(ChartBubble &&) noexcept = default;
    ChartBubble &operator=(ChartBubble &&) noexcept = default;

    /// @brief Updates radius bounds, alpha, and color ramp configuration.
    [[nodiscard]] auto SetOptions(BubbleOptions options) -> std::expected<void, ChartError>;

    [[nodiscard]] const BubbleOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Adds a validated bubble series.
    [[nodiscard]] auto AddSeries(BubbleSeriesSpec spec, std::span<const BubblePoint> points)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Clears all bubble series.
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
        BubbleSeriesSpec m_spec;
        std::vector<BubblePoint> m_points;
    };

    void RebuildLegendEntries();

    BubbleOptions m_options;
    std::vector<SeriesStorage> m_series;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
