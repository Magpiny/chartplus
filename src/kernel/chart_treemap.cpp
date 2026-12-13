// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_treemap.cpp
// Purpose:     Implementation of ChartTreemap (squarified hierarchical partition)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-13
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_treemap.hpp"

#include "chartplus/kernel/axis_scale.hpp"
#include "chartplus/utilities/color_ramp.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <iterator>
#include <limits>
#include <string_view>
#include <unordered_map>

namespace chartplus::kernel {

namespace {

constexpr std::size_t MAX_TREEMAP_DEPTH = 16U;

struct WeightedItem {
    std::size_t m_node_idx = 0U;
    double m_area = 0.0;
};

struct LaidOutTile {
    std::size_t m_node_idx = 0U;
    geometry::RectBounds m_rect{};
};

[[nodiscard]] render::ColorRgba shade_for_depth(render::ColorRgba base,
                                                std::size_t depth) noexcept {
    if (depth == 0U) {
        return base;
    }
    const double RATIO = std::min(0.45, static_cast<double>(depth) * 0.14);
    const auto MIXED = utilities::lerp_rgba(
        utilities::RgbaColor{base.m_red, base.m_green, base.m_blue, base.m_alpha},
        utilities::RgbaColor{245U, 248U, 252U, base.m_alpha},
        RATIO);
    return render::ColorRgba::Rgba(MIXED.m_red, MIXED.m_green, MIXED.m_blue, MIXED.m_alpha);
}

[[nodiscard]] render::ColorRgba darken_color(render::ColorRgba base, double factor) noexcept {
    const double CLAMPED = std::clamp(factor, 0.0, 1.0);
    return render::ColorRgba::Rgba(
        static_cast<std::uint8_t>(std::lround(static_cast<double>(base.m_red) * CLAMPED)),
        static_cast<std::uint8_t>(std::lround(static_cast<double>(base.m_green) * CLAMPED)),
        static_cast<std::uint8_t>(std::lround(static_cast<double>(base.m_blue) * CLAMPED)),
        base.m_alpha);
}

[[nodiscard]] render::ColorRgba contrasting_fg(render::ColorRgba bg) noexcept {
    const auto FG = utilities::contrasting_text_color(
        utilities::RgbaColor{bg.m_red, bg.m_green, bg.m_blue, bg.m_alpha});
    return render::ColorRgba::Rgba(FG.m_red, FG.m_green, FG.m_blue, 255U);
}

[[nodiscard]] double worst_aspect_ratio(double row_sum,
                                        double row_min,
                                        double row_max,
                                        double short_side) noexcept {
    if ((row_sum <= 0.0) || (row_min <= 0.0) || (short_side <= 0.0)) {
        return std::numeric_limits<double>::infinity();
    }
    const double W2 = short_side * short_side;
    const double S2 = row_sum * row_sum;
    return std::max((W2 * row_max) / S2, S2 / (W2 * row_min));
}

void squarify_items(std::span<const WeightedItem> sorted_items,
                    geometry::RectBounds bounds,
                    std::vector<LaidOutTile> &out_tiles) {
    out_tiles.clear();
    if (sorted_items.empty() || (bounds.m_width <= 0.0) || (bounds.m_height <= 0.0)) {
        return;
    }

    std::size_t idx = 0U;
    geometry::RectBounds rem = bounds;

    while ((idx < sorted_items.size()) && (rem.m_width > 0.0) && (rem.m_height > 0.0)) {
        const bool HORIZONTAL_STRIP = (rem.m_width >= rem.m_height);
        const double SHORT_SIDE = HORIZONTAL_STRIP ? rem.m_height : rem.m_width;

        const std::size_t ROW_START = idx;
        double row_sum = sorted_items[idx].m_area;
        double row_min = sorted_items[idx].m_area;
        double row_max = sorted_items[idx].m_area;
        double cur_worst = worst_aspect_ratio(row_sum, row_min, row_max, SHORT_SIDE);
        ++idx;

        while (idx < sorted_items.size()) {
            const double NEXT_A = sorted_items[idx].m_area;
            const double CAND_SUM = row_sum + NEXT_A;
            const double CAND_MIN = std::min(row_min, NEXT_A);
            const double CAND_MAX = std::max(row_max, NEXT_A);
            const double CAND_WORST = worst_aspect_ratio(CAND_SUM, CAND_MIN, CAND_MAX, SHORT_SIDE);
            if (CAND_WORST <= cur_worst) {
                row_sum = CAND_SUM;
                row_min = CAND_MIN;
                row_max = CAND_MAX;
                cur_worst = CAND_WORST;
                ++idx;
            } else {
                break;
            }
        }

        const double STRIP_THICKNESS = (SHORT_SIDE > 0.0) ? (row_sum / SHORT_SIDE) : 0.0;
        if (HORIZONTAL_STRIP) {
            const double CLAMPED_W = std::min(rem.m_width, STRIP_THICKNESS);
            double cursor_y = rem.m_top;
            for (std::size_t k = ROW_START; k < idx; ++k) {
                const double FRAC = (row_sum > 0.0) ? (sorted_items[k].m_area / row_sum) : 0.0;
                const double TILE_H = (k + 1U == idx)
                                          ? std::max(0.0, (rem.m_top + rem.m_height) - cursor_y)
                                          : (rem.m_height * FRAC);
                out_tiles.push_back(LaidOutTile{
                    .m_node_idx = sorted_items[k].m_node_idx,
                    .m_rect =
                        geometry::RectBounds{
                            .m_left = rem.m_left,
                            .m_top = cursor_y,
                            .m_width = CLAMPED_W,
                            .m_height = TILE_H,
                        },
                });
                cursor_y += TILE_H;
            }
            rem.m_left += CLAMPED_W;
            rem.m_width = std::max(0.0, rem.m_width - CLAMPED_W);
        } else {
            const double CLAMPED_H = std::min(rem.m_height, STRIP_THICKNESS);
            double cursor_x = rem.m_left;
            for (std::size_t k = ROW_START; k < idx; ++k) {
                const double FRAC = (row_sum > 0.0) ? (sorted_items[k].m_area / row_sum) : 0.0;
                const double TILE_W = (k + 1U == idx)
                                          ? std::max(0.0, (rem.m_left + rem.m_width) - cursor_x)
                                          : (rem.m_width * FRAC);
                out_tiles.push_back(LaidOutTile{
                    .m_node_idx = sorted_items[k].m_node_idx,
                    .m_rect =
                        geometry::RectBounds{
                            .m_left = cursor_x,
                            .m_top = rem.m_top,
                            .m_width = TILE_W,
                            .m_height = CLAMPED_H,
                        },
                });
                cursor_x += TILE_W;
            }
            rem.m_top += CLAMPED_H;
            rem.m_height = std::max(0.0, rem.m_height - CLAMPED_H);
        }
    }
}

template<typename TreeT>
[[nodiscard]] auto build_resolved_tree(std::span<const TreemapNodeSpec> nodes)
    -> std::expected<TreeT, ChartError> {
    if (nodes.empty()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const std::size_t COUNT = nodes.size();
    std::unordered_map<std::string_view, std::size_t> id_to_idx;
    id_to_idx.reserve(COUNT);

    for (std::size_t idx = 0U; idx < COUNT; ++idx) {
        const TreemapNodeSpec &node = nodes[idx];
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
        const TreemapNodeSpec &node = nodes[idx];
        if (node.m_parent_id.empty()) {
            tree.m_roots.push_back(idx);
        } else {
            const auto FOUND = id_to_idx.find(node.m_parent_id);
            if ((FOUND == id_to_idx.end()) || (FOUND->second == idx)) {
                return std::unexpected(ChartError::INVALID_CONFIG);
            }
            tree.m_children.at(FOUND->second).push_back(idx);
        }
    }

    if (tree.m_roots.empty()) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    std::vector<std::uint8_t> visit_state(COUNT, 0U);
    std::size_t visited_count = 0U;

    auto dfs = [&](auto &self,
                   std::size_t node_idx,
                   std::size_t depth) -> std::expected<double, ChartError> {
        if (depth >= MAX_TREEMAP_DEPTH) {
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

        const TreemapNodeSpec &node = nodes[node_idx];
        tree.m_depths.at(node_idx) = depth;
        if (node.m_visible) {
            tree.m_max_depth = std::max(tree.m_max_depth, depth);
        }

        double child_sum = 0.0;
        for (const std::size_t CHILD_IDX : tree.m_children.at(node_idx)) {
            const auto CHILD_RES = self(self, CHILD_IDX, depth + 1U);
            if (!CHILD_RES) {
                return std::unexpected(CHILD_RES.error());
            }
            child_sum += *CHILD_RES;
        }

        const double TOTAL = !node.m_visible ? 0.0
                                             : (tree.m_children.at(node_idx).empty()
                                                    ? node.m_value
                                                    : std::max(node.m_value, child_sum));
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
        // Unreachable cycle component
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    return tree;
}

}  // namespace

ChartTreemap::ChartTreemap(ChartConfig config, TreemapOptions options)
    : ChartBase(std::move(config)), m_options(options) {
    m_options.m_outer_padding_px = std::clamp(m_options.m_outer_padding_px, 0.0, 24.0);
    m_options.m_inner_padding_px = std::clamp(m_options.m_inner_padding_px, 0.0, 16.0);
    m_options.m_header_height_px = std::clamp(m_options.m_header_height_px, 12.0, 40.0);
    m_options.m_border_width_px = std::clamp(m_options.m_border_width_px, 0.0, 4.0);
}

void ChartTreemap::SetConfig(ChartConfig config) noexcept {
    ChartBase::SetConfig(std::move(config));
    RebuildLegendEntries();
}

void ChartTreemap::SetOptions(TreemapOptions options) noexcept {
    options.m_outer_padding_px = std::clamp(options.m_outer_padding_px, 0.0, 24.0);
    options.m_inner_padding_px = std::clamp(options.m_inner_padding_px, 0.0, 16.0);
    options.m_header_height_px = std::clamp(options.m_header_height_px, 12.0, 40.0);
    options.m_border_width_px = std::clamp(options.m_border_width_px, 0.0, 4.0);
    m_options = options;
}

auto ChartTreemap::AddNode(TreemapNodeSpec node) -> std::expected<std::size_t, ChartError> {
    if (node.m_id.empty() || !std::isfinite(node.m_value) || (node.m_value < 0.0)) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    for (const auto &existing : m_nodes) {
        if (existing.m_id == node.m_id) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
    }
    const std::size_t IDX = m_nodes.size();
    m_nodes.push_back(std::move(node));
    m_cached_tree.reset();
    RebuildLegendEntries();
    return IDX;
}

auto ChartTreemap::SetNodes(std::span<const TreemapNodeSpec> nodes)
    -> std::expected<void, ChartError> {
    auto validated = build_resolved_tree<CachedTree>(nodes);
    if (!validated) {
        return std::unexpected(validated.error());
    }
    m_nodes.assign(nodes.begin(), nodes.end());
    m_cached_tree.emplace(std::move(*validated));
    RebuildLegendEntries();
    return {};
}

auto ChartTreemap::SetNodeVisible(std::size_t node_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    if (node_idx >= m_nodes.size()) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_nodes.at(node_idx).m_visible = visible;
    m_cached_tree.reset();
    RebuildLegendEntries();
    return {};
}

auto ChartTreemap::SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    std::size_t root_ordinal = 0U;
    for (std::size_t idx = 0U; idx < m_nodes.size(); ++idx) {
        if (m_nodes.at(idx).m_parent_id.empty()) {
            if (root_ordinal == item_idx) {
                return SetNodeVisible(idx, visible);
            }
            ++root_ordinal;
        }
    }
    return std::unexpected(ChartError::INVALID_CONFIG);
}

void ChartTreemap::ClearNodes() noexcept {
    m_nodes.clear();
    m_legend_entries.clear();
    m_cached_tree.reset();
}

void ChartTreemap::RebuildLegendEntries() {
    m_legend_entries.clear();
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    std::size_t root_ordinal = 0U;
    for (const auto &node : m_nodes) {
        if (node.m_parent_id.empty()) {
            const render::ColorRgba COLOR =
                node.m_custom_color.value_or(THEME.SeriesColor(root_ordinal));
            m_legend_entries.push_back(LegendEntry{
                .m_label = node.m_label.empty() ? node.m_id : node.m_label,
                .m_color = COLOR,
                .m_visible = node.m_visible,
            });
            ++root_ordinal;
        }
    }
}

auto ChartTreemap::EnsureResolvedTree() const -> std::expected<const CachedTree *, ChartError> {
    if (!m_cached_tree.has_value()) {
        m_cached_tree.emplace(build_resolved_tree<CachedTree>(m_nodes));
    }
    if (!m_cached_tree->has_value()) {
        return std::unexpected(m_cached_tree->error());
    }
    return &(**m_cached_tree);
}

auto ChartTreemap::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    const auto TREE_RES = EnsureResolvedTree();
    if (!TREE_RES) {
        return std::unexpected(TREE_RES.error());
    }
    return geometry::DataBounds::Create(0.0, 1.0, 0.0, 1.0).value();
}

auto ChartTreemap::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const auto TREE_RES = EnsureResolvedTree();
    if (!TREE_RES) {
        return std::unexpected(TREE_RES.error());
    }
    const CachedTree &tree = **TREE_RES;
    if (tree.m_grand_total <= 0.0) {
        return {};
    }

