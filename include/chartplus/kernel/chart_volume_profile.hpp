// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_volume_profile.hpp
// Purpose:     2D & 3D Horizontal Financial Volume Profile (VPVR / POC / VA)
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

/// @brief Side of the plot frame from which horizontal volume bars grow.
enum class VolumeProfileAnchor : std::uint8_t {
    LEFT = 0,   ///< Horizontal bars extend rightward from the left price axis.
    RIGHT = 1,  ///< Horizontal bars extend leftward from the right edge (trading sidebar style).
};

/// @brief Single OHLCV bar used to synthesize a horizontal Volume Profile.
struct OhlcVolumeSample {
    double m_open = 0.0;
    double m_high = 0.0;
    double m_low = 0.0;
    double m_close = 0.0;
    double m_volume = 0.0;

    [[nodiscard]] bool IsValid() const noexcept;
};

/// @brief Aggregated horizontal volume bin spanning [m_price_low, m_price_high].
struct VolumeProfileBin {
    double m_price_low = 0.0;
    double m_price_high = 0.0;
    double m_up_volume = 0.0;    ///< Buy / bullish volume contribution.
    double m_down_volume = 0.0;  ///< Sell / bearish volume contribution.
    bool m_in_value_area = false;

    [[nodiscard]] double TotalVolume() const noexcept { return m_up_volume + m_down_volume; }
};

/// @brief Derived Point of Control (POC) and Value Area (VAH / VAL) metrics.
struct VolumeProfileStats {
    std::size_t m_poc_bin_idx = 0U;
    double m_poc_price = 0.0;
    double m_value_area_low = 0.0;
    double m_value_area_high = 0.0;
    double m_max_bin_volume = 0.0;
    double m_total_volume = 0.0;
};

/// @brief Configuration options for @ref ChartVolumeProfile.
struct VolumeProfileOptions {
    std::size_t m_row_count = 24U;     ///< Number of horizontal price buckets [2, 256].
    double m_value_area_ratio = 0.70;  ///< Fraction of total volume inside VA (standard 70%).
    double m_bar_fill_ratio = 0.84;    ///< Vertical height fraction occupied by each bar.
    VolumeProfileAnchor m_anchor = VolumeProfileAnchor::LEFT;
    bool m_split_up_down_volume = true;   ///< Splits each bar into Buy/Up + Sell/Down segments.
    bool m_show_poc_line = true;          ///< Emits dashed Point-of-Control reference line + badge.
    bool m_show_value_area_lines = true;  ///< Emits VAH and VAL horizontal boundary lines.
    std::optional<render::ColorRgba> m_up_color_override;
    std::optional<render::ColorRgba> m_down_color_override;
    std::optional<render::ColorRgba> m_poc_color_override;
};

/// @brief 2D and 3D Horizontal Financial Volume Profile chart kernel.
/// @details Computes volume-at-price distribution, Point of Control (POC), and Value Area
///          (VAH/VAL) with Buy/Sell delta splits and muted outside-VA shading.
class ChartVolumeProfile final : public IChartBase {
public:
    explicit ChartVolumeProfile(ChartConfig config = ChartConfig{},
                                VolumeProfileOptions options = VolumeProfileOptions{}) noexcept;
    ~ChartVolumeProfile() override = default;

    ChartVolumeProfile(const ChartVolumeProfile &) = default;
    ChartVolumeProfile &operator=(const ChartVolumeProfile &) = default;
    ChartVolumeProfile(ChartVolumeProfile &&) noexcept = default;
    ChartVolumeProfile &operator=(ChartVolumeProfile &&) noexcept = default;

    /// @brief Updates profile row count, anchor side, VA ratio, and colors.
    [[nodiscard]] auto SetOptions(VolumeProfileOptions options) -> std::expected<void, ChartError>;

    [[nodiscard]] const VolumeProfileOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Computes volume-at-price bins from raw OHLCV market bars.
    [[nodiscard]] auto SetBars(std::span<const OhlcVolumeSample> bars)
        -> std::expected<void, ChartError>;

    /// @brief Sets pre-aggregated volume-at-price bins directly and computes POC/VA.
    [[nodiscard]] auto SetBins(std::span<const VolumeProfileBin> bins)
        -> std::expected<void, ChartError>;

    /// @brief Clears stored bars and profile bins.
    void ClearData() noexcept;

    [[nodiscard]] std::size_t BinCount() const noexcept { return m_bins.size(); }
    [[nodiscard]] std::span<const VolumeProfileBin> Bins() const noexcept {
        return std::span<const VolumeProfileBin>{m_bins};
    }
    [[nodiscard]] const VolumeProfileStats &Stats() const noexcept { return m_stats; }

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
    void RecomputePocAndValueArea() noexcept;
    void RebuildLegendEntries();

    VolumeProfileOptions m_options;
    std::vector<OhlcVolumeSample> m_bars;
    std::vector<VolumeProfileBin> m_bins;
    VolumeProfileStats m_stats;
    std::vector<LegendEntry> m_legend_entries;
};

}  // namespace chartplus::kernel
