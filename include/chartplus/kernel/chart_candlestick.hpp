// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_candlestick.hpp
// Purpose:     2D & 3D Financial Candlestick and OHLC Bar chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/transform.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Visual representation style for financial OHLC price bars.
enum class CandleStyle : std::uint8_t {
    CANDLESTICK = 0,  ///< Rectangular Open-Close body with vertical High-Low wick.
    OHLC_BAR = 1,     ///< Vertical High-Low stem with horizontal left Open and right Close ticks.
};

/// @brief Single financial Open-High-Low-Close price sample with optional timestamp label.
struct OhlcSample {
    double m_open = 0.0;   ///< Period opening price.
    double m_high = 0.0;   ///< Period highest traded price.
    double m_low = 0.0;    ///< Period lowest traded price.
    double m_close = 0.0;  ///< Period closing price.
    std::string m_label;   ///< Optional timestamp or session label displayed on X-axis.

    /// @brief Validates that all four prices are finite and satisfy High >= max(O,C) >= min(O,C) >=
    /// Low.
    /// @return True if the OHLC invariants hold; false otherwise.
    [[nodiscard]] bool IsValid() const noexcept {
        if (!std::isfinite(m_open) || !std::isfinite(m_high) || !std::isfinite(m_low) ||
            !std::isfinite(m_close)) {
            return false;
        }
        const double BODY_HIGH = std::max(m_open, m_close);
        const double BODY_LOW = std::min(m_open, m_close);
        return (m_high >= BODY_HIGH) && (m_low <= BODY_LOW);
    }

    /// @brief Returns true when closing price is greater than or equal to opening price.
    [[nodiscard]] constexpr bool IsBullish() const noexcept { return m_close >= m_open; }
};

/// @brief Visual styling and layout options for @ref ChartCandlestick.
struct CandlestickOptions {
    CandleStyle m_style = CandleStyle::CANDLESTICK;  ///< Candlestick or classic OHLC tick bar mode.
    double m_body_width_ratio =
        0.64;                      ///< Fraction of slot width occupied by candle body [0.15, 0.90].
    double m_wick_width_px = 1.5;  ///< Stroke width of High-Low wick in pixels.
    bool m_hollow_bullish = false;  ///< Renders bullish candle bodies hollow in 2D mode.
    bool m_show_category_labels =
        true;  ///< Renders decimated session/timestamp labels along X-axis.
    std::optional<render::ColorRgba>
        m_bullish_color_override;  ///< Optional override for bullish color.
    std::optional<render::ColorRgba>
        m_bearish_color_override;  ///< Optional override for bearish color.
};

/// @brief 2D and 3D Financial Candlestick & OHLC chart kernel.
/// @details Supports batch historical loading as well as zero-reallocation live tick
///          streaming via @ref AppendSample and @ref UpdateLastSample.
class ChartCandlestick final : public IChartBase {
public:
    /// @brief Constructs a financial candlestick chart with configuration and visual options.
    /// @param config Shared chart title, axis, theme, and 3D extrusion settings.
    /// @param options Candlestick style, wick width, and bullish/bearish color overrides.
    explicit ChartCandlestick(ChartConfig config = ChartConfig{},
                              CandlestickOptions options = CandlestickOptions{}) noexcept;

    ~ChartCandlestick() override = default;

    ChartCandlestick(const ChartCandlestick &) = default;
    ChartCandlestick &operator=(const ChartCandlestick &) = default;
    ChartCandlestick(ChartCandlestick &&) noexcept = default;
    ChartCandlestick &operator=(ChartCandlestick &&) noexcept = default;

    /// @brief Updates candlestick style, proportions, and bullish/bearish colors.
    /// @param options Updated @ref CandlestickOptions.
    void SetOptions(CandlestickOptions options);

    /// @brief Returns the active candlestick options.
    /// @return Const reference to current @ref CandlestickOptions.
    [[nodiscard]] const CandlestickOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Replaces the entire OHLC sample series after validating all entries.
    /// @param samples Contiguous span of @ref OhlcSample bars.
    /// @return Empty expected on success, or @ref ChartError::INVALID_CONFIG if any sample fails
    /// @ref OhlcSample::IsValid.
    [[nodiscard]] auto SetSamples(std::span<const OhlcSample> samples)
        -> std::expected<void, ChartError>;

    /// @brief Appends a single validated OHLC bar (for live period roll-over).
    /// @param sample Validated @ref OhlcSample bar.
    /// @return Empty expected on success, or @ref ChartError::INVALID_CONFIG if sample is invalid.
    [[nodiscard]] auto AppendSample(OhlcSample sample) -> std::expected<void, ChartError>;

    /// @brief Updates the latest candle in-place (for intra-period live market ticks).
    /// @param sample Updated @ref OhlcSample for the active final bar.
    /// @return Empty expected on success, or @ref ChartError::INVALID_CONFIG if empty or invalid.
    [[nodiscard]] auto UpdateLastSample(OhlcSample sample) -> std::expected<void, ChartError>;

    /// @brief Removes all stored OHLC samples.
    void ClearSamples() noexcept;

    /// @brief Returns the number of stored OHLC bars.
    [[nodiscard]] std::size_t SampleCount() const noexcept { return m_samples.size(); }

protected:
    /// @brief Computes X bar index range and Y [min_low, max_high] price domain.
    /// @return Validated @ref geometry::DataBounds, or @ref ChartError::EMPTY_SERIES if no samples
    /// exist.
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    /// @brief Returns Bullish and Bearish legend descriptors.
    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

    /// @brief Emits 2D candlesticks/OHLC bars or 3D shaded candle prisms into the frame list.
    /// @param ctx Resolved per-frame viewport, transforms, theme, and 3D projection.
    /// @param frame Target command buffer receiving draw primitives.
    /// @return Empty expected on success, or @ref ChartError on geometry or emission failure.
    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

private:
    /// @brief Synchronizes Bullish/Bearish legend colors with active theme and overrides.
    void RebuildLegendEntries();

    CandlestickOptions m_options;
    std::vector<OhlcSample> m_samples;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
