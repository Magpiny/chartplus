// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_sunburst.cpp
// Purpose:     Implementation of ChartSunburst (concentric hierarchical partition)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-08
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_sunburst.hpp"

#include "chartplus/kernel/axis_scale.hpp"
#include "chartplus/utilities/color_ramp.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <iterator>
#include <numbers>
#include <string_view>
#include <unordered_map>

namespace chartplus::kernel {

namespace {

constexpr double DEG_TO_RAD = std::numbers::pi / 180.0;
constexpr double TWO_PI = 2.0 * std::numbers::pi;
constexpr std::size_t MAX_SUNBURST_DEPTH = 16U;

template<typename TreeT>
[[nodiscard]] auto build_resolved_tree(std::span<const SunburstNodeSpec> nodes)
    -> std::expected<TreeT, ChartError> {
    if (nodes.empty()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const std::size_t COUNT = nodes.size();
    std::unordered_map<std::string_view, std::size_t> id_to_idx;
    id_to_idx.reserve(COUNT);

    for (std::size_t idx = 0U; idx < COUNT; ++idx) {
        const SunburstNodeSpec &node = nodes[idx];
        if (node.m_id.empty()) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        if (!std::isfinite(node.m_value) || (node.m_value < 0.0)) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        if (!id_to_idx.emplace(node.m_id, idx).second) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
    }

    TreeT tree;
    tree.m_children.resize(COUNT);
    tree.m_totals.assign(COUNT, 0.0);
    tree.m_depths.assign(COUNT, 0U);

    for (std::size_t idx = 0U; idx < COUNT; ++idx) {
        const SunburstNodeSpec &node = nodes[idx];
        if (node.m_parent_id.empty()) {
            tree.m_roots.push_back(idx);
        } else {
            const auto FOUND = id_to_idx.find(node.m_parent_id);
            if (FOUND == id_to_idx.end()) {
                return std::unexpected(ChartError::INVALID_CONFIG);
            }
            if (FOUND->second == idx) {
                return std::unexpected(ChartError::INVALID_CONFIG);
            }
            tree.m_children.at(FOUND->second).push_back(idx);
        }
    }

    if (tree.m_roots.empty()) {
        // Every node had a parent -> guaranteed cycle
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    // Cycle detection (3-color DFS: 0=unvisited, 1=visiting, 2=done) + subtree rollup
    std::vector<std::uint8_t> visit_state(COUNT, 0U);
    std::size_t visited_count = 0U;

    auto dfs = [&](auto &self,
                   std::size_t node_idx,
                   std::size_t depth) -> std::expected<double, ChartError> {
        if (depth >= MAX_SUNBURST_DEPTH) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        if (visit_state.at(node_idx) == 1U) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        if (visit_state.at(node_idx) == 2U) {
            return tree.m_totals.at(node_idx);
        }
        visit_state.at(node_idx) = 1U;
        ++visited_count;

        const SunburstNodeSpec &node = nodes[node_idx];
        if (!node.m_visible) {
            visit_state.at(node_idx) = 2U;
            tree.m_totals.at(node_idx) = 0.0;
            return 0.0;
        }

        tree.m_depths.at(node_idx) = depth;
        tree.m_max_depth = std::max(tree.m_max_depth, depth);

        double child_sum = 0.0;
        for (const std::size_t CHILD_IDX : tree.m_children.at(node_idx)) {
            const auto CHILD_RES = self(self, CHILD_IDX, depth + 1U);
            if (!CHILD_RES) {
                return std::unexpected(CHILD_RES.error());
            }
            child_sum += *CHILD_RES;
        }

        const double TOTAL = std::max(node.m_value, child_sum);
        tree.m_totals.at(node_idx) = TOTAL;
        visit_state.at(node_idx) = 2U;
        return TOTAL;
    };

    for (const std::size_t ROOT_IDX : tree.m_roots) {
        const auto ROOT_RES = dfs(dfs, ROOT_IDX, 0U);
        if (!ROOT_RES) {
            return std::unexpected(ROOT_RES.error());
        }
        tree.m_grand_total += *ROOT_RES;
    }

    if (visited_count != COUNT) {
        // Disconnected cycle unreachable from roots
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (tree.m_grand_total <= 0.0) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    return tree;
}

}  // namespace

ChartSunburst::ChartSunburst(ChartConfig config, SunburstOptions options)
    : ChartBase(std::move(config)), m_options(std::move(options)) {
    ChartConfig adjusted = GetConfig();
    adjusted.m_show_grid = false;
    ChartBase::SetConfig(std::move(adjusted));
    m_options.m_inner_radius_ratio = std::clamp(m_options.m_inner_radius_ratio, 0.0, 0.65);
    m_options.m_ring_gap_px = std::clamp(m_options.m_ring_gap_px, 0.0, 12.0);
    m_options.m_pad_angle_deg = std::clamp(m_options.m_pad_angle_deg, 0.0, 8.0);
}

void ChartSunburst::SetConfig(ChartConfig config) noexcept {
    config.m_show_grid = false;
    ChartBase::SetConfig(std::move(config));
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    std::size_t branch_idx = 0U;
    for (const SunburstNodeSpec &node : m_nodes) {
        if (!node.m_parent_id.empty()) {
            continue;
        }
        if (branch_idx < m_legend_entries.size()) {
            m_legend_entries.at(branch_idx).m_color =
                node.m_custom_color.value_or(THEME.SeriesColor(branch_idx));
        }
        ++branch_idx;
    }
}

void ChartSunburst::SetOptions(SunburstOptions options) noexcept {
    options.m_inner_radius_ratio = std::clamp(options.m_inner_radius_ratio, 0.0, 0.65);
    options.m_ring_gap_px = std::clamp(options.m_ring_gap_px, 0.0, 12.0);
    options.m_pad_angle_deg = std::clamp(options.m_pad_angle_deg, 0.0, 8.0);
    m_options = std::move(options);
}

auto ChartSunburst::AddNode(SunburstNodeSpec node) -> std::expected<std::size_t, ChartError> {
    if (node.m_id.empty()) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (!std::isfinite(node.m_value) || (node.m_value < 0.0)) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    for (const SunburstNodeSpec &existing : m_nodes) {
        if (existing.m_id == node.m_id) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
    }
    const std::size_t NODE_IDX = m_nodes.size();
    m_nodes.push_back(std::move(node));
    m_cached_tree.reset();
    RebuildLegendEntries();
    return NODE_IDX;
}

auto ChartSunburst::SetNodes(std::span<const SunburstNodeSpec> nodes)
    -> std::expected<void, ChartError> {
    auto tree_res = build_resolved_tree<CachedTree>(nodes);
    if (!tree_res) {
        return std::unexpected(tree_res.error());
    }
    m_nodes.assign(nodes.begin(), nodes.end());
    m_cached_tree = std::move(tree_res);
    RebuildLegendEntries();
    return {};
}

auto ChartSunburst::SetNodeVisible(std::size_t node_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    if (node_idx >= m_nodes.size()) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_nodes.at(node_idx).m_visible = visible;
    m_cached_tree.reset();
    if (m_nodes.at(node_idx).m_parent_id.empty()) {
        std::size_t branch_idx = 0U;
        for (std::size_t idx = 0U; idx < m_nodes.size(); ++idx) {
            if (!m_nodes.at(idx).m_parent_id.empty()) {
                continue;
            }
            if (idx == node_idx && branch_idx < m_legend_entries.size()) {
                m_legend_entries.at(branch_idx).m_visible = visible;
                break;
            }
            ++branch_idx;
        }
    }
    return {};
}

auto ChartSunburst::SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    std::size_t branch_idx = 0U;
    for (std::size_t idx = 0U; idx < m_nodes.size(); ++idx) {
        if (!m_nodes.at(idx).m_parent_id.empty()) {
            continue;
        }
        if (branch_idx == item_idx) {
            return SetNodeVisible(idx, visible);
        }
        ++branch_idx;
    }
    return std::unexpected(ChartError::INVALID_CONFIG);
}

void ChartSunburst::ClearNodes() noexcept {
    m_nodes.clear();
    m_legend_entries.clear();
    m_cached_tree.reset();
}

void ChartSunburst::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    std::size_t branch_idx = 0U;
    for (const SunburstNodeSpec &node : m_nodes) {
        if (!node.m_parent_id.empty()) {
            continue;
        }
        const render::ColorRgba COLOR = node.m_custom_color.value_or(THEME.SeriesColor(branch_idx));
        m_legend_entries.push_back(LegendEntry{
            .m_label = node.m_label.empty() ? node.m_id : node.m_label,
            .m_color = COLOR,
            .m_visible = node.m_visible,
        });
        ++branch_idx;
    }
}

auto ChartSunburst::EnsureResolvedTree() const -> std::expected<const CachedTree *, ChartError> {
    if (!m_cached_tree.has_value()) {
        m_cached_tree = build_resolved_tree<CachedTree>(std::span<const SunburstNodeSpec>{m_nodes});
    }
    if (!*m_cached_tree) {
        return std::unexpected(m_cached_tree->error());
    }
    return &(**m_cached_tree);
}

auto ChartSunburst::ComputePrimaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    const auto TREE_RES = EnsureResolvedTree();
    if (!TREE_RES) {
        return std::unexpected(TREE_RES.error());
    }
    return geometry::DataBounds::Create(-1.0, 1.0, -1.0, 1.0)
        .transform_error([](geometry::GeometryError) { return ChartError::GEOMETRY_FAILURE; });
}

auto ChartSunburst::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const auto TREE_RES = EnsureResolvedTree();
    if (!TREE_RES) {
        return std::unexpected(TREE_RES.error());
    }
    const CachedTree &tree = **TREE_RES;

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const double CENTER_X = PLOT_RECT.m_left + (PLOT_RECT.m_width * 0.5);
    const double CENTER_Y = PLOT_RECT.m_top + (PLOT_RECT.m_height * 0.5);
    const double OUTER_R =
        std::max(24.0, (std::min(PLOT_RECT.m_width, PLOT_RECT.m_height) * 0.5) - 10.0);
    const double INNER_R = OUTER_R * m_options.m_inner_radius_ratio;
    const std::size_t RING_COUNT = tree.m_max_depth + 1U;
    const double TOTAL_GAPS =
        m_options.m_ring_gap_px * static_cast<double>(RING_COUNT > 0U ? RING_COUNT - 1U : 0U);
    const double RING_THICKNESS =
        std::max(6.0, (OUTER_R - INNER_R - TOTAL_GAPS) / static_cast<double>(RING_COUNT));
    const double PAD_RAD = m_options.m_pad_angle_deg * DEG_TO_RAD;

