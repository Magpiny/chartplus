// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ffi/cp_charts.cpp
// Purpose:     C ABI polymorphic chart dispatch, mutators, and decimation
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ffi/cp_charts.h"

#include "ffi/ffi_bridge.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/transform.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/categorical_series.hpp"
#include "chartplus/kernel/chart_bar_graph.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/kernel/chart_candlestick.hpp"
#include "chartplus/kernel/chart_column_graph.hpp"
#include "chartplus/kernel/chart_combo.hpp"
#include "chartplus/kernel/chart_heatmap.hpp"
#include "chartplus/kernel/chart_histogram.hpp"
#include "chartplus/kernel/chart_line.hpp"
#include "chartplus/kernel/chart_pie.hpp"
#include "chartplus/kernel/chart_scatter.hpp"
#include "chartplus/kernel/decimation.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

static_assert(sizeof(CpDataPoint2D) == sizeof(chartplus::ds::DataPoint2D),
              "CpDataPoint2D and DataPoint2D must share identical byte size.");
static_assert(alignof(CpDataPoint2D) == alignof(chartplus::ds::DataPoint2D),
              "CpDataPoint2D and DataPoint2D must share identical alignment.");
static_assert(offsetof(CpDataPoint2D, m_x) == offsetof(chartplus::ds::DataPoint2D, m_x) &&
                  offsetof(CpDataPoint2D, m_y) == offsetof(chartplus::ds::DataPoint2D, m_y),
              "CpDataPoint2D and DataPoint2D field offsets must match.");
static_assert(
    std::is_standard_layout_v<chartplus::ds::DataPoint2D> &&
        std::is_trivially_copyable_v<chartplus::ds::DataPoint2D>,
    "DataPoint2D must be standard-layout and trivially copyable for zero-copy FFI spans.");

namespace {
template<typename ChartT, typename ClearFn>
[[nodiscard]] CpStatus clear_chart_as(CpChartHandle chart, ClearFn clear_fn) {
    // Runtime type was already verified against chart->m_type by the caller's switch.
    auto *ptr = static_cast<ChartT *>(chart->m_chart.get());
    clear_fn(*ptr);
    return CP_STATUS_OK;
}

}  // namespace

