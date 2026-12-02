// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_gantt.hpp
// Purpose:     2D & 3D Engineering Gantt Timeline & Milestone chart kernel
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
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Single task bar or milestone event on a @ref ChartGantt timeline.
struct GanttTaskSpec {
    std::string m_label;
    std::string m_group;
    double m_start = 0.0;
    double m_end = 1.0;
    double m_progress = 0.0;  ///< Completion fraction in [0.0, 1.0].
    bool m_is_milestone = false;
    std::vector<std::size_t> m_depends_on;  ///< Indices of predecessor tasks for connector lines.
    std::optional<render::ColorRgba> m_custom_color;

    [[nodiscard]] bool IsValid() const noexcept {
        const bool TIMES_OK = std::isfinite(m_start) && std::isfinite(m_end) &&
                              (m_is_milestone ? (m_end >= m_start) : (m_end > m_start));
        const bool PROG_OK =
            std::isfinite(m_progress) && (m_progress >= 0.0) && (m_progress <= 1.0);
        return TIMES_OK && PROG_OK;
    }
};

/// @brief Visual layout and marker options for @ref ChartGantt.
struct GanttOptions {
    double m_bar_height_ratio =
        0.62;  ///< Fraction of row height occupied by task bar [0.25, 0.90].
    bool m_show_progress_fill = true;
    bool m_show_dependencies = true;
    bool m_show_zebra_rows = true;
    bool m_show_progress_labels = true;
    std::optional<double> m_now_marker_x;  ///< Optional vertical "Today/Now" reference line.
};

/// @brief 2D and 3D Engineering & Operations Gantt Timeline chart kernel.
class ChartGantt final : public IChartBase {
public:
    explicit ChartGantt(ChartConfig config = ChartConfig{},
                        GanttOptions options = GanttOptions{}) noexcept;
    ~ChartGantt() override = default;

    ChartGantt(const ChartGantt &) = default;
    ChartGantt &operator=(const ChartGantt &) = default;
    ChartGantt(ChartGantt &&) noexcept = default;
    ChartGantt &operator=(ChartGantt &&) noexcept = default;

    [[nodiscard]] auto SetOptions(GanttOptions options) -> std::expected<void, ChartError>;
    [[nodiscard]] const GanttOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Appends a validated Gantt task or milestone.
    [[nodiscard]] auto AddTask(GanttTaskSpec task) -> std::expected<std::size_t, ChartError>;

    /// @brief Replaces all tasks after validating timestamps and progress ranges.
    [[nodiscard]] auto SetTasks(std::span<const GanttTaskSpec> tasks)
        -> std::expected<void, ChartError>;

    /// @brief Clears all tasks.
    void ClearTasks() noexcept;

    [[nodiscard]] std::size_t TaskCount() const noexcept { return m_tasks.size(); }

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
    void RebuildLegendEntries();

    GanttOptions m_options;
    std::vector<GanttTaskSpec> m_tasks;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
