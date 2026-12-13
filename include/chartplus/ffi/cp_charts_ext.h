// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ffi/cp_charts_ext.h
// Purpose:     Flat C11 ABI for the 17 extended chart types and ChartComposite
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-07
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#ifndef CHARTPLUS_FFI_CP_CHARTS_EXT_H
#define CHARTPLUS_FFI_CP_CHARTS_EXT_H

// SPDX-License-Identifier: Apache-2.0

/**
 * @file cp_charts_ext.h
 * @brief Flat C11 ABI for all 17 extended ChartPlus chart kernels plus
 *        @ref CP_CHART_COMPOSITE multi-layer overlays.
 *
 * @details
 * Every chart created by these functions returns a standard polymorphic
 * @ref CpChartHandle compatible with @ref CpChartSetConfig,
 * @ref CpChartBuildFrame, @ref CpChartComputeLegendItems,
 * @ref CpChartGetPrimaryDataBounds, @ref CpChartClearData, and
 * @ref CpChartDestroy — as well as all SVG/PDF/PNG exporters in
 * @ref cp_exporter.h.
 */

#include "chartplus/ffi/cp_charts.h"

CP_EXTERN_C_BEGIN

/* ========================================================================= */
/* 1. Financial Extended Charts (Heikin-Ashi, Renko, Kagi, Volume Profile)   */
/* ========================================================================= */

/** @brief OHLCV bar sample for @ref CP_CHART_VOLUME_PROFILE. */
typedef struct CpOhlcVolumeSample {
    double m_open;
    double m_high;
    double m_low;
    double m_close;
    double m_volume;
} CpOhlcVolumeSample;

