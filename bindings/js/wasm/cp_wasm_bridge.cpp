// /////////////////////////////////////////////////////////////////////////////
// Name:        bindings/js/wasm/cp_wasm_bridge.cpp
// Purpose:     Emscripten ABI struct-return wrappers & runtime layout table
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-28
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ffi/chartplus_c.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

static_assert(sizeof(void *) == 4U, "Emscripten wasm32 target expects 4-byte pointers.");
static_assert(sizeof(CpDataPoint2D) == 16U,
              "CpDataPoint2D must be 16 bytes for Float64Array zero-copy.");

namespace {

constexpr auto kWasmLayoutTable = std::to_array<std::uint32_t>({
    // [0..10]: Core primitive & geometry sizes
    static_cast<std::uint32_t>(sizeof(void *)),
    static_cast<std::uint32_t>(sizeof(std::size_t)),
    static_cast<std::uint32_t>(sizeof(CpAbiVersion)),
    static_cast<std::uint32_t>(sizeof(CpColorRgba)),
    static_cast<std::uint32_t>(sizeof(CpScreenPoint)),
    static_cast<std::uint32_t>(sizeof(CpScreenSegment)),
    static_cast<std::uint32_t>(sizeof(CpRectBounds)),
    static_cast<std::uint32_t>(sizeof(CpMargins)),
    static_cast<std::uint32_t>(sizeof(CpViewport)),
    static_cast<std::uint32_t>(sizeof(CpDataPoint2D)),
    static_cast<std::uint32_t>(sizeof(CpOhlcSample)),

    // [11..15]: Viewport, OhlcSample & DrawCommand size
    static_cast<std::uint32_t>(offsetof(CpViewport, m_total_width)),
    static_cast<std::uint32_t>(offsetof(CpViewport, m_total_height)),
    static_cast<std::uint32_t>(offsetof(CpViewport, m_margins)),
    static_cast<std::uint32_t>(offsetof(CpOhlcSample, m_label)),
    static_cast<std::uint32_t>(sizeof(CpDrawCommand)),

    // [16..33]: DrawCommand & shape payload offsets
    static_cast<std::uint32_t>(offsetof(CpDrawCommand, m_type)),
    static_cast<std::uint32_t>(offsetof(CpDrawCommand, m_payload)),
    static_cast<std::uint32_t>(offsetof(CpDrawLineCmd, m_segment)),
    static_cast<std::uint32_t>(offsetof(CpDrawLineCmd, m_stroke)),
    static_cast<std::uint32_t>(offsetof(CpDrawRectCmd, m_rect)),
    static_cast<std::uint32_t>(offsetof(CpDrawRectCmd, m_fill)),
    static_cast<std::uint32_t>(offsetof(CpDrawRectCmd, m_stroke)),
    static_cast<std::uint32_t>(offsetof(CpDrawCircleCmd, m_center)),
    static_cast<std::uint32_t>(offsetof(CpDrawCircleCmd, m_radius)),
    static_cast<std::uint32_t>(offsetof(CpDrawCircleCmd, m_fill)),
    static_cast<std::uint32_t>(offsetof(CpDrawCircleCmd, m_stroke)),
    static_cast<std::uint32_t>(offsetof(CpDrawPolylineCmd, m_point_offset)),
    static_cast<std::uint32_t>(offsetof(CpDrawPolylineCmd, m_point_count)),
    static_cast<std::uint32_t>(offsetof(CpDrawPolylineCmd, m_stroke)),
    static_cast<std::uint32_t>(offsetof(CpDrawPolygonCmd, m_point_offset)),
    static_cast<std::uint32_t>(offsetof(CpDrawPolygonCmd, m_point_count)),
    static_cast<std::uint32_t>(offsetof(CpDrawPolygonCmd, m_fill)),
    static_cast<std::uint32_t>(offsetof(CpDrawPolygonCmd, m_stroke)),

    // [34..51]: ArcSector, Text & StrokeStyle offsets
    static_cast<std::uint32_t>(offsetof(CpDrawArcSectorCmd, m_center)),
    static_cast<std::uint32_t>(offsetof(CpDrawArcSectorCmd, m_inner_radius)),
    static_cast<std::uint32_t>(offsetof(CpDrawArcSectorCmd, m_outer_radius)),
    static_cast<std::uint32_t>(offsetof(CpDrawArcSectorCmd, m_start_angle_rad)),
    static_cast<std::uint32_t>(offsetof(CpDrawArcSectorCmd, m_sweep_angle_rad)),
    static_cast<std::uint32_t>(offsetof(CpDrawArcSectorCmd, m_fill)),
    static_cast<std::uint32_t>(offsetof(CpDrawArcSectorCmd, m_stroke)),
    static_cast<std::uint32_t>(offsetof(CpDrawTextCmd, m_anchor)),
    static_cast<std::uint32_t>(offsetof(CpDrawTextCmd, m_text_offset)),
    static_cast<std::uint32_t>(offsetof(CpDrawTextCmd, m_text_length)),
    static_cast<std::uint32_t>(offsetof(CpDrawTextCmd, m_font_size_pt)),
    static_cast<std::uint32_t>(offsetof(CpDrawTextCmd, m_color)),
    static_cast<std::uint32_t>(offsetof(CpDrawTextCmd, m_align)),
    static_cast<std::uint32_t>(offsetof(CpDrawTextCmd, m_baseline)),
    static_cast<std::uint32_t>(offsetof(CpDrawTextCmd, m_rotation_deg)),
    static_cast<std::uint32_t>(offsetof(CpStrokeStyle, m_color)),
    static_cast<std::uint32_t>(offsetof(CpStrokeStyle, m_width)),
    static_cast<std::uint32_t>(offsetof(CpStrokeStyle, m_dash)),

    // [52..71]: CpChartConfig & nested struct sizes/offsets
    static_cast<std::uint32_t>(sizeof(CpChartConfig)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_title)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_subtitle)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_x_axis_title)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_y_axis_title)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_secondary_y_axis_title)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_has_secondary_y_axis)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_show_grid)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_show_legend)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_highlight_zero_origin)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_scale_mode)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_live_stream_config)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_theme_preset)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_projection_3d)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_x_axis_config)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_y_axis_config)),
    static_cast<std::uint32_t>(offsetof(CpChartConfig, m_secondary_y_axis_config)),
    static_cast<std::uint32_t>(sizeof(CpLiveStreamConfig)),
    static_cast<std::uint32_t>(sizeof(CpExtrusion3DConfig)),
    static_cast<std::uint32_t>(sizeof(CpAxisScaleConfig)),

    // [72..87]: LiveStream, Extrusion3D & AxisScale offsets
    static_cast<std::uint32_t>(offsetof(CpLiveStreamConfig, m_window_mode)),
    static_cast<std::uint32_t>(offsetof(CpLiveStreamConfig, m_window_duration)),
    static_cast<std::uint32_t>(offsetof(CpLiveStreamConfig, m_window_sample_count)),
    static_cast<std::uint32_t>(offsetof(CpLiveStreamConfig, m_y_headroom_ratio)),
    static_cast<std::uint32_t>(offsetof(CpLiveStreamConfig, m_include_zero_origin)),
    static_cast<std::uint32_t>(offsetof(CpLiveStreamConfig, m_adaptive_grid_density)),
    static_cast<std::uint32_t>(offsetof(CpLiveStreamConfig, m_min_label_font_pt)),
    static_cast<std::uint32_t>(offsetof(CpExtrusion3DConfig, m_dimension)),
    static_cast<std::uint32_t>(offsetof(CpExtrusion3DConfig, m_depth_pixels)),
    static_cast<std::uint32_t>(offsetof(CpExtrusion3DConfig, m_angle_deg)),
    static_cast<std::uint32_t>(offsetof(CpExtrusion3DConfig, m_top_light_factor)),
    static_cast<std::uint32_t>(offsetof(CpExtrusion3DConfig, m_side_shade_factor)),
    static_cast<std::uint32_t>(offsetof(CpAxisScaleConfig, m_scale_type)),
    static_cast<std::uint32_t>(offsetof(CpAxisScaleConfig, m_target_tick_count)),
    static_cast<std::uint32_t>(offsetof(CpAxisScaleConfig, m_snap_bounds_to_ticks)),
    static_cast<std::uint32_t>(offsetof(CpAxisScaleConfig, m_anchor_zero)),

    // [88..111]: Hover, Legend & Chart Spec/Options sizes
    static_cast<std::uint32_t>(sizeof(CpHoverOverlay)),
    static_cast<std::uint32_t>(offsetof(CpHoverOverlay, m_active)),
    static_cast<std::uint32_t>(offsetof(CpHoverOverlay, m_cursor_pos)),
    static_cast<std::uint32_t>(offsetof(CpHoverOverlay, m_readout_text)),
    static_cast<std::uint32_t>(sizeof(CpLegendItemInfo)),
    static_cast<std::uint32_t>(offsetof(CpLegendItemInfo, m_series_idx)),
    static_cast<std::uint32_t>(offsetof(CpLegendItemInfo, m_swatch_rect)),
    static_cast<std::uint32_t>(offsetof(CpLegendItemInfo, m_hit_rect)),
    static_cast<std::uint32_t>(offsetof(CpLegendItemInfo, m_color)),
    static_cast<std::uint32_t>(offsetof(CpLegendItemInfo, m_visible)),
    static_cast<std::uint32_t>(sizeof(CpSeriesSummaryStats)),
    static_cast<std::uint32_t>(sizeof(CpLineSeriesSpec)),
    static_cast<std::uint32_t>(sizeof(CpLineHitResult)),
    static_cast<std::uint32_t>(sizeof(CpScatterSeriesSpec)),
    static_cast<std::uint32_t>(sizeof(CpCategoricalSeriesSpec)),
    static_cast<std::uint32_t>(sizeof(CpBarColumnOptions)),
    static_cast<std::uint32_t>(sizeof(CpComboLineSeriesSpec)),
    static_cast<std::uint32_t>(sizeof(CpCandlestickOptions)),
    static_cast<std::uint32_t>(sizeof(CpPieSliceSpec)),
    static_cast<std::uint32_t>(sizeof(CpPieChartOptions)),
    static_cast<std::uint32_t>(sizeof(CpHeatmapOptions)),
    static_cast<std::uint32_t>(sizeof(CpHistogramBin)),
    static_cast<std::uint32_t>(sizeof(CpHistogramOptions)),
    static_cast<std::uint32_t>(offsetof(CpLineSeriesSpec, m_max_retained_samples)),

    // [112..186]: Field offsets across all 10 chart spec & option PODs
    static_cast<std::uint32_t>(offsetof(CpLineSeriesSpec, m_has_custom_color)),
    static_cast<std::uint32_t>(offsetof(CpLineSeriesSpec, m_custom_color)),
    static_cast<std::uint32_t>(offsetof(CpLineSeriesSpec, m_mode)),
    static_cast<std::uint32_t>(offsetof(CpLineSeriesSpec, m_dash_style)),
    static_cast<std::uint32_t>(offsetof(CpLineSeriesSpec, m_line_width)),
    static_cast<std::uint32_t>(offsetof(CpLineSeriesSpec, m_show_markers)),
    static_cast<std::uint32_t>(offsetof(CpLineSeriesSpec, m_visible)),
    static_cast<std::uint32_t>(offsetof(CpLineSeriesSpec, m_decimation)),
    static_cast<std::uint32_t>(offsetof(CpLineSeriesSpec, m_max_render_points)),

    static_cast<std::uint32_t>(offsetof(CpScatterSeriesSpec, m_has_custom_color)),
    static_cast<std::uint32_t>(offsetof(CpScatterSeriesSpec, m_custom_color)),
    static_cast<std::uint32_t>(offsetof(CpScatterSeriesSpec, m_point_radius)),
    static_cast<std::uint32_t>(offsetof(CpScatterSeriesSpec, m_fill_alpha)),
    static_cast<std::uint32_t>(offsetof(CpScatterSeriesSpec, m_show_drop_stems_in_3d)),
    static_cast<std::uint32_t>(offsetof(CpScatterSeriesSpec, m_visible)),
    static_cast<std::uint32_t>(offsetof(CpScatterSeriesSpec, m_decimation)),
    static_cast<std::uint32_t>(offsetof(CpScatterSeriesSpec, m_max_render_points)),

    static_cast<std::uint32_t>(offsetof(CpCategoricalSeriesSpec, m_has_custom_color)),
    static_cast<std::uint32_t>(offsetof(CpCategoricalSeriesSpec, m_custom_color)),
    static_cast<std::uint32_t>(offsetof(CpCategoricalSeriesSpec, m_visible)),
    static_cast<std::uint32_t>(offsetof(CpCategoricalSeriesSpec, m_values)),
    static_cast<std::uint32_t>(offsetof(CpCategoricalSeriesSpec, m_value_count)),

    static_cast<std::uint32_t>(offsetof(CpBarColumnOptions, m_stack_mode)),
    static_cast<std::uint32_t>(offsetof(CpBarColumnOptions, m_category_fill_ratio)),
    static_cast<std::uint32_t>(offsetof(CpBarColumnOptions, m_group_gap_ratio)),
    static_cast<std::uint32_t>(offsetof(CpBarColumnOptions, m_show_category_labels)),
    static_cast<std::uint32_t>(offsetof(CpBarColumnOptions, m_show_value_labels)),

    static_cast<std::uint32_t>(offsetof(CpComboLineSeriesSpec, m_has_custom_color)),
    static_cast<std::uint32_t>(offsetof(CpComboLineSeriesSpec, m_custom_color)),
    static_cast<std::uint32_t>(offsetof(CpComboLineSeriesSpec, m_mode)),
    static_cast<std::uint32_t>(offsetof(CpComboLineSeriesSpec, m_dash_style)),
    static_cast<std::uint32_t>(offsetof(CpComboLineSeriesSpec, m_line_width)),
    static_cast<std::uint32_t>(offsetof(CpComboLineSeriesSpec, m_show_markers)),
    static_cast<std::uint32_t>(offsetof(CpComboLineSeriesSpec, m_use_secondary_y_axis)),
    static_cast<std::uint32_t>(offsetof(CpComboLineSeriesSpec, m_visible)),
    static_cast<std::uint32_t>(offsetof(CpComboLineSeriesSpec, m_values)),
    static_cast<std::uint32_t>(offsetof(CpComboLineSeriesSpec, m_value_count)),

    static_cast<std::uint32_t>(offsetof(CpCandlestickOptions, m_style)),
    static_cast<std::uint32_t>(offsetof(CpCandlestickOptions, m_body_width_ratio)),
    static_cast<std::uint32_t>(offsetof(CpCandlestickOptions, m_wick_width_px)),
    static_cast<std::uint32_t>(offsetof(CpCandlestickOptions, m_hollow_bullish)),
    static_cast<std::uint32_t>(offsetof(CpCandlestickOptions, m_show_category_labels)),
    static_cast<std::uint32_t>(offsetof(CpCandlestickOptions, m_has_bullish_override)),
    static_cast<std::uint32_t>(offsetof(CpCandlestickOptions, m_bullish_color_override)),
    static_cast<std::uint32_t>(offsetof(CpCandlestickOptions, m_has_bearish_override)),
    static_cast<std::uint32_t>(offsetof(CpCandlestickOptions, m_bearish_color_override)),

    static_cast<std::uint32_t>(offsetof(CpPieSliceSpec, m_value)),
    static_cast<std::uint32_t>(offsetof(CpPieSliceSpec, m_has_custom_color)),
    static_cast<std::uint32_t>(offsetof(CpPieSliceSpec, m_custom_color)),
    static_cast<std::uint32_t>(offsetof(CpPieSliceSpec, m_exploded)),
    static_cast<std::uint32_t>(offsetof(CpPieSliceSpec, m_visible)),

    static_cast<std::uint32_t>(offsetof(CpPieChartOptions, m_inner_radius_ratio)),
    static_cast<std::uint32_t>(offsetof(CpPieChartOptions, m_start_angle_deg)),
    static_cast<std::uint32_t>(offsetof(CpPieChartOptions, m_explode_offset_px)),
    static_cast<std::uint32_t>(offsetof(CpPieChartOptions, m_extrude_depth_px)),
    static_cast<std::uint32_t>(offsetof(CpPieChartOptions, m_show_slice_labels)),
    static_cast<std::uint32_t>(offsetof(CpPieChartOptions, m_show_percentages)),

    static_cast<std::uint32_t>(offsetof(CpHeatmapOptions, m_palette)),
    static_cast<std::uint32_t>(offsetof(CpHeatmapOptions, m_has_min_clamp)),
    static_cast<std::uint32_t>(offsetof(CpHeatmapOptions, m_min_value)),
    static_cast<std::uint32_t>(offsetof(CpHeatmapOptions, m_has_max_clamp)),
    static_cast<std::uint32_t>(offsetof(CpHeatmapOptions, m_max_value)),
    static_cast<std::uint32_t>(offsetof(CpHeatmapOptions, m_cell_gap_px)),
    static_cast<std::uint32_t>(offsetof(CpHeatmapOptions, m_show_axis_labels)),
    static_cast<std::uint32_t>(offsetof(CpHeatmapOptions, m_show_cell_values)),
    static_cast<std::uint32_t>(offsetof(CpHeatmapOptions, m_value_precision)),

    static_cast<std::uint32_t>(offsetof(CpHistogramOptions, m_series_name)),
    static_cast<std::uint32_t>(offsetof(CpHistogramOptions, m_bin_rule)),
    static_cast<std::uint32_t>(offsetof(CpHistogramOptions, m_normalization)),
    static_cast<std::uint32_t>(offsetof(CpHistogramOptions, m_fixed_bin_count)),
    static_cast<std::uint32_t>(offsetof(CpHistogramOptions, m_max_bin_count)),
    static_cast<std::uint32_t>(offsetof(CpHistogramOptions, m_bin_gap_px)),
    static_cast<std::uint32_t>(offsetof(CpHistogramOptions, m_has_custom_color)),
    static_cast<std::uint32_t>(offsetof(CpHistogramOptions, m_custom_color)),
    static_cast<std::uint32_t>(offsetof(CpHistogramOptions, m_show_bin_labels)),

    // [187..189]: CpHistogramBin field offsets
    static_cast<std::uint32_t>(offsetof(CpHistogramBin, m_upper)),
    static_cast<std::uint32_t>(offsetof(CpHistogramBin, m_count)),
    static_cast<std::uint32_t>(offsetof(CpHistogramBin, m_normalized_value)),

    // [190..219]: Live paged sweep, DataBounds, ExportOptions & extended point sizes
    static_cast<std::uint32_t>(offsetof(CpLiveStreamConfig, m_page_advance_ratio)),
    static_cast<std::uint32_t>(sizeof(CpDataBounds)),
    static_cast<std::uint32_t>(sizeof(CpExportOptions)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_scale)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_dpi)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_transparent_background)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_deterministic)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_compress_pdf)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_svg_responsive)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_linear_alpha_blend)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_float_precision)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_compression)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_svg_text_mode)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_pdf_page_size)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_pdf_orient)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_pdf_margin_mm)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_pdf_custom_width_mm)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_pdf_custom_height_mm)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_max_pixel_dim)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_max_output_bytes)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_font)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_font_family)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_title)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_description)),
    static_cast<std::uint32_t>(offsetof(CpExportOptions, m_author)),
    static_cast<std::uint32_t>(sizeof(CpOhlcVolumeSample)),
    static_cast<std::uint32_t>(sizeof(CpBubblePoint)),
    static_cast<std::uint32_t>(sizeof(CpErrorBarPoint)),
    static_cast<std::uint32_t>(sizeof(CpPolarPoint)),
    static_cast<std::uint32_t>(sizeof(CpSmithPoint)),
});

