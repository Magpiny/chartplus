// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_treemap.hpp
// Purpose:     Squarified hierarchical space-filling Treemap chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-13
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
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Single hierarchical node in a @ref ChartTreemap tree.
struct TreemapNodeSpec {
    std::string m_id{};         ///< Unique non-empty node identifier.
    std::string m_parent_id{};  ///< Parent node ID, or empty string for top-level roots.
    std::string m_label{};      ///< Display label (defaults to @ref m_id when empty).
    double m_value = 0.0;       ///< Non-negative leaf or explicit node value.
    std::optional<render::ColorRgba> m_custom_color{};
    bool m_visible = true;
};

/// @brief Layout and styling options for @ref ChartTreemap.
struct TreemapOptions {
    double m_outer_padding_px = 4.0;   ///< Padding inside parent group containers.
    double m_inner_padding_px = 2.0;   ///< Gap between sibling tiles.
    double m_header_height_px = 20.0;  ///< Title strip height for branch containers.
    double m_border_width_px = 1.0;    ///< Tile outline width in pixels.
    bool m_show_group_headers = true;  ///< Draws category header bars on non-leaf groups.
    bool m_show_labels = true;         ///< Draws labels inside tiles large enough to fit text.
    bool m_show_values = true;         ///< Draws formatted numeric values inside leaf tiles.
};

/// @brief Squarified hierarchical space-filling Treemap chart kernel.
///
/// Validates unique node IDs, parent references, non-negative finite values, and
/// cycle-free tree structure, then partitions the plot stage using the
/// Bruls-Huizing-van Wijk squarified layout algorithm to minimize tile aspect ratios.
class ChartTreemap final : public ChartBase {
public:
    explicit ChartTreemap(ChartConfig config = {}, TreemapOptions options = {});

    void SetConfig(ChartConfig config) noexcept override;
    void SetOptions(TreemapOptions options) noexcept;
    [[nodiscard]] const TreemapOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Adds a single node to the hierarchy (rejects empty/duplicate IDs or negative values).
    [[nodiscard]] auto AddNode(TreemapNodeSpec node) -> std::expected<std::size_t, ChartError>;

    /// @brief Replaces the entire node list atomically after validating all nodes.
    [[nodiscard]] auto SetNodes(std::span<const TreemapNodeSpec> nodes)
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
    struct WeightedItem {
        std::size_t m_node_idx = 0U;
        double m_area = 0.0;
    };

    struct LaidOutTile {
        std::size_t m_node_idx = 0U;
        geometry::RectBounds m_rect{};
    };

    struct DepthScratch {
        std::vector<WeightedItem> m_items;
        std::vector<LaidOutTile> m_tiles;
    };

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

    TreemapOptions m_options;
    std::vector<TreemapNodeSpec> m_nodes;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::optional<std::expected<CachedTree, ChartError>> m_cached_tree;
    mutable std::vector<DepthScratch> m_depth_scratch;
};

}  // namespace chartplus::kernel