namespace chartplus::ffi_internal {

namespace {

template<typename ChartType>
[[nodiscard]] auto unwrap_chart_as(CpChartHandle handle, CpChartType expected_type) noexcept
    -> std::expected<ChartType *, CpStatus> {
    if (handle == nullptr || handle->m_chart == nullptr) {
        return std::unexpected(
            record_error(CP_STATUS_NULL_POINTER, "CpChartHandle must not be NULL."));
    }
    if (handle->m_type != expected_type) {
        return std::unexpected(record_error(CP_STATUS_UNSUPPORTED_OPERATION,
                                            "Chart handle type does not support this operation."));
    }
    return static_cast<ChartType *>(handle->m_chart.get());
}

[[nodiscard]] CpStatus map_decimation_error(kernel::DecimationError err) noexcept {
    switch (err) {
        case kernel::DecimationError::EMPTY_INPUT:
            return CP_STATUS_EMPTY_DATA;
        case kernel::DecimationError::NON_FINITE_SAMPLE:
            return CP_STATUS_NON_FINITE_DATA;
        case kernel::DecimationError::DESTINATION_TOO_SMALL:
            return CP_STATUS_BUFFER_TOO_SMALL;
        case kernel::DecimationError::INVALID_TARGET_COUNT:
            return CP_STATUS_INVALID_ARGUMENT;
    }
    return CP_STATUS_INVALID_ARGUMENT;
}

[[nodiscard]] auto resolve_initial_config(const CpChartConfig *config_ptr)
    -> std::expected<kernel::ChartConfig, CpStatus> {
    if (config_ptr == nullptr) {
        return kernel::ChartConfig{};
    }
    return to_cpp_chart_config(*config_ptr);
}

template<typename ChartType, typename... Args>
[[nodiscard]] CpStatus create_chart_handle(CpChartType chart_type,
                                           const CpChartConfig *config_ptr,
                                           CpChartHandle *out_chart,
                                           Args &&...extra_args) {
    if (out_chart == nullptr) {
        return record_error(CP_STATUS_NULL_POINTER, "out_chart must not be NULL.");
    }
    *out_chart = nullptr;

    const auto CFG_RES = resolve_initial_config(config_ptr);
    if (!CFG_RES.has_value()) {
        return CFG_RES.error();
    }

    auto instance = std::make_unique<ChartType>(CFG_RES.value(), std::forward<Args>(extra_args)...);
    auto wrapper = std::make_unique<CpChartHandle_T>(CpChartHandle_T{
        .m_type = chart_type,
        .m_chart = std::move(instance),
        .m_histogram_norm = CP_HIST_NORM_COUNT,
    });
    *out_chart = wrapper.release();
    return CP_STATUS_OK;
}

[[nodiscard]] auto parse_decimation_algorithm(CpDecimationAlgorithm algo) noexcept
    -> std::expected<kernel::DecimationAlgorithm, CpStatus> {
    switch (algo) {
        case CP_DECIMATE_NONE:
            return kernel::DecimationAlgorithm::NONE;
        case CP_DECIMATE_LTTB:
            return kernel::DecimationAlgorithm::LTTB;
        case CP_DECIMATE_MIN_MAX:
            return kernel::DecimationAlgorithm::MIN_MAX;
        case CP_DECIMATE_MAX_ENUM:
            break;
    }
    return std::unexpected(
        record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpDecimationAlgorithm enumerator."));
}

[[nodiscard]] auto parse_line_mode(CpLineSeriesMode mode) noexcept
    -> std::expected<kernel::LineSeriesMode, CpStatus> {
    switch (mode) {
        case CP_LINE_MODE_LINE_ONLY:
            return kernel::LineSeriesMode::LINE_ONLY;
        case CP_LINE_MODE_AREA_FILLED:
            return kernel::LineSeriesMode::AREA_FILLED;
        case CP_LINE_MODE_MAX_ENUM:
            break;
    }
    return std::unexpected(
        record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpLineSeriesMode enumerator."));
}

[[nodiscard]] auto parse_dash_style(CpLineDashStyle dash) noexcept
    -> std::expected<render::LineDashStyle, CpStatus> {
    switch (dash) {
        case CP_DASH_SOLID:
            return render::LineDashStyle::SOLID;
        case CP_DASH_DASHED:
            return render::LineDashStyle::DASHED;
        case CP_DASH_DOTTED:
            return render::LineDashStyle::DOTTED;
        case CP_DASH_MAX_ENUM:
            break;
    }
    return std::unexpected(
        record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpLineDashStyle enumerator."));
}

[[nodiscard]] auto parse_stack_mode(CpCategoricalStackMode mode) noexcept
    -> std::expected<kernel::CategoricalStackMode, CpStatus> {
    switch (mode) {
        case CP_STACK_GROUPED:
            return kernel::CategoricalStackMode::GROUPED;
        case CP_STACK_STACKED:
            return kernel::CategoricalStackMode::STACKED;
        case CP_STACK_MAX_ENUM:
            break;
    }
    return std::unexpected(
        record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpCategoricalStackMode enumerator."));
}

[[nodiscard]] auto parse_candle_style(CpCandleStyle style) noexcept
    -> std::expected<kernel::CandleStyle, CpStatus> {
    switch (style) {
        case CP_CANDLE_STYLE_CANDLESTICK:
            return kernel::CandleStyle::CANDLESTICK;
        case CP_CANDLE_STYLE_OHLC_BAR:
            return kernel::CandleStyle::OHLC_BAR;
        case CP_CANDLE_STYLE_MAX_ENUM:
            break;
    }
    return std::unexpected(
        record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpCandleStyle enumerator."));
}

[[nodiscard]] auto parse_heatmap_palette(CpHeatmapPalette palette) noexcept
    -> std::expected<kernel::HeatmapColorRamp, CpStatus> {
    switch (palette) {
        case CP_HEATMAP_VIRIDIS:
            return kernel::HeatmapColorRamp::VIRIDIS;
        case CP_HEATMAP_PLASMA:
            return kernel::HeatmapColorRamp::PLASMA;
        case CP_HEATMAP_THERMAL:
            return kernel::HeatmapColorRamp::THERMAL;
        case CP_HEATMAP_DIVERGING_COOL_WARM:
            return kernel::HeatmapColorRamp::DIVERGING_COOL_WARM;
        case CP_HEATMAP_MAX_ENUM:
            break;
    }
    return std::unexpected(
        record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpHeatmapPalette enumerator."));
}

[[nodiscard]] auto validate_histogram_normalization(CpHistogramNormalization norm)
    -> std::expected<CpHistogramNormalization, CpStatus> {
    switch (norm) {
        case CP_HIST_NORM_COUNT:
        case CP_HIST_NORM_PROBABILITY:
        case CP_HIST_NORM_DENSITY:
            return norm;
        case CP_HIST_NORM_MAX_ENUM:
            break;
    }
    return std::unexpected(
        record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpHistogramNormalization enumerator."));
}

[[nodiscard]] auto view_c_points_2d(const CpDataPoint2D *points, std::size_t count) noexcept
    -> std::expected<std::span<const ds::DataPoint2D>, CpStatus> {
    if (count == 0U) {
        return std::span<const ds::DataPoint2D>{};
    }
    if (count > MAX_FFI_ELEMENT_CAPACITY) [[unlikely]] {
        return std::unexpected(record_error(CP_STATUS_INVALID_ARGUMENT,
                                            "point_count exceeds maximum FFI safety limit."));
    }
    if (points == nullptr) [[unlikely]] {
        return std::unexpected(
            record_error(CP_STATUS_NULL_POINTER, "points buffer must not be NULL when count > 0."));
    }

    const std::span<const ds::DataPoint2D> ZERO_COPY_SPAN{
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
        reinterpret_cast<const ds::DataPoint2D *>(points),
        count,
    };
    for (const ds::DataPoint2D &sample : ZERO_COPY_SPAN) {
        if (!sample.IsFinite()) [[unlikely]] {
            return std::unexpected(
                record_error(CP_STATUS_NON_FINITE_DATA, "2D sample coordinates must be finite."));
        }
    }
    return ZERO_COPY_SPAN;
}

[[nodiscard]] auto convert_double_buffer(const double *values,
                                         std::size_t count,
                                         std::string_view label)
    -> std::expected<std::vector<double>, CpStatus> {
    if (count == 0U) {
        return std::vector<double>{};
    }
    if (count > MAX_FFI_ELEMENT_CAPACITY) [[unlikely]] {
        return std::unexpected(
            record_error(CP_STATUS_INVALID_ARGUMENT, "Numeric array count exceeds safety limit."));
    }
    if (values == nullptr) {
        return std::unexpected(record_error(CP_STATUS_NULL_POINTER, label));
    }

    const std::span<const double> C_SPAN{values, count};
    for (const double VAL : C_SPAN) {
        if (!std::isfinite(VAL)) {
            return std::unexpected(record_error(CP_STATUS_NON_FINITE_DATA,
                                                "Input numeric array contains NaN or Inf."));
        }
    }
    return std::vector<double>{C_SPAN.begin(), C_SPAN.end()};
}

[[nodiscard]] auto convert_c_string_array(const char *const *strings, std::size_t count)
    -> std::expected<std::vector<std::string>, CpStatus> {
    if (count == 0U) {
        return std::vector<std::string>{};
    }
    if (count > MAX_FFI_ELEMENT_CAPACITY) [[unlikely]] {
        return std::unexpected(
            record_error(CP_STATUS_INVALID_ARGUMENT, "String array count exceeds safety limit."));
    }
    if (strings == nullptr) {
        return std::unexpected(
            record_error(CP_STATUS_NULL_POINTER, "String array pointer must not be NULL."));
    }

    const std::span<const char *const> C_SPAN{strings, count};
    std::vector<std::string> result;
    result.reserve(count);
    for (const char *entry : C_SPAN) {
        auto str_res = copy_bounded_c_string(entry);
        if (!str_res.has_value()) {
            return std::unexpected(str_res.error());
        }
        result.push_back(std::move(str_res.value()));
    }
    return result;
}

[[nodiscard]] auto to_cpp_line_spec(const CpLineSeriesSpec &c_spec)
    -> std::expected<kernel::LineSeriesSpec, CpStatus> {
    const auto MODE_RES = parse_line_mode(c_spec.m_mode);
    if (!MODE_RES.has_value()) {
        return std::unexpected(MODE_RES.error());
    }
    const auto DASH_RES = parse_dash_style(c_spec.m_dash_style);
    if (!DASH_RES.has_value()) {
        return std::unexpected(DASH_RES.error());
    }
    const auto DEC_RES = parse_decimation_algorithm(c_spec.m_decimation);
    if (!DEC_RES.has_value()) {
        return std::unexpected(DEC_RES.error());
    }
    if (!std::isfinite(c_spec.m_line_width)) {
        return std::unexpected(
            record_error(CP_STATUS_INVALID_ARGUMENT, "m_line_width must be finite."));
    }
    if (c_spec.m_max_render_points > MAX_FFI_ELEMENT_CAPACITY ||
        c_spec.m_max_retained_samples > MAX_FFI_ELEMENT_CAPACITY) [[unlikely]] {
        return std::unexpected(
            record_error(CP_STATUS_INVALID_ARGUMENT,
                         "Line series point/retention cap exceeds safety limit."));
    }
    auto name_res = copy_bounded_c_string(c_spec.m_name);
    if (!name_res.has_value()) {
        return std::unexpected(name_res.error());
    }

    kernel::LineSeriesSpec spec{};
    spec.m_name = std::move(name_res.value());
    if (c_spec.m_has_custom_color) {
        spec.m_custom_color = to_cpp_color(c_spec.m_custom_color);
    }
    spec.m_mode = MODE_RES.value();
    spec.m_dash_style = DASH_RES.value();
    spec.m_line_width = c_spec.m_line_width;
    spec.m_show_markers = c_spec.m_show_markers;
    spec.m_visible = c_spec.m_visible;
    spec.m_decimation = DEC_RES.value();
    if (c_spec.m_max_render_points > 0U) {
        spec.m_max_render_points = c_spec.m_max_render_points;
    }
    if (c_spec.m_max_retained_samples > 0U) {
        spec.m_max_retained_samples = c_spec.m_max_retained_samples;
    }
    return spec;
}

[[nodiscard]] auto to_cpp_scatter_spec(const CpScatterSeriesSpec &c_spec)
    -> std::expected<kernel::ScatterSeriesSpec, CpStatus> {
    const auto DEC_RES = parse_decimation_algorithm(c_spec.m_decimation);
    if (!DEC_RES.has_value()) {
        return std::unexpected(DEC_RES.error());
    }
    if (!std::isfinite(c_spec.m_point_radius) || c_spec.m_point_radius <= 0.0) {
        return std::unexpected(
            record_error(CP_STATUS_INVALID_ARGUMENT, "m_point_radius must be finite and > 0.0."));
    }
    if (c_spec.m_max_render_points > MAX_FFI_ELEMENT_CAPACITY) [[unlikely]] {
        return std::unexpected(
            record_error(CP_STATUS_INVALID_ARGUMENT, "m_max_render_points exceeds safety limit."));
    }
    auto name_res = copy_bounded_c_string(c_spec.m_name);
    if (!name_res.has_value()) {
        return std::unexpected(name_res.error());
    }

    kernel::ScatterSeriesSpec spec{};
    spec.m_name = std::move(name_res.value());
    if (c_spec.m_has_custom_color) {
        spec.m_custom_color = to_cpp_color(c_spec.m_custom_color);
    }
    spec.m_point_radius = c_spec.m_point_radius;
    spec.m_fill_alpha = c_spec.m_fill_alpha;
    spec.m_show_drop_stems_in_3d = c_spec.m_show_drop_stems_in_3d;
    spec.m_visible = c_spec.m_visible;
    spec.m_decimation = DEC_RES.value();
    if (c_spec.m_max_render_points > 0U) {
        spec.m_max_render_points = c_spec.m_max_render_points;
    }
    return spec;
}

[[nodiscard]] auto to_cpp_column_options(const CpBarColumnOptions &c_opts) noexcept
    -> std::expected<kernel::ColumnGraphOptions, CpStatus> {
    const auto STACK_RES = parse_stack_mode(c_opts.m_stack_mode);
    if (!STACK_RES.has_value()) {
        return std::unexpected(STACK_RES.error());
    }
    if (!std::isfinite(c_opts.m_category_fill_ratio) || c_opts.m_category_fill_ratio <= 0.0 ||
        c_opts.m_category_fill_ratio > 1.0) {
        return std::unexpected(record_error(CP_STATUS_INVALID_ARGUMENT,
                                            "m_category_fill_ratio must be in (0.0, 1.0]."));
    }
    if (!std::isfinite(c_opts.m_group_gap_ratio) || c_opts.m_group_gap_ratio < 0.0 ||
        c_opts.m_group_gap_ratio >= 1.0) {
        return std::unexpected(
            record_error(CP_STATUS_INVALID_ARGUMENT, "m_group_gap_ratio must be in [0.0, 1.0)."));
    }

    return kernel::ColumnGraphOptions{
        .m_stack_mode = STACK_RES.value(),
        .m_category_fill_ratio = c_opts.m_category_fill_ratio,
        .m_group_gap_ratio = c_opts.m_group_gap_ratio,
        .m_show_category_labels = c_opts.m_show_category_labels,
        .m_show_value_labels = c_opts.m_show_value_labels,
    };
}

[[nodiscard]] auto to_cpp_bar_options(const CpBarColumnOptions &c_opts) noexcept
    -> std::expected<kernel::BarGraphOptions, CpStatus> {
    const auto STACK_RES = parse_stack_mode(c_opts.m_stack_mode);
    if (!STACK_RES.has_value()) {
        return std::unexpected(STACK_RES.error());
    }
    if (!std::isfinite(c_opts.m_category_fill_ratio) || c_opts.m_category_fill_ratio <= 0.0 ||
        c_opts.m_category_fill_ratio > 1.0) {
        return std::unexpected(record_error(CP_STATUS_INVALID_ARGUMENT,
                                            "m_category_fill_ratio must be in (0.0, 1.0]."));
    }
    if (!std::isfinite(c_opts.m_group_gap_ratio) || c_opts.m_group_gap_ratio < 0.0 ||
        c_opts.m_group_gap_ratio >= 1.0) {
        return std::unexpected(
            record_error(CP_STATUS_INVALID_ARGUMENT, "m_group_gap_ratio must be in [0.0, 1.0)."));
    }

    return kernel::BarGraphOptions{
        .m_stack_mode = STACK_RES.value(),
        .m_category_fill_ratio = c_opts.m_category_fill_ratio,
        .m_group_gap_ratio = c_opts.m_group_gap_ratio,
        .m_show_category_labels = c_opts.m_show_category_labels,
        .m_show_value_labels = c_opts.m_show_value_labels,
    };
}

[[nodiscard]] auto to_cpp_categorical_spec(const CpCategoricalSeriesSpec &c_spec)
    -> std::expected<kernel::CategoricalSeriesSpec, CpStatus> {
    auto name_res = copy_bounded_c_string(c_spec.m_name);
    if (!name_res.has_value()) {
        return std::unexpected(name_res.error());
    }
    auto vals_res = convert_double_buffer(c_spec.m_values,
                                          c_spec.m_value_count,
                                          "m_values must not be NULL when m_value_count > 0.");
    if (!vals_res.has_value()) {
        return std::unexpected(vals_res.error());
    }

    kernel::CategoricalSeriesSpec spec{};
    spec.m_name = std::move(name_res.value());
    if (c_spec.m_has_custom_color) {
        spec.m_custom_color = to_cpp_color(c_spec.m_custom_color);
    }
    spec.m_visible = c_spec.m_visible;
    spec.m_values = std::move(vals_res.value());
    return spec;
}

[[nodiscard]] auto to_cpp_combo_line_spec(const CpComboLineSeriesSpec &c_spec)
    -> std::expected<kernel::ComboLineSeriesSpec, CpStatus> {
    const auto MODE_RES = parse_line_mode(c_spec.m_mode);
    if (!MODE_RES.has_value()) {
        return std::unexpected(MODE_RES.error());
    }
    const auto DASH_RES = parse_dash_style(c_spec.m_dash_style);
    if (!DASH_RES.has_value()) {
        return std::unexpected(DASH_RES.error());
    }
    if (!std::isfinite(c_spec.m_line_width)) {
        return std::unexpected(
            record_error(CP_STATUS_INVALID_ARGUMENT, "m_line_width must be finite."));
    }
    auto name_res = copy_bounded_c_string(c_spec.m_name);
    if (!name_res.has_value()) {
        return std::unexpected(name_res.error());
    }

    auto vals_res = convert_double_buffer(c_spec.m_values,
                                          c_spec.m_value_count,
                                          "m_values must not be NULL when m_value_count > 0.");
    if (!vals_res.has_value()) {
        return std::unexpected(vals_res.error());
    }

    kernel::ComboLineSeriesSpec spec{};
    spec.m_name = std::move(name_res.value());
    if (c_spec.m_has_custom_color) {
        spec.m_custom_color = to_cpp_color(c_spec.m_custom_color);
    }
    spec.m_mode = MODE_RES.value();
    spec.m_dash_style = DASH_RES.value();
    spec.m_line_width = c_spec.m_line_width;
    spec.m_show_markers = c_spec.m_show_markers;
    spec.m_use_secondary_y_axis = c_spec.m_use_secondary_y_axis;
    spec.m_visible = c_spec.m_visible;
    spec.m_values = std::move(vals_res.value());
    return spec;
}

[[nodiscard]] auto to_cpp_candlestick_options(const CpCandlestickOptions &c_opts) noexcept
    -> std::expected<kernel::CandlestickOptions, CpStatus> {
    const auto STYLE_RES = parse_candle_style(c_opts.m_style);
    if (!STYLE_RES.has_value()) {
        return std::unexpected(STYLE_RES.error());
    }
    if (!std::isfinite(c_opts.m_body_width_ratio) || c_opts.m_body_width_ratio <= 0.0 ||
        c_opts.m_body_width_ratio > 1.0) {
        return std::unexpected(
            record_error(CP_STATUS_INVALID_ARGUMENT, "m_body_width_ratio must be in (0.0, 1.0]."));
    }
    if (!std::isfinite(c_opts.m_wick_width_px) || c_opts.m_wick_width_px <= 0.0) {
        return std::unexpected(
            record_error(CP_STATUS_INVALID_ARGUMENT, "m_wick_width_px must be finite and > 0.0."));
    }

    kernel::CandlestickOptions opts{};
    opts.m_style = STYLE_RES.value();
    opts.m_body_width_ratio = c_opts.m_body_width_ratio;
    opts.m_wick_width_px = c_opts.m_wick_width_px;
    opts.m_hollow_bullish = c_opts.m_hollow_bullish;
    opts.m_show_category_labels = c_opts.m_show_category_labels;
    if (c_opts.m_has_bullish_override) {
        opts.m_bullish_color_override = to_cpp_color(c_opts.m_bullish_color_override);
    }
    if (c_opts.m_has_bearish_override) {
        opts.m_bearish_color_override = to_cpp_color(c_opts.m_bearish_color_override);
    }
    return opts;
}

[[nodiscard]] auto to_cpp_ohlc_sample(const CpOhlcSample &c_sample)
    -> std::expected<kernel::OhlcSample, CpStatus> {
    auto label_res = copy_bounded_c_string(c_sample.m_label);
    if (!label_res.has_value()) {
        return std::unexpected(label_res.error());
    }
    kernel::OhlcSample sample{
        .m_open = c_sample.m_open,
        .m_high = c_sample.m_high,
        .m_low = c_sample.m_low,
        .m_close = c_sample.m_close,
        .m_label = std::move(label_res.value()),
    };
    if (!sample.IsValid()) {
        return std::unexpected(record_error(
            CP_STATUS_NON_FINITE_DATA,
            "CpOhlcSample must have finite prices with High >= max(O,C) >= min(O,C) >= Low."));
    }
    return sample;
}

[[nodiscard]] auto to_cpp_pie_options(const CpPieChartOptions &c_opts) noexcept
    -> std::expected<kernel::PieChartOptions, CpStatus> {
    if (!std::isfinite(c_opts.m_inner_radius_ratio) || c_opts.m_inner_radius_ratio < 0.0 ||
        c_opts.m_inner_radius_ratio >= 1.0) {
        return std::unexpected(record_error(CP_STATUS_INVALID_ARGUMENT,
                                            "m_inner_radius_ratio must be in [0.0, 1.0)."));
    }
    if (!std::isfinite(c_opts.m_start_angle_deg) || !std::isfinite(c_opts.m_explode_offset_px) ||
        c_opts.m_explode_offset_px < 0.0 || !std::isfinite(c_opts.m_extrude_depth_px) ||
        c_opts.m_extrude_depth_px < 0.0) {
        return std::unexpected(record_error(CP_STATUS_INVALID_ARGUMENT,
                                            "Pie angle and offset parameters must be valid."));
    }

    return kernel::PieChartOptions{
        .m_inner_radius_ratio = c_opts.m_inner_radius_ratio,
        .m_start_angle_deg = c_opts.m_start_angle_deg,
        .m_explode_offset_px = c_opts.m_explode_offset_px,
        .m_extrude_depth_px = c_opts.m_extrude_depth_px,
        .m_show_slice_labels = c_opts.m_show_slice_labels,
        .m_show_percentages = c_opts.m_show_percentages,
    };
}

[[nodiscard]] auto to_cpp_pie_slice(const CpPieSliceSpec &c_slice)
    -> std::expected<kernel::PieSliceSpec, CpStatus> {
    if (!std::isfinite(c_slice.m_value) || c_slice.m_value < 0.0) {
        return std::unexpected(record_error(CP_STATUS_NON_FINITE_DATA,
                                            "Pie slice magnitude must be finite and >= 0.0."));
    }
    auto label_res = copy_bounded_c_string(c_slice.m_label);
    if (!label_res.has_value()) {
        return std::unexpected(label_res.error());
    }

    kernel::PieSliceSpec slice{};
    slice.m_label = std::move(label_res.value());
    slice.m_value = c_slice.m_value;
    if (c_slice.m_has_custom_color) {
        slice.m_custom_color = to_cpp_color(c_slice.m_custom_color);
    }
    slice.m_exploded = c_slice.m_exploded;
    slice.m_visible = c_slice.m_visible;
    return slice;
}

[[nodiscard]] auto to_cpp_heatmap_options(const CpHeatmapOptions &c_opts) noexcept
    -> std::expected<kernel::HeatmapOptions, CpStatus> {
    const auto PALETTE_RES = parse_heatmap_palette(c_opts.m_palette);
    if (!PALETTE_RES.has_value()) {
        return std::unexpected(PALETTE_RES.error());
    }
    if (!std::isfinite(c_opts.m_cell_gap_px) || c_opts.m_cell_gap_px < 0.0) {
        return std::unexpected(
            record_error(CP_STATUS_INVALID_ARGUMENT, "m_cell_gap_px must be finite and >= 0.0."));
    }
    if (c_opts.m_has_min_clamp && !std::isfinite(c_opts.m_min_value)) {
        return std::unexpected(
            record_error(CP_STATUS_NON_FINITE_DATA, "m_min_value must be finite when clamped."));
    }
    if (c_opts.m_has_max_clamp && !std::isfinite(c_opts.m_max_value)) {
        return std::unexpected(
            record_error(CP_STATUS_NON_FINITE_DATA, "m_max_value must be finite when clamped."));
    }
    if (c_opts.m_has_min_clamp && c_opts.m_has_max_clamp &&
        c_opts.m_min_value >= c_opts.m_max_value) {
        return std::unexpected(record_error(CP_STATUS_INVALID_ARGUMENT,
                                            "m_min_value must be strictly less than m_max_value."));
    }

    kernel::HeatmapOptions opts{};
    opts.m_color_ramp = PALETTE_RES.value();
    opts.m_cell_gap_px = c_opts.m_cell_gap_px;
    opts.m_show_axis_labels = c_opts.m_show_axis_labels;
    opts.m_show_cell_values = c_opts.m_show_cell_values;
    if (c_opts.m_has_min_clamp) {
        opts.m_min_value_override = c_opts.m_min_value;
    }
    if (c_opts.m_has_max_clamp) {
        opts.m_max_value_override = c_opts.m_max_value;
    }
    return opts;
}

[[nodiscard]] auto to_kernel_histogram_bin_method(CpHistogramBinRule rule)
    -> std::expected<kernel::HistogramBinMethod, CpStatus> {
    switch (rule) {
        case CP_HIST_BIN_STURGES:
            return kernel::HistogramBinMethod::STURGES;
        case CP_HIST_BIN_SCOTT:
            return kernel::HistogramBinMethod::SCOTT;
        case CP_HIST_BIN_FREEDMAN_DIACONIS:
            return kernel::HistogramBinMethod::FREEDMAN_DIACONIS;
        case CP_HIST_BIN_FIXED_COUNT:
            return kernel::HistogramBinMethod::FIXED_COUNT;
        case CP_HIST_BIN_MAX_ENUM:
            break;
    }
    return std::unexpected(
        record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpHistogramBinRule enumerator."));
}

[[nodiscard]] auto to_kernel_histogram_options(const CpHistogramOptions &c_opts)
    -> std::expected<kernel::HistogramOptions, CpStatus> {
    const auto METHOD_RES = to_kernel_histogram_bin_method(c_opts.m_bin_rule);
    if (!METHOD_RES) {
        return std::unexpected(METHOD_RES.error());
    }
    const auto NORM_RES = validate_histogram_normalization(c_opts.m_normalization);
    if (!NORM_RES) {
        return std::unexpected(NORM_RES.error());
    }

    std::size_t bin_count = (c_opts.m_fixed_bin_count > 0U) ? c_opts.m_fixed_bin_count : 10U;
    if ((c_opts.m_max_bin_count > 0U) && (bin_count > c_opts.m_max_bin_count)) {
        bin_count = c_opts.m_max_bin_count;
    }

    kernel::HistogramOptions opts{};
    opts.m_bin_method = METHOD_RES.value();
    opts.m_fixed_bin_count = bin_count;
    opts.m_normalize_density = (NORM_RES.value() == CP_HIST_NORM_DENSITY);
    opts.m_bar_gap_ratio =
        (c_opts.m_bin_gap_px > 0.0) ? std::clamp(c_opts.m_bin_gap_px / 24.0, 0.0, 0.5) : 0.04;
    opts.m_show_bin_labels = c_opts.m_show_bin_labels;
    if (c_opts.m_has_custom_color) {
        opts.m_custom_color = to_cpp_color(c_opts.m_custom_color);
    }
    if (c_opts.m_series_name != nullptr) {
        auto name_res = copy_bounded_c_string(c_opts.m_series_name);
        if (!name_res.has_value()) {
            return std::unexpected(name_res.error());
        }
        if (!name_res->empty()) {
            opts.m_series_name = std::move(name_res.value());
        }
    }
    return opts;
}

[[nodiscard]] render::ColorRgba sample_ramp_stops(std::span<const render::ColorRgba> stops,
                                                  double normalized_t) noexcept {
    const double CLAMPED_T = std::clamp(normalized_t, 0.0, 1.0);
    if (stops.empty()) {
        return render::ColorRgba::BLACK;
    }
    if (stops.size() == 1U || CLAMPED_T <= 0.0) {
        return stops.front();
    }
    if (CLAMPED_T >= 1.0) {
        return stops.back();
    }

    const std::size_t SEGMENT_COUNT = stops.size() - 1U;
    const double SCALED = CLAMPED_T * static_cast<double>(SEGMENT_COUNT);
    const std::size_t IDX =
        std::min(static_cast<std::size_t>(std::floor(SCALED)), SEGMENT_COUNT - 1U);
    const double LOCAL_T = SCALED - static_cast<double>(IDX);

    const render::ColorRgba &C0 = stops[IDX];
    const render::ColorRgba &C1 = stops[IDX + 1U];

    const auto lerp_u8 = [](std::uint8_t a, std::uint8_t b, double frac) noexcept -> std::uint8_t {
        const double BLENDED =
            static_cast<double>(a) + ((static_cast<double>(b) - static_cast<double>(a)) * frac);
        return static_cast<std::uint8_t>(std::lround(std::clamp(BLENDED, 0.0, 255.0)));
    };

    return render::ColorRgba::Rgba(lerp_u8(C0.m_red, C1.m_red, LOCAL_T),
                                   lerp_u8(C0.m_green, C1.m_green, LOCAL_T),
                                   lerp_u8(C0.m_blue, C1.m_blue, LOCAL_T),
                                   lerp_u8(C0.m_alpha, C1.m_alpha, LOCAL_T));
}

}  // namespace

}  // namespace chartplus::ffi_internal

extern "C" {

// =============================================================================
// 1. Shared Polymorphic Operations
// =============================================================================

void CpChartDestroy(CpChartHandle chart) {
    delete chart;
}

CpStatus CpChartGetType(CpChartHandle chart, CpChartType *out_type) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || out_type == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "chart and out_type must not be NULL.");
        }
        *out_type = chart->m_type;
        return CP_STATUS_OK;
    });
}

CpStatus CpChartSetConfig(CpChartHandle chart, const CpChartConfig *config) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr || config == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "chart and config must not be NULL.");
        }
        const auto CFG_RES = chartplus::ffi_internal::to_cpp_chart_config(*config);
        if (!CFG_RES.has_value()) {
            return CFG_RES.error();
        }
        chart->m_chart->SetConfig(CFG_RES.value());
        return CP_STATUS_OK;
    });
}