    const geometry::ScreenPoint CENTER_PT{.m_x_coord = CENTER_X, .m_y_coord = CENTER_Y};
    const render::StrokeStyle ARC_STROKE{
        .m_color = ctx.m_theme.m_plot_background_color,
        .m_width = 1.1,
        .m_dash = render::LineDashStyle::SOLID,
    };

    auto render_subtree = [&](auto &self,
                              std::size_t node_idx,
                              double start_rad,
                              double sweep_rad,
                              render::ColorRgba branch_color) -> std::expected<void, ChartError> {
        const SunburstNodeSpec &node = m_nodes.at(node_idx);
        const double NODE_TOTAL = tree.m_totals.at(node_idx);
        if (!node.m_visible || NODE_TOTAL <= 0.0 || sweep_rad <= 1e-4) {
            return {};
        }

        const std::size_t DEPTH = tree.m_depths.at(node_idx);
        const double R_IN =
            INNER_R + (static_cast<double>(DEPTH) * (RING_THICKNESS + m_options.m_ring_gap_px));
        const double R_OUT = R_IN + RING_THICKNESS;

        const double DEPTH_SHADE = 1.0 + (0.09 * static_cast<double>(DEPTH));
        const render::ColorRgba ARC_COLOR =
            node.m_custom_color.value_or(ChartTheme::AdjustBrightness(branch_color, DEPTH_SHADE));

        const bool IS_FULL_CIRCLE = sweep_rad >= (TWO_PI - 1e-6);
        const double EFF_PAD = IS_FULL_CIRCLE ? 0.0 : std::min(PAD_RAD, sweep_rad * 0.2);
        const double DRAW_START = start_rad + (EFF_PAD * 0.5);
        const double DRAW_SWEEP = std::max(0.0, sweep_rad - EFF_PAD);

        if (DRAW_SWEEP > 1e-4) {
            const render::FillStyle ARC_FILL{
                .m_color = ARC_COLOR,
                .m_mode = render::FillMode::SOLID,
            };
            const render::StrokeStyle EFF_STROKE =
                IS_FULL_CIRCLE ? render::StrokeStyle{.m_color = render::ColorRgba::TRANSPARENT,
                                                     .m_width = 0.0,
                                                     .m_dash = render::LineDashStyle::SOLID}
                               : ARC_STROKE;
            const render::DrawArcSectorCmd ARC_CMD{
                .m_center = CENTER_PT,
                .m_inner_radius = R_IN,
                .m_outer_radius = R_OUT,
                .m_start_angle_rad = DRAW_START,
                .m_sweep_angle_rad = DRAW_SWEEP,
                .m_fill = ARC_FILL,
                .m_stroke = EFF_STROKE,
            };
            if (!frame.PushArcSector(ARC_CMD)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }

            // Label arc when angular arc length & ring thickness can hold readable text
            const double MID_R = 0.5 * (R_IN + R_OUT);
            const double ARC_LEN_PX = MID_R * DRAW_SWEEP;
            if (m_options.m_show_labels && (ARC_LEN_PX >= 34.0) && (RING_THICKNESS >= 16.0)) {
                const double MID_ANGLE = DRAW_START + (DRAW_SWEEP * 0.5);
                const std::string_view BASE_LABEL = node.m_label.empty()
                                                        ? std::string_view{node.m_id}
                                                        : std::string_view{node.m_label};
                std::array<char, 128> stack_label{};
                std::array<char, 32> val_buf{};
                std::string heap_label{};
                std::string_view text_view = BASE_LABEL;
                if (m_options.m_show_values) {
                    const std::string_view VAL_STR =
                        AxisScale::FormatTickValueTo(std::span<char>{val_buf},
                                                     NODE_TOTAL,
                                                     tree.m_grand_total * 0.05);
                    if ((BASE_LABEL.size() + VAL_STR.size() + 4U) < stack_label.size()) {
                        const auto FMT = std::format_to_n(
                            stack_label.data(), stack_label.size(), "{} ({})", BASE_LABEL, VAL_STR);
                        const auto LEN =
                            static_cast<std::size_t>(std::distance(stack_label.data(), FMT.out));
                        text_view = std::string_view{stack_label.data(), LEN};
                    } else {
                        heap_label = std::format("{} ({})", BASE_LABEL, VAL_STR);
                        text_view = heap_label;
                    }
                }
                // WCAG 2.1 linearized relative-luminance contrast selection
                const utilities::RgbaColor CONTRAST =
                    utilities::contrasting_text_color(utilities::RgbaColor{
                        .m_red = ARC_COLOR.m_red,
                        .m_green = ARC_COLOR.m_green,
                        .m_blue = ARC_COLOR.m_blue,
                        .m_alpha = 255U,
                    });
                const render::ColorRgba LABEL_COLOR = render::ColorRgba::Rgba(CONTRAST.m_red,
                                                                              CONTRAST.m_green,
                                                                              CONTRAST.m_blue,
                                                                              CONTRAST.m_alpha);
                if (!frame.PushText(
                        geometry::ScreenPoint{
                            .m_x_coord = CENTER_X + (MID_R * std::cos(MID_ANGLE)),
                            .m_y_coord = CENTER_Y + (MID_R * std::sin(MID_ANGLE)),
                        },
                        text_view,
                        std::max(7.5, ctx.m_theme.m_axis_label_font_pt - 1.0),
                        LABEL_COLOR,
                        render::TextAlign::CENTER,
                        render::TextBaseline::MIDDLE)) {
                    return std::unexpected(ChartError::RENDER_FAILURE);
                }
            }
        }

        // Partition child arcs proportionally within parent's angular span
        const auto &children = tree.m_children.at(node_idx);
        double child_cursor = start_rad;
        for (const std::size_t CHILD_IDX : children) {
            const double CHILD_TOTAL = tree.m_totals.at(CHILD_IDX);
            if (CHILD_TOTAL <= 0.0) {
                continue;
            }
            const double CHILD_SWEEP = sweep_rad * (CHILD_TOTAL / NODE_TOTAL);
            const auto CHILD_RES = self(self, CHILD_IDX, child_cursor, CHILD_SWEEP, branch_color);
            if (!CHILD_RES) {
                return std::unexpected(CHILD_RES.error());
            }
            child_cursor += CHILD_SWEEP;
        }
        return {};
    };

    double root_cursor = m_options.m_start_angle_deg * DEG_TO_RAD;
    for (std::size_t branch_idx = 0U; branch_idx < tree.m_roots.size(); ++branch_idx) {
        const std::size_t ROOT_IDX = tree.m_roots.at(branch_idx);
        const double ROOT_TOTAL = tree.m_totals.at(ROOT_IDX);
        if (ROOT_TOTAL <= 0.0) {
            continue;
        }
        const double ROOT_SWEEP = TWO_PI * (ROOT_TOTAL / tree.m_grand_total);
        const render::ColorRgba BRANCH_COLOR =
            m_nodes.at(ROOT_IDX).m_custom_color.value_or(ctx.m_theme.SeriesColor(branch_idx));
        const auto RES =
            render_subtree(render_subtree, ROOT_IDX, root_cursor, ROOT_SWEEP, BRANCH_COLOR);
        if (!RES) {
            return std::unexpected(RES.error());
        }
        root_cursor += ROOT_SWEEP;
    }

    return {};
}

}  // namespace chartplus::kernel
