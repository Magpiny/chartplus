// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_kagi.hpp
// Purpose:     2D & 3D Financial Kagi Yang/Yin reversal chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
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
#include <vector>

namespace chartplus::kernel {

/// @brief Reversal threshold mode for @ref ChartKagi.
enum class KagiReversalMode : std::uint8_t {
    PERCENTAGE = 0,    ///< Reversal threshold expressed as percentage of pivot (e.g. 4.0 = 4%).
    FIXED_AMOUNT = 1,  ///< Reversal threshold expressed in absolute price units.
};

/// @brief Vertical leg of a Kagi chart (Yang = bullish thick, Yin = bearish thin).
struct KagiSegment {
    std::size_t m_column_idx = 0U;
    double m_start_price = 0.0;
    double m_end_price = 0.0;
    double m_switch_price = 0.0;  ///< Price where Yin/Yang flipped mid-leg, if @ref m_flipped.
    bool m_start_is_yang = true;
    bool m_end_is_yang = true;
    bool m_flipped = false;
    bool m_is_rising = true;
};

/// @brief Styling and reversal parameters for @ref ChartKagi.
struct KagiOptions {
    KagiReversalMode m_reversal_mode = KagiReversalMode::PERCENTAGE;
    double m_reversal_value = 4.0;      ///< 4.0% in PERCENTAGE mode or price units in FIXED mode.
    double m_yang_line_width_px = 3.2;  ///< Thick bullish Yang stroke width.
    double m_yin_line_width_px = 1.6;   ///< Thin bearish Yin stroke width.
    bool m_show_inflection_markers = true;  ///< Highlights shoulder/waist pivot inflections.
    std::optional<render::ColorRgba> m_yang_color_override;
    std::optional<render::ColorRgba> m_yin_color_override;
};

/// @brief 2D and 3D Japanese Kagi trend-reversal financial chart kernel.
/// @details Tracks rising/falling price columns, horizontal reversal shoulders/waists, and
///          automatic Yang (bullish thick) <-> Yin (bearish thin) line-weight transitions.
class ChartKagi final : public IChartBase {
public:
    explicit ChartKagi(ChartConfig config = ChartConfig{},
                       KagiOptions options = KagiOptions{}) noexcept;
    ~ChartKagi() override = default;

    ChartKagi(const ChartKagi &) = default;
    ChartKagi &operator=(const ChartKagi &) = default;
    ChartKagi(ChartKagi &&) noexcept = default;
    ChartKagi &operator=(ChartKagi &&) noexcept = default;

    /// @brief Updates reversal threshold and stroke styling, rebuilding segments if data exists.
    [[nodiscard]] auto SetOptions(KagiOptions options) -> std::expected<void, ChartError>;

    [[nodiscard]] const KagiOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Computes Kagi segments from a finite chronological closing-price series.
    [[nodiscard]] auto SetPrices(std::span<const double> prices) -> std::expected<void, ChartError>;

    /// @brief Removes all stored prices and derived Kagi segments.
    void ClearData() noexcept;

    [[nodiscard]] std::size_t SegmentCount() const noexcept { return m_segments.size(); }

    /// @brief Zero-copy view of derived Kagi vertical segments.
    [[nodiscard]] std::span<const KagiSegment> Segments() const noexcept {
        return std::span<const KagiSegment>{m_segments};
    }

protected:
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

private:
    [[nodiscard]] auto RebuildSegments() -> std::expected<void, ChartError>;
    void RebuildLegendEntries();

    KagiOptions m_options;
    std::vector<double> m_prices;
    std::vector<KagiSegment> m_segments;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
