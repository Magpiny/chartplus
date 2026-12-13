// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_composite.hpp
// Purpose:     Multi-chart composite overlay kernel (e.g., Candlestick + Line)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/transform.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/render/frame_list.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <span>
#include <vector>

namespace chartplus::kernel {

/// @brief Selects which vertical axis a child layer in @ref ChartComposite binds to.
enum class CompositeYAxis : std::uint8_t {
    PRIMARY = 0,    ///< Renders against the primary (left) Y-axis.
    SECONDARY = 1,  ///< Renders against the secondary (right) Y-axis.
};

/// @brief Descriptor for one child chart layer inside @ref ChartComposite.
struct CompositeLayer {
    std::shared_ptr<IChartBase> m_chart;               ///< Non-null child chart kernel.
    CompositeYAxis m_y_axis{CompositeYAxis::PRIMARY};  ///< Target vertical axis binding.
    bool m_visible{true};                              ///< Visibility toggle for this layer.
};

/// @brief Multi-chart composite overlay kernel combining arbitrary Cartesian charts on one plot.
/// @details Unions primary/secondary data bounds and legends across an ordered stack of child
///          @ref IChartBase kernels (rendered back-to-front onto the shared @ref
///          render::FrameList). Enables combinations such as Candlestick + Moving Average Lines
///          (SMA/EMA), Candlestick + Volume Bars, Scatter + Regression Line, or Histogram + Density
///          Curve inside a single chart frame and a single @ref ui::wx::wxChartPlusCtrl.
class ChartComposite final : public IChartBase {
public:
    /// @brief Constructs an empty composite overlay chart with shared frame configuration.
    explicit ChartComposite(ChartConfig config = ChartConfig{}) noexcept;
    ~ChartComposite() override = default;

    ChartComposite(const ChartComposite &) = default;
    ChartComposite &operator=(const ChartComposite &) = default;
    ChartComposite(ChartComposite &&) noexcept = default;
    ChartComposite &operator=(ChartComposite &&) noexcept = default;

    /// @brief Appends a child chart layer rendered in insertion order (back-to-front).
    /// @param chart Non-null child chart (must not be @c this).
    /// @param y_axis Primary (left) or Secondary (right) Y-axis binding.
    /// @return Zero-based layer index, or @ref ChartError::INVALID_CONFIG on null/self chart.
    [[nodiscard]] auto AddLayer(std::shared_ptr<IChartBase> chart,
                                CompositeYAxis y_axis = CompositeYAxis::PRIMARY)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Toggles visibility of a child layer and refreshes merged legend entries.
    [[nodiscard]] auto SetLayerVisible(std::size_t layer_idx, bool visible)
        -> std::expected<void, ChartError>;

    /// @brief Returns whether the specified layer is currently visible.
    [[nodiscard]] bool IsLayerVisible(std::size_t layer_idx) const noexcept;

    /// @brief Rebuilds merged legend entries after mutating any child chart's series.
    void RefreshLayers();

    /// @brief Removes all child layers and legend entries.
    void ClearLayers() noexcept;

    /// @brief Returns the number of registered child layers.
    [[nodiscard]] std::size_t LayerCount() const noexcept { return m_layers.size(); }

    /// @brief Returns a read-only view of all registered layers.
    [[nodiscard]] std::span<const CompositeLayer> Layers() const noexcept {
        return std::span<const CompositeLayer>{m_layers};
    }

    /// @brief Returns merged legend entries from all registered child layers.
    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

    [[nodiscard]] auto SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
        -> std::expected<void, ChartError> override;

protected:
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    [[nodiscard]] auto ComputeSecondaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    [[nodiscard]] std::size_t ActiveSampleCount() const noexcept override;

    [[nodiscard]] bool ShouldRenderCartesianPlane() const noexcept override;
    [[nodiscard]] bool ShouldRenderNumericXTicks() const noexcept override;
    [[nodiscard]] bool ShouldRenderNumericYTicks() const noexcept override;

    [[nodiscard]] double ComputeAdditionalLeftMarginPx(
        const ChartTheme &scaled_theme) const noexcept override;

    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

private:
    void RebuildLegendEntries();

    std::vector<CompositeLayer> m_layers;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
