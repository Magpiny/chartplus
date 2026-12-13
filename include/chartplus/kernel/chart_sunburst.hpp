// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_sunburst.hpp
// Purpose:     Hierarchical concentric Sunburst partition chart kernel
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

/// @brief Single hierarchical node in a @ref ChartSunburst tree.
struct SunburstNodeSpec {
    std::string m_id{};         ///< Unique non-empty node identifier.
    std::string m_parent_id{};  ///< Parent node ID, or empty string for top-level (ring 0) nodes.
    std::string m_label{};      ///< Display label (defaults to @ref m_id when empty).
    double m_value = 0.0;       ///< Non-negative leaf or explicit node value.
    std::optional<render::ColorRgba> m_custom_color = std::nullopt;
    bool m_visible = true;
};

/// @brief Layout and styling options for @ref ChartSunburst.
struct SunburstOptions {
    double m_inner_radius_ratio = 0.22;  ///< Center hole ratio in [0.0, 0.65].
    double m_start_angle_deg = -90.0;    ///< Starting angle in degrees (-90.0 = 12 o'clock).
    double m_ring_gap_px = 2.0;          ///< Radial gap between consecutive hierarchy rings.
    double m_pad_angle_deg = 0.8;        ///< Angular gap between sibling arcs.
    bool m_show_labels = true;           ///< Draws labels on arcs wide enough to fit text.
    bool m_show_values = false;          ///< Appends numeric values to arc labels.
};

/// @brief Hierarchical multi-ring concentric Sunburst partition chart kernel.
///
/// Validates unique node IDs, parent references, non-negative finite values, and
/// cycle-free tree structure. Top-level branches receive distinct theme colors and
/// deeper descendant rings automatically inherit progressively lightened shades of
/// their ancestor branch color unless overridden via @ref SunburstNodeSpec::m_custom_color.
class ChartSunburst final : public ChartBase {
public:
    explicit ChartSunburst(ChartConfig config = {}, SunburstOptions options = {});

    void SetConfig(ChartConfig config) noexcept override;
    void SetOptions(SunburstOptions options) noexcept;
    [[nodiscard]] const SunburstOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Adds a single node to the hierarchy (rejects duplicate IDs or negative/non-finite
    /// values).
    [[nodiscard]] auto AddNode(SunburstNodeSpec node) -> std::expected<std::size_t, ChartError>;

    /// @brief Replaces the entire node list atomically after validating all nodes.
    [[nodiscard]] auto SetNodes(std::span<const SunburstNodeSpec> nodes)
        -> std::expected<void, ChartError>;

    /// @brief Toggles visibility of a node (and its subtree) by index.
    [[nodiscard]] auto SetNodeVisible(std::size_t node_idx, bool visible) noexcept
        -> std::expected<void, ChartError>;

    /// @brief Toggles visibility of a top-level root branch by legend entry index.
    [[nodiscard]] auto SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
        -> std::expected<void, ChartError> override;

    void ClearNodes() noexcept;

    [[nodiscard]] std::size_t NodeCount() const noexcept { return m_nodes.size(); }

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
    struct CachedTree {
        std::vector<std::size_t> m_roots;
        std::vector<std::vector<std::size_t>> m_children;
        std::vector<double> m_totals;
        std::vector<std::size_t> m_depths;
        std::size_t m_max_depth = 0U;
        double m_grand_total = 0.0;
    };

    void RebuildLegendEntries();
    [[nodiscard]] auto EnsureResolvedTree() const -> std::expected<const CachedTree *, ChartError>;

    SunburstOptions m_options;
    std::vector<SunburstNodeSpec> m_nodes;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::optional<std::expected<CachedTree, ChartError>> m_cached_tree;
};

}  // namespace chartplus::kernel
