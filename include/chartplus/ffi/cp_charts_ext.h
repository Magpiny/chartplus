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

/* ========================================================================= */
/* 6. Sankey, Treemap & Calendar Heatmap Charts (v0.2.1 Future-Proof ABI)    */
/* ========================================================================= */

/** @brief Link ribbon coloring mode for @ref CP_CHART_SANKEY. */
typedef enum CpSankeyLinkColorMode {
    CP_SANKEY_COLOR_SOURCE = 0,
    CP_SANKEY_COLOR_TARGET = 1,
    CP_SANKEY_COLOR_GRADIENT_MIDPOINT = 2,
    CP_SANKEY_COLOR_MAX_ENUM = 0x7FFFFFFF
} CpSankeyLinkColorMode;

/**
 * @brief Versioned options struct for @ref CpChartSankeyCreate.
 * @details Initialize via @ref CpSankeyOptionsDefault so `m_struct_size` is set.
 */
typedef struct CpSankeyOptions {
    uint32_t m_struct_size;             /**< Must be `sizeof(CpSankeyOptions)` or `0`. */
    uint32_t m_layout_iterations;       /**< Barycenter crossing-minimization sweeps [0, 64]. */
    double m_node_width_px;             /**< Node bar width in pixels [4, 64]. */
    double m_node_padding_px;           /**< Vertical gap between nodes in pixels [2, 48]. */
    double m_link_opacity;              /**< Ribbon alpha opacity [0.05, 1.0]. */
    double m_curvature;                 /**< Cubic-Bezier horizontal tangent ratio [0.1, 0.9]. */
    CpSankeyLinkColorMode m_color_mode; /**< Ribbon coloring strategy. */
    uint8_t m_show_labels;              /**< Non-zero to draw node labels. */
    uint8_t m_show_values;              /**< Non-zero to append total node flow values. */
    uint8_t m_reserved[2];              /**< Reserved for future flags (must be zero). */
} CpSankeyOptions;

/** @brief Fixed-width POD node specification for @ref CP_CHART_SANKEY. */
typedef struct CpSankeyNodeSpec {
    const char *m_id;           /**< Unique non-empty UTF-8 node identifier. */
    const char *m_label;        /**< Optional display label (`NULL` defaults to `m_id`). */
    uint32_t m_layer;           /**< Explicit column layer index when `m_has_layer != 0`. */
    uint8_t m_has_layer;        /**< Non-zero to override automatic topological layering. */
    uint8_t m_has_custom_color; /**< Non-zero to apply `m_custom_color`. */
    uint8_t m_visible;          /**< Non-zero for visible node. */
    uint8_t m_reserved;         /**< Reserved padding (set to 0). */
    CpColorRgba m_custom_color; /**< Optional node color override. */
} CpSankeyNodeSpec;

/** @brief Fixed-width POD weighted flow link for @ref CP_CHART_SANKEY. */
typedef struct CpSankeyLinkSpec {
    const char *m_source_id;    /**< Source node ID. */
    const char *m_target_id;    /**< Target node ID (DAG required). */
    const char *m_label;        /**< Optional link annotation (`NULL` allowed). */
    double m_value;             /**< Strictly positive finite flow value. */
    uint8_t m_has_custom_color; /**< Non-zero to apply `m_custom_color`. */
    uint8_t m_visible;          /**< Non-zero for visible link. */
    uint8_t m_reserved[2];      /**< Reserved padding (set to 0). */
    CpColorRgba m_custom_color; /**< Optional ribbon color override. */
} CpSankeyLinkSpec;

/** @brief Returns a zero-initialized @ref CpSankeyOptions with default values. */
CP_API CpSankeyOptions CP_CALL CpSankeyOptionsDefault(void);

/** @brief Creates a directed acyclic @ref CP_CHART_SANKEY handle (`options` may be `NULL`). */
CP_API CpStatus CP_CALL CpChartSankeyCreate(const CpChartConfig *config,
                                            const CpSankeyOptions *options,
                                            CpChartHandle *out_chart);