CpStatus CpChartSetHoverOverlay(CpChartHandle chart, const CpHoverOverlay *overlay) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr || overlay == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "chart and overlay must not be NULL.");
        }
        const auto OVERLAY_RES = chartplus::ffi_internal::to_cpp_hover_overlay(*overlay);
        if (!OVERLAY_RES.has_value()) {
            return OVERLAY_RES.error();
        }
        chart->m_chart->SetHoverOverlay(OVERLAY_RES.value());
        return CP_STATUS_OK;
    });
}

CpStatus CpChartHasCartesianAxes(CpChartHandle chart, bool *out_has_axes) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr || out_has_axes == nullptr) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_NULL_POINTER, "chart and out_has_axes must not be NULL.");
        }
        *out_has_axes = chart->m_chart->HasCartesianAxes();
        return CP_STATUS_OK;
    });
}

CpStatus CpChartSetLegendItemVisible(CpChartHandle chart, size_t item_idx, bool visible) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "chart must not be NULL.");
        }
        const auto VIS_RES = chart->m_chart->SetLegendItemVisible(item_idx, visible);
        if (!VIS_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(VIS_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartGetPrimaryDataBounds(CpChartHandle chart,
                                     bool *out_has_bounds,
                                     CpDataBounds *out_bounds) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr || out_has_bounds == nullptr ||
            out_bounds == nullptr) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_NULL_POINTER, "chart, out_has_bounds, and out_bounds must not be NULL.");
        }
        if (!chart->m_chart->HasCartesianAxes()) {
            *out_has_bounds = false;
            *out_bounds = CpDataBounds{};
            return CP_STATUS_OK;
        }
        const auto BOUNDS = chart->m_chart->GetPrimaryDataBounds();
        if (BOUNDS.has_value()) {
            *out_has_bounds = true;
            *out_bounds = chartplus::ffi_internal::to_c_data_bounds(*BOUNDS);
        } else {
            *out_has_bounds = false;
            *out_bounds = CpDataBounds{};
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartClearHoverOverlay(CpChartHandle chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "chart must not be NULL.");
        }
        chart->m_chart->ClearHoverOverlay();
        return CP_STATUS_OK;
    });
}

