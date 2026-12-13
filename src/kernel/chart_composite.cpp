// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_composite.cpp
// Purpose:     Implementation of ChartComposite multi-chart overlay kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_composite.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>

namespace chartplus::kernel {

ChartComposite::ChartComposite(ChartConfig config) noexcept : IChartBase(std::move(config)) {}

auto ChartComposite::AddLayer(std::shared_ptr<IChartBase> chart, CompositeYAxis y_axis)
    -> std::expected<std::size_t, ChartError> {
    if ((chart == nullptr) || (chart.get() == this)) {
        return std::unexpected{ChartError::INVALID_CONFIG};
    }

    const std::size_t LAYER_IDX = m_layers.size();
    m_layers.push_back(CompositeLayer{
        .m_chart = std::move(chart),
        .m_y_axis = y_axis,
        .m_visible = true,
    });
    RebuildLegendEntries();
    return LAYER_IDX;
}

auto ChartComposite::SetLayerVisible(std::size_t layer_idx, bool visible)
    -> std::expected<void, ChartError> {
    if (layer_idx >= m_layers.size()) {
        return std::unexpected{ChartError::INVALID_CONFIG};
    }
    m_layers.at(layer_idx).m_visible = visible;
    RebuildLegendEntries();
    return {};
}

bool ChartComposite::IsLayerVisible(std::size_t layer_idx) const noexcept {
    if (layer_idx >= m_layers.size()) {
        return false;
    }
    return m_layers.at(layer_idx).m_visible;
}

void ChartComposite::RefreshLayers() {
    RebuildLegendEntries();
}

void ChartComposite::ClearLayers() noexcept {
    m_layers.clear();
    m_legend_entries.clear();
}

auto ChartComposite::SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    std::size_t offset = 0U;
    for (CompositeLayer &layer : m_layers) {
        if (layer.m_chart == nullptr) {
            continue;
        }
        const std::size_t COUNT = layer.m_chart->GetLegendEntries().size();
        if (item_idx < (offset + COUNT)) {
            if (!layer.m_visible && visible) {
                layer.m_visible = true;
            }
            const auto RES = layer.m_chart->SetLegendItemVisible(item_idx - offset, visible);
            if (!RES) {
                return std::unexpected{RES.error()};
            }
            RebuildLegendEntries();
            return {};
        }
        offset += COUNT;
    }
    return std::unexpected{ChartError::INVALID_CONFIG};
}

auto ChartComposite::ComputePrimaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    std::optional<geometry::DataBounds> merged;
    bool has_any_x = false;
    double merged_min_x = 0.0;
    double merged_max_x = 0.0;

    for (const CompositeLayer &layer : m_layers) {
        if (!layer.m_visible || (layer.m_chart == nullptr)) {
            continue;
        }
        const auto CHILD_BOUNDS = layer.m_chart->ComputePrimaryBounds();
        if (!CHILD_BOUNDS) {
            continue;
        }

        if (!has_any_x) {
            merged_min_x = CHILD_BOUNDS->MinX();
            merged_max_x = CHILD_BOUNDS->MaxX();
            has_any_x = true;
        } else {
            merged_min_x = std::min(merged_min_x, CHILD_BOUNDS->MinX());
            merged_max_x = std::max(merged_max_x, CHILD_BOUNDS->MaxX());
        }

        if (layer.m_y_axis == CompositeYAxis::PRIMARY) {
            merged = merged.has_value() ? merged->UnionWith(*CHILD_BOUNDS) : *CHILD_BOUNDS;
        }
    }

    if (!merged.has_value()) {
        return std::unexpected{ChartError::EMPTY_SERIES};
    }

    if (has_any_x) {
        const auto EXPANDED = geometry::DataBounds::Create(std::min(merged->MinX(), merged_min_x),
                                                           std::max(merged->MaxX(), merged_max_x),
                                                           merged->MinY(),
                                                           merged->MaxY());
        if (EXPANDED) {
            return *EXPANDED;
        }
    }
    return *merged;
}

