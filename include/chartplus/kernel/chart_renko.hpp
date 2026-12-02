// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_renko.hpp
// Purpose:     2D & 3D Financial Renko price-brick chart kernel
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
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Selects fixed brick height vs. automatic Wilder ATR-derived brick sizing.
enum class RenkoSizingMode : std::uint8_t {
    FIXED_BRICK_SIZE = 0,  ///< Uses @ref RenkoOptions::m_brick_size directly.
    ATR_PERIOD = 1,        ///< Derives brick size from @ref RenkoOptions::m_atr_period ATR.
};

/// @brief Single synthesized Renko brick representing a fixed directional price step.
struct RenkoBrick {
    double m_open = 0.0;
    double m_close = 0.0;
    double m_wick_extreme = 0.0;  ///< Opposite intrabar price excursion prior to brick close.
    bool m_is_bullish = true;
    std::string m_label;
};

/// @brief Visual and sizing configuration for @ref ChartRenko.
struct RenkoOptions {
    RenkoSizingMode m_sizing_mode = RenkoSizingMode::FIXED_BRICK_SIZE;
    double m_brick_size = 1.0;       ///< Fixed price height per brick (must be > 0 in FIXED mode).
    std::size_t m_atr_period = 14U;  ///< Lookback period when using ATR_PERIOD sizing.
    double m_brick_width_ratio = 0.84;  ///< Fraction of column slot width [0.25, 0.98].
    bool m_show_wicks = true;           ///< Draws subtle reversal wick extensions when present.
    bool m_hollow_bullish = false;      ///< Renders bullish bricks hollow in 2D mode.
    bool m_show_category_labels = true;
    std::optional<render::ColorRgba> m_bullish_color_override;
    std::optional<render::ColorRgba> m_bearish_color_override;
};

/// @brief 2D and 3D Financial Renko chart kernel.
/// @details Filters time noise by emitting equal-height price bricks only when price
///          advances by one brick size or reverses by two brick sizes. Guards against
///          pathological micro-brick explosion via a hard upper brick cap.
class ChartRenko final : public IChartBase {
public:
    explicit ChartRenko(ChartConfig config = ChartConfig{},
                        RenkoOptions options = RenkoOptions{}) noexcept;
    ~ChartRenko() override = default;

    ChartRenko(const ChartRenko &) = default;
    ChartRenko &operator=(const ChartRenko &) = default;
    ChartRenko(ChartRenko &&) noexcept = default;
    ChartRenko &operator=(ChartRenko &&) noexcept = default;

    /// @brief Updates brick sizing options and rebuilds bricks from cached input data.
    [[nodiscard]] auto SetOptions(RenkoOptions options) -> std::expected<void, ChartError>;

    [[nodiscard]] const RenkoOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Builds Renko bricks from closing prices.
    [[nodiscard]] auto SetPrices(std::span<const double> close_prices)
        -> std::expected<void, ChartError>;

    /// @brief Builds Renko bricks from OHLC bars (supports ATR sizing and intrabar wicks).
    [[nodiscard]] auto SetSamples(std::span<const OhlcSample> samples)
        -> std::expected<void, ChartError>;

    /// @brief Clears stored inputs and synthesized Renko bricks.
    void ClearData() noexcept;

    [[nodiscard]] std::size_t BrickCount() const noexcept { return m_bricks.size(); }
    [[nodiscard]] double EffectiveBrickSize() const noexcept { return m_effective_brick_size; }

    /// @brief Zero-copy view of generated Renko bricks.
    [[nodiscard]] std::span<const RenkoBrick> Bricks() const noexcept {
        return std::span<const RenkoBrick>{m_bricks};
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
    [[nodiscard]] auto RebuildBricks() -> std::expected<void, ChartError>;
    void RebuildLegendEntries();

    RenkoOptions m_options;
    double m_effective_brick_size = 1.0;
    std::vector<OhlcSample> m_source_samples;
    std::vector<RenkoBrick> m_bricks;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
