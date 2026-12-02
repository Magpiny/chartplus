// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_heikin_ashi.hpp
// Purpose:     2D & 3D Smooth-Cylinder Heikin-Ashi financial chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/transform.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/kernel/chart_candlestick.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"

#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <vector>

namespace chartplus::kernel {

/// @brief Visual styling and layout options for @ref ChartHeikinAshi.
struct HeikinAshiOptions {
    double m_body_width_ratio = 0.66;  ///< Fraction of slot width occupied by body [0.15, 0.90].
    double m_wick_width_px = 1.5;      ///< Stroke width of High-Low wicks in pixels.
    bool m_hollow_bullish = false;  ///< Renders bullish bodies hollow in 2D / frosted glass in 3D.
    bool m_show_category_labels = true;  ///< Emits strided timestamp labels along X-axis.
    std::optional<render::ColorRgba> m_bullish_color_override;
    std::optional<render::ColorRgba> m_bearish_color_override;
};

/// @brief 2D and 3D Smooth-Cylinder Heikin-Ashi trend-smoothed financial chart kernel.
/// @details Accepts raw OHLC bars and incrementally derives noise-filtered Heikin-Ashi
///          candles: HA_Close = (O+H+L+C)/4, HA_Open[i] = (HA_Open[i-1]+HA_Close[i-1])/2.
///          In 3D mode, renders studio-shaded smooth cylinders rather than flat prisms.
class ChartHeikinAshi final : public IChartBase {
public:
    explicit ChartHeikinAshi(ChartConfig config = ChartConfig{},
                             HeikinAshiOptions options = HeikinAshiOptions{}) noexcept;
    ~ChartHeikinAshi() override = default;

    ChartHeikinAshi(const ChartHeikinAshi &) = default;
    ChartHeikinAshi &operator=(const ChartHeikinAshi &) = default;
    ChartHeikinAshi(ChartHeikinAshi &&) noexcept = default;
    ChartHeikinAshi &operator=(ChartHeikinAshi &&) noexcept = default;

    /// @brief Updates visual proportions, hollow mode, and bullish/bearish colors.
    void SetOptions(HeikinAshiOptions options);

    [[nodiscard]] const HeikinAshiOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Replaces raw OHLC input and recomputes the Heikin-Ashi series.
    [[nodiscard]] auto SetSamples(std::span<const OhlcSample> raw_samples)
        -> std::expected<void, ChartError>;

    /// @brief Appends a single validated raw OHLC bar in O(1) time.
    [[nodiscard]] auto AppendSample(OhlcSample raw_sample) -> std::expected<void, ChartError>;

    /// @brief Updates the active final raw OHLC bar in-place (intra-bar live tick).
    [[nodiscard]] auto UpdateLastSample(OhlcSample raw_sample) -> std::expected<void, ChartError>;

    /// @brief Removes all stored raw and computed Heikin-Ashi candles.
    void ClearSamples() noexcept;

    [[nodiscard]] std::size_t SampleCount() const noexcept { return m_ha_candles.size(); }

    /// @brief Zero-copy view of derived Heikin-Ashi OHLC candles.
    [[nodiscard]] std::span<const OhlcSample> ComputedCandles() const noexcept {
        return std::span<const OhlcSample>{m_ha_candles};
    }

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

    HeikinAshiOptions m_options;
    std::vector<OhlcSample> m_raw_samples;
    std::vector<OhlcSample> m_ha_candles;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
