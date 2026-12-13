// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_sankey.cpp
// Purpose:     Implementation of ChartSankey (directed acyclic flow diagram)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-13
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_sankey.hpp"

#include "chartplus/kernel/axis_scale.hpp"
#include "chartplus/utilities/color_ramp.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <iterator>
#include <queue>
#include <string_view>
#include <unordered_map>

namespace chartplus::kernel {

namespace {

constexpr std::size_t BEZIER_STEPS = 24U;
constexpr std::size_t MAX_SANKEY_LAYERS = 64U;

[[nodiscard]] render::ColorRgba blend_midpoint(render::ColorRgba lhs,
                                               render::ColorRgba rhs,
                                               std::uint8_t alpha) noexcept {
    const auto MID =
        utilities::lerp_rgba(utilities::RgbaColor{lhs.m_red, lhs.m_green, lhs.m_blue, 255U},
                             utilities::RgbaColor{rhs.m_red, rhs.m_green, rhs.m_blue, 255U},
                             0.5);
    return render::ColorRgba::Rgba(MID.m_red, MID.m_green, MID.m_blue, alpha);
}

[[nodiscard]] constexpr double eval_cubic_bezier(
    double p0, double p1, double p2, double p3, double t_param) noexcept {
    const double U = 1.0 - t_param;
    const double UU = U * U;
    const double TT = t_param * t_param;
    return (UU * U * p0) + (3.0 * UU * t_param * p1) + (3.0 * U * TT * p2) + (TT * t_param * p3);
}

template<typename GraphT, typename LinkT>
[[nodiscard]] auto build_resolved_graph(std::span<const SankeyNodeSpec> nodes,
                                        std::span<const SankeyLinkSpec> links)
    -> std::expected<GraphT, ChartError> {
    if (nodes.empty() || links.empty()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const std::size_t NODE_COUNT = nodes.size();
    std::unordered_map<std::string_view, std::size_t> id_to_idx;
    id_to_idx.reserve(NODE_COUNT);

    for (std::size_t idx = 0U; idx < NODE_COUNT; ++idx) {
        if (nodes[idx].m_id.empty()) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        if (!id_to_idx.emplace(nodes[idx].m_id, idx).second) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        if (nodes[idx].m_layer.has_value() && (*nodes[idx].m_layer >= MAX_SANKEY_LAYERS)) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
    }

    GraphT graph;
    graph.m_in_flow.assign(NODE_COUNT, 0.0);
    graph.m_out_flow.assign(NODE_COUNT, 0.0);
    graph.m_node_flow.assign(NODE_COUNT, 0.0);
    graph.m_layers.assign(NODE_COUNT, 0U);

    std::vector<std::vector<std::size_t>> adj(NODE_COUNT);
    std::vector<std::size_t> in_degree(NODE_COUNT, 0U);

    for (std::size_t link_idx = 0U; link_idx < links.size(); ++link_idx) {
        const SankeyLinkSpec &spec = links[link_idx];
        if (!std::isfinite(spec.m_value) || (spec.m_value <= 0.0)) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        const auto SRC_IT = id_to_idx.find(spec.m_source_id);
        const auto DST_IT = id_to_idx.find(spec.m_target_id);
        if ((SRC_IT == id_to_idx.end()) || (DST_IT == id_to_idx.end())) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        const std::size_t SRC = SRC_IT->second;
        const std::size_t DST = DST_IT->second;
        if (SRC == DST) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }

        // Validate DAG acyclicity across the full structural graph
        adj.at(SRC).push_back(DST);
        ++in_degree.at(DST);

        if (spec.m_visible && nodes[SRC].m_visible && nodes[DST].m_visible) {
            graph.m_active_links.push_back(LinkT{
                .m_source_idx = SRC,
                .m_target_idx = DST,
                .m_spec_idx = link_idx,
                .m_value = spec.m_value,
            });
            graph.m_out_flow.at(SRC) += spec.m_value;
            graph.m_in_flow.at(DST) += spec.m_value;
        }
    }

    // Kahn's topological sort + longest-path layering
    std::queue<std::size_t> ready;
    for (std::size_t idx = 0U; idx < NODE_COUNT; ++idx) {
        if (in_degree.at(idx) == 0U) {
            ready.push(idx);
        }
    }

    std::vector<std::size_t> topo_order;
    topo_order.reserve(NODE_COUNT);
    while (!ready.empty()) {
        const std::size_t CUR = ready.front();
        ready.pop();
        topo_order.push_back(CUR);
        for (const std::size_t NEXT : adj.at(CUR)) {
            if (graph.m_layers.at(NEXT) < graph.m_layers.at(CUR) + 1U) {
                graph.m_layers.at(NEXT) = graph.m_layers.at(CUR) + 1U;
            }
            if (--in_degree.at(NEXT) == 0U) {
                ready.push(NEXT);
            }
        }
    }

    if (topo_order.size() != NODE_COUNT) {
        // Cycle detected in directed graph
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    // Apply explicit layer overrides if specified
    for (std::size_t idx = 0U; idx < NODE_COUNT; ++idx) {
        if (nodes[idx].m_layer.has_value()) {
            graph.m_layers.at(idx) = *nodes[idx].m_layer;
        }
        graph.m_node_flow.at(idx) = std::max(graph.m_in_flow.at(idx), graph.m_out_flow.at(idx));
    }

    std::size_t max_layer = 0U;
    for (std::size_t idx = 0U; idx < NODE_COUNT; ++idx) {
        if (graph.m_layers.at(idx) >= MAX_SANKEY_LAYERS) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        max_layer = std::max(max_layer, graph.m_layers.at(idx));
    }

    graph.m_layer_count = max_layer + 1U;
    graph.m_layer_nodes.resize(graph.m_layer_count);

    for (std::size_t idx = 0U; idx < NODE_COUNT; ++idx) {
        if (graph.m_layers.at(idx) == 0U) {
            graph.m_legend_node_indices.push_back(idx);
        }
        if (nodes[idx].m_visible && (graph.m_node_flow.at(idx) > 0.0)) {
            graph.m_layer_nodes.at(graph.m_layers.at(idx)).push_back(idx);
        }
    }

    if (graph.m_legend_node_indices.empty()) {
        for (std::size_t idx = 0U; idx < NODE_COUNT; ++idx) {
            graph.m_legend_node_indices.push_back(idx);
        }
    }

    graph.m_in_links.resize(NODE_COUNT);
    graph.m_out_links.resize(NODE_COUNT);
    for (std::size_t l_idx = 0U; l_idx < graph.m_active_links.size(); ++l_idx) {
        const auto &link = graph.m_active_links.at(l_idx);
        graph.m_out_links.at(link.m_source_idx).push_back(l_idx);
        graph.m_in_links.at(link.m_target_idx).push_back(l_idx);
    }

    return graph;
}

}  // namespace

ChartSankey::ChartSankey(ChartConfig config, SankeyOptions options)
    : ChartBase(std::move(config)), m_options(options) {
    m_options.m_node_width_px = std::clamp(m_options.m_node_width_px, 4.0, 64.0);
    m_options.m_node_padding_px = std::clamp(m_options.m_node_padding_px, 2.0, 48.0);
    m_options.m_link_opacity = std::clamp(m_options.m_link_opacity, 0.05, 1.0);
    m_options.m_curvature = std::clamp(m_options.m_curvature, 0.1, 0.9);
    m_options.m_layout_iterations = std::clamp<std::size_t>(m_options.m_layout_iterations, 0U, 64U);
}

void ChartSankey::SetConfig(ChartConfig config) noexcept {
    ChartBase::SetConfig(std::move(config));
    RebuildLegendEntries();
}

void ChartSankey::SetOptions(SankeyOptions options) noexcept {
    options.m_node_width_px = std::clamp(options.m_node_width_px, 4.0, 64.0);
    options.m_node_padding_px = std::clamp(options.m_node_padding_px, 2.0, 48.0);
    options.m_link_opacity = std::clamp(options.m_link_opacity, 0.05, 1.0);
    options.m_curvature = std::clamp(options.m_curvature, 0.1, 0.9);
    options.m_layout_iterations = std::clamp<std::size_t>(options.m_layout_iterations, 0U, 64U);
    m_options = options;
}

auto ChartSankey::AddNode(SankeyNodeSpec node) -> std::expected<std::size_t, ChartError> {
    if (node.m_id.empty()) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (node.m_layer.has_value() && (*node.m_layer >= MAX_SANKEY_LAYERS)) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    for (const auto &existing : m_nodes) {
        if (existing.m_id == node.m_id) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
    }
    const std::size_t IDX = m_nodes.size();
    m_nodes.push_back(std::move(node));
    m_cached_graph.reset();
    RebuildLegendEntries();
    return IDX;
}

auto ChartSankey::AddLink(SankeyLinkSpec link) -> std::expected<std::size_t, ChartError> {
    if (link.m_source_id.empty() || link.m_target_id.empty() ||
        (link.m_source_id == link.m_target_id)) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (!std::isfinite(link.m_value) || (link.m_value <= 0.0)) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t IDX = m_links.size();
    m_links.push_back(std::move(link));
    m_cached_graph.reset();
    RebuildLegendEntries();
    return IDX;
}

auto ChartSankey::SetGraph(std::span<const SankeyNodeSpec> nodes,
                           std::span<const SankeyLinkSpec> links)
    -> std::expected<void, ChartError> {
    auto validated = build_resolved_graph<CachedGraph, ResolvedLink>(nodes, links);
    if (!validated) {
        return std::unexpected(validated.error());
    }
    m_nodes.assign(nodes.begin(), nodes.end());
    m_links.assign(links.begin(), links.end());
    m_cached_graph.emplace(std::move(*validated));
    RebuildLegendEntries();
    return {};
}

auto ChartSankey::SetNodeVisible(std::size_t node_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    if (node_idx >= m_nodes.size()) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_nodes.at(node_idx).m_visible = visible;
    m_cached_graph.reset();
    RebuildLegendEntries();
    return {};
}

auto ChartSankey::SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    const auto GRAPH_RES = EnsureResolvedGraph();
    if (!GRAPH_RES) {
        if (item_idx >= m_nodes.size()) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        return SetNodeVisible(item_idx, visible);
    }
    const auto &legend_indices = (*GRAPH_RES)->m_legend_node_indices;
    if (item_idx >= legend_indices.size()) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    return SetNodeVisible(legend_indices.at(item_idx), visible);
}

void ChartSankey::Clear() noexcept {
    m_nodes.clear();
    m_links.clear();
    m_legend_entries.clear();
    m_cached_graph.reset();
}

void ChartSankey::RebuildLegendEntries() {
    m_legend_entries.clear();
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    const auto GRAPH_RES = EnsureResolvedGraph();
    if (GRAPH_RES) {
        const auto &legend_nodes = (*GRAPH_RES)->m_legend_node_indices;
        m_legend_entries.reserve(legend_nodes.size());
        for (const std::size_t NODE_IDX : legend_nodes) {
            const SankeyNodeSpec &node = m_nodes.at(NODE_IDX);
            const render::ColorRgba COLOR =
                node.m_custom_color.value_or(THEME.SeriesColor(NODE_IDX));
            m_legend_entries.push_back(LegendEntry{
                .m_label = node.m_label.empty() ? node.m_id : node.m_label,
                .m_color = COLOR,
                .m_visible = node.m_visible,
            });
        }
        return;
    }

    // Fallback before links are attached
    m_legend_entries.reserve(m_nodes.size());
    for (std::size_t idx = 0U; idx < m_nodes.size(); ++idx) {
        const SankeyNodeSpec &node = m_nodes.at(idx);
        const render::ColorRgba COLOR = node.m_custom_color.value_or(THEME.SeriesColor(idx));
        m_legend_entries.push_back(LegendEntry{
            .m_label = node.m_label.empty() ? node.m_id : node.m_label,
            .m_color = COLOR,
            .m_visible = node.m_visible,
        });
    }
}

auto ChartSankey::EnsureResolvedGraph() const -> std::expected<const CachedGraph *, ChartError> {
    if (!m_cached_graph.has_value()) {
        m_cached_graph.emplace(build_resolved_graph<CachedGraph, ResolvedLink>(m_nodes, m_links));
    }
    if (!m_cached_graph->has_value()) {
        return std::unexpected(m_cached_graph->error());
    }
    return &(**m_cached_graph);
}

auto ChartSankey::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    const auto GRAPH_RES = EnsureResolvedGraph();
    if (!GRAPH_RES) {
        return std::unexpected(GRAPH_RES.error());
    }
    return geometry::DataBounds::Create(0.0, 1.0, 0.0, 1.0).value();
}