CpStatus CpChartBuildFrame(CpChartHandle chart,
                           CpViewport viewport,
                           CpFrameListHandle out_frame_list) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr || out_frame_list == nullptr) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_NULL_POINTER, "chart and out_frame_list must not be NULL.");
        }
        const auto VP_RES = chartplus::ffi_internal::to_cpp_viewport(viewport);
        if (!VP_RES.has_value()) {
            return VP_RES.error();
        }
        out_frame_list->InvalidateCommandCache();
        const auto BUILD_RES = chart->m_chart->BuildFrame(VP_RES.value(), out_frame_list->m_frame);
        if (!BUILD_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(BUILD_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartComputeLegendItems(CpChartHandle chart,
                                   CpViewport viewport,
                                   CpLegendItemInfo *out_items,
                                   size_t item_cap,
                                   size_t *out_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr || out_count == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "chart and out_count must not be NULL.");
        }
        const auto VP_RES = chartplus::ffi_internal::to_cpp_viewport(viewport);
        if (!VP_RES.has_value()) {
            return VP_RES.error();
        }

        const chartplus::kernel::ChartConfig &cfg = chart->m_chart->GetConfig();
        const chartplus::kernel::ChartTheme THEME =
            chartplus::kernel::ChartTheme::FromPreset(cfg.m_theme_preset)
                .ScaledForViewport(VP_RES->TotalWidth(), VP_RES->TotalHeight());
        const auto LAYOUT =
            chartplus::kernel::ChartBase::ComputeLegendLayout(VP_RES.value(),
                                                              cfg,
                                                              THEME,
                                                              chart->m_chart->GetLegendEntries(),
                                                              chart->m_chart->HasCartesianAxes());

        const std::size_t TOTAL = LAYOUT.m_items.size();
        *out_count = TOTAL;

        if (out_items == nullptr) {
            return CP_STATUS_OK;
        }
        if (item_cap < TOTAL) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_BUFFER_TOO_SMALL,
                "out_items capacity is smaller than legend item count.");
        }

        const std::span<CpLegendItemInfo> OUT_ITEMS{out_items, TOTAL};
        for (const auto &[IDX, item] : std::views::zip(std::views::iota(0UZ), LAYOUT.m_items)) {
            OUT_ITEMS[IDX] = CpLegendItemInfo{
                .m_series_idx = item.m_series_idx,
                .m_swatch_rect = chartplus::ffi_internal::to_c_rect(item.m_swatch_rect),
                .m_hit_rect = chartplus::ffi_internal::to_c_rect(item.m_hit_rect),
                .m_color = chartplus::ffi_internal::to_c_color(item.m_color),
                .m_visible = item.m_visible,
            };
        }

        return CP_STATUS_OK;
    });
}

// =============================================================================
// 2. Decimation & Statistical Summary Utilities
// =============================================================================

CpStatus CpDecimateLttb(const CpDataPoint2D *source,
                        size_t source_count,
                        CpDataPoint2D *dest,
                        size_t dest_cap,
                        size_t target_count,
                        size_t *out_written) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (dest == nullptr || out_written == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "dest and out_written must not be NULL.");
        }
        if (dest_cap > chartplus::ffi_internal::MAX_FFI_ELEMENT_CAPACITY) [[unlikely]] {
            return chartplus::ffi_internal::record_error(CP_STATUS_INVALID_ARGUMENT,
                                                         "dest_cap exceeds safety limit.");
        }
        const auto SRC_RES = chartplus::ffi_internal::view_c_points_2d(source, source_count);
        if (!SRC_RES.has_value()) {
            return SRC_RES.error();
        }

        const std::span<chartplus::ds::DataPoint2D> DEST_SPAN{
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
            reinterpret_cast<chartplus::ds::DataPoint2D *>(dest),
            dest_cap,
        };
        const auto DEC_RES =
            chartplus::kernel::Decimator::DecimateLttb(SRC_RES.value(), DEST_SPAN, target_count);
        if (!DEC_RES.has_value()) {
            return chartplus::ffi_internal::map_decimation_error(DEC_RES.error());
        }

        *out_written = DEC_RES.value();
        return CP_STATUS_OK;
    });
}

CpStatus CpDecimateMinMax(const CpDataPoint2D *source,
                          size_t source_count,
                          CpDataPoint2D *dest,
                          size_t dest_cap,
                          size_t bucket_count,
                          size_t *out_written) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (dest == nullptr || out_written == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "dest and out_written must not be NULL.");
        }
        if (dest_cap > chartplus::ffi_internal::MAX_FFI_ELEMENT_CAPACITY) [[unlikely]] {
            return chartplus::ffi_internal::record_error(CP_STATUS_INVALID_ARGUMENT,
                                                         "dest_cap exceeds safety limit.");
        }
        const auto SRC_RES = chartplus::ffi_internal::view_c_points_2d(source, source_count);
        if (!SRC_RES.has_value()) {
            return SRC_RES.error();
        }

        const std::span<chartplus::ds::DataPoint2D> DEST_SPAN{
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
            reinterpret_cast<chartplus::ds::DataPoint2D *>(dest),
            dest_cap,
        };
        const auto DEC_RES =
            chartplus::kernel::Decimator::DecimateMinMax(SRC_RES.value(), DEST_SPAN, bucket_count);
        if (!DEC_RES.has_value()) {
            return chartplus::ffi_internal::map_decimation_error(DEC_RES.error());
        }

        *out_written = DEC_RES.value();
        return CP_STATUS_OK;
    });
}

CpStatus CpComputeSeriesStats(const CpDataPoint2D *source,
                              size_t source_count,
                              CpSeriesSummaryStats *out_stats) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (out_stats == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "out_stats must not be NULL.");
        }
        const auto SRC_RES = chartplus::ffi_internal::view_c_points_2d(source, source_count);
        if (!SRC_RES.has_value()) {
            return SRC_RES.error();
        }

        const auto STATS_RES = chartplus::kernel::Decimator::ComputeSeriesStats(SRC_RES.value());
        if (!STATS_RES.has_value()) {
            return chartplus::ffi_internal::map_decimation_error(STATS_RES.error());
        }

        const chartplus::kernel::SeriesSummaryStats &STATS = STATS_RES.value();
        *out_stats = CpSeriesSummaryStats{
            .m_count = STATS.m_count,
            .m_min_y = STATS.m_min_y,
            .m_max_y = STATS.m_max_y,
            .m_mean_y = STATS.m_mean_y,
            .m_variance_y = STATS.m_variance_y,
            .m_std_dev_y = STATS.m_std_dev_y,
        };
        return CP_STATUS_OK;
    });
}

// =============================================================================
// 3. Chart Family A: Line & Area Chart (CP_CHART_LINE)
// =============================================================================

CpStatus CpChartLineCreate(const CpChartConfig *config, CpChartHandle *out_chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        return chartplus::ffi_internal::create_chart_handle<chartplus::kernel::ChartLine>(
            CP_CHART_LINE, config, out_chart);
    });
}

CpStatus CpChartLineAddSeries(CpChartHandle chart,
                              const CpLineSeriesSpec *spec,
                              const CpDataPoint2D *points,
                              size_t point_count,
                              size_t *out_series_idx) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (spec == nullptr || out_series_idx == nullptr) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_NULL_POINTER, "spec and out_series_idx must not be NULL.");
        }
        auto line_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartLine>(chart,
                                                                                   CP_CHART_LINE);
        if (!line_res.has_value()) {
            return line_res.error();
        }
        auto spec_res = chartplus::ffi_internal::to_cpp_line_spec(*spec);
        if (!spec_res.has_value()) {
            return spec_res.error();
        }
        const auto PTS_RES = chartplus::ffi_internal::view_c_points_2d(points, point_count);
        if (!PTS_RES.has_value()) {
            return PTS_RES.error();
        }

        const auto ADD_RES =
            line_res.value()->AddSeries(std::move(spec_res.value()), PTS_RES.value());
        if (!ADD_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(ADD_RES.error());
        }
        *out_series_idx = ADD_RES.value();
        return CP_STATUS_OK;
    });
}