auto ChartComposite::ComputeSecondaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    std::optional<geometry::DataBounds> merged;

    for (const CompositeLayer &layer : m_layers) {
        if (!layer.m_visible || (layer.m_chart == nullptr) ||
            (layer.m_y_axis != CompositeYAxis::SECONDARY)) {
            continue;
        }
        const auto CHILD_BOUNDS = layer.m_chart->ComputePrimaryBounds();
        if (!CHILD_BOUNDS) {
            continue;
        }
        merged = merged.has_value() ? merged->UnionWith(*CHILD_BOUNDS) : *CHILD_BOUNDS;
    }

    if (!merged.has_value()) {
        return IChartBase::ComputeSecondaryBounds();
    }
    return *merged;
}

std::size_t ChartComposite::ActiveSampleCount() const noexcept {
    std::size_t max_samples = 0U;
    for (const CompositeLayer &layer : m_layers) {
        if (layer.m_visible && (layer.m_chart != nullptr)) {
            max_samples = std::max(max_samples, layer.m_chart->ActiveSampleCount());
        }
    }
    return max_samples;
}

bool ChartComposite::ShouldRenderCartesianPlane() const noexcept {
    bool any_visible = false;
    for (const CompositeLayer &layer : m_layers) {
        if (!layer.m_visible || (layer.m_chart == nullptr)) {
            continue;
        }
        any_visible = true;
        if (layer.m_chart->HasCartesianAxes()) {
            return true;
        }
    }
    return !any_visible;
}

bool ChartComposite::ShouldRenderNumericXTicks() const noexcept {
    return std::ranges::all_of(m_layers, [](const CompositeLayer &layer) noexcept {
        return !layer.m_visible || (layer.m_chart == nullptr) ||
               layer.m_chart->ShouldRenderNumericXTicks();
    });
}

bool ChartComposite::ShouldRenderNumericYTicks() const noexcept {
    return std::ranges::all_of(m_layers, [](const CompositeLayer &layer) noexcept {
        return !layer.m_visible || (layer.m_chart == nullptr) ||
               layer.m_chart->ShouldRenderNumericYTicks();
    });
}

double ChartComposite::ComputeAdditionalLeftMarginPx(
    const ChartTheme &scaled_theme) const noexcept {
    double extra_margin = 0.0;
    for (const CompositeLayer &layer : m_layers) {
        if (layer.m_visible && (layer.m_chart != nullptr)) {
            extra_margin =
                std::max(extra_margin, layer.m_chart->ComputeAdditionalLeftMarginPx(scaled_theme));
        }
    }
    return extra_margin;
}

auto ChartComposite::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    for (const CompositeLayer &layer : m_layers) {
        if (!layer.m_visible || (layer.m_chart == nullptr)) {
            continue;
        }

        if (layer.m_y_axis == CompositeYAxis::PRIMARY) {
            const auto RES = layer.m_chart->RenderPlotContent(ctx, frame);
            if (!RES) {
                return std::unexpected{RES.error()};
            }
        } else {
            ChartFrameContext secondary_ctx = ctx;
            secondary_ctx.m_primary_bounds = ctx.m_secondary_bounds;
            secondary_ctx.m_primary_transform = ctx.m_secondary_transform;
            secondary_ctx.m_y_axis = ctx.m_secondary_y_axis;
            const auto RES = layer.m_chart->RenderPlotContent(secondary_ctx, frame);
            if (!RES) {
                return std::unexpected{RES.error()};
            }
        }
    }
    return {};
}

void ChartComposite::RebuildLegendEntries() {
    m_legend_entries.clear();
    for (const CompositeLayer &layer : m_layers) {
        if (layer.m_chart == nullptr) {
            continue;
        }
        for (LegendEntry entry : layer.m_chart->GetLegendEntries()) {
            if (!layer.m_visible) {
                entry.m_visible = false;
            }
            m_legend_entries.push_back(std::move(entry));
        }
    }
}

}  // namespace chartplus::kernel