auto ChartSankey::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const auto GRAPH_RES = EnsureResolvedGraph();
    if (!GRAPH_RES) {
        return std::unexpected(GRAPH_RES.error());
    }
    const CachedGraph &graph = **GRAPH_RES;
    if (graph.m_active_links.empty()) {
        return {};
    }

    const geometry::RectBounds PLOT = ctx.m_effective_viewport.GetPlotRect();
    const double SIDE_PAD = m_options.m_show_labels ? 16.0 : 8.0;
    const double TOP_PAD = 8.0;
    const double BOT_PAD = 8.0;
    const double USABLE_W = std::max(40.0, PLOT.m_width - (2.0 * SIDE_PAD));
    const double USABLE_H = std::max(40.0, PLOT.m_height - TOP_PAD - BOT_PAD);
    const double NODE_W = std::min(m_options.m_node_width_px, USABLE_W * 0.12);
    const double ORIGIN_X = PLOT.m_left + SIDE_PAD;
    const double ORIGIN_Y = PLOT.m_top + TOP_PAD;

    // Reuse scratch buffers across frames (zero per-frame heap churn)
    auto &columns = m_scratch.m_columns;
    columns.clear();
    for (const auto &col : graph.m_layer_nodes) {
        if (!col.empty()) {
            columns.push_back(col);
        }
    }
    if (columns.empty()) {
        return {};
    }

    const std::size_t NODE_COUNT = m_nodes.size();
    const std::size_t COL_COUNT = columns.size();

    // Compute common vertical flow scale so the tallest column fits cleanly in USABLE_H
    double flow_scale = 1e30;
    for (const auto &col : columns) {
        double col_flow = 0.0;
        for (const std::size_t N_IDX : col) {
            col_flow += graph.m_node_flow.at(N_IDX);
        }
        const double TOTAL_PAD =
            (col.size() > 1U) ? (static_cast<double>(col.size() - 1U) * m_options.m_node_padding_px)
                              : 0.0;
        const double AVAIL_H = std::max(16.0, USABLE_H - TOTAL_PAD);
        if (col_flow > 0.0) {
            flow_scale = std::min(flow_scale, AVAIL_H / col_flow);
        }
    }
    if (!std::isfinite(flow_scale) || (flow_scale <= 0.0)) {
        return {};
    }

    auto &in_links = m_scratch.m_in_links_sorted;
    auto &out_links = m_scratch.m_out_links_sorted;
    in_links.resize(NODE_COUNT);
    out_links.resize(NODE_COUNT);
    for (std::size_t n_idx = 0U; n_idx < NODE_COUNT; ++n_idx) {
        in_links.at(n_idx).assign(graph.m_in_links.at(n_idx).begin(),
                                  graph.m_in_links.at(n_idx).end());
        out_links.at(n_idx).assign(graph.m_out_links.at(n_idx).begin(),
                                   graph.m_out_links.at(n_idx).end());
    }

    auto &node_x = m_scratch.m_node_x;
    auto &node_y = m_scratch.m_node_y;
    auto &node_h = m_scratch.m_node_h;
    node_x.assign(NODE_COUNT, 0.0);
    node_y.assign(NODE_COUNT, 0.0);
    node_h.assign(NODE_COUNT, 0.0);

    const double COL_STEP =
        (COL_COUNT > 1U) ? ((USABLE_W - NODE_W) / static_cast<double>(COL_COUNT - 1U)) : 0.0;

    auto stack_column = [&](std::size_t col_idx) {
        const auto &col = columns.at(col_idx);
        double total_h = 0.0;
        for (const std::size_t N_IDX : col) {
            node_h.at(N_IDX) = std::max(4.0, graph.m_node_flow.at(N_IDX) * flow_scale);
            total_h += node_h.at(N_IDX);
        }
        const double TOTAL_PAD =
            (col.size() > 1U) ? (static_cast<double>(col.size() - 1U) * m_options.m_node_padding_px)
                              : 0.0;
        double cur_y = ORIGIN_Y + std::max(0.0, (USABLE_H - (total_h + TOTAL_PAD)) * 0.5);
        const double COL_X = ORIGIN_X + (static_cast<double>(col_idx) * COL_STEP);
        for (const std::size_t N_IDX : col) {
            node_x.at(N_IDX) = COL_X;
            node_y.at(N_IDX) = cur_y;
            cur_y += node_h.at(N_IDX) + m_options.m_node_padding_px;
        }
    };

    for (std::size_t col_idx = 0U; col_idx < COL_COUNT; ++col_idx) {
        stack_column(col_idx);
    }

    // Iterative forward/backward barycenter sweeps to minimize ribbon crossings
    auto &barycenter = m_scratch.m_barycenter;
    barycenter.assign(NODE_COUNT, 0.0);
    for (std::size_t iter = 0U; iter < m_options.m_layout_iterations; ++iter) {
        // Forward sweep (left to right)
        for (std::size_t col_idx = 1U; col_idx < COL_COUNT; ++col_idx) {
            auto &col = columns.at(col_idx);
            for (const std::size_t N_IDX : col) {
                double weighted_sum = 0.0;
                double weight_total = 0.0;
                for (const std::size_t L_IDX : in_links.at(N_IDX)) {
                    const auto &link = graph.m_active_links.at(L_IDX);
                    const double SRC_MID =
                        node_y.at(link.m_source_idx) + (0.5 * node_h.at(link.m_source_idx));
                    weighted_sum += SRC_MID * link.m_value;
                    weight_total += link.m_value;
                }
                barycenter.at(N_IDX) = (weight_total > 0.0)
                                           ? (weighted_sum / weight_total)
                                           : (node_y.at(N_IDX) + (0.5 * node_h.at(N_IDX)));
            }
            std::ranges::stable_sort(col, [&](std::size_t lhs, std::size_t rhs) {
                return barycenter.at(lhs) < barycenter.at(rhs);
            });
            stack_column(col_idx);
        }

        // Backward sweep (right to left)
        for (std::size_t rev = COL_COUNT; rev-- > 1U;) {
            const std::size_t COL_IDX = rev - 1U;
            auto &col = columns.at(COL_IDX);
            for (const std::size_t N_IDX : col) {
                double weighted_sum = 0.0;
                double weight_total = 0.0;
                for (const std::size_t L_IDX : out_links.at(N_IDX)) {
                    const auto &link = graph.m_active_links.at(L_IDX);
                    const double DST_MID =
                        node_y.at(link.m_target_idx) + (0.5 * node_h.at(link.m_target_idx));
                    weighted_sum += DST_MID * link.m_value;
                    weight_total += link.m_value;
                }
                barycenter.at(N_IDX) = (weight_total > 0.0)
                                           ? (weighted_sum / weight_total)
                                           : (node_y.at(N_IDX) + (0.5 * node_h.at(N_IDX)));
            }
            std::ranges::stable_sort(col, [&](std::size_t lhs, std::size_t rhs) {
                return barycenter.at(lhs) < barycenter.at(rhs);
            });
            stack_column(COL_IDX);
        }
    }

    // Sort outgoing and incoming port order by target/source Y so adjacent ribbons never cross
    for (std::size_t n_idx = 0U; n_idx < NODE_COUNT; ++n_idx) {
        std::ranges::stable_sort(out_links.at(n_idx), [&](std::size_t lhs, std::size_t rhs) {
            return node_y.at(graph.m_active_links.at(lhs).m_target_idx) <
                   node_y.at(graph.m_active_links.at(rhs).m_target_idx);
        });
        std::ranges::stable_sort(in_links.at(n_idx), [&](std::size_t lhs, std::size_t rhs) {
            return node_y.at(graph.m_active_links.at(lhs).m_source_idx) <
                   node_y.at(graph.m_active_links.at(rhs).m_source_idx);
        });
    }

    // Assign stacked vertical port offsets for each link
    const std::size_t ACTIVE_LINKS = graph.m_active_links.size();
    auto &link_src_y0 = m_scratch.m_link_src_y0;
    auto &link_dst_y0 = m_scratch.m_link_dst_y0;
    auto &link_thick = m_scratch.m_link_thick;
    link_src_y0.assign(ACTIVE_LINKS, 0.0);
    link_dst_y0.assign(ACTIVE_LINKS, 0.0);
    link_thick.assign(ACTIVE_LINKS, 0.0);

    for (std::size_t n_idx = 0U; n_idx < NODE_COUNT; ++n_idx) {
        const double NODE_FLOW = graph.m_node_flow.at(n_idx);
        if (NODE_FLOW <= 0.0) {
            continue;
        }
        double out_cursor = node_y.at(n_idx);
        for (const std::size_t L_IDX : out_links.at(n_idx)) {
            const double H =
                (graph.m_active_links.at(L_IDX).m_value / NODE_FLOW) * node_h.at(n_idx);
            link_src_y0.at(L_IDX) = out_cursor;
            link_thick.at(L_IDX) = std::max(1.0, H);
            out_cursor += H;
        }
        double in_cursor = node_y.at(n_idx);
        for (const std::size_t L_IDX : in_links.at(n_idx)) {
            const double H =
                (graph.m_active_links.at(L_IDX).m_value / NODE_FLOW) * node_h.at(n_idx);
            link_dst_y0.at(L_IDX) = in_cursor;
            in_cursor += H;
        }
    }

    // Resolve node colors
    auto &node_colors = m_scratch.m_node_colors;
    node_colors.resize(NODE_COUNT);
    for (std::size_t n_idx = 0U; n_idx < NODE_COUNT; ++n_idx) {
        node_colors.at(n_idx) =
            m_nodes.at(n_idx).m_custom_color.value_or(ctx.m_theme.SeriesColor(n_idx));
    }

    // 1. Emit smooth cubic-Bézier flow ribbons
    const auto LINK_ALPHA = static_cast<std::uint8_t>(
        std::clamp(std::lround(m_options.m_link_opacity * 255.0), 12L, 255L));
    auto &ribbon_scratch = m_scratch.m_ribbon;
    ribbon_scratch.resize((BEZIER_STEPS + 1U) * 2U);

    for (std::size_t l_idx = 0U; l_idx < ACTIVE_LINKS; ++l_idx) {
        const auto &link = graph.m_active_links.at(l_idx);
        const SankeyLinkSpec &spec = m_links.at(link.m_spec_idx);

        const double X0 = node_x.at(link.m_source_idx) + NODE_W;
        const double X1 = node_x.at(link.m_target_idx);
        const double DX = X1 - X0;
        const double CX0 = X0 + (DX * m_options.m_curvature);
        const double CX1 = X1 - (DX * m_options.m_curvature);

        const double SY0 = link_src_y0.at(l_idx);
        const double DY0 = link_dst_y0.at(l_idx);
        const double THICK = link_thick.at(l_idx);
        const double SY1 = SY0 + THICK;
        const double DY1 = DY0 + THICK;

        for (std::size_t step = 0U; step <= BEZIER_STEPS; ++step) {
            const double T_VAL = static_cast<double>(step) / static_cast<double>(BEZIER_STEPS);
            const double PX = eval_cubic_bezier(X0, CX0, CX1, X1, T_VAL);
            const double TOP_Y = eval_cubic_bezier(SY0, SY0, DY0, DY0, T_VAL);
            ribbon_scratch.at(step) = geometry::ScreenPoint{.m_x_coord = PX, .m_y_coord = TOP_Y};
        }
        for (std::size_t step = 0U; step <= BEZIER_STEPS; ++step) {
            const std::size_t REV_STEP = BEZIER_STEPS - step;
            const double T_VAL = static_cast<double>(REV_STEP) / static_cast<double>(BEZIER_STEPS);
            const double PX = eval_cubic_bezier(X0, CX0, CX1, X1, T_VAL);
            const double BOT_Y = eval_cubic_bezier(SY1, SY1, DY1, DY1, T_VAL);
            ribbon_scratch.at(BEZIER_STEPS + 1U + step) =
                geometry::ScreenPoint{.m_x_coord = PX, .m_y_coord = BOT_Y};
        }

        render::ColorRgba fill_color{};
        if (spec.m_custom_color.has_value()) {
            const auto C = *spec.m_custom_color;
            fill_color = render::ColorRgba::Rgba(C.m_red, C.m_green, C.m_blue, LINK_ALPHA);
        } else if (m_options.m_color_mode == SankeyLinkColorMode::TARGET) {
            const auto C = node_colors.at(link.m_target_idx);
            fill_color = render::ColorRgba::Rgba(C.m_red, C.m_green, C.m_blue, LINK_ALPHA);
        } else if (m_options.m_color_mode == SankeyLinkColorMode::GRADIENT_MIDPOINT) {
            fill_color = blend_midpoint(node_colors.at(link.m_source_idx),
                                        node_colors.at(link.m_target_idx),
                                        LINK_ALPHA);
        } else {
            const auto C = node_colors.at(link.m_source_idx);
            fill_color = render::ColorRgba::Rgba(C.m_red, C.m_green, C.m_blue, LINK_ALPHA);
        }

        const render::FillStyle RIBBON_FILL{
            .m_color = fill_color,
            .m_mode = render::FillMode::SOLID,
        };
        const render::StrokeStyle NO_STROKE{
            .m_color = render::ColorRgba::TRANSPARENT,
            .m_width = 0.0,
        };
        if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{ribbon_scratch},
                               RIBBON_FILL,
                               NO_STROKE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    // 2. Emit node bars and crisp labels
    const render::StrokeStyle NODE_BORDER{
        .m_color = ctx.m_theme.m_background_color,
        .m_width = 1.0,
    };
    const double LABEL_FONT_PT = std::max(8.5, ctx.m_theme.m_axis_label_font_pt);

    std::array<char, 96U> label_buf{};
    std::array<char, 32U> val_buf{};

    for (std::size_t col_idx = 0U; col_idx < COL_COUNT; ++col_idx) {
        const bool IS_RIGHTMOST = (col_idx + 1U == COL_COUNT) && (COL_COUNT > 1U);
        for (const std::size_t N_IDX : columns.at(col_idx)) {
            const geometry::RectBounds BAR{
                .m_left = node_x.at(N_IDX),
                .m_top = node_y.at(N_IDX),
                .m_width = NODE_W,
                .m_height = node_h.at(N_IDX),
            };
            const render::FillStyle BAR_FILL{
                .m_color = node_colors.at(N_IDX),
                .m_mode = render::FillMode::SOLID,
            };
            if (!frame.PushRect(BAR, BAR_FILL, NODE_BORDER)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }

            if (m_options.m_show_labels && (node_h.at(N_IDX) >= 10.0)) {
                const SankeyNodeSpec &node = m_nodes.at(N_IDX);
                const std::string_view BASE_NAME = node.m_label.empty()
                                                       ? std::string_view{node.m_id}
                                                       : std::string_view{node.m_label};
                std::string_view text_to_draw = BASE_NAME;
                if (m_options.m_show_values) {
                    const double NODE_FLOW_VAL = graph.m_node_flow.at(N_IDX);
                    const std::string_view VAL_STR =
                        AxisScale::FormatTickValueTo(std::span<char>{val_buf},
                                                     NODE_FLOW_VAL,
                                                     std::max(0.1, NODE_FLOW_VAL * 0.05));
                    const auto FMT_RES =
                        std::format_to_n(label_buf.data(),
                                         static_cast<std::ptrdiff_t>(label_buf.size()),
                                         "{} ({})",
                                         BASE_NAME,
                                         VAL_STR);
                    text_to_draw = std::string_view{
                        label_buf.data(),
                        static_cast<std::size_t>(std::distance(label_buf.data(), FMT_RES.out)),
                    };
                }

                const render::TextAlign ALIGN =
                    IS_RIGHTMOST ? render::TextAlign::RIGHT : render::TextAlign::LEFT;
                const double TEXT_X =
                    IS_RIGHTMOST ? (BAR.m_left - 6.0) : (BAR.m_left + BAR.m_width + 6.0);
                const double TEXT_Y = BAR.m_top + (0.5 * BAR.m_height);

                if (!frame.PushText(geometry::ScreenPoint{.m_x_coord = TEXT_X, .m_y_coord = TEXT_Y},
                                    text_to_draw,
                                    LABEL_FONT_PT,
                                    ctx.m_theme.m_title_color,
                                    ALIGN,
                                    render::TextBaseline::MIDDLE)) {
                    return std::unexpected(ChartError::RENDER_FAILURE);
                }
            }
        }
    }

    return {};
}

}  // namespace chartplus::kernel