CpStatus CpChartLineUpdateSeriesData(CpChartHandle chart,
                                     size_t series_idx,
                                     const CpDataPoint2D *points,
                                     size_t point_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto line_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartLine>(chart,
                                                                                   CP_CHART_LINE);
        if (!line_res.has_value()) {
            return line_res.error();
        }
        const auto PTS_RES = chartplus::ffi_internal::view_c_points_2d(points, point_count);
        if (!PTS_RES.has_value()) {
            return PTS_RES.error();
        }

        const auto UPD_RES = line_res.value()->UpdateSeriesData(series_idx, PTS_RES.value());
        if (!UPD_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(UPD_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartLinePushLiveSample(CpChartHandle chart, size_t series_idx, CpDataPoint2D point) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto line_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartLine>(chart,
                                                                                   CP_CHART_LINE);
        if (!line_res.has_value()) {
            return line_res.error();
        }
        const auto PT_RES = chartplus::ds::DataPoint2D::Create(point.m_x, point.m_y);
        if (!PT_RES.has_value()) {
            return chartplus::ffi_internal::record_error(
                chartplus::ffi_internal::map_sanitize_error(PT_RES.error()),
                "Live sample coordinates must be finite.");
        }

        const auto PUSH_RES = line_res.value()->PushLiveSample(series_idx, PT_RES.value());
        if (!PUSH_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(PUSH_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartLinePushLiveSamples(CpChartHandle chart,
                                    size_t series_idx,
                                    const CpDataPoint2D *points,
                                    size_t point_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto line_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartLine>(chart,
                                                                                   CP_CHART_LINE);
        if (!line_res.has_value()) {
            return line_res.error();
        }
        const auto PTS_RES = chartplus::ffi_internal::view_c_points_2d(points, point_count);
        if (!PTS_RES.has_value()) {
            return PTS_RES.error();
        }

        const auto PUSH_RES = line_res.value()->PushLiveSamples(series_idx, PTS_RES.value());
        if (!PUSH_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(PUSH_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartLineResetLiveSessionYBounds(CpChartHandle chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto line_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartLine>(chart,
                                                                                   CP_CHART_LINE);
        if (!line_res.has_value()) {
            return line_res.error();
        }
        line_res.value()->ResetLiveSessionYBounds();
        return CP_STATUS_OK;
    });
}

CpStatus CpChartLineSetSeriesVisible(CpChartHandle chart, size_t series_idx, bool visible) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto line_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartLine>(chart,
                                                                                   CP_CHART_LINE);
        if (!line_res.has_value()) {
            return line_res.error();
        }
        const auto VIS_RES = line_res.value()->SetSeriesVisible(series_idx, visible);
        if (!VIS_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(VIS_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartLineClearSeries(CpChartHandle chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto line_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartLine>(chart,
                                                                                   CP_CHART_LINE);
        if (!line_res.has_value()) {
            return line_res.error();
        }
        line_res.value()->ClearSeries();
        return CP_STATUS_OK;
    });
}

CpStatus CpChartLineFindNearestPoint(CpChartHandle chart,
                                     CpViewport viewport,
                                     CpScreenPoint cursor_pos,
                                     double max_radius_px,
                                     bool *out_found,
                                     CpLineHitResult *out_hit) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (out_found == nullptr || out_hit == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "out_found and out_hit must not be NULL.");
        }
        *out_found = false;

        auto line_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartLine>(chart,
                                                                                   CP_CHART_LINE);
        if (!line_res.has_value()) {
            return line_res.error();
        }
        const auto VP_RES = chartplus::ffi_internal::to_cpp_viewport(viewport);
        if (!VP_RES.has_value()) {
            return VP_RES.error();
        }
        if (!std::isfinite(cursor_pos.m_x_coord) || !std::isfinite(cursor_pos.m_y_coord) ||
            !std::isfinite(max_radius_px) || max_radius_px < 0.0) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_INVALID_ARGUMENT,
                "cursor_pos and max_radius_px must be finite and valid.");
        }

        const auto HIT =
            line_res.value()->FindNearestPoint(VP_RES.value(),
                                               chartplus::ffi_internal::to_cpp_point(cursor_pos),
                                               max_radius_px);
        if (HIT.has_value()) {
            *out_found = true;
            *out_hit = CpLineHitResult{
                .m_series_idx = HIT->m_series_idx,
                .m_sample_idx = HIT->m_sample_idx,
                .m_data_point =
                    CpDataPoint2D{
                        .m_x = HIT->m_data_point.m_x,
                        .m_y = HIT->m_data_point.m_y,
                    },
                .m_screen_point = chartplus::ffi_internal::to_c_point(HIT->m_screen_point),
                .m_distance_sq = HIT->m_distance_sq,
            };
        }
        return CP_STATUS_OK;
    });
}

// =============================================================================
// 4. Chart Family B: Scatter Plot (CP_CHART_SCATTER)
// =============================================================================

CpStatus CpChartScatterCreate(const CpChartConfig *config, CpChartHandle *out_chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        return chartplus::ffi_internal::create_chart_handle<chartplus::kernel::ChartScatter>(
            CP_CHART_SCATTER, config, out_chart);
    });
}

CpStatus CpChartScatterAddSeries(CpChartHandle chart,
                                 const CpScatterSeriesSpec *spec,
                                 const CpDataPoint2D *points,
                                 size_t point_count,
                                 size_t *out_series_idx) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (spec == nullptr || out_series_idx == nullptr) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_NULL_POINTER, "spec and out_series_idx must not be NULL.");
        }
        auto scatter_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartScatter>(
                chart, CP_CHART_SCATTER);
        if (!scatter_res.has_value()) {
            return scatter_res.error();
        }
        auto spec_res = chartplus::ffi_internal::to_cpp_scatter_spec(*spec);
        if (!spec_res.has_value()) {
            return spec_res.error();
        }
        const auto PTS_RES = chartplus::ffi_internal::view_c_points_2d(points, point_count);
        if (!PTS_RES.has_value()) {
            return PTS_RES.error();
        }

        const auto ADD_RES =
            scatter_res.value()->AddSeries(std::move(spec_res.value()), PTS_RES.value());
        if (!ADD_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(ADD_RES.error());
        }
        *out_series_idx = ADD_RES.value();
        return CP_STATUS_OK;
    });
}

CpStatus CpChartScatterUpdateSeriesData(CpChartHandle chart,
                                        size_t series_idx,
                                        const CpDataPoint2D *points,
                                        size_t point_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto scatter_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartScatter>(
                chart, CP_CHART_SCATTER);
        if (!scatter_res.has_value()) {
            return scatter_res.error();
        }
        const auto PTS_RES = chartplus::ffi_internal::view_c_points_2d(points, point_count);
        if (!PTS_RES.has_value()) {
            return PTS_RES.error();
        }

        const auto UPD_RES = scatter_res.value()->UpdateSeriesData(series_idx, PTS_RES.value());
        if (!UPD_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(UPD_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartScatterSetSeriesVisible(CpChartHandle chart, size_t series_idx, bool visible) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto scatter_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartScatter>(
                chart, CP_CHART_SCATTER);
        if (!scatter_res.has_value()) {
            return scatter_res.error();
        }
        const auto VIS_RES = scatter_res.value()->SetSeriesVisible(series_idx, visible);
        if (!VIS_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(VIS_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartScatterClearSeries(CpChartHandle chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto scatter_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartScatter>(
                chart, CP_CHART_SCATTER);
        if (!scatter_res.has_value()) {
            return scatter_res.error();
        }
        scatter_res.value()->ClearSeries();
        return CP_STATUS_OK;
    });
}

// =============================================================================
// 5. Chart Families C, D & E: Column, Horizontal Bar & Combo Charts
// =============================================================================

CpStatus CpChartColumnCreate(const CpChartConfig *config,
                             const CpBarColumnOptions *options,
                             CpChartHandle *out_chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        chartplus::kernel::ColumnGraphOptions cpp_opts{};
        if (options != nullptr) {
            const auto OPTS_RES = chartplus::ffi_internal::to_cpp_column_options(*options);
            if (!OPTS_RES.has_value()) {
                return OPTS_RES.error();
            }
            cpp_opts = OPTS_RES.value();
        }
        return chartplus::ffi_internal::create_chart_handle<chartplus::kernel::ChartColumnGraph>(
            CP_CHART_COLUMN, config, out_chart, cpp_opts);
    });
}

CpStatus CpChartBarCreate(const CpChartConfig *config,
                          const CpBarColumnOptions *options,
                          CpChartHandle *out_chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        chartplus::kernel::BarGraphOptions cpp_opts{};
        if (options != nullptr) {
            const auto OPTS_RES = chartplus::ffi_internal::to_cpp_bar_options(*options);
            if (!OPTS_RES.has_value()) {
                return OPTS_RES.error();
            }
            cpp_opts = OPTS_RES.value();
        }
        return chartplus::ffi_internal::create_chart_handle<chartplus::kernel::ChartBarGraph>(
            CP_CHART_BAR, config, out_chart, cpp_opts);
    });
}

CpStatus CpChartBarColumnSetOptions(CpChartHandle chart, const CpBarColumnOptions *options) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr || options == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "chart and options must not be NULL.");
        }

        if (chart->m_type == CP_CHART_COLUMN) {
            auto col_res =
                chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartColumnGraph>(
                    chart, CP_CHART_COLUMN);
            if (!col_res.has_value()) {
                return col_res.error();
            }
            const auto OPTS_RES = chartplus::ffi_internal::to_cpp_column_options(*options);
            if (!OPTS_RES.has_value()) {
                return OPTS_RES.error();
            }
            col_res.value()->SetOptions(OPTS_RES.value());
            return CP_STATUS_OK;
        }

        if (chart->m_type == CP_CHART_BAR) {
            auto bar_res =
                chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartBarGraph>(
                    chart, CP_CHART_BAR);
            if (!bar_res.has_value()) {
                return bar_res.error();
            }
            const auto OPTS_RES = chartplus::ffi_internal::to_cpp_bar_options(*options);
            if (!OPTS_RES.has_value()) {
                return OPTS_RES.error();
            }
            bar_res.value()->SetOptions(OPTS_RES.value());
            return CP_STATUS_OK;
        }

        return chartplus::ffi_internal::record_error(
            CP_STATUS_UNSUPPORTED_OPERATION,
            "CpChartBarColumnSetOptions requires CP_CHART_COLUMN or CP_CHART_BAR.");
    });
}

