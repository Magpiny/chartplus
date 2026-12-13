// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_calendar_heatmap.cpp
// Purpose:     Implementation of ChartCalendarHeatmap (Gregorian contribution grid)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-13
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_calendar_heatmap.hpp"

#include "chartplus/kernel/axis_scale.hpp"
#include "chartplus/utilities/color_ramp.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <format>
#include <limits>
#include <string_view>

namespace chartplus::kernel {

namespace {

constexpr std::int64_t MAX_CALENDAR_SPAN_DAYS = 3660;  // 10 years max span guard
constexpr std::size_t DAYS_PER_WEEK = 7U;
constexpr std::size_t LEGEND_STEP_COUNT = 5U;

constexpr std::array<std::string_view, 12U> MONTH_NAMES{
    "Jan",
    "Feb",
    "Mar",
    "Apr",
    "May",
    "Jun",
    "Jul",
    "Aug",
    "Sep",
    "Oct",
    "Nov",
    "Dec",
};

constexpr std::array<std::string_view, 7U> WEEKDAY_SUN_FIRST{
    "Sun",
    "Mon",
    "Tue",
    "Wed",
    "Thu",
    "Fri",
    "Sat",
};

constexpr std::array<std::string_view, 7U> WEEKDAY_MON_FIRST{
    "Mon",
    "Tue",
    "Wed",
    "Thu",
    "Fri",
    "Sat",
    "Sun",
};

[[nodiscard]] auto parse_day_serial(const CalendarDaySample &sample) noexcept
    -> std::expected<std::int64_t, ChartError> {
    if (!std::isfinite(sample.m_value)) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if ((sample.m_year < 1900) || (sample.m_year > 2200)) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::chrono::year_month_day YMD{
        std::chrono::year{sample.m_year},
        std::chrono::month{sample.m_month},
        std::chrono::day{sample.m_day},
    };
    if (!YMD.ok()) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::chrono::sys_days SYS_D{YMD};
    return static_cast<std::int64_t>(SYS_D.time_since_epoch().count());
}

[[nodiscard]] std::size_t weekday_row_for(std::int64_t day_serial,
                                          bool week_starts_monday) noexcept {
    const std::chrono::sys_days SYS_D{std::chrono::days{day_serial}};
    const std::chrono::weekday WD{SYS_D};
    const unsigned SUN_ZERO = WD.c_encoding();  // 0 = Sun .. 6 = Sat
    if (!week_starts_monday) {
        return static_cast<std::size_t>(SUN_ZERO);
    }
    return static_cast<std::size_t>((SUN_ZERO + 6U) % 7U);  // 0 = Mon .. 6 = Sun
}

[[nodiscard]] render::ColorRgba sample_calendar_ramp(CalendarColorRamp ramp,
                                                     double normalized_t) noexcept {
    const double CLAMPED = std::clamp(normalized_t, 0.0, 1.0);
    if (ramp == CalendarColorRamp::GITHUB_GREEN) {
        constexpr std::array<utilities::RgbaColor, 5U> STOPS{
            utilities::RgbaColor{22U, 52U, 42U, 255U},
            utilities::RgbaColor{14U, 102U, 56U, 255U},
            utilities::RgbaColor{26U, 152U, 80U, 255U},
            utilities::RgbaColor{57U, 211U, 83U, 255U},
            utilities::RgbaColor{134U, 239U, 172U, 255U},
        };
        const double SCALED = CLAMPED * static_cast<double>(STOPS.size() - 1U);
        const std::size_t LO =
            std::min(static_cast<std::size_t>(std::floor(SCALED)), STOPS.size() - 2U);
        const double LOCAL_T = SCALED - static_cast<double>(LO);
        const auto C = utilities::lerp_rgba(STOPS.at(LO), STOPS.at(LO + 1U), LOCAL_T);
        return render::ColorRgba::Rgba(C.m_red, C.m_green, C.m_blue, 255U);
    }

    utilities::ColorRampPreset preset = utilities::ColorRampPreset::VIRIDIS;
    switch (ramp) {
        case CalendarColorRamp::VIRIDIS:
            preset = utilities::ColorRampPreset::VIRIDIS;
            break;
        case CalendarColorRamp::PLASMA:
            preset = utilities::ColorRampPreset::PLASMA;
            break;
        case CalendarColorRamp::THERMAL:
            preset = utilities::ColorRampPreset::THERMAL;
            break;
        case CalendarColorRamp::OCEAN_TEAL:
            preset = utilities::ColorRampPreset::OCEAN_TEAL;
            break;
        case CalendarColorRamp::GITHUB_GREEN:
            break;
    }
    const auto C = utilities::sample_color_ramp(preset, CLAMPED);
    return render::ColorRgba::Rgba(C.m_red, C.m_green, C.m_blue, 255U);
}

template<typename CalT>
[[nodiscard]] auto build_resolved_calendar(std::span<const CalendarDaySample> samples,
                                           const CalendarHeatmapOptions &options)
    -> std::expected<CalT, ChartError> {
    if (samples.empty()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    std::vector<std::int64_t> serials;
    serials.reserve(samples.size());
    std::int64_t min_serial = std::numeric_limits<std::int64_t>::max();
    std::int64_t max_serial = std::numeric_limits<std::int64_t>::min();

    for (const auto &sample : samples) {
        const auto SERIAL_RES = parse_day_serial(sample);
        if (!SERIAL_RES) {
            return std::unexpected(SERIAL_RES.error());
        }
        serials.push_back(*SERIAL_RES);
        min_serial = std::min(min_serial, *SERIAL_RES);
        max_serial = std::max(max_serial, *SERIAL_RES);
    }

    const std::int64_t SPAN_DAYS = (max_serial - min_serial) + 1;
    if ((SPAN_DAYS <= 0) || (SPAN_DAYS > MAX_CALENDAR_SPAN_DAYS)) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    CalT cal;
    cal.m_min_day_serial = min_serial;
    cal.m_max_day_serial = max_serial;
    cal.m_first_weekday_offset = weekday_row_for(min_serial, options.m_week_starts_monday);
    cal.m_day_values.assign(static_cast<std::size_t>(SPAN_DAYS), std::nullopt);

    double data_min = std::numeric_limits<double>::infinity();
    double data_max = -std::numeric_limits<double>::infinity();
    for (std::size_t idx = 0U; idx < samples.size(); ++idx) {
        const auto OFFSET = static_cast<std::size_t>(serials.at(idx) - min_serial);
        cal.m_day_values.at(OFFSET) = samples[idx].m_value;
    }

    for (const auto &opt_val : cal.m_day_values) {
        if (opt_val.has_value()) {
            data_min = std::min(data_min, *opt_val);
            data_max = std::max(data_max, *opt_val);
        }
    }

    if (options.m_min_value_override.has_value()) {
        if (!std::isfinite(*options.m_min_value_override)) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        data_min = *options.m_min_value_override;
    }
    if (options.m_max_value_override.has_value()) {
        if (!std::isfinite(*options.m_max_value_override)) {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
        data_max = *options.m_max_value_override;
    }
    if (data_max < data_min) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    cal.m_min_val = data_min;
    cal.m_max_val = (data_max > data_min) ? data_max : (data_min + 1.0);
    const std::size_t TOTAL_SLOTS =
        cal.m_first_weekday_offset + static_cast<std::size_t>(SPAN_DAYS);
    cal.m_week_count = (TOTAL_SLOTS + DAYS_PER_WEEK - 1U) / DAYS_PER_WEEK;

    return cal;
}

}  // namespace

ChartCalendarHeatmap::ChartCalendarHeatmap(ChartConfig config, CalendarHeatmapOptions options)
    : ChartBase(std::move(config)), m_options(options) {
    m_options.m_cell_gap_px = std::clamp(m_options.m_cell_gap_px, 0.0, 12.0);
    RebuildLegendEntries();
}

void ChartCalendarHeatmap::SetConfig(ChartConfig config) noexcept {
    ChartBase::SetConfig(std::move(config));
    RebuildLegendEntries();
}

void ChartCalendarHeatmap::SetOptions(CalendarHeatmapOptions options) noexcept {
    options.m_cell_gap_px = std::clamp(options.m_cell_gap_px, 0.0, 12.0);
    m_options = options;
    m_cached_calendar.reset();
    RebuildLegendEntries();
}

auto ChartCalendarHeatmap::AddSample(CalendarDaySample sample) -> std::expected<void, ChartError> {
    const auto SERIAL_RES = parse_day_serial(sample);
    if (!SERIAL_RES) {
        return std::unexpected(SERIAL_RES.error());
    }
    m_samples.push_back(sample);
    m_cached_calendar.reset();
    RebuildLegendEntries();
    return {};
}

auto ChartCalendarHeatmap::SetSamples(std::span<const CalendarDaySample> samples)
    -> std::expected<void, ChartError> {
    auto validated = build_resolved_calendar<CachedCalendar>(samples, m_options);
    if (!validated) {
        return std::unexpected(validated.error());
    }
    m_samples.assign(samples.begin(), samples.end());
    m_cached_calendar.emplace(std::move(*validated));
    RebuildLegendEntries();
    return {};
}

void ChartCalendarHeatmap::ClearSamples() noexcept {
    m_samples.clear();
    m_cached_calendar.reset();
    RebuildLegendEntries();
}

void ChartCalendarHeatmap::RebuildLegendEntries() {
    m_legend_entries.clear();
    m_legend_entries.reserve(LEGEND_STEP_COUNT);

    const auto CAL_RES = EnsureResolvedCalendar();
    const double MIN_V = CAL_RES ? (*CAL_RES)->m_min_val : 0.0;
    const double MAX_V = CAL_RES ? (*CAL_RES)->m_max_val : 1.0;

    std::array<char, 32U> buf{};
    const double STEP_SIZE =
        std::max(0.1, (MAX_V - MIN_V) / static_cast<double>(LEGEND_STEP_COUNT - 1U));
    for (std::size_t step = 0U; step < LEGEND_STEP_COUNT; ++step) {
        const double T_VAL =
            static_cast<double>(step) / static_cast<double>(LEGEND_STEP_COUNT - 1U);
        const double VAL = MIN_V + (T_VAL * (MAX_V - MIN_V));
        const std::string_view VAL_STR =
            AxisScale::FormatTickValueTo(std::span<char>{buf}, VAL, STEP_SIZE);
        m_legend_entries.push_back(LegendEntry{
            .m_label = std::string{VAL_STR},
            .m_color = sample_calendar_ramp(m_options.m_color_ramp, T_VAL),
            .m_visible = true,
        });
    }
}

auto ChartCalendarHeatmap::EnsureResolvedCalendar() const
    -> std::expected<const CachedCalendar *, ChartError> {
    if (!m_cached_calendar.has_value()) {
        m_cached_calendar.emplace(build_resolved_calendar<CachedCalendar>(m_samples, m_options));
    }
    if (!m_cached_calendar->has_value()) {
        return std::unexpected(m_cached_calendar->error());
    }
    return &(**m_cached_calendar);
}

auto ChartCalendarHeatmap::ComputePrimaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    const auto CAL_RES = EnsureResolvedCalendar();
    if (!CAL_RES) {
        return std::unexpected(CAL_RES.error());
    }
    return geometry::DataBounds::Create(0.0, 1.0, 0.0, 1.0).value();
}

auto ChartCalendarHeatmap::RenderPlotContent(const ChartFrameContext &ctx,
                                             render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const auto CAL_RES = EnsureResolvedCalendar();
    if (!CAL_RES) {
        return std::unexpected(CAL_RES.error());
    }
    const CachedCalendar &cal = **CAL_RES;
    if (cal.m_week_count == 0U) {
        return {};
    }

    const geometry::RectBounds PLOT = ctx.m_effective_viewport.GetPlotRect();
    const double LEFT_GUTTER = m_options.m_show_weekday_labels ? 36.0 : 8.0;
    const double TOP_HEADER = m_options.m_show_month_labels ? 22.0 : 8.0;
    const double RIGHT_PAD = 8.0;
    const double BOT_PAD = 8.0;

    const double AVAIL_W = std::max(24.0, PLOT.m_width - LEFT_GUTTER - RIGHT_PAD);
    const double AVAIL_H = std::max(24.0, PLOT.m_height - TOP_HEADER - BOT_PAD);

    const double GAP = m_options.m_cell_gap_px;
    const double TOTAL_GAP_X =
        (cal.m_week_count > 1U) ? (static_cast<double>(cal.m_week_count - 1U) * GAP) : 0.0;
    const double TOTAL_GAP_Y = static_cast<double>(DAYS_PER_WEEK - 1U) * GAP;

    const double MAX_CELL_W = (AVAIL_W - TOTAL_GAP_X) / static_cast<double>(cal.m_week_count);
    const double MAX_CELL_H = (AVAIL_H - TOTAL_GAP_Y) / static_cast<double>(DAYS_PER_WEEK);
    const double CELL_SIZE = std::max(2.0, std::min(MAX_CELL_W, MAX_CELL_H));

    const double GRID_W = (CELL_SIZE * static_cast<double>(cal.m_week_count)) + TOTAL_GAP_X;
    const double GRID_H = (CELL_SIZE * static_cast<double>(DAYS_PER_WEEK)) + TOTAL_GAP_Y;

    const double GRID_X = PLOT.m_left + LEFT_GUTTER + std::max(0.0, (AVAIL_W - GRID_W) * 0.5);
    const double GRID_Y = PLOT.m_top + TOP_HEADER + std::max(0.0, (AVAIL_H - GRID_H) * 0.5);
    const double STEP = CELL_SIZE + GAP;

    const render::ColorRgba EMPTY_BG =
        render::ColorRgba::Rgba(ctx.m_theme.m_major_grid_stroke.m_color.m_red,
                                ctx.m_theme.m_major_grid_stroke.m_color.m_green,
                                ctx.m_theme.m_major_grid_stroke.m_color.m_blue,
                                90U);
    const render::StrokeStyle CELL_BORDER{
        .m_color = render::ColorRgba::Rgba(ctx.m_theme.m_background_color.m_red,
                                           ctx.m_theme.m_background_color.m_green,
                                           ctx.m_theme.m_background_color.m_blue,
                                           140U),
        .m_width = (CELL_SIZE >= 8.0) ? 0.8 : 0.0,
    };

    const double VAL_SPAN = std::max(1e-12, cal.m_max_val - cal.m_min_val);

    // 1. Weekday labels on left gutter (Mon/Wed/Fri or alternating rows when compact)
    if (m_options.m_show_weekday_labels && (CELL_SIZE >= 6.0)) {
        const auto &names = m_options.m_week_starts_monday ? WEEKDAY_MON_FIRST : WEEKDAY_SUN_FIRST;
        const double FONT_PT = std::clamp(CELL_SIZE * 0.65, 7.5, ctx.m_theme.m_axis_label_font_pt);
        const bool ALL_ROWS = (STEP >= (FONT_PT + 3.0));
        for (std::size_t row = 0U; row < DAYS_PER_WEEK; ++row) {
            if (!ALL_ROWS && ((row % 2U) != 1U)) {
                continue;
            }
            const double TEXT_Y = GRID_Y + (static_cast<double>(row) * STEP) + (0.5 * CELL_SIZE);
            if (!frame.PushText(geometry::ScreenPoint{.m_x_coord = GRID_X - 6.0,
                                                      .m_y_coord = TEXT_Y},
                                names.at(row),
                                FONT_PT,
                                ctx.m_theme.m_axis_label_color,
                                render::TextAlign::RIGHT,
                                render::TextBaseline::MIDDLE)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    // 2. Day cells + month headers
    const double MONTH_FONT_PT = std::max(8.0, ctx.m_theme.m_axis_label_font_pt);

    unsigned last_labeled_month = 0U;
    double last_month_label_x = -1e9;

    const std::size_t DAY_COUNT = cal.m_day_values.size();
    for (std::size_t day_idx = 0U; day_idx < DAY_COUNT; ++day_idx) {
        const std::size_t SLOT = cal.m_first_weekday_offset + day_idx;
        const std::size_t WEEK_COL = SLOT / DAYS_PER_WEEK;
        const std::size_t WD_ROW = SLOT % DAYS_PER_WEEK;

        const double CX = GRID_X + (static_cast<double>(WEEK_COL) * STEP);
        const double CY = GRID_Y + (static_cast<double>(WD_ROW) * STEP);

        if (m_options.m_show_month_labels) {
            const std::chrono::sys_days SYS_D{
                std::chrono::days{cal.m_min_day_serial + static_cast<std::int64_t>(day_idx)}};
            const std::chrono::year_month_day YMD{SYS_D};
            const unsigned MONTH_NUM = static_cast<unsigned>(YMD.month());
            if ((MONTH_NUM != last_labeled_month) && (MONTH_NUM >= 1U) && (MONTH_NUM <= 12U)) {
                if ((CX - last_month_label_x) >= (MONTH_FONT_PT * 2.6)) {
                    if (!frame.PushText(geometry::ScreenPoint{.m_x_coord = CX,
                                                              .m_y_coord = GRID_Y - 5.0},
                                        MONTH_NAMES.at(MONTH_NUM - 1U),
                                        MONTH_FONT_PT,
                                        ctx.m_theme.m_axis_label_color,
                                        render::TextAlign::LEFT,
                                        render::TextBaseline::BOTTOM)) {
                        return std::unexpected(ChartError::RENDER_FAILURE);
                    }
                    last_month_label_x = CX;
                }
                last_labeled_month = MONTH_NUM;
            }
        }

        const auto &opt_val = cal.m_day_values.at(day_idx);
        if (!opt_val.has_value() && !m_options.m_show_empty_days) {
            continue;
        }

        render::ColorRgba fill_color = EMPTY_BG;
        if (opt_val.has_value()) {
            const double NORM_T = (*opt_val - cal.m_min_val) / VAL_SPAN;
            fill_color = sample_calendar_ramp(m_options.m_color_ramp, NORM_T);
        }

        const geometry::RectBounds CELL_RECT{
            .m_left = CX,
            .m_top = CY,
            .m_width = CELL_SIZE,
            .m_height = CELL_SIZE,
        };
        const render::FillStyle CELL_FILL{
            .m_color = fill_color,
            .m_mode = render::FillMode::SOLID,
        };
        if (!frame.PushRect(CELL_RECT, CELL_FILL, CELL_BORDER)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    return {};
}

}  // namespace chartplus::kernel