/** @brief Adds a single node to a Sankey chart (`out_node_idx` may be `NULL`). */
CP_API CpStatus CP_CALL CpChartSankeyAddNode(CpChartHandle chart,
                                             const CpSankeyNodeSpec *node,
                                             size_t *out_node_idx);

/** @brief Adds a single weighted link to a Sankey chart (`out_link_idx` may be `NULL`). */
CP_API CpStatus CP_CALL CpChartSankeyAddLink(CpChartHandle chart,
                                             const CpSankeyLinkSpec *link,
                                             size_t *out_link_idx);

/** @brief Replaces all Sankey nodes and links atomically in a single FFI crossing. */
CP_API CpStatus CP_CALL CpChartSankeySetGraph(CpChartHandle chart,
                                              const CpSankeyNodeSpec *nodes,
                                              size_t node_count,
                                              const CpSankeyLinkSpec *links,
                                              size_t link_count);

/** @brief Toggles visibility of a Sankey node by index. */
CP_API CpStatus CP_CALL CpChartSankeySetNodeVisible(CpChartHandle chart,
                                                    size_t node_idx,
                                                    bool visible);

/**
 * @brief Versioned options struct for @ref CpChartTreemapCreate.
 * @details Initialize via @ref CpTreemapOptionsDefault so `m_struct_size` is set.
 */
typedef struct CpTreemapOptions {
    uint32_t m_struct_size;       /**< Must be `sizeof(CpTreemapOptions)` or `0`. */
    uint32_t m_reserved_pad;      /**< Explicit 8-byte alignment padding (set to 0). */
    double m_outer_padding_px;    /**< Padding inside parent containers [0, 24]. */
    double m_inner_padding_px;    /**< Gap between sibling tiles [0, 16]. */
    double m_header_height_px;    /**< Title strip height for branch containers [12, 40]. */
    double m_border_width_px;     /**< Tile outline width in pixels [0, 4]. */
    uint8_t m_show_group_headers; /**< Non-zero to draw group header strips. */
    uint8_t m_show_labels;        /**< Non-zero to draw tile labels. */
    uint8_t m_show_values;        /**< Non-zero to draw formatted values inside leaf tiles. */
    uint8_t m_reserved[5];        /**< Reserved for future flags (must be zero). */
} CpTreemapOptions;

/** @brief Fixed-width POD node specification for @ref CP_CHART_TREEMAP. */
typedef struct CpTreemapNodeSpec {
    const char *m_id;           /**< Unique non-empty UTF-8 node identifier. */
    const char *m_parent_id;    /**< Parent node ID, or `NULL`/empty for top-level roots. */
    const char *m_label;        /**< Display label (`NULL` defaults to `m_id`). */
    double m_value;             /**< Non-negative finite leaf or explicit node value. */
    uint8_t m_has_custom_color; /**< Non-zero to apply `m_custom_color`. */
    uint8_t m_visible;          /**< Non-zero for visible node/subtree. */
    uint8_t m_reserved[2];      /**< Reserved padding (set to 0). */
    CpColorRgba m_custom_color; /**< Optional color override. */
} CpTreemapNodeSpec;

/** @brief Returns a zero-initialized @ref CpTreemapOptions with default values. */
CP_API CpTreemapOptions CP_CALL CpTreemapOptionsDefault(void);

/** @brief Creates a squarified hierarchical @ref CP_CHART_TREEMAP handle (`options` may be `NULL`).
 */
CP_API CpStatus CP_CALL CpChartTreemapCreate(const CpChartConfig *config,
                                             const CpTreemapOptions *options,
                                             CpChartHandle *out_chart);

/** @brief Adds a single node to a Treemap hierarchy (`out_node_idx` may be `NULL`). */
CP_API CpStatus CP_CALL CpChartTreemapAddNode(CpChartHandle chart,
                                              const CpTreemapNodeSpec *node,
                                              size_t *out_node_idx);

/** @brief Replaces all Treemap nodes atomically in a single FFI crossing. */
CP_API CpStatus CP_CALL CpChartTreemapSetNodes(CpChartHandle chart,
                                               const CpTreemapNodeSpec *nodes,
                                               size_t count);

