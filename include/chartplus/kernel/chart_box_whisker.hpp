// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_box_whisker.hpp
// Purpose:     2D & 3D Statistical Box-and-Whisker (Tukey + Notched) kernel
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

/// @brief Single statistical group rendered as a Box-and-Whisker column.
struct BoxWhiskerGroup {
    std::string m_label;
    utilities::BoxSummaryStats m_stats;
    std::optional<render::ColorRgba> m_custom_color;
    bool m_visible = true;
};

/// @brief Visual and statistical fence options for @ref ChartBoxWhisker.
struct BoxWhiskerOptions {
    double m_whisker_iqr_factor = 1.5;  ///< Tukey fence multiplier (standard 1.5).
    double m_box_width_ratio = 0.52;    ///< Fraction of category slot width [0.15, 0.85].
    double m_cap_width_ratio = 0.55;    ///< Whisker T-cap width relative to box width.
    bool m_notched = false;             ///< Draws 95% median confidence interval notches.
    bool m_show_mean_marker = true;     ///< Emits diamond marker at arithmetic mean.
    bool m_show_outliers = true;        ///< Emits outlier circle markers beyond Tukey fences.
    bool m_show_category_labels = true;
};

/// @brief 2D and 3D Statistical Box-and-Whisker chart kernel.
/// @details Backed by Boost.Math univariate statistics via @ref utilities::compute_box_summary.
class ChartBoxWhisker final : public IChartBase {
public:
    explicit ChartBoxWhisker(ChartConfig config = ChartConfig{},
                             BoxWhiskerOptions options = BoxWhiskerOptions{}) noexcept;
    ~ChartBoxWhisker() override = default;

    ChartBoxWhisker(const ChartBoxWhisker &) = default;
    ChartBoxWhisker &operator=(const ChartBoxWhisker &) = default;
    ChartBoxWhisker(ChartBoxWhisker &&) noexcept = default;
    ChartBoxWhisker &operator=(ChartBoxWhisker &&) noexcept = default;

    /// @brief Updates visual styling and Tukey fence configuration.
    [[nodiscard]] auto SetOptions(BoxWhiskerOptions options) -> std::expected<void, ChartError>;

    [[nodiscard]] const BoxWhiskerOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Computes Tukey five-number summary + outliers from raw observations and adds a group.
    [[nodiscard]] auto AddGroupFromSamples(
        std::string_view label,
        std::span<const double> samples,
        std::optional<render::ColorRgba> custom_color = std::nullopt)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Adds a group directly from a pre-computed @ref utilities::BoxSummaryStats summary.
    [[nodiscard]] auto AddGroupSummary(BoxWhiskerGroup group)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Removes all groups.
    void ClearGroups() noexcept;

    [[nodiscard]] std::size_t GroupCount() const noexcept { return m_groups.size(); }
    [[nodiscard]] std::span<const BoxWhiskerGroup> Groups() const noexcept {
        return std::span<const BoxWhiskerGroup>{m_groups};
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

    BoxWhiskerOptions m_options;
    std::vector<BoxWhiskerGroup> m_groups;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
