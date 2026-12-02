// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_error_bar.hpp
// Purpose:     Scientific & Engineering Error-Bar & Confidence Band kernel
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

#include <cmath>
#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Single measurement coordinate with asymmetric or symmetric Y and optional X error bars.
struct ErrorBarPoint {
    double m_x = 0.0;
    double m_y = 0.0;
    double m_y_err_low = 0.0;   ///< Non-negative downward uncertainty from @ref m_y.
    double m_y_err_high = 0.0;  ///< Non-negative upward uncertainty from @ref m_y.
    double m_x_err_low = 0.0;   ///< Optional non-negative leftward X uncertainty.
    double m_x_err_high = 0.0;  ///< Optional non-negative rightward X uncertainty.

    [[nodiscard]] bool IsValid() const noexcept {
        return std::isfinite(m_x) && std::isfinite(m_y) && std::isfinite(m_y_err_low) &&
               std::isfinite(m_y_err_high) && std::isfinite(m_x_err_low) &&
               std::isfinite(m_x_err_high) && (m_y_err_low >= 0.0) && (m_y_err_high >= 0.0) &&
               (m_x_err_low >= 0.0) && (m_x_err_high >= 0.0);
    }
};

/// @brief Named error-bar series descriptor.
struct ErrorBarSeriesSpec {
    std::string m_name;
    std::optional<render::ColorRgba> m_custom_color;
    bool m_connect_line = true;
    bool m_show_confidence_band = false;  ///< Shaded translucent ribbon spanning [y-lo, y+hi].
    bool m_visible = true;
};

/// @brief Whisker cap and marker styling options for @ref ChartErrorBar.
struct ErrorBarOptions {
    double m_cap_half_width_px = 5.0;
    double m_whisker_width_px = 1.4;
    double m_line_width_px = 1.8;
    double m_marker_radius_px = 3.8;
};

/// @brief Scientific & Engineering Error-Bar chart kernel with optional confidence ribbons.
class ChartErrorBar final : public IChartBase {
public:
    explicit ChartErrorBar(ChartConfig config = ChartConfig{},
                           ErrorBarOptions options = ErrorBarOptions{}) noexcept;
    ~ChartErrorBar() override = default;

    ChartErrorBar(const ChartErrorBar &) = default;
    ChartErrorBar &operator=(const ChartErrorBar &) = default;
    ChartErrorBar(ChartErrorBar &&) noexcept = default;
    ChartErrorBar &operator=(ChartErrorBar &&) noexcept = default;

    [[nodiscard]] auto SetOptions(ErrorBarOptions options) -> std::expected<void, ChartError>;
    [[nodiscard]] const ErrorBarOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Adds a validated error-bar measurement series.
    [[nodiscard]] auto AddSeries(ErrorBarSeriesSpec spec, std::span<const ErrorBarPoint> points)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Removes all error-bar series.
    void ClearSeries() noexcept;

    [[nodiscard]] std::size_t SeriesCount() const noexcept { return m_series.size(); }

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
    struct SeriesStorage {
        ErrorBarSeriesSpec m_spec;
        std::vector<ErrorBarPoint> m_points;
    };

    void RebuildLegendEntries();

    ErrorBarOptions m_options;
    std::vector<SeriesStorage> m_series;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::vector<geometry::ScreenPoint> m_poly_scratch;
};

}  // namespace chartplus::kernel
