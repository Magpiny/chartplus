// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_histogram.hpp
// Purpose:     2D & 3D Statistical Histogram chart kernel with automatic binning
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

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Statistical bin-count selection rules for continuous numeric distributions.
enum class HistogramBinMethod : std::uint8_t {
    STURGES = 0,            ///< k = ceil(log2(N)) + 1 (balanced default for normal samples).
    SCOTT = 1,              ///< Bin width h = 3.49 * sigma * N^(-1/3).
    FREEDMAN_DIACONIS = 2,  ///< Bin width h = 2 * IQR * N^(-1/3) (outlier-resistant).
    FIXED_COUNT = 3,        ///< Uses @ref HistogramOptions::m_fixed_bin_count directly.
};

/// @brief Computed interval bounds, raw count, and probability density for one histogram bin.
struct HistogramBin {
    double m_lower_bound = 0.0;
    double m_upper_bound = 0.0;
    std::size_t m_count = 0U;
    double m_density = 0.0;
};

/// @brief Binning, normalization, and visual styling options for @ref ChartHistogram.
struct HistogramOptions {
    HistogramBinMethod m_bin_method = HistogramBinMethod::STURGES;
    std::size_t m_fixed_bin_count = 10U;
    bool m_normalize_density = false;
    double m_bar_gap_ratio = 0.04;
    bool m_show_bin_labels = false;
    std::optional<render::ColorRgba> m_custom_color = std::nullopt;
    std::string m_series_name = "Distribution";
};

/// @brief 2D and 3D Statistical Distribution Histogram chart kernel.
class ChartHistogram final : public IChartBase {
public:
    explicit ChartHistogram(ChartConfig config = ChartConfig{},
                            HistogramOptions options = HistogramOptions{}) noexcept;
    ~ChartHistogram() override = default;

    ChartHistogram(const ChartHistogram &) = default;
    ChartHistogram &operator=(const ChartHistogram &) = default;
    ChartHistogram(ChartHistogram &&) noexcept = default;
    ChartHistogram &operator=(ChartHistogram &&) noexcept = default;

    /// @brief Updates binning rule, normalization mode, and visual styling, recomputing bins.
    void SetOptions(HistogramOptions options);

    /// @brief Returns active histogram configuration options.
    [[nodiscard]] const HistogramOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Replaces raw numeric samples and partitions them into @ref HistogramBin intervals.
    [[nodiscard]] auto SetSamples(std::span<const double> samples)
        -> std::expected<void, ChartError>;

    /// @brief Appends a single finite observation and updates histogram bins.
    [[nodiscard]] auto AppendSample(double sample) -> std::expected<void, ChartError>;

    /// @brief Appends a batch of finite observations and updates histogram bins.
    [[nodiscard]] auto AppendSamples(std::span<const double> samples)
        -> std::expected<void, ChartError>;

    /// @brief Returns read-only view of computed histogram bins.
    [[nodiscard]] std::span<const HistogramBin> GetBins() const noexcept {
        return std::span<const HistogramBin>{m_bins};
    }

    /// @brief Removes all stored samples and computed bins.
    void ClearSamples() noexcept;

    [[nodiscard]] std::size_t SampleCount() const noexcept { return m_samples.size(); }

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
    void RecomputeBins();
    void RebuildLegendEntries();

    HistogramOptions m_options = HistogramOptions{};
    std::vector<double> m_samples;
    std::vector<HistogramBin> m_bins;
    std::vector<LegendEntry> m_legend_entries;
    std::vector<double> m_iqr_scratch;
};

}  // namespace chartplus::kernel
