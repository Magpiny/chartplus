// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_waterfall.hpp
// Purpose:     2D & 3D Financial & Engineering Variance Waterfall chart kernel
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

/// @brief Semantic role of an individual step in @ref ChartWaterfall.
enum class WaterfallStepKind : std::uint8_t {
    DELTA = 0,  ///< Incremental positive or negative change floating from prior cumulative level.
    SUBTOTAL = 1,  ///< Intermediate cumulative anchor bar rooted at zero.
    TOTAL = 2,     ///< Final summary anchor bar rooted at zero.
};

/// @brief Single step entry for @ref ChartWaterfall.
struct WaterfallStep {
    std::string m_label;
    double m_value = 0.0;  ///< Used as delta for DELTA steps; ignored (auto-summed) for
                           ///< SUBTOTAL/TOTAL unless m_use_explicit_total.
    WaterfallStepKind m_kind = WaterfallStepKind::DELTA;
    bool m_use_explicit_total = false;  ///< When true on SUBTOTAL/TOTAL, anchors at @ref m_value.
    std::optional<render::ColorRgba> m_custom_color;
};

/// @brief Layout, connector, and color options for @ref ChartWaterfall.
struct WaterfallOptions {
    double m_bar_width_ratio = 0.62;
    bool m_show_connectors = true;
    bool m_show_value_labels = true;
    bool m_show_category_labels = true;
    std::optional<render::ColorRgba> m_positive_color_override;
    std::optional<render::ColorRgba> m_negative_color_override;
    std::optional<render::ColorRgba> m_total_color_override;
};

/// @brief 2D and 3D Variance Bridge Waterfall chart kernel.
class ChartWaterfall final : public IChartBase {
public:
    explicit ChartWaterfall(ChartConfig config = ChartConfig{},
                            WaterfallOptions options = WaterfallOptions{}) noexcept;
    ~ChartWaterfall() override = default;

    ChartWaterfall(const ChartWaterfall &) = default;
    ChartWaterfall &operator=(const ChartWaterfall &) = default;
    ChartWaterfall(ChartWaterfall &&) noexcept = default;
    ChartWaterfall &operator=(ChartWaterfall &&) noexcept = default;

    void SetOptions(WaterfallOptions options);
    [[nodiscard]] const WaterfallOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Replaces all waterfall steps after validating finite values.
    [[nodiscard]] auto SetSteps(std::span<const WaterfallStep> steps)
        -> std::expected<void, ChartError>;

    /// @brief Appends a single waterfall step.
    [[nodiscard]] auto AddStep(WaterfallStep step) -> std::expected<std::size_t, ChartError>;

    /// @brief Clears all waterfall steps.
    void ClearSteps() noexcept;

    [[nodiscard]] std::size_t StepCount() const noexcept { return m_steps.size(); }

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

    WaterfallOptions m_options;
    std::vector<WaterfallStep> m_steps;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