    const geometry::RectBounds PLOT = ctx.m_effective_viewport.GetPlotRect();
    const geometry::RectBounds STAGE{
        .m_left = PLOT.m_left + 4.0,
        .m_top = PLOT.m_top + 4.0,
        .m_width = std::max(8.0, PLOT.m_width - 8.0),
        .m_height = std::max(8.0, PLOT.m_height - 8.0),
    };

    const render::StrokeStyle TILE_BORDER{
        .m_color = ctx.m_theme.m_background_color,
        .m_width = m_options.m_border_width_px,
    };

    std::array<char, 64U> val_buf{};

    auto render_group = [&](auto &self,
                            std::span<const std::size_t> child_indices,
                            geometry::RectBounds region,
                            std::optional<render::ColorRgba> inherited_color,
                            std::size_t depth) -> std::expected<void, ChartError> {
        if ((region.m_width <= 2.0) || (region.m_height <= 2.0) || child_indices.empty()) {
            return {};
        }

        double total_val = 0.0;
        std::vector<WeightedItem> items;
        items.reserve(child_indices.size());
        for (const std::size_t N_IDX : child_indices) {
            const double VAL = tree.m_totals.at(N_IDX);
            if (m_nodes.at(N_IDX).m_visible && (VAL > 0.0)) {
                total_val += VAL;
                items.push_back(WeightedItem{.m_node_idx = N_IDX, .m_area = VAL});
            }
        }
        if (items.empty() || (total_val <= 0.0)) {
            return {};
        }

        std::ranges::stable_sort(items, [](const WeightedItem &lhs, const WeightedItem &rhs) {
            return lhs.m_area > rhs.m_area;
        });

        const double REGION_AREA = region.m_width * region.m_height;
        for (auto &item : items) {
            item.m_area = (item.m_area / total_val) * REGION_AREA;
        }

        std::vector<LaidOutTile> tiles;
        tiles.reserve(items.size());
        squarify_items(items, region, tiles);

        for (std::size_t t_idx = 0U; t_idx < tiles.size(); ++t_idx) {
            const std::size_t N_IDX = tiles.at(t_idx).m_node_idx;
            const TreemapNodeSpec &node = m_nodes.at(N_IDX);
            const geometry::RectBounds &raw_rect = tiles.at(t_idx).m_rect;

            const double HALF_GAP = m_options.m_inner_padding_px * 0.5;
            const geometry::RectBounds TILE_RECT{
                .m_left = raw_rect.m_left + HALF_GAP,
                .m_top = raw_rect.m_top + HALF_GAP,
                .m_width = std::max(1.0, raw_rect.m_width - m_options.m_inner_padding_px),
                .m_height = std::max(1.0, raw_rect.m_height - m_options.m_inner_padding_px),
            };

            // Determine root palette color or inherit from ancestor
            render::ColorRgba base_color{};
            if (node.m_custom_color.has_value()) {
                base_color = *node.m_custom_color;
            } else if (inherited_color.has_value()) {
                base_color = *inherited_color;
            } else {
                // Find root ordinal for consistent legend coloring
                std::size_t root_ord = 0U;
                for (std::size_t r_idx = 0U; r_idx < tree.m_roots.size(); ++r_idx) {
                    if (tree.m_roots.at(r_idx) == N_IDX) {
                        root_ord = r_idx;
                        break;
                    }
                }
                base_color = ctx.m_theme.SeriesColor(root_ord);
            }

            const auto &children = tree.m_children.at(N_IDX);
            bool has_visible_children = false;
            for (const std::size_t C_IDX : children) {
                if (m_nodes.at(C_IDX).m_visible && (tree.m_totals.at(C_IDX) > 0.0)) {
                    has_visible_children = true;
                    break;
                }
            }

            if (has_visible_children) {
                const render::ColorRgba GROUP_BG = darken_color(base_color, 0.52);
                const render::FillStyle GROUP_FILL{
                    .m_color = GROUP_BG,
                    .m_mode = render::FillMode::SOLID,
                };
                if (!frame.PushRect(TILE_RECT, GROUP_FILL, TILE_BORDER)) {
                    return std::unexpected(ChartError::RENDER_FAILURE);
                }

                double top_inset = m_options.m_outer_padding_px;
                if (m_options.m_show_group_headers &&
                    (TILE_RECT.m_height >= (m_options.m_header_height_px + 14.0)) &&
                    (TILE_RECT.m_width >= 42.0)) {
                    const std::string_view HEADER_LABEL = node.m_label.empty()
                                                              ? std::string_view{node.m_id}
                                                              : std::string_view{node.m_label};
                    const double FONT_PT = std::max(8.5, ctx.m_theme.m_axis_label_font_pt);
                    if (!frame.PushText(
                            geometry::ScreenPoint{
                                .m_x_coord = TILE_RECT.m_left + m_options.m_outer_padding_px + 2.0,
                                .m_y_coord = TILE_RECT.m_top + (m_options.m_header_height_px * 0.5),
                            },
                            HEADER_LABEL,
                            FONT_PT,
                            contrasting_fg(GROUP_BG),
                            render::TextAlign::LEFT,
                            render::TextBaseline::MIDDLE)) {
                        return std::unexpected(ChartError::RENDER_FAILURE);
                    }
                    top_inset = m_options.m_header_height_px;
                }

                const geometry::RectBounds INNER_RECT{
                    .m_left = TILE_RECT.m_left + m_options.m_outer_padding_px,
                    .m_top = TILE_RECT.m_top + top_inset,
                    .m_width =
                        std::max(0.0, TILE_RECT.m_width - (2.0 * m_options.m_outer_padding_px)),
                    .m_height =
                        std::max(0.0,
                                 TILE_RECT.m_height - top_inset - m_options.m_outer_padding_px),
                };
                const auto SUB_RES = self(self, children, INNER_RECT, base_color, depth + 1U);
                if (!SUB_RES) {
                    return std::unexpected(SUB_RES.error());
                }
            } else {
                const render::ColorRgba LEAF_COLOR = node.m_custom_color.has_value()
                                                         ? *node.m_custom_color
                                                         : shade_for_depth(base_color, depth);
                const render::FillStyle LEAF_FILL{
                    .m_color = LEAF_COLOR,
                    .m_mode = render::FillMode::SOLID,
                };
                if (!frame.PushRect(TILE_RECT, LEAF_FILL, TILE_BORDER)) {
                    return std::unexpected(ChartError::RENDER_FAILURE);
                }

                if (m_options.m_show_labels && (TILE_RECT.m_width >= 38.0) &&
                    (TILE_RECT.m_height >= 20.0)) {
                    const std::string_view LABEL = node.m_label.empty()
                                                       ? std::string_view{node.m_id}
                                                       : std::string_view{node.m_label};
                    const render::ColorRgba FG = contrasting_fg(LEAF_COLOR);
                    const double FONT_PT = std::max(8.5, ctx.m_theme.m_axis_label_font_pt);
                    const bool DRAW_VALUE = m_options.m_show_values && (TILE_RECT.m_height >= 36.0);

                    const double CENTER_X = TILE_RECT.m_left + (0.5 * TILE_RECT.m_width);
                    const double CENTER_Y = TILE_RECT.m_top + (0.5 * TILE_RECT.m_height);
                    const double LABEL_Y = DRAW_VALUE ? (CENTER_Y - (FONT_PT * 0.65)) : CENTER_Y;

                    const double EST_LABEL_W = static_cast<double>(LABEL.size()) * (FONT_PT * 0.60);
                    if (EST_LABEL_W <= (TILE_RECT.m_width - 8.0)) {
                        if (!frame.PushText(geometry::ScreenPoint{.m_x_coord = CENTER_X,
                                                                  .m_y_coord = LABEL_Y},
                                            LABEL,
                                            FONT_PT,
                                            FG,
                                            render::TextAlign::CENTER,
                                            render::TextBaseline::MIDDLE)) {
                            return std::unexpected(ChartError::RENDER_FAILURE);
                        }
                    }

                    if (DRAW_VALUE) {
                        const std::string_view VAL_STR =
                            AxisScale::FormatTickValueTo(std::span<char>{val_buf},
                                                         tree.m_totals.at(N_IDX),
                                                         std::max(0.1, tree.m_grand_total * 0.05));
                        const double VAL_FONT = std::max(7.5, FONT_PT * 0.88);
                        const double EST_VAL_W =
                            static_cast<double>(VAL_STR.size()) * (VAL_FONT * 0.60);
                        if (EST_VAL_W <= (TILE_RECT.m_width - 8.0)) {
                            const render::ColorRgba VAL_COLOR =
                                render::ColorRgba::Rgba(FG.m_red, FG.m_green, FG.m_blue, 215U);
                            if (!frame.PushText(
                                    geometry::ScreenPoint{
                                        .m_x_coord = CENTER_X,
                                        .m_y_coord = CENTER_Y + (FONT_PT * 0.65),
                                    },
                                    VAL_STR,
                                    VAL_FONT,
                                    VAL_COLOR,
                                    render::TextAlign::CENTER,
                                    render::TextBaseline::MIDDLE)) {
                                return std::unexpected(ChartError::RENDER_FAILURE);
                            }
                        }
                    }
                }
            }
        }
        return {};
    };

    return render_group(render_group, tree.m_roots, STAGE, std::nullopt, 0U);
}

}  // namespace chartplus::kernel