/** @brief Creates a Heikin-Ashi chart handle. */
CP_API CpStatus CP_CALL CpChartHeikinAshiCreate(const CpChartConfig *config,
                                                CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartHeikinAshiSetSamples(CpChartHandle chart,
                                                    const CpOhlcSample *samples,
                                                    size_t count);
CP_API CpStatus CP_CALL CpChartHeikinAshiAppendSample(CpChartHandle chart, CpOhlcSample sample);

/** @brief Creates a Renko brick chart handle (`brick_size <= 0` uses default 1.0). */
CP_API CpStatus CP_CALL CpChartRenkoCreate(const CpChartConfig *config,
                                           double brick_size,
                                           CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartRenkoSetPrices(CpChartHandle chart,
                                              const double *close_prices,
                                              size_t count);

/** @brief Creates a Kagi reversal chart (`use_percentage=true` for %, else fixed amount). */
CP_API CpStatus CP_CALL CpChartKagiCreate(const CpChartConfig *config,
                                          bool use_percentage,
                                          double reversal_value,
                                          CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartKagiSetPrices(CpChartHandle chart,
                                             const double *prices,
                                             size_t count);

/** @brief Creates a Volume Profile chart (`row_count == 0` uses default 24). */
CP_API CpStatus CP_CALL CpChartVolumeProfileCreate(const CpChartConfig *config,
                                                   size_t row_count,
                                                   double value_area_ratio,
                                                   CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartVolumeProfileSetBars(CpChartHandle chart,
                                                    const CpOhlcVolumeSample *bars,
                                                    size_t count);

/* ========================================================================= */
/* 2. Statistical & Scientific Charts                                        */
/* ========================================================================= */

/** @brief Bubble chart point `(x, y, size)`. */
typedef struct CpBubblePoint {
    double m_x;
    double m_y;
    double m_size;
} CpBubblePoint;

/** @brief Error bar data point with asymmetric X/Y uncertainties. */
typedef struct CpErrorBarPoint {
    double m_x;
    double m_y;
    double m_y_err_low;
    double m_y_err_high;
    double m_x_err_low;
    double m_x_err_high;
} CpErrorBarPoint;

/** @brief Creates a Box-and-Whisker chart handle. */
CP_API CpStatus CP_CALL CpChartBoxWhiskerCreate(const CpChartConfig *config,
                                                bool notched,
                                                bool show_outliers,
                                                CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartBoxWhiskerAddGroup(CpChartHandle chart,
                                                  const char *label,
                                                  const double *samples,
                                                  size_t count,
                                                  bool has_custom_color,
                                                  CpColorRgba custom_color);

/** @brief Creates a Violin (KDE) chart handle. */
CP_API CpStatus CP_CALL CpChartViolinCreate(const CpChartConfig *config,
                                            bool show_inner_box,
                                            CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartViolinAddGroup(CpChartHandle chart,
                                              const char *label,
                                              const double *samples,
                                              size_t count,
                                              bool has_custom_color,
                                              CpColorRgba custom_color);

/** @brief Creates a Bubble chart handle. */
CP_API CpStatus CP_CALL CpChartBubbleCreate(const CpChartConfig *config,
                                            double min_radius_px,
                                            double max_radius_px,
                                            CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartBubbleAddSeries(CpChartHandle chart,
                                               const char *name,
                                               const CpBubblePoint *points,
                                               size_t count,
                                               bool has_custom_color,
                                               CpColorRgba custom_color,
                                               size_t *out_series_idx);

/** @brief Creates a Marching-Squares Contour chart handle (`render_mode`: 0=both, 1=fill, 2=lines).
 */
CP_API CpStatus CP_CALL CpChartContourCreate(const CpChartConfig *config,
                                             size_t level_count,
                                             int32_t render_mode,
                                             CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartContourSetUniformGrid(CpChartHandle chart,
                                                     size_t rows,
                                                     size_t cols,
                                                     double x_min,
                                                     double x_max,
                                                     double y_min,
                                                     double y_max,
                                                     const double *row_major_values,
                                                     size_t value_count);

/** @brief Creates an Error Bar chart handle. */
CP_API CpStatus CP_CALL CpChartErrorBarCreate(const CpChartConfig *config,
                                              CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartErrorBarAddSeries(CpChartHandle chart,
                                                 const char *name,
                                                 const CpErrorBarPoint *points,
                                                 size_t count,
                                                 bool connect_line,
                                                 bool show_confidence_band,
                                                 bool has_custom_color,
                                                 CpColorRgba custom_color,
                                                 size_t *out_series_idx);

/** @brief Creates a Horizon chart handle (`band_count == 0` uses default 3). */
CP_API CpStatus CP_CALL CpChartHorizonCreate(const CpChartConfig *config,
                                             size_t band_count,
                                             double baseline,
                                             CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartHorizonAddSeries(CpChartHandle chart,
                                                const char *name,
                                                const CpDataPoint2D *points,
                                                size_t count,
                                                size_t *out_lane_idx);

/* ========================================================================= */
/* 3. Engineering, Radial, Planning & Financial Bridge Charts                */
/* ========================================================================= */

/** @brief Polar chart point `(angle, radius)`. */
typedef struct CpPolarPoint {
    double m_angle;
    double m_radius;
} CpPolarPoint;

/** @brief Smith chart point `(real_part, imag_part)`. */
typedef struct CpSmithPoint {
    double m_real_part;
    double m_imag_part;
} CpSmithPoint;

/** @brief Waterfall step kind (`0 = DELTA`, `1 = SUBTOTAL`, `2 = TOTAL`). */
typedef enum CpWaterfallStepKind {
    CP_WATERFALL_DELTA = 0,
    CP_WATERFALL_SUBTOTAL = 1,
    CP_WATERFALL_TOTAL = 2,
    CP_WATERFALL_MAX_ENUM = 0x7FFFFFFF
} CpWaterfallStepKind;

/** @brief Creates a Radar / Spider chart (`circle_grid=true` for circular rings). */
CP_API CpStatus CP_CALL CpChartRadarCreate(const CpChartConfig *config,
                                           bool circle_grid,
                                           size_t ring_count,
                                           CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartRadarSetAxes(CpChartHandle chart,
                                            const char *const *labels,
                                            const double *min_values,
                                            const double *max_values,
                                            size_t count);
CP_API CpStatus CP_CALL CpChartRadarAddSeries(CpChartHandle chart,
                                              const char *name,
                                              const double *values,
                                              size_t count,
                                              bool fill_area,
                                              bool has_custom_color,
                                              CpColorRgba custom_color,
                                              size_t *out_series_idx);
CP_API CpStatus CP_CALL CpChartRadarSetSeriesVisible(CpChartHandle chart,
                                                     size_t series_idx,
                                                     bool visible);

/** @brief Creates a Gantt schedule chart handle. */
CP_API CpStatus CP_CALL CpChartGanttCreate(const CpChartConfig *config,
                                           bool show_progress_fill,
                                           CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartGanttAddTask(CpChartHandle chart,
                                            const char *label,
                                            const char *group,
                                            double start_val,
                                            double end_val,
                                            double progress,
                                            bool is_milestone,
                                            bool has_custom_color,
                                            CpColorRgba custom_color,
                                            size_t *out_task_idx);

/** @brief Creates a Waterfall bridge chart handle. */
CP_API CpStatus CP_CALL CpChartWaterfallCreate(const CpChartConfig *config,
                                               bool show_connectors,
                                               CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartWaterfallAddStep(CpChartHandle chart,
                                                const char *label,
                                                double value,
                                                CpWaterfallStepKind kind,
                                                bool has_custom_color,
                                                CpColorRgba custom_color);

/** @brief Creates a Polar plot handle (`use_radians=false` for degrees). */
CP_API CpStatus CP_CALL CpChartPolarCreate(const CpChartConfig *config,
                                           bool use_radians,
                                           bool clockwise,
                                           CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartPolarAddSeries(CpChartHandle chart,
                                              const char *name,
                                              const CpPolarPoint *points,
                                              size_t count,
                                              bool close_loop,
                                              bool fill_area,
                                              bool has_custom_color,
                                              CpColorRgba custom_color,
                                              size_t *out_series_idx);
CP_API CpStatus CP_CALL CpChartPolarSetSeriesVisible(CpChartHandle chart,
                                                     size_t series_idx,
                                                     bool visible);

/** @brief Creates an RF Smith chart handle. */
CP_API CpStatus CP_CALL CpChartSmithCreate(const CpChartConfig *config, CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartSmithAddTrace(CpChartHandle chart,
                                             const char *name,
                                             int32_t input_mode,
                                             const CpSmithPoint *points,
                                             size_t count,
                                             bool show_markers,
                                             bool has_custom_color,
                                             CpColorRgba custom_color,
                                             size_t *out_trace_idx);
CP_API CpStatus CP_CALL CpChartSmithSetTraceVisible(CpChartHandle chart,
                                                    size_t trace_idx,
                                                    bool visible);

/** @brief Creates a Funnel chart handle (`stepped=false` for tapered). */
CP_API CpStatus CP_CALL CpChartFunnelCreate(const CpChartConfig *config,
                                            bool stepped,
                                            CpChartHandle *out_chart);
CP_API CpStatus CP_CALL CpChartFunnelAddStage(CpChartHandle chart,
                                              const char *label,
                                              double value,
                                              bool has_custom_color,
                                              CpColorRgba custom_color);
CP_API CpStatus CP_CALL CpChartFunnelSetStageVisible(CpChartHandle chart,
                                                     size_t stage_idx,
                                                     bool visible);

/* ========================================================================= */
/* 4. Multi-Layer Composite Overlay Chart                                    */
/* ========================================================================= */

/** @brief Composite layer Y-axis binding (`0 = PRIMARY`, `1 = SECONDARY`). */
typedef enum CpCompositeYAxis {
    CP_COMPOSITE_Y_PRIMARY = 0,
    CP_COMPOSITE_Y_SECONDARY = 1,
    CP_COMPOSITE_Y_MAX_ENUM = 0x7FFFFFFF
} CpCompositeYAxis;

/** @brief Creates a multi-layer @ref CP_CHART_COMPOSITE overlay chart handle. */
CP_API CpStatus CP_CALL CpChartCompositeCreate(const CpChartConfig *config,
                                               CpChartHandle *out_chart);

/**
 * @brief Adds an existing chart handle as a layer in a composite chart.
 *
 * @details
 * Ownership of the underlying chart is shared safely via `std::shared_ptr`;
 * both handles remain valid and may be destroyed in any order.
 */
CP_API CpStatus CP_CALL CpChartCompositeAddLayer(CpChartHandle composite,
                                                 CpChartHandle layer_chart,
                                                 CpCompositeYAxis y_axis,
                                                 size_t *out_layer_idx);

/** @brief Toggles visibility of a composite layer by index. */
CP_API CpStatus CP_CALL CpChartCompositeSetLayerVisible(CpChartHandle composite,
                                                        size_t layer_idx,
                                                        bool visible);

/** @brief Removes all layers from a composite chart. */
CP_API CpStatus CP_CALL CpChartCompositeClearLayers(CpChartHandle composite);

/* ========================================================================= */
/* 5. Wind Rose & Hierarchical Sunburst Charts                               */
/* ========================================================================= */

/** @brief Creates a directional stacked-petal @ref CP_CHART_WIND_ROSE handle. */
CP_API CpStatus CP_CALL CpChartWindRoseCreate(const CpChartConfig *config,
                                              size_t sector_count,
                                              double calm_radius_ratio,
                                              CpChartHandle *out_chart);

/** @brief Adds a speed/intensity band across all compass sectors of a Wind Rose chart. */
CP_API CpStatus CP_CALL CpChartWindRoseAddBand(CpChartHandle chart,
                                               const char *name,
                                               const double *sector_values,
                                               size_t count,
                                               bool has_custom_color,
                                               CpColorRgba custom_color,
                                               size_t *out_band_idx);
CP_API CpStatus CP_CALL CpChartWindRoseSetBandVisible(CpChartHandle chart,
                                                      size_t band_idx,
                                                      bool visible);

/** @brief Creates a concentric hierarchical @ref CP_CHART_SUNBURST handle. */
CP_API CpStatus CP_CALL CpChartSunburstCreate(const CpChartConfig *config,
                                              double inner_radius_ratio,
                                              bool show_labels,
                                              CpChartHandle *out_chart);

/** @brief Adds a node to a Sunburst hierarchy (`parent_id` NULL/empty for top-level roots). */
CP_API CpStatus CP_CALL CpChartSunburstAddNode(CpChartHandle chart,
                                               const char *node_id,
                                               const char *parent_id,
                                               const char *label,
                                               double value,
                                               bool has_custom_color,
                                               CpColorRgba custom_color,
                                               size_t *out_node_idx);
CP_API CpStatus CP_CALL CpChartSunburstSetNodeVisible(CpChartHandle chart,
                                                      size_t node_idx,
                                                      bool visible);

CP_EXTERN_C_END

#endif /* CHARTPLUS_FFI_CP_CHARTS_EXT_H */
