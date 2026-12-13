// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_sankey.hpp
// Purpose:     Directed acyclic Sankey flow diagram chart kernel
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

/// @brief Coloring strategy for Sankey flow ribbons.
enum class SankeyLinkColorMode : std::uint8_t {
    SOURCE = 0,             ///< Inherit source node color.
    TARGET = 1,             ///< Inherit target node color.
    GRADIENT_MIDPOINT = 2,  ///< Blend midpoint between source and target node colors.
};

/// @brief Single node in a @ref ChartSankey directed flow graph.
struct SankeyNodeSpec {
    std::string m_id{};                    ///< Unique non-empty node identifier.
    std::string m_label{};                 ///< Display label (defaults to @ref m_id).
    std::optional<std::size_t> m_layer{};  ///< Optional explicit column layer override.
    std::optional<render::ColorRgba> m_custom_color{};
    bool m_visible = true;
};

/// @brief Directed weighted flow link between two @ref SankeyNodeSpec nodes.
struct SankeyLinkSpec {
    std::string m_source_id{};  ///< Source node ID.
    std::string m_target_id{};  ///< Target node ID (must differ from source; DAG required).
    double m_value = 0.0;       ///< Strictly positive finite flow magnitude.
    std::string m_label{};      ///< Optional flow annotation label.
    std::optional<render::ColorRgba> m_custom_color{};
    bool m_visible = true;
};

/// @brief Layout and visual styling options for @ref ChartSankey.
struct SankeyOptions {
    double m_node_width_px = 18.0;          ///< Width of vertical node bars in pixels.
    double m_node_padding_px = 12.0;        ///< Vertical gap between nodes in the same column.
    double m_link_opacity = 0.44;           ///< Alpha opacity [0.05, 1.0] applied to flow ribbons.
    double m_curvature = 0.50;              ///< Horizontal cubic-Bézier tangent ratio [0.1, 0.9].
    std::size_t m_layout_iterations = 24U;  ///< Barycenter crossing-minimization sweeps.
    bool m_show_labels = true;              ///< Draws node labels adjacent to node bars.
    bool m_show_values = true;              ///< Appends total node flow values to labels.
    SankeyLinkColorMode m_color_mode = SankeyLinkColorMode::SOURCE;
};

/// @brief Directed acyclic Sankey flow diagram kernel.
///
/// Validates DAG acyclicity (Kahn's topological sort), assigns column layers via
/// longest-path depth (or explicit @ref SankeyNodeSpec::m_layer overrides), minimizes
/// ribbon crossings via iterative barycenter sweeps, conserves flow across node ports,
/// and renders smooth cubic-Bézier ribbons without Cartesian X/Y axes.
class ChartSankey final : public ChartBase {
public:
    explicit ChartSankey(ChartConfig config = {}, SankeyOptions options = {});

    void SetConfig(ChartConfig config) noexcept override;
    void SetOptions(SankeyOptions options) noexcept;
    [[nodiscard]] const SankeyOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Adds a single node (rejects empty or duplicate IDs).
    [[nodiscard]] auto AddNode(SankeyNodeSpec node) -> std::expected<std::size_t, ChartError>;

    /// @brief Adds a directed flow link (rejects empty IDs, self-loops, or non-positive values).
    [[nodiscard]] auto AddLink(SankeyLinkSpec link) -> std::expected<std::size_t, ChartError>;

    /// @brief Replaces all nodes and links atomically after validating DAG invariants.
    [[nodiscard]] auto SetGraph(std::span<const SankeyNodeSpec> nodes,
                                std::span<const SankeyLinkSpec> links)
        -> std::expected<void, ChartError>;

    /// @brief Toggles visibility of a node (and its incident links) by node index.
    [[nodiscard]] auto SetNodeVisible(std::size_t node_idx, bool visible) noexcept
        -> std::expected<void, ChartError>;

    /// @brief Toggles visibility of a legend entry (maps to layer-0 / source nodes).
    [[nodiscard]] auto SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
        -> std::expected<void, ChartError> override;

    void Clear() noexcept;

    [[nodiscard]] std::size_t NodeCount() const noexcept { return m_nodes.size(); }
    [[nodiscard]] std::size_t LinkCount() const noexcept { return m_links.size(); }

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
    struct ResolvedLink {
        std::size_t m_source_idx = 0U;
        std::size_t m_target_idx = 0U;
        std::size_t m_spec_idx = 0U;
        double m_value = 0.0;
    };

    struct CachedGraph {
        std::vector<std::size_t> m_layers;
        std::size_t m_layer_count = 0U;
        std::vector<std::vector<std::size_t>> m_layer_nodes;
        std::vector<ResolvedLink> m_active_links;
        std::vector<std::vector<std::size_t>> m_in_links;
        std::vector<std::vector<std::size_t>> m_out_links;
        std::vector<double> m_in_flow;
        std::vector<double> m_out_flow;
        std::vector<double> m_node_flow;
        std::vector<std::size_t> m_legend_node_indices;
    };

    struct LayoutScratch {
        std::vector<std::vector<std::size_t>> m_columns;
        std::vector<std::vector<std::size_t>> m_in_links_sorted;
        std::vector<std::vector<std::size_t>> m_out_links_sorted;
        std::vector<double> m_node_x;
        std::vector<double> m_node_y;
        std::vector<double> m_node_h;
        std::vector<double> m_barycenter;
        std::vector<double> m_link_src_y0;
        std::vector<double> m_link_dst_y0;
        std::vector<double> m_link_thick;
        std::vector<render::ColorRgba> m_node_colors;
        std::vector<geometry::ScreenPoint> m_ribbon;
    };

    void RebuildLegendEntries();
    [[nodiscard]] auto EnsureResolvedGraph() const
        -> std::expected<const CachedGraph *, ChartError>;

    SankeyOptions m_options;
    std::vector<SankeyNodeSpec> m_nodes;
    std::vector<SankeyLinkSpec> m_links;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::optional<std::expected<CachedGraph, ChartError>> m_cached_graph;
    mutable LayoutScratch m_scratch;
};

}  // namespace chartplus::kernel