[[nodiscard]] CpColorRgba unpack_rgba(std::uint32_t packed) noexcept {
    return CpColorRgba{
        .m_red = static_cast<std::uint8_t>(packed & 0xFFU),
        .m_green = static_cast<std::uint8_t>((packed >> 8U) & 0xFFU),
        .m_blue = static_cast<std::uint8_t>((packed >> 16U) & 0xFFU),
        .m_alpha = static_cast<std::uint8_t>((packed >> 24U) & 0xFFU),
    };
}

}  // namespace

extern "C" {

CP_API void CP_CALL CpWasmGetAbiVersion(CpAbiVersion *out_version) {
    if (out_version != nullptr) {
        *out_version = CpGetAbiVersion();
    }
}

CP_API void CP_CALL CpWasmDefaultMargins(CpMargins *out_margins) {
    if (out_margins != nullptr) {
        *out_margins = CpDefaultMargins();
    }
}

CP_API void CP_CALL CpWasmMakeViewport(double total_width,
                                       double total_height,
                                       CpViewport *out_viewport) {
    if (out_viewport != nullptr) {
        *out_viewport = CpMakeViewport(total_width, total_height);
    }
}

CP_API void CP_CALL CpWasmDefaultChartConfig(CpChartConfig *out_config) {
    if (out_config != nullptr) {
        *out_config = CpDefaultChartConfig();
    }
}

CP_API void CP_CALL CpWasmDefaultExportOptions(CpExportOptions *out_options) {
    if (out_options != nullptr) {
        *out_options = CpDefaultExportOptions();
    }
}

CP_API CpStatus CP_CALL CpWasmBoxWhiskerAddGroup(CpChartHandle chart,
                                                 const char *label,
                                                 const double *samples,
                                                 std::size_t count,
                                                 bool has_color,
                                                 std::uint32_t packed_rgba) {
    return CpChartBoxWhiskerAddGroup(
        chart, label, samples, count, has_color, unpack_rgba(packed_rgba));
}

CP_API CpStatus CP_CALL CpWasmViolinAddGroup(CpChartHandle chart,
                                             const char *label,
                                             const double *samples,
                                             std::size_t count,
                                             bool has_color,
                                             std::uint32_t packed_rgba) {
    return CpChartViolinAddGroup(chart, label, samples, count, has_color, unpack_rgba(packed_rgba));
}

CP_API CpStatus CP_CALL CpWasmBubbleAddSeries(CpChartHandle chart,
                                              const char *name,
                                              const CpBubblePoint *points,
                                              std::size_t count,
                                              bool has_color,
                                              std::uint32_t packed_rgba,
                                              std::size_t *out_series_idx) {
    return CpChartBubbleAddSeries(
        chart, name, points, count, has_color, unpack_rgba(packed_rgba), out_series_idx);
}

CP_API CpStatus CP_CALL CpWasmErrorBarAddSeries(CpChartHandle chart,
                                                const char *name,
                                                const CpErrorBarPoint *points,
                                                std::size_t count,
                                                bool connect_line,
                                                bool show_confidence_band,
                                                bool has_color,
                                                std::uint32_t packed_rgba,
                                                std::size_t *out_series_idx) {
    return CpChartErrorBarAddSeries(chart,
                                    name,
                                    points,
                                    count,
                                    connect_line,
                                    show_confidence_band,
                                    has_color,
                                    unpack_rgba(packed_rgba),
                                    out_series_idx);
}

CP_API CpStatus CP_CALL CpWasmRadarAddSeries(CpChartHandle chart,
                                             const char *name,
                                             const double *values,
                                             std::size_t count,
                                             bool fill_area,
                                             bool has_color,
                                             std::uint32_t packed_rgba,
                                             std::size_t *out_series_idx) {
    return CpChartRadarAddSeries(
        chart, name, values, count, fill_area, has_color, unpack_rgba(packed_rgba), out_series_idx);
}

CP_API CpStatus CP_CALL CpWasmGanttAddTask(CpChartHandle chart,
                                           const char *label,
                                           const char *group,
                                           double start_val,
                                           double end_val,
                                           double progress,
                                           bool is_milestone,
                                           bool has_color,
                                           std::uint32_t packed_rgba,
                                           std::size_t *out_task_idx) {
    return CpChartGanttAddTask(chart,
                               label,
                               group,
                               start_val,
                               end_val,
                               progress,
                               is_milestone,
                               has_color,
                               unpack_rgba(packed_rgba),
                               out_task_idx);
}

CP_API CpStatus CP_CALL CpWasmWaterfallAddStep(CpChartHandle chart,
                                               const char *label,
                                               double value,
                                               CpWaterfallStepKind kind,
                                               bool has_color,
                                               std::uint32_t packed_rgba) {
    return CpChartWaterfallAddStep(chart, label, value, kind, has_color, unpack_rgba(packed_rgba));
}

CP_API CpStatus CP_CALL CpWasmPolarAddSeries(CpChartHandle chart,
                                             const char *name,
                                             const CpPolarPoint *points,
                                             std::size_t count,
                                             bool close_loop,
                                             bool fill_area,
                                             bool has_color,
                                             std::uint32_t packed_rgba,
                                             std::size_t *out_series_idx) {
    return CpChartPolarAddSeries(chart,
                                 name,
                                 points,
                                 count,
                                 close_loop,
                                 fill_area,
                                 has_color,
                                 unpack_rgba(packed_rgba),
                                 out_series_idx);
}

CP_API CpStatus CP_CALL CpWasmSmithAddTrace(CpChartHandle chart,
                                            const char *name,
                                            std::int32_t input_mode,
                                            const CpSmithPoint *points,
                                            std::size_t count,
                                            bool show_markers,
                                            bool has_color,
                                            std::uint32_t packed_rgba,
                                            std::size_t *out_trace_idx) {
    return CpChartSmithAddTrace(chart,
                                name,
                                input_mode,
                                points,
                                count,
                                show_markers,
                                has_color,
                                unpack_rgba(packed_rgba),
                                out_trace_idx);
}

CP_API CpStatus CP_CALL CpWasmFunnelAddStage(CpChartHandle chart,
                                             const char *label,
                                             double value,
                                             bool has_color,
                                             std::uint32_t packed_rgba) {
    return CpChartFunnelAddStage(chart, label, value, has_color, unpack_rgba(packed_rgba));
}

CP_API CpStatus CP_CALL CpWasmWindRoseAddBand(CpChartHandle chart,
                                              const char *name,
                                              const double *sector_values,
                                              std::size_t count,
                                              bool has_color,
                                              std::uint32_t packed_rgba,
                                              std::size_t *out_band_idx) {
    return CpChartWindRoseAddBand(
        chart, name, sector_values, count, has_color, unpack_rgba(packed_rgba), out_band_idx);
}

CP_API CpStatus CP_CALL CpWasmSunburstAddNode(CpChartHandle chart,
                                              const char *node_id,
                                              const char *parent_id,
                                              const char *label,
                                              double value,
                                              bool has_color,
                                              std::uint32_t packed_rgba,
                                              std::size_t *out_node_idx) {
    return CpChartSunburstAddNode(
        chart, node_id, parent_id, label, value, has_color, unpack_rgba(packed_rgba), out_node_idx);
}

CP_API void CP_CALL CpWasmHeatmapSamplePalette(CpHeatmapPalette palette,
                                               double normalized_t,
                                               CpColorRgba *out_color) {
    if (out_color != nullptr) {
        *out_color = CpHeatmapSamplePalette(palette, normalized_t);
    }
}

CP_API std::size_t CP_CALL CpWasmGetLayoutTableLength(void) {
    return kWasmLayoutTable.size();
}

CP_API std::size_t CP_CALL CpWasmGetLayoutTable(std::uint32_t *out_entries,
                                                std::size_t entry_capacity) {
    if (out_entries == nullptr || entry_capacity == 0U) {
        return kWasmLayoutTable.size();
    }
    const std::size_t count =
        (entry_capacity < kWasmLayoutTable.size()) ? entry_capacity : kWasmLayoutTable.size();
    std::span<std::uint32_t> dest{out_entries, count};
    for (std::size_t idx = 0U; idx < count; ++idx) {
        dest[idx] = kWasmLayoutTable[idx];
    }
    return kWasmLayoutTable.size();
}

}  // extern "C"