/** @brief Toggles visibility of a Treemap node (and its subtree) by index. */
CP_API CpStatus CP_CALL CpChartTreemapSetNodeVisible(CpChartHandle chart,
                                                     size_t node_idx,
                                                     bool visible);

/** @brief Color ramp presets for @ref CP_CHART_CALENDAR_HEATMAP. */
typedef enum CpCalendarColorRamp {
    CP_CALENDAR_RAMP_GITHUB_GREEN = 0,
    CP_CALENDAR_RAMP_VIRIDIS = 1,
    CP_CALENDAR_RAMP_PLASMA = 2,
    CP_CALENDAR_RAMP_THERMAL = 3,
    CP_CALENDAR_RAMP_OCEAN_TEAL = 4,
    CP_CALENDAR_RAMP_MAX_ENUM = 0x7FFFFFFF
} CpCalendarColorRamp;

/**
 * @brief Versioned options struct for @ref CpChartCalendarHeatmapCreate.
 * @details Initialize via @ref CpCalendarHeatmapOptionsDefault so `m_struct_size` is set.
 */
typedef struct CpCalendarHeatmapOptions {
    uint32_t m_struct_size;           /**< Must be `sizeof(CpCalendarHeatmapOptions)` or `0`. */
    CpCalendarColorRamp m_color_ramp; /**< Multi-stop intensity ramp preset. */
    double m_cell_gap_px;             /**< Gap between day cells in pixels [0, 12]. */
    double m_min_value_override;   /**< Explicit min scale value when `m_has_min_override != 0`. */
    double m_max_value_override;   /**< Explicit max scale value when `m_has_max_override != 0`. */
    uint8_t m_week_starts_monday;  /**< 0 = Sun..Sat rows; non-zero = Mon..Sun rows. */
    uint8_t m_show_month_labels;   /**< Non-zero to draw month abbreviations above grid. */
    uint8_t m_show_weekday_labels; /**< Non-zero to draw weekday gutter labels. */
    uint8_t m_show_empty_days;     /**< Non-zero to draw muted placeholder cells. */
    uint8_t m_has_min_override;    /**< Non-zero to enable `m_min_value_override`. */
    uint8_t m_has_max_override;    /**< Non-zero to enable `m_max_value_override`. */
    uint8_t m_reserved[2];         /**< Reserved for future flags (must be zero). */
} CpCalendarHeatmapOptions;

/** @brief Fixed-width POD Gregorian calendar day sample for @ref CP_CHART_CALENDAR_HEATMAP. */
typedef struct CpCalendarDaySample {
    int32_t m_year;        /**< Gregorian year [1900, 2200]. */
    uint8_t m_month;       /**< Calendar month [1, 12]. */
    uint8_t m_day;         /**< Day of month [1, 31] (validated for leap years). */
    uint8_t m_reserved[2]; /**< Reserved padding (set to 0). */
    double m_value;        /**< Finite scalar intensity value. */
} CpCalendarDaySample;

/** @brief Returns a zero-initialized @ref CpCalendarHeatmapOptions with default values. */
CP_API CpCalendarHeatmapOptions CP_CALL CpCalendarHeatmapOptionsDefault(void);

/** @brief Creates a Gregorian @ref CP_CHART_CALENDAR_HEATMAP handle (`options` may be `NULL`). */
CP_API CpStatus CP_CALL CpChartCalendarHeatmapCreate(const CpChartConfig *config,
                                                     const CpCalendarHeatmapOptions *options,
                                                     CpChartHandle *out_chart);

/** @brief Adds or updates a single calendar day sample. */
CP_API CpStatus CP_CALL CpChartCalendarHeatmapAddSample(CpChartHandle chart,
                                                        const CpCalendarDaySample *sample);

/** @brief Replaces all calendar day samples atomically in a single FFI crossing. */
CP_API CpStatus CP_CALL CpChartCalendarHeatmapSetSamples(CpChartHandle chart,
                                                         const CpCalendarDaySample *samples,
                                                         size_t count);

CP_EXTERN_C_END

#endif /* CHARTPLUS_FFI_CP_CHARTS_EXT_H */