CpStatus CpChartCategoricalSetCategories(CpChartHandle chart,
                                         const char *const *categories,
                                         size_t category_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "chart must not be NULL.");
        }
        const auto CATS_RES =
            chartplus::ffi_internal::convert_c_string_array(categories, category_count);
        if (!CATS_RES.has_value()) {
            return CATS_RES.error();
        }
        const std::span<const std::string> CATS_SPAN{CATS_RES.value()};

        switch (chart->m_type) {
            case CP_CHART_COLUMN: {
                auto res =
                    chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartColumnGraph>(
                        chart, CP_CHART_COLUMN);
                if (!res.has_value()) {
                    return res.error();
                }
                res.value()->SetCategories(CATS_SPAN);
                return CP_STATUS_OK;
            }
            case CP_CHART_BAR: {
                auto res =
                    chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartBarGraph>(
                        chart, CP_CHART_BAR);
                if (!res.has_value()) {
                    return res.error();
                }
                res.value()->SetCategories(CATS_SPAN);
                return CP_STATUS_OK;
            }
            case CP_CHART_COMBO: {
                auto res = chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartCombo>(
                    chart, CP_CHART_COMBO);
                if (!res.has_value()) {
                    return res.error();
                }
                res.value()->SetCategories(CATS_SPAN);
                return CP_STATUS_OK;
            }
            case CP_CHART_LINE:
            default:
                break;
        }
        return chartplus::ffi_internal::record_error(
            CP_STATUS_UNSUPPORTED_OPERATION,
            "CpChartCategoricalSetCategories requires Column, Bar, or Combo chart.");
    });
}

CpStatus CpChartBarColumnAddSeries(CpChartHandle chart,
                                   const CpCategoricalSeriesSpec *spec,
                                   size_t *out_series_idx) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr || spec == nullptr ||
            out_series_idx == nullptr) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_NULL_POINTER, "chart, spec, and out_series_idx must not be NULL.");
        }
        auto spec_res = chartplus::ffi_internal::to_cpp_categorical_spec(*spec);
        if (!spec_res.has_value()) {
            return spec_res.error();
        }

        if (chart->m_type == CP_CHART_COLUMN) {
            auto col_res =
                chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartColumnGraph>(
                    chart, CP_CHART_COLUMN);
            if (!col_res.has_value()) {
                return col_res.error();
            }
            const auto ADD_RES = col_res.value()->AddSeries(std::move(spec_res.value()));
            if (!ADD_RES.has_value()) {
                return chartplus::ffi_internal::map_chart_error(ADD_RES.error());
            }
            *out_series_idx = ADD_RES.value();
            return CP_STATUS_OK;
        }

        if (chart->m_type == CP_CHART_BAR) {
            auto bar_res =
                chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartBarGraph>(
                    chart, CP_CHART_BAR);
            if (!bar_res.has_value()) {
                return bar_res.error();
            }
            const auto ADD_RES = bar_res.value()->AddSeries(std::move(spec_res.value()));
            if (!ADD_RES.has_value()) {
                return chartplus::ffi_internal::map_chart_error(ADD_RES.error());
            }
            *out_series_idx = ADD_RES.value();
            return CP_STATUS_OK;
        }

        return chartplus::ffi_internal::record_error(
            CP_STATUS_UNSUPPORTED_OPERATION,
            "CpChartBarColumnAddSeries requires CP_CHART_COLUMN or CP_CHART_BAR.");
    });
}

CpStatus CpChartBarColumnUpdateSeriesValues(CpChartHandle chart,
                                            size_t series_idx,
                                            const double *values,
                                            size_t value_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "chart must not be NULL.");
        }
        const auto VALS_RES = chartplus::ffi_internal::convert_double_buffer(
            values, value_count, "values must not be NULL when value_count > 0.");
        if (!VALS_RES.has_value()) {
            return VALS_RES.error();
        }
        const std::span<const double> VALS_SPAN{VALS_RES.value()};

        if (chart->m_type == CP_CHART_COLUMN) {
            auto col_res =
                chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartColumnGraph>(
                    chart, CP_CHART_COLUMN);
            if (!col_res.has_value()) {
                return col_res.error();
            }
            const auto UPD_RES = col_res.value()->UpdateSeriesValues(series_idx, VALS_SPAN);
            if (!UPD_RES.has_value()) {
                return chartplus::ffi_internal::map_chart_error(UPD_RES.error());
            }
            return CP_STATUS_OK;
        }

        if (chart->m_type == CP_CHART_BAR) {
            auto bar_res =
                chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartBarGraph>(
                    chart, CP_CHART_BAR);
            if (!bar_res.has_value()) {
                return bar_res.error();
            }
            const auto UPD_RES = bar_res.value()->UpdateSeriesValues(series_idx, VALS_SPAN);
            if (!UPD_RES.has_value()) {
                return chartplus::ffi_internal::map_chart_error(UPD_RES.error());
            }
            return CP_STATUS_OK;
        }

        return chartplus::ffi_internal::record_error(
            CP_STATUS_UNSUPPORTED_OPERATION,
            "CpChartBarColumnUpdateSeriesValues requires CP_CHART_COLUMN or CP_CHART_BAR.");
    });
}

CpStatus CpChartBarColumnSetSeriesVisible(CpChartHandle chart, size_t series_idx, bool visible) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "chart must not be NULL.");
        }

        if (chart->m_type == CP_CHART_COLUMN) {
            auto col_res =
                chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartColumnGraph>(
                    chart, CP_CHART_COLUMN);
            if (!col_res.has_value()) {
                return col_res.error();
            }
            const auto VIS_RES = col_res.value()->SetSeriesVisible(series_idx, visible);
            if (!VIS_RES.has_value()) {
                return chartplus::ffi_internal::map_chart_error(VIS_RES.error());
            }
            return CP_STATUS_OK;
        }

        if (chart->m_type == CP_CHART_BAR) {
            auto bar_res =
                chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartBarGraph>(
                    chart, CP_CHART_BAR);
            if (!bar_res.has_value()) {
                return bar_res.error();
            }
            const auto VIS_RES = bar_res.value()->SetSeriesVisible(series_idx, visible);
            if (!VIS_RES.has_value()) {
                return chartplus::ffi_internal::map_chart_error(VIS_RES.error());
            }
            return CP_STATUS_OK;
        }

        return chartplus::ffi_internal::record_error(
            CP_STATUS_UNSUPPORTED_OPERATION,
            "CpChartBarColumnSetSeriesVisible requires CP_CHART_COLUMN or CP_CHART_BAR.");
    });
}

CpStatus CpChartComboCreate(const CpChartConfig *config,
                            CpCategoricalStackMode column_stack_mode,
                            CpChartHandle *out_chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        const auto STACK_RES = chartplus::ffi_internal::parse_stack_mode(column_stack_mode);
        if (!STACK_RES.has_value()) {
            return STACK_RES.error();
        }
        return chartplus::ffi_internal::create_chart_handle<chartplus::kernel::ChartCombo>(
            CP_CHART_COMBO, config, out_chart, STACK_RES.value());
    });
}

CpStatus CpChartComboAddColumnSeries(CpChartHandle chart,
                                     const CpCategoricalSeriesSpec *spec,
                                     size_t *out_series_idx) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (spec == nullptr || out_series_idx == nullptr) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_NULL_POINTER, "spec and out_series_idx must not be NULL.");
        }
        auto combo_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartCombo>(chart,
                                                                                    CP_CHART_COMBO);
        if (!combo_res.has_value()) {
            return combo_res.error();
        }
        auto spec_res = chartplus::ffi_internal::to_cpp_categorical_spec(*spec);
        if (!spec_res.has_value()) {
            return spec_res.error();
        }

        const auto ADD_RES = combo_res.value()->AddColumnSeries(std::move(spec_res.value()));
        if (!ADD_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(ADD_RES.error());
        }
        *out_series_idx = ADD_RES.value();
        return CP_STATUS_OK;
    });
}

CpStatus CpChartComboAddLineSeries(CpChartHandle chart,
                                   const CpComboLineSeriesSpec *spec,
                                   size_t *out_series_idx) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (spec == nullptr || out_series_idx == nullptr) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_NULL_POINTER, "spec and out_series_idx must not be NULL.");
        }
        auto combo_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartCombo>(chart,
                                                                                    CP_CHART_COMBO);
        if (!combo_res.has_value()) {
            return combo_res.error();
        }
        auto spec_res = chartplus::ffi_internal::to_cpp_combo_line_spec(*spec);
        if (!spec_res.has_value()) {
            return spec_res.error();
        }

        const auto ADD_RES = combo_res.value()->AddLineSeries(std::move(spec_res.value()));
        if (!ADD_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(ADD_RES.error());
        }
        *out_series_idx = ADD_RES.value();
        return CP_STATUS_OK;
    });
}

// =============================================================================
// 6. Chart Family F: Financial Candlestick & OHLC (CP_CHART_CANDLESTICK)
// =============================================================================

CpStatus CpChartCandlestickCreate(const CpChartConfig *config,
                                  const CpCandlestickOptions *options,
                                  CpChartHandle *out_chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        chartplus::kernel::CandlestickOptions cpp_opts{};
        if (options != nullptr) {
            const auto OPTS_RES = chartplus::ffi_internal::to_cpp_candlestick_options(*options);
            if (!OPTS_RES.has_value()) {
                return OPTS_RES.error();
            }
            cpp_opts = OPTS_RES.value();
        }
        return chartplus::ffi_internal::create_chart_handle<chartplus::kernel::ChartCandlestick>(
            CP_CHART_CANDLESTICK, config, out_chart, cpp_opts);
    });
}

CpStatus CpChartCandlestickSetOptions(CpChartHandle chart, const CpCandlestickOptions *options) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (options == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "options must not be NULL.");
        }
        auto candle_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartCandlestick>(
                chart, CP_CHART_CANDLESTICK);
        if (!candle_res.has_value()) {
            return candle_res.error();
        }
        const auto OPTS_RES = chartplus::ffi_internal::to_cpp_candlestick_options(*options);
        if (!OPTS_RES.has_value()) {
            return OPTS_RES.error();
        }
        candle_res.value()->SetOptions(OPTS_RES.value());
        return CP_STATUS_OK;
    });
}

