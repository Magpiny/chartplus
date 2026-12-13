// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_funnel.hpp
// Purpose:     2D & 3D Operations & Conversion Pipeline Funnel chart kernel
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

/// @brief Geometric transition style between consecutive funnel stages.
enum class FunnelStyle : std::uint8_t {
    TAPERED = 0,  ///< Smooth trapezoid stages tapering from each stage's width to the next.
    STEPPED = 1,  ///< Centered horizontal bars separated by crisp stage gaps.
};

/// @brief Single stage entry in a conversion or operations pipeline funnel.
struct FunnelStageSpec {
    std::string m_label;
    double m_value = 0.0;
    std::optional<render::ColorRgba> m_custom_color;

    [[nodiscard]] bool IsValid() const noexcept {
        return std::isfinite(m_value) && (m_value >= 0.0);
    }
};

/// @brief Visual layout, neck width, and conversion-rate label options for @ref ChartFunnel.
struct FunnelOptions {
    FunnelStyle m_style = FunnelStyle::TAPERED;
    double m_min_neck_ratio =
        0.14;  ///< Minimum normalized bottom width [0.05, 0.50] for readability.
    double m_stage_gap_px = 4.0;
    bool m_show_values = true;
    bool m_show_conversion_pct = true;
};

/// @brief 2D and 3D Operations & Conversion Pipeline Funnel chart kernel.
class ChartFunnel final : public IChartBase {
public:
    explicit ChartFunnel(ChartConfig config = ChartConfig{},
                         FunnelOptions options = FunnelOptions{}) noexcept;
    ~ChartFunnel() override = default;

    ChartFunnel(const ChartFunnel &) = default;
    ChartFunnel &operator=(const ChartFunnel &) = default;
    ChartFunnel(ChartFunnel &&) noexcept = default;
    ChartFunnel &operator=(ChartFunnel &&) noexcept = default;

    void SetConfig(ChartConfig config) noexcept override;

    [[nodiscard]] auto SetOptions(FunnelOptions options) -> std::expected<void, ChartError>;
    [[nodiscard]] const FunnelOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Replaces all funnel stages after validating non-negative finite magnitudes.
    [[nodiscard]] auto SetStages(std::span<const FunnelStageSpec> stages)
        -> std::expected<void, ChartError>;

    /// @brief Appends a single validated funnel stage.
    [[nodiscard]] auto AddStage(FunnelStageSpec stage) -> std::expected<std::size_t, ChartError>;

    /// @brief Toggles visibility of a funnel stage by index.
    [[nodiscard]] auto SetStageVisible(std::size_t stage_idx, bool visible) noexcept
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
        -> std::expected<void, ChartError> override {
        return SetStageVisible(item_idx, visible);
    }

    /// @brief Removes all funnel stages.
    void ClearStages() noexcept;

    [[nodiscard]] std::size_t StageCount() const noexcept { return m_stages.size(); }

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

    FunnelOptions m_options;
    std::vector<FunnelStageSpec> m_stages;
    std::vector<std::uint8_t> m_stage_visible;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
