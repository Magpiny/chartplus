// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_calendar_heatmap.hpp
// Purpose:     Gregorian Calendar Contribution Heatmap chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-13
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

/// @brief Multi-stop intensity color ramps tailored for @ref ChartCalendarHeatmap.
enum class CalendarColorRamp : std::uint8_t {
    GITHUB_GREEN = 0,  ///< Classic emerald contribution ramp.
    VIRIDIS = 1,       ///< Perceptually uniform violet -> teal -> yellow.
    PLASMA = 2,        ///< Deep indigo -> magenta -> gold.
    THERMAL = 3,       ///< Obsidian -> crimson -> amber -> white-hot.
    OCEAN_TEAL = 4,    ///< Midnight navy -> cyan -> seafoam.
};

/// @brief Single calendar-day observation in @ref ChartCalendarHeatmap.
struct CalendarDaySample {
    std::int32_t m_year = 2026;  ///< Gregorian year (e.g., 2026).
    std::uint8_t m_month = 1U;   ///< Calendar month in [1, 12].
    std::uint8_t m_day = 1U;     ///< Day of month in [1, 31] (validated for leap years).
    double m_value = 0.0;        ///< Finite scalar intensity value.
};

/// @brief Visual and layout options for @ref ChartCalendarHeatmap.
struct CalendarHeatmapOptions {
    CalendarColorRamp m_color_ramp = CalendarColorRamp::GITHUB_GREEN;
    double m_cell_gap_px = 3.0;         ///< Spacing between adjacent day cells in pixels.
    bool m_week_starts_monday = false;  ///< False = Sun..Sat rows; True = Mon..Sun rows.
    bool m_show_month_labels = true;    ///< Renders month abbreviations above week columns.
    bool m_show_weekday_labels = true;  ///< Renders weekday abbreviations in left gutter.
    bool m_show_empty_days = true;      ///< Draws muted placeholder cells for missing dates.
    std::optional<double> m_min_value_override{};
    std::optional<double> m_max_value_override{};
};

/// @brief Gregorian Calendar Contribution Heatmap chart kernel.
///
/// Validates exact Gregorian dates via `std::chrono::year_month_day` (including leap years),
/// arranges days into 7-row weekly columns with uniform square cells, draws month headers
/// and weekday gutters, and renders a 5-step intensity legend without Cartesian X/Y axes.
class ChartCalendarHeatmap final : public ChartBase {
public:
    explicit ChartCalendarHeatmap(ChartConfig config = {}, CalendarHeatmapOptions options = {});

    void SetConfig(ChartConfig config) noexcept override;
    void SetOptions(CalendarHeatmapOptions options) noexcept;
    [[nodiscard]] const CalendarHeatmapOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Adds or updates a single calendar day sample (rejects invalid dates or NaN/Inf).
    [[nodiscard]] auto AddSample(CalendarDaySample sample) -> std::expected<void, ChartError>;

    /// @brief Replaces all calendar samples atomically after validating dates and span bounds.
    [[nodiscard]] auto SetSamples(std::span<const CalendarDaySample> samples)
        -> std::expected<void, ChartError>;

    void ClearSamples() noexcept;

    [[nodiscard]] std::size_t SampleCount() const noexcept { return m_samples.size(); }

    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

protected:
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

    [[nodiscard]] bool ShouldRenderCartesianPlane() const noexcept override { return false; }
    [[nodiscard]] bool ShouldRenderNumericXTicks() const noexcept override { return false; }
    [[nodiscard]] bool ShouldRenderNumericYTicks() const noexcept override { return false; }

private:
    struct CachedCalendar {
        std::int64_t m_min_day_serial = 0;
        std::int64_t m_max_day_serial = 0;
        std::size_t m_first_weekday_offset = 0U;
        std::size_t m_week_count = 0U;
        std::vector<std::optional<double>> m_day_values;  ///< Indexed by (day - min_day).
        double m_min_val = 0.0;
        double m_max_val = 1.0;
    };

    void RebuildLegendEntries();
    [[nodiscard]] auto EnsureResolvedCalendar() const
        -> std::expected<const CachedCalendar *, ChartError>;

    CalendarHeatmapOptions m_options;
    std::vector<CalendarDaySample> m_samples;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::optional<std::expected<CachedCalendar, ChartError>> m_cached_calendar;
};

}  // namespace chartplus::kernel