CpStatus CpChartCandlestickSetSamples(CpChartHandle chart,
                                      const CpOhlcSample *samples,
                                      size_t sample_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto candle_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartCandlestick>(
                chart, CP_CHART_CANDLESTICK);
        if (!candle_res.has_value()) {
            return candle_res.error();
        }
        if (sample_count > chartplus::ffi_internal::MAX_FFI_ELEMENT_CAPACITY) [[unlikely]] {
            return chartplus::ffi_internal::record_error(CP_STATUS_INVALID_ARGUMENT,
                                                         "sample_count exceeds safety limit.");
        }
        if (sample_count > 0U && samples == nullptr) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_NULL_POINTER, "samples must not be NULL when sample_count > 0.");
        }

        std::vector<chartplus::kernel::OhlcSample> cpp_samples;
        cpp_samples.reserve(sample_count);

        if (sample_count > 0U) {
            const std::span<const CpOhlcSample> C_SPAN{samples, sample_count};
            for (const CpOhlcSample &item : C_SPAN) {
                auto sample_res = chartplus::ffi_internal::to_cpp_ohlc_sample(item);
                if (!sample_res.has_value()) {
                    return sample_res.error();
                }
                cpp_samples.push_back(std::move(sample_res.value()));
            }
        }

        const auto SET_RES = candle_res.value()->SetSamples(
            std::span<const chartplus::kernel::OhlcSample>{cpp_samples});
        if (!SET_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(SET_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartCandlestickAppendSample(CpChartHandle chart, const CpOhlcSample *sample) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (sample == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "sample must not be NULL.");
        }
        auto candle_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartCandlestick>(
                chart, CP_CHART_CANDLESTICK);
        if (!candle_res.has_value()) {
            return candle_res.error();
        }
        auto sample_res = chartplus::ffi_internal::to_cpp_ohlc_sample(*sample);
        if (!sample_res.has_value()) {
            return sample_res.error();
        }
        const auto APP_RES = candle_res.value()->AppendSample(std::move(sample_res.value()));
        if (!APP_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(APP_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartCandlestickUpdateLastSample(CpChartHandle chart, const CpOhlcSample *sample) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (sample == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "sample must not be NULL.");
        }
        auto candle_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartCandlestick>(
                chart, CP_CHART_CANDLESTICK);
        if (!candle_res.has_value()) {
            return candle_res.error();
        }
        auto sample_res = chartplus::ffi_internal::to_cpp_ohlc_sample(*sample);
        if (!sample_res.has_value()) {
            return sample_res.error();
        }
        const auto UPD_RES = candle_res.value()->UpdateLastSample(std::move(sample_res.value()));
        if (!UPD_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(UPD_RES.error());
        }
        return CP_STATUS_OK;
    });
}

// =============================================================================
// 7. Chart Family G: Pie & Annular Doughnut (CP_CHART_PIE)
// =============================================================================

CpStatus CpChartPieCreate(const CpChartConfig *config,
                          const CpPieChartOptions *options,
                          CpChartHandle *out_chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        chartplus::kernel::PieChartOptions cpp_opts{};
        if (options != nullptr) {
            const auto OPTS_RES = chartplus::ffi_internal::to_cpp_pie_options(*options);
            if (!OPTS_RES.has_value()) {
                return OPTS_RES.error();
            }
            cpp_opts = OPTS_RES.value();
        }
        return chartplus::ffi_internal::create_chart_handle<chartplus::kernel::ChartPie>(
            CP_CHART_PIE, config, out_chart, cpp_opts);
    });
}

CpStatus CpChartPieSetOptions(CpChartHandle chart, const CpPieChartOptions *options) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (options == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "options must not be NULL.");
        }
        auto pie_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartPie>(chart,
                                                                                  CP_CHART_PIE);
        if (!pie_res.has_value()) {
            return pie_res.error();
        }
        const auto OPTS_RES = chartplus::ffi_internal::to_cpp_pie_options(*options);
        if (!OPTS_RES.has_value()) {
            return OPTS_RES.error();
        }
        pie_res.value()->SetOptions(OPTS_RES.value());
        return CP_STATUS_OK;
    });
}

CpStatus CpChartPieAddSlice(CpChartHandle chart,
                            const CpPieSliceSpec *slice,
                            size_t *out_slice_idx) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (slice == nullptr || out_slice_idx == nullptr) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_NULL_POINTER, "slice and out_slice_idx must not be NULL.");
        }
        auto pie_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartPie>(chart,
                                                                                  CP_CHART_PIE);
        if (!pie_res.has_value()) {
            return pie_res.error();
        }
        auto slice_res = chartplus::ffi_internal::to_cpp_pie_slice(*slice);
        if (!slice_res.has_value()) {
            return slice_res.error();
        }
        const auto ADD_RES = pie_res.value()->AddSlice(std::move(slice_res.value()));
        if (!ADD_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(ADD_RES.error());
        }
        *out_slice_idx = ADD_RES.value();
        return CP_STATUS_OK;
    });
}

CpStatus CpChartPieSetSlices(CpChartHandle chart,
                             const CpPieSliceSpec *slices,
                             size_t slice_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto pie_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartPie>(chart,
                                                                                  CP_CHART_PIE);
        if (!pie_res.has_value()) {
            return pie_res.error();
        }
        if (slice_count > chartplus::ffi_internal::MAX_FFI_ELEMENT_CAPACITY) [[unlikely]] {
            return chartplus::ffi_internal::record_error(CP_STATUS_INVALID_ARGUMENT,
                                                         "slice_count exceeds safety limit.");
        }
        if (slice_count > 0U && slices == nullptr) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_NULL_POINTER, "slices must not be NULL when slice_count > 0.");
        }

        std::vector<chartplus::kernel::PieSliceSpec> cpp_slices;
        cpp_slices.reserve(slice_count);

        if (slice_count > 0U) {
            const std::span<const CpPieSliceSpec> C_SPAN{slices, slice_count};
            for (const CpPieSliceSpec &item : C_SPAN) {
                auto slice_res = chartplus::ffi_internal::to_cpp_pie_slice(item);
                if (!slice_res.has_value()) {
                    return slice_res.error();
                }
                cpp_slices.push_back(std::move(slice_res.value()));
            }
        }

        const auto SET_RES = pie_res.value()->SetSlices(
            std::span<const chartplus::kernel::PieSliceSpec>{cpp_slices});
        if (!SET_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(SET_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartPieSetSliceVisible(CpChartHandle chart, size_t slice_idx, bool visible) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto pie_res =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartPie>(chart,
                                                                                  CP_CHART_PIE);
        if (!pie_res.has_value()) {
            return pie_res.error();
        }
        const auto VIS_RES = pie_res.value()->SetSliceVisible(slice_idx, visible);
        if (!VIS_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(VIS_RES.error());
        }
        return CP_STATUS_OK;
    });
}

// =============================================================================
// 8. Chart Family H: Matrix Heatmap (CP_CHART_HEATMAP)
// =============================================================================

CpStatus CpChartHeatmapCreate(const CpChartConfig *config,
                              const CpHeatmapOptions *options,
                              CpChartHandle *out_chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        chartplus::kernel::HeatmapOptions cpp_opts{};
        if (options != nullptr) {
            const auto OPTS_RES = chartplus::ffi_internal::to_cpp_heatmap_options(*options);
            if (!OPTS_RES.has_value()) {
                return OPTS_RES.error();
            }
            cpp_opts = OPTS_RES.value();
        }
        return chartplus::ffi_internal::create_chart_handle<chartplus::kernel::ChartHeatmap>(
            CP_CHART_HEATMAP, config, out_chart, cpp_opts);
    });
}

CpStatus CpChartHeatmapSetOptions(CpChartHandle chart, const CpHeatmapOptions *options) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (options == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "options must not be NULL.");
        }
        auto hm_res = chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartHeatmap>(
            chart, CP_CHART_HEATMAP);
        if (!hm_res.has_value()) {
            return hm_res.error();
        }
        const auto OPTS_RES = chartplus::ffi_internal::to_cpp_heatmap_options(*options);
        if (!OPTS_RES.has_value()) {
            return OPTS_RES.error();
        }
        hm_res.value()->SetOptions(OPTS_RES.value());
        return CP_STATUS_OK;
    });
}

CpStatus CpChartHeatmapSetMatrix(CpChartHandle chart,
                                 size_t rows,
                                 size_t cols,
                                 const double *row_major_values,
                                 size_t value_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto hm_res = chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartHeatmap>(
            chart, CP_CHART_HEATMAP);
        if (!hm_res.has_value()) {
            return hm_res.error();
        }
        const auto TOTAL_CELLS = chartplus::utilities::checked_mul_size(rows, cols);
        if (rows == 0U || cols == 0U || !TOTAL_CELLS.has_value() ||
            *TOTAL_CELLS > chartplus::ffi_internal::MAX_FFI_ELEMENT_CAPACITY ||
            value_count != *TOTAL_CELLS) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_INVALID_ARGUMENT,
                "rows and cols must be > 0 and value_count must safely equal rows * cols.");
        }
        if (row_major_values == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "row_major_values must not be NULL.");
        }

        const auto SET_RES =
            hm_res.value()->SetMatrix(rows,
                                      cols,
                                      std::span<const double>{row_major_values, value_count});
        if (!SET_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(SET_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartHeatmapSetCellValue(CpChartHandle chart, size_t row, size_t col, double value) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto hm_res = chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartHeatmap>(
            chart, CP_CHART_HEATMAP);
        if (!hm_res.has_value()) {
            return hm_res.error();
        }
        const auto UPD_RES = hm_res.value()->UpdateCell(row, col, value);
        if (!UPD_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(UPD_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartHeatmapSetColumnLabels(CpChartHandle chart,
                                       const char *const *labels,
                                       size_t label_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto hm_res = chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartHeatmap>(
            chart, CP_CHART_HEATMAP);
        if (!hm_res.has_value()) {
            return hm_res.error();
        }
        const auto LABELS_RES =
            chartplus::ffi_internal::convert_c_string_array(labels, label_count);
        if (!LABELS_RES.has_value()) {
            return LABELS_RES.error();
        }
        hm_res.value()->SetXLabels(std::span<const std::string>{LABELS_RES.value()});
        return CP_STATUS_OK;
    });
}

CpStatus CpChartHeatmapSetRowLabels(CpChartHandle chart,
                                    const char *const *labels,
                                    size_t label_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto hm_res = chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartHeatmap>(
            chart, CP_CHART_HEATMAP);
        if (!hm_res.has_value()) {
            return hm_res.error();
        }
        const auto LABELS_RES =
            chartplus::ffi_internal::convert_c_string_array(labels, label_count);
        if (!LABELS_RES.has_value()) {
            return LABELS_RES.error();
        }
        hm_res.value()->SetYLabels(std::span<const std::string>{LABELS_RES.value()});
        return CP_STATUS_OK;
    });
}

