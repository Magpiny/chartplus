// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_pie.hpp
// Purpose:     2D & 3D Pie and Annular Doughnut chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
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
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace chartplus::kernel {

/// @brief Single slice entry for a Pie or Annular Doughnut chart.
struct PieSliceSpec {
    std::string m_label;
    double m_value = 0.0;
    std::optional<render::ColorRgba> m_custom_color;
    bool m_exploded = false;
    bool m_visible = true;
};

/// @brief Geometry and label configuration for ChartPie.
struct PieChartOptions {
    double m_inner_radius_ratio = 0.0;  ///< 0.0 = solid Pie; (0.0, 0.85] = Annular Doughnut.
    double m_start_angle_deg = -90.0;   ///< -90.0 starts first slice at 12 o'clock.
    double m_explode_offset_px = 12.0;
    double m_extrude_depth_px = 18.0;
    bool m_show_slice_labels = true;
    bool m_show_percentages = true;
};

/// @brief 2D and 3D Radial Pie & Annular Doughnut chart kernel.
class ChartPie final : public IChartBase {
public:
    explicit ChartPie(ChartConfig config = ChartConfig{},
                      PieChartOptions options = PieChartOptions{}) noexcept;
    ~ChartPie() override = default;

    ChartPie(const ChartPie &) = default;
    ChartPie &operator=(const ChartPie &) = default;
    ChartPie(ChartPie &&) noexcept = default;
    ChartPie &operator=(ChartPie &&) noexcept = default;

    void SetConfig(ChartConfig config) noexcept override;

    /// @brief Updates inner radius ratio, start angle, explosion offset, and label options.
    void SetOptions(PieChartOptions options) noexcept { m_options = options; }

    /// @brief Sets optional KPI title and subtitle rendered inside a hollow doughnut opening.
    void SetCenterLabels(std::string_view title, std::string_view subtitle = {}) {
        m_center_label = std::string{title};
        m_center_sublabel = std::string{subtitle};
    }

    /// @brief Returns active pie/doughnut options.
    [[nodiscard]] const PieChartOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Appends a slice to the pie or doughnut chart.
    [[nodiscard]] auto AddSlice(PieSliceSpec slice) -> std::expected<std::size_t, ChartError>;

    /// @brief Replaces all slices at once.
    [[nodiscard]] auto SetSlices(std::span<const PieSliceSpec> slices)
        -> std::expected<void, ChartError>;

    /// @brief Toggles visibility of a slice (recomputes total percentage automatically).
    [[nodiscard]] auto SetSliceVisible(std::size_t slice_idx, bool visible) noexcept
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
        -> std::expected<void, ChartError> override {
        return SetSliceVisible(item_idx, visible);
    }

    /// @brief Removes all slices.
    void ClearSlices() noexcept;

    [[nodiscard]] std::size_t SliceCount() const noexcept { return m_slices.size(); }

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
    struct ResolvedSliceScratch {
        std::string_view m_label;
        double m_fraction = 0.0;
        double m_start_rad = 0.0;
        double m_sweep_rad = 0.0;
        geometry::ScreenPoint m_center;
        render::ColorRgba m_color;
    };

    void RebuildLegendEntries();

    PieChartOptions m_options;
    std::string m_center_label;
    std::string m_center_sublabel;
    std::vector<PieSliceSpec> m_slices;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::vector<ResolvedSliceScratch> m_resolved_scratch;
    mutable std::vector<std::size_t> m_depth_order_scratch;
};

}  // namespace chartplus::kernel
