// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_violin.hpp
// Purpose:     2D & 3D Statistical Violin (Gaussian KDE + Box) chart kernel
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
#include "chartplus/utilities/statistics.hpp"

#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chartplus::kernel {

/// @brief Pre-evaluated KDE density curve and summary statistics for one Violin category.
struct ViolinGroup {
    std::string m_label;
    utilities::BoxSummaryStats m_stats;
    std::vector<double> m_grid_y;
    std::vector<double> m_norm_density;  ///< Normalized density in [0.0, 1.0].
    std::optional<render::ColorRgba> m_custom_color;
    bool m_visible = true;
};

/// @brief KDE resolution, bandwidth, and inner-box options for @ref ChartViolin.
struct ViolinOptions {
    std::size_t m_kde_grid_points = 48U;   ///< Evaluation vertices per side [12, 192].
    double m_bandwidth = 0.0;              ///< 0.0 = automatic Silverman rule-of-thumb.
    double m_max_half_width_ratio = 0.40;  ///< Max half-width in slot units [0.10, 0.48].
    bool m_show_inner_box = true;          ///< Draws central IQR bar and median dot inside violin.
    bool m_show_mean_marker = false;       ///< Optional diamond marker at arithmetic mean.
    bool m_show_category_labels = true;
};

/// @brief 2D and 3D Statistical Violin chart kernel combining Gaussian KDE with inner quartiles.
class ChartViolin final : public IChartBase {
public:
    explicit ChartViolin(ChartConfig config = ChartConfig{},
                         ViolinOptions options = ViolinOptions{}) noexcept;
    ~ChartViolin() override = default;

    ChartViolin(const ChartViolin &) = default;
    ChartViolin &operator=(const ChartViolin &) = default;
    ChartViolin(ChartViolin &&) noexcept = default;
    ChartViolin &operator=(ChartViolin &&) noexcept = default;

    /// @brief Updates KDE resolution, bandwidth, and inner box options.
    [[nodiscard]] auto SetOptions(ViolinOptions options) -> std::expected<void, ChartError>;

    [[nodiscard]] const ViolinOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Computes Gaussian KDE density curve and summary stats from raw finite observations.
    [[nodiscard]] auto AddGroupFromSamples(
        std::string_view label,
        std::span<const double> samples,
        std::optional<render::ColorRgba> custom_color = std::nullopt)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Clears all violin groups.
    void ClearGroups() noexcept;

    [[nodiscard]] std::size_t GroupCount() const noexcept { return m_groups.size(); }
    [[nodiscard]] std::span<const ViolinGroup> Groups() const noexcept {
        return std::span<const ViolinGroup>{m_groups};
    }

protected:
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

    [[nodiscard]] bool ShouldRenderNumericXTicks() const noexcept override { return false; }

    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

private:
    void RebuildLegendEntries();

    ViolinOptions m_options;
    std::vector<ViolinGroup> m_groups;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::vector<geometry::ScreenPoint> m_poly_scratch;
};

}  // namespace chartplus::kernel