CpColorRgba CpHeatmapSamplePalette(CpHeatmapPalette palette, double normalized_t) {
    using chartplus::render::ColorRgba;

    static constexpr std::array<ColorRgba, 5U> VIRIDIS_STOPS{
        ColorRgba::Rgb(68U, 1U, 84U),
        ColorRgba::Rgb(59U, 82U, 139U),
        ColorRgba::Rgb(33U, 145U, 140U),
        ColorRgba::Rgb(94U, 201U, 98U),
        ColorRgba::Rgb(253U, 231U, 37U),
    };
    static constexpr std::array<ColorRgba, 5U> PLASMA_STOPS{
        ColorRgba::Rgb(13U, 8U, 135U),
        ColorRgba::Rgb(126U, 3U, 168U),
        ColorRgba::Rgb(204U, 71U, 120U),
        ColorRgba::Rgb(248U, 149U, 64U),
        ColorRgba::Rgb(240U, 249U, 33U),
    };
    static constexpr std::array<ColorRgba, 5U> THERMAL_STOPS{
        ColorRgba::Rgb(12U, 10U, 20U),
        ColorRgba::Rgb(138U, 20U, 42U),
        ColorRgba::Rgb(224U, 92U, 22U),
        ColorRgba::Rgb(250U, 198U, 56U),
        ColorRgba::Rgb(255U, 252U, 240U),
    };
    static constexpr std::array<ColorRgba, 3U> COOL_WARM_STOPS{
        ColorRgba::Rgb(59U, 76U, 192U),
        ColorRgba::Rgb(245U, 245U, 242U),
        ColorRgba::Rgb(180U, 4U, 38U),
    };

    const double SAFE_T = std::isfinite(normalized_t) ? normalized_t : 0.0;
    ColorRgba sampled = ColorRgba::BLACK;

    switch (palette) {
        case CP_HEATMAP_VIRIDIS:
        case CP_HEATMAP_MAX_ENUM:
            sampled = chartplus::ffi_internal::sample_ramp_stops(VIRIDIS_STOPS, SAFE_T);
            break;
        case CP_HEATMAP_PLASMA:
            sampled = chartplus::ffi_internal::sample_ramp_stops(PLASMA_STOPS, SAFE_T);
            break;
        case CP_HEATMAP_THERMAL:
            sampled = chartplus::ffi_internal::sample_ramp_stops(THERMAL_STOPS, SAFE_T);
            break;
        case CP_HEATMAP_DIVERGING_COOL_WARM:
            sampled = chartplus::ffi_internal::sample_ramp_stops(COOL_WARM_STOPS, SAFE_T);
            break;
    }

    return chartplus::ffi_internal::to_c_color(sampled);
}

// =============================================================================
// 9. Chart Family I: Statistical Histogram (CP_CHART_HISTOGRAM)
// =============================================================================
CpStatus CpChartHistogramCreate(const CpChartConfig *config,
                                const CpHistogramOptions *options,
                                CpChartHandle *out_chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        chartplus::kernel::HistogramOptions cpp_opts{};
        CpHistogramNormalization norm_mode = CP_HIST_NORM_COUNT;
        if (options != nullptr) {
            const auto OPTS_RES = chartplus::ffi_internal::to_kernel_histogram_options(*options);
            if (!OPTS_RES.has_value()) {
                return OPTS_RES.error();
            }
            cpp_opts = OPTS_RES.value();
            norm_mode = options->m_normalization;
        }
        const CpStatus STATUS =
            chartplus::ffi_internal::create_chart_handle<chartplus::kernel::ChartHistogram>(
                CP_CHART_HISTOGRAM, config, out_chart, cpp_opts);
        if ((STATUS == CP_STATUS_OK) && (*out_chart != nullptr)) {
            (*out_chart)->m_histogram_norm = norm_mode;
        }
        return STATUS;
    });
}

CpStatus CpChartHistogramSetOptions(CpChartHandle chart, const CpHistogramOptions *options) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (options == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "options must not be NULL.");
        }
        const auto HIST_RES =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartHistogram>(
                chart, CP_CHART_HISTOGRAM);
        if (!HIST_RES.has_value()) {
            return HIST_RES.error();
        }
        const auto OPTS_RES = chartplus::ffi_internal::to_kernel_histogram_options(*options);
        if (!OPTS_RES.has_value()) {
            return OPTS_RES.error();
        }
        chart->m_histogram_norm = options->m_normalization;
        HIST_RES.value()->SetOptions(OPTS_RES.value());
        return CP_STATUS_OK;
    });
}

CpStatus CpChartHistogramSetSamples(CpChartHandle chart,
                                    const double *samples,
                                    size_t sample_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (samples == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "samples must not be NULL.");
        }
        if (sample_count > chartplus::ffi_internal::MAX_FFI_ELEMENT_CAPACITY) [[unlikely]] {
            return chartplus::ffi_internal::record_error(CP_STATUS_INVALID_ARGUMENT,
                                                         "sample_count exceeds safety limit.");
        }
        const auto HIST_RES =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartHistogram>(
                chart, CP_CHART_HISTOGRAM);
        if (!HIST_RES.has_value()) {
            return HIST_RES.error();
        }
        const std::span<const double> SRC_SPAN{samples, sample_count};
        const auto SET_RES = HIST_RES.value()->SetSamples(SRC_SPAN);
        if (!SET_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(SET_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartHistogramAppendSample(CpChartHandle chart, double sample) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        const auto HIST_RES =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartHistogram>(
                chart, CP_CHART_HISTOGRAM);
        if (!HIST_RES.has_value()) {
            return HIST_RES.error();
        }
        if (!std::isfinite(sample)) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NON_FINITE_DATA,
                                                         "Histogram sample must be finite.");
        }
        const auto APP_RES = HIST_RES.value()->AppendSample(sample);
        if (!APP_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(APP_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartHistogramAppendSamples(CpChartHandle chart,
                                       const double *samples,
                                       size_t sample_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if ((sample_count > 0U) && (samples == nullptr)) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "samples is NULL while sample_count > 0.");
        }
        if (sample_count > chartplus::ffi_internal::MAX_FFI_ELEMENT_CAPACITY) [[unlikely]] {
            return chartplus::ffi_internal::record_error(CP_STATUS_INVALID_ARGUMENT,
                                                         "sample_count exceeds safety limit.");
        }
        const auto HIST_RES =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartHistogram>(
                chart, CP_CHART_HISTOGRAM);
        if (!HIST_RES.has_value()) {
            return HIST_RES.error();
        }
        if (sample_count == 0U) {
            return CP_STATUS_OK;
        }
        const std::span<const double> NEW_SPAN{samples, sample_count};
        for (const double VAL : NEW_SPAN) {
            if (!std::isfinite(VAL)) [[unlikely]] {
                return chartplus::ffi_internal::map_chart_error(
                    chartplus::kernel::ChartError::INVALID_CONFIG);
            }
        }
        const auto APP_RES = HIST_RES.value()->AppendSamples(NEW_SPAN);
        if (!APP_RES.has_value()) {
            return chartplus::ffi_internal::map_chart_error(APP_RES.error());
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartHistogramGetBins(CpChartHandle chart,
                                 CpHistogramBin *out_bins,
                                 size_t bin_cap,
                                 size_t *out_count) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (out_count == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "out_count must not be NULL.");
        }
        const auto HIST_RES =
            chartplus::ffi_internal::unwrap_chart_as<chartplus::kernel::ChartHistogram>(
                chart, CP_CHART_HISTOGRAM);
        if (!HIST_RES.has_value()) {
            return HIST_RES.error();
        }

        const std::span<const chartplus::kernel::HistogramBin> BINS = HIST_RES.value()->GetBins();
        const std::size_t TOTAL = BINS.size();
        *out_count = TOTAL;

        if (out_bins == nullptr) {
            return CP_STATUS_OK;
        }
        if (bin_cap < TOTAL) {
            return chartplus::ffi_internal::record_error(
                CP_STATUS_BUFFER_TOO_SMALL, "out_bins capacity is smaller than bin count.");
        }

        const std::size_t TOTAL_SAMPLES = HIST_RES.value()->SampleCount();
        const double INV_SAMPLES =
            (TOTAL_SAMPLES > 0U) ? (1.0 / static_cast<double>(TOTAL_SAMPLES)) : 0.0;

        const std::span<CpHistogramBin> OUT_SPAN{out_bins, TOTAL};
        for (const auto &[IDX, bin] : std::views::zip(std::views::iota(0UZ), BINS)) {
            auto norm_val = static_cast<double>(bin.m_count);
            if (chart->m_histogram_norm == CP_HIST_NORM_PROBABILITY) {
                norm_val = static_cast<double>(bin.m_count) * INV_SAMPLES;
            } else if (chart->m_histogram_norm == CP_HIST_NORM_DENSITY) {
                norm_val = bin.m_density;
            }
            OUT_SPAN[IDX] = CpHistogramBin{
                .m_lower = bin.m_lower_bound,
                .m_upper = bin.m_upper_bound,
                .m_count = bin.m_count,
                .m_normalized_value = norm_val,
            };
        }
        return CP_STATUS_OK;
    });
}

// =============================================================================
// 10. Shared Data Reset Helper
// =============================================================================

CpStatus CpChartClearData(CpChartHandle chart) {
    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        if (chart == nullptr || chart->m_chart == nullptr) {
            return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                         "chart must not be NULL.");
        }

        switch (chart->m_type) {
            case CP_CHART_LINE:
                return clear_chart_as<chartplus::kernel::ChartLine>(chart, [](auto &target) {
                    target.ClearSeries();
                });
            case CP_CHART_SCATTER:
                return clear_chart_as<chartplus::kernel::ChartScatter>(chart, [](auto &target) {
                    target.ClearSeries();
                });
            case CP_CHART_COLUMN:
                return clear_chart_as<chartplus::kernel::ChartColumnGraph>(chart, [](auto &target) {
                    target.ClearAll();
                });
            case CP_CHART_BAR:
                return clear_chart_as<chartplus::kernel::ChartBarGraph>(chart, [](auto &target) {
                    target.ClearAll();
                });
            case CP_CHART_COMBO:
                return clear_chart_as<chartplus::kernel::ChartCombo>(chart, [](auto &target) {
                    target.ClearAll();
                });
            case CP_CHART_CANDLESTICK:
                return clear_chart_as<chartplus::kernel::ChartCandlestick>(chart, [](auto &target) {
                    target.ClearSamples();
                });
            case CP_CHART_PIE:
                return clear_chart_as<chartplus::kernel::ChartPie>(chart, [](auto &target) {
                    target.ClearSlices();
                });
            case CP_CHART_HEATMAP:
                return clear_chart_as<chartplus::kernel::ChartHeatmap>(chart, [](auto &target) {
                    target.ClearMatrix();
                });
            case CP_CHART_HISTOGRAM:
                return clear_chart_as<chartplus::kernel::ChartHistogram>(chart, [](auto &hist) {
                    hist.ClearSamples();
                });
            case CP_CHART_HEIKIN_ASHI:
            case CP_CHART_RENKO:
            case CP_CHART_KAGI:
            case CP_CHART_VOLUME_PROFILE:
            case CP_CHART_BOX_WHISKER:
            case CP_CHART_VIOLIN:
            case CP_CHART_BUBBLE:
            case CP_CHART_CONTOUR:
            case CP_CHART_RADAR:
            case CP_CHART_GANTT:
            case CP_CHART_ERROR_BAR:
            case CP_CHART_HORIZON:
            case CP_CHART_WATERFALL:
            case CP_CHART_POLAR:
            case CP_CHART_SMITH:
            case CP_CHART_FUNNEL:
            case CP_CHART_COMPOSITE:
            case CP_CHART_WIND_ROSE:
            case CP_CHART_SUNBURST:
            case CP_CHART_SANKEY:
            case CP_CHART_TREEMAP:
            case CP_CHART_CALENDAR_HEATMAP:
                return chartplus::ffi_internal::clear_extended_chart(chart);
            case CP_CHART_MAX_ENUM:
                break;
        }

        return chartplus::ffi_internal::record_error(
            CP_STATUS_INTERNAL_ERROR, "Unknown CpChartType encountered in CpChartClearData.");
    });
}

}  // extern "C"
