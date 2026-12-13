// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ffi/cp_charts.h
// Purpose:     Unified CpChartHandle lifecycle & all 10 2D/3D chart kernel APIs
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#ifndef CHARTPLUS_FFI_CP_CHARTS_H
#define CHARTPLUS_FFI_CP_CHARTS_H

// SPDX-License-Identifier: Apache-2.0

/**
 * @file cp_charts.h
 * @brief Opaque @ref CpChartHandle lifecycle, polymorphic rendering/layout
 *        operations, downsampling utilities, and constructors/mutators for all
 *        10 foundational Chartplus 2D & 3D chart types.
 *
 * @details
 * Every chart kernel in `chartplus::kernel` inherits from `IChartBase`, which
 * allows all 10 chart types to share a single polymorphic handle type
 * (@ref CpChartHandle) for configuration, hover crosshairs, legend layout
 * queries, and frame generation (@ref CpChartBuildFrame), while exposing
 * strongly typed data-ingestion functions per chart family.
 *
 * @par Supported Chart Families
 * 1. **Line & Area** (`CP_CHART_LINE`) — multi-series polylines, filled areas, LTTB, live streaming
 * 2. **Scatter Plot** (`CP_CHART_SCATTER`) — 2D point clouds & 3D drop-stem markers
 * 3. **Vertical Column** (`CP_CHART_COLUMN`) — grouped & stacked 2D/3D columns
 * 4. **Horizontal Bar** (`CP_CHART_BAR`) — grouped & stacked 2D/3D horizontal bars
 * 5. **Combo (Column + Line/Area)** (`CP_CHART_COMBO`) — dual-axis categorical + continuous overlay
 * 6. **Financial Candlestick & OHLC** (`CP_CHART_CANDLESTICK`) — bullish/bearish wicks & 3D prisms
 * 7. **Pie & Annular Doughnut** (`CP_CHART_PIE`) — radial wedges, exploded slices & 3D cylinders
 * 8. **Matrix Heatmap** (`CP_CHART_HEATMAP`) — 2D color tiles & 3D extruded prism surfaces
 * 9. **Statistical Histogram** (`CP_CHART_HISTOGRAM`) — Sturges, Scott & Freedman-Diaconis binning
 * 10. **Live Telemetry Stream** (`CP_CHART_LINE` + `CP_SCALE_MODE_LIVE_SLIDING` +
 * `CpSpscQueueHandle`)
 */

#include "chartplus/ffi/cp_config.h"
#include "chartplus/ffi/cp_export.h"
#include "chartplus/ffi/cp_render.h"
#include "chartplus/ffi/cp_status.h"
#include "chartplus/ffi/cp_types.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

CP_EXTERN_C_BEGIN

/**
 * @brief Opaque handle owning a polymorphic `chartplus::kernel::IChartBase` instance.
 */
CP_DEFINE_HANDLE(CpChartHandle);

/**
 * @brief Identifies the concrete chart kernel held inside a @ref CpChartHandle.
 */
typedef enum CpChartType {
    CP_CHART_LINE = 0,              /**< @ref chartplus::kernel::ChartLine (Line & Area). */
    CP_CHART_SCATTER = 1,           /**< @ref chartplus::kernel::ChartScatter. */
    CP_CHART_COLUMN = 2,            /**< @ref chartplus::kernel::ChartColumnGraph. */
    CP_CHART_BAR = 3,               /**< @ref chartplus::kernel::ChartBarGraph. */
    CP_CHART_COMBO = 4,             /**< @ref chartplus::kernel::ChartCombo. */
    CP_CHART_CANDLESTICK = 5,       /**< @ref chartplus::kernel::ChartCandlestick. */
    CP_CHART_PIE = 6,               /**< @ref chartplus::kernel::ChartPie. */
    CP_CHART_HEATMAP = 7,           /**< @ref chartplus::kernel::ChartHeatmap. */
    CP_CHART_HISTOGRAM = 8,         /**< @ref chartplus::kernel::ChartHistogram. */
    CP_CHART_HEIKIN_ASHI = 9,       /**< @ref chartplus::kernel::ChartHeikinAshi. */
    CP_CHART_RENKO = 10,            /**< @ref chartplus::kernel::ChartRenko. */
    CP_CHART_KAGI = 11,             /**< @ref chartplus::kernel::ChartKagi. */
    CP_CHART_VOLUME_PROFILE = 12,   /**< @ref chartplus::kernel::ChartVolumeProfile. */
    CP_CHART_BOX_WHISKER = 13,      /**< @ref chartplus::kernel::ChartBoxWhisker. */
    CP_CHART_VIOLIN = 14,           /**< @ref chartplus::kernel::ChartViolin. */
    CP_CHART_BUBBLE = 15,           /**< @ref chartplus::kernel::ChartBubble. */
    CP_CHART_CONTOUR = 16,          /**< @ref chartplus::kernel::ChartContour. */
    CP_CHART_RADAR = 17,            /**< @ref chartplus::kernel::ChartRadar. */
    CP_CHART_GANTT = 18,            /**< @ref chartplus::kernel::ChartGantt. */
    CP_CHART_ERROR_BAR = 19,        /**< @ref chartplus::kernel::ChartErrorBar. */
    CP_CHART_HORIZON = 20,          /**< @ref chartplus::kernel::ChartHorizon. */
    CP_CHART_WATERFALL = 21,        /**< @ref chartplus::kernel::ChartWaterfall. */
    CP_CHART_POLAR = 22,            /**< @ref chartplus::kernel::ChartPolar. */
    CP_CHART_SMITH = 23,            /**< @ref chartplus::kernel::ChartSmith. */
    CP_CHART_FUNNEL = 24,           /**< @ref chartplus::kernel::ChartFunnel. */
    CP_CHART_COMPOSITE = 25,        /**< @ref chartplus::kernel::ChartComposite. */
    CP_CHART_WIND_ROSE = 26,        /**< @ref chartplus::kernel::ChartWindRose. */
    CP_CHART_SUNBURST = 27,         /**< @ref chartplus::kernel::ChartSunburst. */
    CP_CHART_SANKEY = 28,           /**< @ref chartplus::kernel::ChartSankey. */
    CP_CHART_TREEMAP = 29,          /**< @ref chartplus::kernel::ChartTreemap. */
    CP_CHART_CALENDAR_HEATMAP = 30, /**< @ref chartplus::kernel::ChartCalendarHeatmap. */
    CP_CHART_SANKEY = 28,         /**< @ref chartplus::kernel::ChartSankey. */
    CP_CHART_TREEMAP = 29,        /**< @ref chartplus::kernel::ChartTreemap. */
    CP_CHART_CALENDAR_HEATMAP = 30, /**< @ref chartplus::kernel::ChartCalendarHeatmap. */
    CP_CHART_MAX_ENUM = 0x7FFFFFFF
} CpChartType;

/* ========================================================================= */
/* 1. Shared Polymorphic Operations (Valid on Every CpChartHandle)           */
/* ========================================================================= */

/**
 * @brief Destroys any @ref CpChartHandle instance and releases its resources.
 *
 * @param[in] chart Chart handle to destroy (no-op if `NULL`).
 */
CP_API void CP_CALL CpChartDestroy(CpChartHandle chart);

/**
 * @brief Queries the concrete @ref CpChartType discriminator of a chart handle.
 *
 * @param[in]  chart    Target chart handle.
 * @param[out] out_type Receives the concrete chart type enum.
 * @return @ref CP_STATUS_OK on success, or @ref CP_STATUS_NULL_POINTER.
 */
CP_API CpStatus CP_CALL CpChartGetType(CpChartHandle chart, CpChartType *out_type);

/**
 * @brief Replaces the shared visual, axis, theme, and 2D/3D configuration of any chart.
 *
 * @param[in] chart  Target chart handle.
 * @param[in] config Pointer to updated @ref CpChartConfig (borrowed synchronously).
 * @return @ref CP_STATUS_OK on success, or @ref CP_STATUS_NULL_POINTER.
 */
CP_API CpStatus CP_CALL CpChartSetConfig(CpChartHandle chart, const CpChartConfig *config);

/**
 * @brief Updates the interactive hover crosshair and tooltip overlay state.
 *
 * @param[in] chart   Target chart handle.
 * @param[in] overlay Hover state descriptor (`m_readout_text` borrowed synchronously).
 * @return @ref CP_STATUS_OK on success, or @ref CP_STATUS_NULL_POINTER.
 */
CP_API CpStatus CP_CALL CpChartSetHoverOverlay(CpChartHandle chart, const CpHoverOverlay *overlay);

/**
 * @brief Queries whether a chart handle uses Cartesian X and Y axes.
 *
 * @details Returns `false` for circular and non-Cartesian stage charts
 * (`CP_CHART_PIE`, `CP_CHART_RADAR`, `CP_CHART_POLAR`, `CP_CHART_SMITH`,
 * `CP_CHART_FUNNEL`, `CP_CHART_WIND_ROSE`, and `CP_CHART_SUNBURST`).
 */
CP_API CpStatus CP_CALL CpChartHasCartesianAxes(CpChartHandle chart, bool *out_has_axes);

/**
 * @brief Toggles visibility of a legend entry (series, slice, band, trace, stage, or branch)
 *        by its zero-based legend index on any chart handle.
 */
CP_API CpStatus CP_CALL CpChartSetLegendItemVisible(CpChartHandle chart,
                                                    size_t item_idx,
                                                    bool visible);

/**
 * @brief Queries the primary Cartesian data bounds computed by a chart (if available).
 *        Always sets @p out_has_bounds to `false` on non-Cartesian circular/stage charts.
 */
CP_API CpStatus CP_CALL CpChartGetPrimaryDataBounds(CpChartHandle chart,
                                                    bool *out_has_bounds,
                                                    CpDataBounds *out_bounds);

/**
 * @brief Deactivates the interactive hover crosshair overlay.
 */
CP_API CpStatus CP_CALL CpChartClearHoverOverlay(CpChartHandle chart);

/**
 * @brief Renders a complete, backend-agnostic frame into @p out_frame_list.
 *
 * @details
 * Automatically resets @p out_frame_list to @p viewport, computes nice axis
 * ticks or live sliding bounds, lays out responsive headers/legends, and
 * emits all 2D or 3D plot primitives.
 *
 * @param[in]     chart          Target chart handle.
 * @param[in]     viewport       Target surface dimensions and plot margins.
 * @param[in,out] out_frame_list Pre-allocated frame list receiving draw commands.
 * @retval CP_STATUS_OK             Frame generated cleanly into @p out_frame_list.
 * @retval CP_STATUS_NULL_POINTER   @p chart or @p out_frame_list was `NULL`.
 * @retval CP_STATUS_EMPTY_DATA     Chart has no visible series or samples to plot.
 * @retval CP_STATUS_GEOMETRY_ERROR Viewport dimensions or data bounds were invalid.
 * @retval CP_STATUS_RENDER_ERROR   FrameList rejected a draw command.
 *
 * @par Performance Note
 * Passing the same pre-reserved @ref CpFrameListHandle across consecutive
 * frames avoids heap allocations during real-time streaming.
 */
CP_API CpStatus CP_CALL CpChartBuildFrame(CpChartHandle chart,
                                          CpViewport viewport,
                                          CpFrameListHandle out_frame_list);

/**
 * @brief Computes responsive wrapped legend item bounding boxes for hit-testing
 *        legend click toggles in custom UI frontends.
 *
 * @param[in]  chart      Target chart handle.
 * @param[in]  viewport   Target viewport dimensions.
 * @param[out] out_items  Caller-supplied buffer receiving @ref CpLegendItemInfo entries
 *                        (may be `NULL` when querying required count via @p out_count).
 * @param[in]  item_cap   Capacity of @p out_items in elements.
 * @param[out] out_count  Receives total legend item count.
 * @return @ref CP_STATUS_OK on success, or @ref CP_STATUS_BUFFER_TOO_SMALL if
 *         @p out_items is non-NULL and `item_cap < *out_count`.
 */
CP_API CpStatus CP_CALL CpChartComputeLegendItems(CpChartHandle chart,
                                                  CpViewport viewport,
                                                  CpLegendItemInfo *out_items,
                                                  size_t item_cap,
                                                  size_t *out_count);

/* ========================================================================= */
/* 2. Decimation & Statistical Summary Utilities                             */
/* ========================================================================= */

/**
 * @brief Downsampling algorithm applied to high-density time-series spans.
 */
typedef enum CpDecimationAlgorithm {
    CP_DECIMATE_NONE = 0,    /**< Render all points verbatim without downsampling. */
    CP_DECIMATE_LTTB = 1,    /**< Largest-Triangle-Three-Buckets perceptual preservation. */
    CP_DECIMATE_MIN_MAX = 2, /**< Exact vertical min/max extrema preservation per bucket. */
    CP_DECIMATE_MAX_ENUM = 0x7FFFFFFF
} CpDecimationAlgorithm;

/**
 * @brief Single-pass summary statistics computed across a 2D series.
 */
typedef struct CpSeriesSummaryStats {
    size_t m_count;      /**< Number of samples evaluated. */
    double m_min_y;      /**< Minimum Y value. */
    double m_max_y;      /**< Maximum Y value. */
    double m_mean_y;     /**< Arithmetic mean of Y values. */
    double m_variance_y; /**< Sample variance of Y values. */
    double m_std_dev_y;  /**< Sample standard deviation of Y values. */
} CpSeriesSummaryStats;

/**
 * @brief Downsamples a contiguous @ref CpDataPoint2D array using LTTB without
 *        performing any dynamic heap allocations.
 *
 * @param[in]  source       Input sample buffer.
 * @param[in]  source_count Number of input samples.
 * @param[out] dest         Pre-allocated output buffer (size >= @p target_count).
 * @param[in]  dest_cap     Capacity of @p dest in elements.
 * @param[in]  target_count Desired output sample count (`>= 3`).
 * @param[out] out_written  Receives actual number of points written to @p dest.
 * @return @ref CP_STATUS_OK on success, or an error status.
 */
CP_API CpStatus CP_CALL CpDecimateLttb(const CpDataPoint2D *source,
                                       size_t source_count,
                                       CpDataPoint2D *dest,
                                       size_t dest_cap,
                                       size_t target_count,
                                       size_t *out_written);

/**
 * @brief Downsamples a contiguous @ref CpDataPoint2D array by preserving exact
 *        vertical minimum and maximum spikes per horizontal bucket.
 */
CP_API CpStatus CP_CALL CpDecimateMinMax(const CpDataPoint2D *source,
                                         size_t source_count,
                                         CpDataPoint2D *dest,
                                         size_t dest_cap,
                                         size_t bucket_count,
                                         size_t *out_written);

/**
 * @brief Computes count, min, max, mean, variance, and standard deviation in
 *        a single O(N) pass.
 */
CP_API CpStatus CP_CALL CpComputeSeriesStats(const CpDataPoint2D *source,
                                             size_t source_count,
                                             CpSeriesSummaryStats *out_stats);

/* ========================================================================= */
/* 3. Chart Family A: Line & Area Chart (`CP_CHART_LINE`)                    */
/* ========================================================================= */

/**
 * @brief Visual curve style for a line series.
 */
typedef enum CpLineSeriesMode {
    CP_LINE_MODE_LINE_ONLY = 0,   /**< Crisp polyline stroke only. */
    CP_LINE_MODE_AREA_FILLED = 1, /**< Polyline stroke with translucent area fill to baseline. */
    CP_LINE_MODE_MAX_ENUM = 0x7FFFFFFF
} CpLineSeriesMode;

/**
 * @brief Configuration specification for a single line or area series.
 */
typedef struct CpLineSeriesSpec {
    const char *m_name;           /**< Series legend label (may be NULL). */
    bool m_has_custom_color;      /**< Uses `m_custom_color` when `true`; theme cyclic otherwise. */
    CpColorRgba m_custom_color;   /**< Custom series RGBA color. */
    CpLineSeriesMode m_mode;      /**< Line-only or area-filled mode. */
    CpLineDashStyle m_dash_style; /**< Solid, dashed, or dotted stroke pattern. */
    double m_line_width;          /**< Stroke width in px (`<= 0.0` uses theme default). */
    bool m_show_markers;          /**< Renders circular vertex markers when `true`. */
    bool m_visible;               /**< Initial visibility state. */
    CpDecimationAlgorithm m_decimation; /**< Automatic downsampling strategy for dense streams. */
    size_t m_max_render_points;         /**< Decimation target point budget (e.g., `4000`). */
    size_t m_max_retained_samples; /**< Trailing ring retention limit in live streaming mode. */
} CpLineSeriesSpec;

/**
 * @brief Nearest-point hit-test result returned by @ref CpChartLineFindNearestPoint.
 */
typedef struct CpLineHitResult {
    size_t m_series_idx;          /**< Matched series index. */
    size_t m_sample_idx;          /**< Matched sample index within the series. */
    CpDataPoint2D m_data_point;   /**< Data-space coordinates of the matched sample. */
    CpScreenPoint m_screen_point; /**< Screen-space pixel coordinates of the matched sample. */
    double m_distance_sq;         /**< Squared pixel distance from query cursor to sample. */
} CpLineHitResult;

/** @brief Creates a new 2D/3D Line & Area chart instance. */
CP_API CpStatus CP_CALL CpChartLineCreate(const CpChartConfig *config, CpChartHandle *out_chart);

/** @brief Appends a new line or area series with initial sample data. */
CP_API CpStatus CP_CALL CpChartLineAddSeries(CpChartHandle chart,
                                             const CpLineSeriesSpec *spec,
                                             const CpDataPoint2D *points,
                                             size_t point_count,
                                             size_t *out_series_idx);

/** @brief Replaces sample data for an existing line series in-place. */
CP_API CpStatus CP_CALL CpChartLineUpdateSeriesData(CpChartHandle chart,
                                                    size_t series_idx,
                                                    const CpDataPoint2D *points,
                                                    size_t point_count);

/** @brief Appends a single live telemetry sample and expands the session Y envelope. */
CP_API CpStatus CP_CALL CpChartLinePushLiveSample(CpChartHandle chart,
                                                  size_t series_idx,
                                                  CpDataPoint2D point);

/** @brief Appends a batch of live telemetry samples and expands the session Y envelope. */
CP_API CpStatus CP_CALL CpChartLinePushLiveSamples(CpChartHandle chart,
                                                   size_t series_idx,
                                                   const CpDataPoint2D *points,
                                                   size_t point_count);

/** @brief Resets the cumulative non-contracting session Y floor/ceiling. */
CP_API CpStatus CP_CALL CpChartLineResetLiveSessionYBounds(CpChartHandle chart);

/** @brief Toggles visibility of a line series. */
CP_API CpStatus CP_CALL CpChartLineSetSeriesVisible(CpChartHandle chart,
                                                    size_t series_idx,
                                                    bool visible);

/** @brief Removes all series and resets live session tracking. */
CP_API CpStatus CP_CALL CpChartLineClearSeries(CpChartHandle chart);

/**
 * @brief Queries the nearest visible sample within @p max_radius_px of @p cursor_pos.
 *
 * @param[in]  chart         Line chart handle.
 * @param[in]  viewport      Active rendering viewport.
 * @param[in]  cursor_pos    Pointer position in screen pixels.
 * @param[in]  max_radius_px Maximum search radius in pixels.
 * @param[out] out_found     Set to `true` if a sample was matched within radius.
 * @param[out] out_hit       Populated with hit details when `*out_found == true`.
 */
CP_API CpStatus CP_CALL CpChartLineFindNearestPoint(CpChartHandle chart,
                                                    CpViewport viewport,
                                                    CpScreenPoint cursor_pos,
                                                    double max_radius_px,
                                                    bool *out_found,
                                                    CpLineHitResult *out_hit);

/* ========================================================================= */
/* 4. Chart Family B: Scatter Plot (`CP_CHART_SCATTER`)                      */
/* ========================================================================= */

/**
 * @brief Styling and decimation specification for a scatter point cloud series.
 */
typedef struct CpScatterSeriesSpec {
    const char *m_name;                 /**< Series legend label (may be NULL). */
    bool m_has_custom_color;            /**< Uses `m_custom_color` when `true`. */
    CpColorRgba m_custom_color;         /**< Custom marker RGBA color. */
    double m_point_radius;              /**< Circle radius in logical pixels (default: 4.0). */
    uint8_t m_fill_alpha;               /**< Marker interior fill opacity [0, 255]. */
    bool m_show_drop_stems_in_3d;       /**< Draws vertical depth stems onto floor in 3D mode. */
    bool m_visible;                     /**< Initial visibility state. */
    CpDecimationAlgorithm m_decimation; /**< Optional downsampling strategy. */
    size_t m_max_render_points;         /**< Maximum rendered markers per series. */
} CpScatterSeriesSpec;

/** @brief Creates a new 2D/3D Scatter plot chart instance. */
CP_API CpStatus CP_CALL CpChartScatterCreate(const CpChartConfig *config, CpChartHandle *out_chart);

/** @brief Appends a scatter point series to the chart. */
CP_API CpStatus CP_CALL CpChartScatterAddSeries(CpChartHandle chart,
                                                const CpScatterSeriesSpec *spec,
                                                const CpDataPoint2D *points,
                                                size_t point_count,
                                                size_t *out_series_idx);

/** @brief Replaces sample coordinates for an existing scatter series. */
CP_API CpStatus CP_CALL CpChartScatterUpdateSeriesData(CpChartHandle chart,
                                                       size_t series_idx,
                                                       const CpDataPoint2D *points,
                                                       size_t point_count);

/** @brief Toggles visibility of a scatter series. */
CP_API CpStatus CP_CALL CpChartScatterSetSeriesVisible(CpChartHandle chart,
                                                       size_t series_idx,
                                                       bool visible);

/** @brief Removes all scatter series. */
CP_API CpStatus CP_CALL CpChartScatterClearSeries(CpChartHandle chart);

/* ========================================================================= */
/* 5. Chart Families C, D & E: Column, Horizontal Bar & Combo Charts         */
/* ========================================================================= */

/**
 * @brief Multi-series arrangement within each categorical slot.
 */
typedef enum CpCategoricalStackMode {
    CP_STACK_GROUPED = 0, /**< Side-by-side clustered bars per category. */
    CP_STACK_STACKED = 1, /**< Cumulative positive and negative stacks per category. */
    CP_STACK_MAX_ENUM = 0x7FFFFFFF
} CpCategoricalStackMode;

/**
 * @brief Data and styling specification for a single categorical series.
 */
typedef struct CpCategoricalSeriesSpec {
    const char *m_name;         /**< Series legend label (may be NULL). */
    bool m_has_custom_color;    /**< Uses `m_custom_color` when `true`. */
    CpColorRgba m_custom_color; /**< Custom series RGBA color. */
    bool m_visible;             /**< Initial visibility state. */
    const double *m_values;     /**< Pointer to contiguous array of category magnitudes. */
    size_t m_value_count;       /**< Number of elements in `m_values`. */
} CpCategoricalSeriesSpec;

/**
 * @brief Layout and label options for Vertical Column and Horizontal Bar charts.
 */
typedef struct CpBarColumnOptions {
    CpCategoricalStackMode m_stack_mode; /**< Grouped or stacked arrangement. */
    double m_category_fill_ratio;        /**< Fraction of category slot occupied `[0.1, 0.95]`. */
    double m_group_gap_ratio;            /**< Intra-group gap fraction `[0.0, 0.5]`. */
    bool m_show_category_labels;         /**< Renders category names along category axis. */
    bool m_show_value_labels;            /**< Renders formatted values above/beside bars. */
} CpBarColumnOptions;

/**
 * @brief Line/Area overlay series specification for @ref CP_CHART_COMBO.
 */
typedef struct CpComboLineSeriesSpec {
    const char *m_name;           /**< Series legend label (may be NULL). */
    bool m_has_custom_color;      /**< Uses `m_custom_color` when `true`. */
    CpColorRgba m_custom_color;   /**< Custom curve RGBA color. */
    CpLineSeriesMode m_mode;      /**< Line-only or area-filled mode. */
    CpLineDashStyle m_dash_style; /**< Stroke dash style. */
    double m_line_width;          /**< Stroke width in px (`<= 0.0` uses theme default). */
    bool m_show_markers;          /**< Renders circular vertex markers when `true`. */
    bool m_use_secondary_y_axis;  /**< Plots against right secondary Y-axis when `true`. */
    bool m_visible;               /**< Initial visibility state. */
    const double *m_values;       /**< Pointer to category-aligned Y values. */
    size_t m_value_count;         /**< Number of elements in `m_values`. */
} CpComboLineSeriesSpec;

/** @brief Creates a new 2D/3D Vertical Column chart (`CP_CHART_COLUMN`). */
CP_API CpStatus CP_CALL CpChartColumnCreate(const CpChartConfig *config,
                                            const CpBarColumnOptions *options,
                                            CpChartHandle *out_chart);

/** @brief Creates a new 2D/3D Horizontal Bar chart (`CP_CHART_BAR`). */
CP_API CpStatus CP_CALL CpChartBarCreate(const CpChartConfig *config,
                                         const CpBarColumnOptions *options,
                                         CpChartHandle *out_chart);

/** @brief Updates layout options on a Column or Bar chart. */
CP_API CpStatus CP_CALL CpChartBarColumnSetOptions(CpChartHandle chart,
                                                   const CpBarColumnOptions *options);

/** @brief Sets ordered UTF-8 category labels on a Column, Bar, or Combo chart. */
CP_API CpStatus CP_CALL CpChartCategoricalSetCategories(CpChartHandle chart,
                                                        const char *const *categories,
                                                        size_t category_count);

/** @brief Appends a categorical series to a Column or Bar chart. */
CP_API CpStatus CP_CALL CpChartBarColumnAddSeries(CpChartHandle chart,
                                                  const CpCategoricalSeriesSpec *spec,
                                                  size_t *out_series_idx);

/** @brief Updates numeric values for an existing series on a Column or Bar chart. */
CP_API CpStatus CP_CALL CpChartBarColumnUpdateSeriesValues(CpChartHandle chart,
                                                           size_t series_idx,
                                                           const double *values,
                                                           size_t value_count);

/** @brief Toggles series visibility on a Column or Bar chart. */
CP_API CpStatus CP_CALL CpChartBarColumnSetSeriesVisible(CpChartHandle chart,
                                                         size_t series_idx,
                                                         bool visible);

/** @brief Creates a new 2D/3D Mixed Column + Line/Area Combo chart (`CP_CHART_COMBO`). */
CP_API CpStatus CP_CALL CpChartComboCreate(const CpChartConfig *config,
                                           CpCategoricalStackMode column_stack_mode,
                                           CpChartHandle *out_chart);

/** @brief Appends a primary-axis vertical column series to a Combo chart. */
CP_API CpStatus CP_CALL CpChartComboAddColumnSeries(CpChartHandle chart,
                                                    const CpCategoricalSeriesSpec *spec,
                                                    size_t *out_series_idx);

/** @brief Appends a primary- or secondary-axis line/area series to a Combo chart. */
CP_API CpStatus CP_CALL CpChartComboAddLineSeries(CpChartHandle chart,
                                                  const CpComboLineSeriesSpec *spec,
                                                  size_t *out_series_idx);

/* ========================================================================= */
/* 6. Chart Family F: Financial Candlestick & OHLC (`CP_CHART_CANDLESTICK`)  */
/* ========================================================================= */

/**
 * @brief Visual representation style for financial OHLC price bars.
 */
typedef enum CpCandleStyle {
    CP_CANDLE_STYLE_CANDLESTICK = 0, /**< Rectangular Open-Close body with High-Low wick. */
    CP_CANDLE_STYLE_OHLC_BAR = 1, /**< Vertical High-Low stem with left Open / right Close ticks. */
    CP_CANDLE_STYLE_MAX_ENUM = 0x7FFFFFFF
} CpCandleStyle;

/**
 * @brief Visual and proportion options for @ref CP_CHART_CANDLESTICK.
 */
typedef struct CpCandlestickOptions {
    CpCandleStyle m_style;                /**< Candlestick or classic OHLC tick bar mode. */
    double m_body_width_ratio;            /**< Fraction of slot width occupied `[0.15, 0.90]`. */
    double m_wick_width_px;               /**< Stroke width of High-Low wick in pixels. */
    bool m_hollow_bullish;                /**< Renders bullish bodies hollow in 2D mode. */
    bool m_show_category_labels;          /**< Renders decimated session labels along X-axis. */
    bool m_has_bullish_override;          /**< Uses `m_bullish_color_override` when `true`. */
    CpColorRgba m_bullish_color_override; /**< Custom bullish candle color. */
    bool m_has_bearish_override;          /**< Uses `m_bearish_color_override` when `true`. */
    CpColorRgba m_bearish_color_override; /**< Custom bearish candle color. */
} CpCandlestickOptions;

/** @brief Creates a new 2D/3D Financial Candlestick & OHLC chart. */
CP_API CpStatus CP_CALL CpChartCandlestickCreate(const CpChartConfig *config,
                                                 const CpCandlestickOptions *options,
                                                 CpChartHandle *out_chart);

/** @brief Updates visual style and color overrides on a Candlestick chart. */
CP_API CpStatus CP_CALL CpChartCandlestickSetOptions(CpChartHandle chart,
                                                     const CpCandlestickOptions *options);

/** @brief Replaces the entire OHLC candle series after validating all price invariants. */
CP_API CpStatus CP_CALL CpChartCandlestickSetSamples(CpChartHandle chart,
                                                     const CpOhlcSample *samples,
                                                     size_t sample_count);

/** @brief Appends a single validated OHLC bar (for live period roll-over). */
CP_API CpStatus CP_CALL CpChartCandlestickAppendSample(CpChartHandle chart,
                                                       const CpOhlcSample *sample);

/** @brief Updates the latest OHLC candle in-place (for intra-period live ticks). */
CP_API CpStatus CP_CALL CpChartCandlestickUpdateLastSample(CpChartHandle chart,
                                                           const CpOhlcSample *sample);

/* ========================================================================= */
/* 7. Chart Family G: Pie & Annular Doughnut (`CP_CHART_PIE`)                */
/* ========================================================================= */

/**
 * @brief Single radial wedge descriptor for @ref CP_CHART_PIE.
 */
typedef struct CpPieSliceSpec {
    const char *m_label;        /**< Slice category label (may be NULL). */
    double m_value;             /**< Non-negative slice magnitude (`>= 0.0`). */
    bool m_has_custom_color;    /**< Uses `m_custom_color` when `true`. */
    CpColorRgba m_custom_color; /**< Custom slice RGBA color. */
    bool m_exploded;            /**< Radially offsets slice outward when `true`. */
    bool m_visible;             /**< Initial visibility state. */
} CpPieSliceSpec;

/**
 * @brief Geometry and callout label options for @ref CP_CHART_PIE.
 */
typedef struct CpPieChartOptions {
    double m_inner_radius_ratio; /**< `0.0` = solid Pie; `(0.0, 0.85]` = Annular Doughnut. */
    double m_start_angle_deg;    /**< Starting angle in degrees (`-90.0` = 12 o'clock). */
    double m_explode_offset_px;  /**< Radial offset in pixels for exploded slices. */
    double m_extrude_depth_px;   /**< Vertical cylinder extrusion depth in 3D mode. */
    bool m_show_slice_labels;    /**< Renders category callout labels around perimeter. */
    bool m_show_percentages;     /**< Appends computed percentage share to slice labels. */
} CpPieChartOptions;

/** @brief Creates a new 2D/3D Radial Pie or Annular Doughnut chart. */
CP_API CpStatus CP_CALL CpChartPieCreate(const CpChartConfig *config,
                                         const CpPieChartOptions *options,
                                         CpChartHandle *out_chart);

/** @brief Updates inner radius ratio, start angle, explosion, and label options. */
CP_API CpStatus CP_CALL CpChartPieSetOptions(CpChartHandle chart, const CpPieChartOptions *options);

/** @brief Appends a single slice to a Pie or Doughnut chart. */
CP_API CpStatus CP_CALL CpChartPieAddSlice(CpChartHandle chart,
                                           const CpPieSliceSpec *slice,
                                           size_t *out_slice_idx);

/** @brief Replaces all slices at once on a Pie or Doughnut chart. */
CP_API CpStatus CP_CALL CpChartPieSetSlices(CpChartHandle chart,
                                            const CpPieSliceSpec *slices,
                                            size_t slice_count);

/** @brief Toggles slice visibility and automatically recomputes share percentages. */
CP_API CpStatus CP_CALL CpChartPieSetSliceVisible(CpChartHandle chart,
                                                  size_t slice_idx,
                                                  bool visible);

/* ========================================================================= */
/* 8. Chart Family H: Matrix Heatmap (`CP_CHART_HEATMAP`)                    */
/* ========================================================================= */

/**
 * @brief Built-in perceptually uniform and diverging scientific color ramps.
 */
typedef enum CpHeatmapPalette {
    CP_HEATMAP_VIRIDIS = 0, /**< Dark-purple -> teal -> bright-yellow ramp. */
    CP_HEATMAP_PLASMA = 1,  /**< Indigo -> magenta -> warm-yellow ramp. */
    CP_HEATMAP_THERMAL = 2, /**< Obsidian -> crimson -> gold -> white black-body ramp. */
    CP_HEATMAP_DIVERGING_COOL_WARM = 3, /**< Symmetric blue -> neutral -> red diverging ramp. */
    CP_HEATMAP_MAX_ENUM = 0x7FFFFFFF
} CpHeatmapPalette;

/**
 * @brief Color-ramp clamping, cell spacing, and annotation options for @ref CP_CHART_HEATMAP.
 */
typedef struct CpHeatmapOptions {
    CpHeatmapPalette m_palette; /**< Active color interpolation ramp. */
    bool m_has_min_clamp;       /**< Clamps lower color scale to `m_min_value` when `true`. */
    double m_min_value;         /**< Fixed lower scale clamp value. */
    bool m_has_max_clamp;       /**< Clamps upper color scale to `m_max_value` when `true`. */
    double m_max_value;         /**< Fixed upper scale clamp value. */
    double m_cell_gap_px;       /**< Pixel gap between adjacent matrix tiles. */
    bool m_show_axis_labels;    /**< Renders row and column labels along axes. */
    bool m_show_cell_values;    /**< Renders formatted numeric values inside matrix cells. */
    uint8_t m_value_precision;  /**< Decimal digits when `m_show_cell_values` is `true`. */
} CpHeatmapOptions;

/** @brief Creates a new 2D Matrix Heatmap & 3D Extruded Prism Surface chart. */
CP_API CpStatus CP_CALL CpChartHeatmapCreate(const CpChartConfig *config,
                                             const CpHeatmapOptions *options,
                                             CpChartHandle *out_chart);

/** @brief Updates palette, scale clamping, spacing, and label options on a Heatmap. */
CP_API CpStatus CP_CALL CpChartHeatmapSetOptions(CpChartHandle chart,
                                                 const CpHeatmapOptions *options);

/**
 * @brief Replaces matrix dimensions and row-major scalar values (`rows * cols`).
 */
CP_API CpStatus CP_CALL CpChartHeatmapSetMatrix(CpChartHandle chart,
                                                size_t rows,
                                                size_t cols,
                                                const double *row_major_values,
                                                size_t value_count);

/** @brief Updates a single matrix cell in-place without reallocating storage. */
CP_API CpStatus CP_CALL CpChartHeatmapSetCellValue(CpChartHandle chart,
                                                   size_t row,
                                                   size_t col,
                                                   double value);

/** @brief Sets X-axis column category labels from left to right. */
CP_API CpStatus CP_CALL CpChartHeatmapSetColumnLabels(CpChartHandle chart,
                                                      const char *const *labels,
                                                      size_t label_count);

/** @brief Sets Y-axis row category labels from top to bottom. */
CP_API CpStatus CP_CALL CpChartHeatmapSetRowLabels(CpChartHandle chart,
                                                   const char *const *labels,
                                                   size_t label_count);

/** @brief Evaluates a scientific color ramp at normalized intensity `t` in `[0.0, 1.0]`. */
CP_API CpColorRgba CP_CALL CpHeatmapSamplePalette(CpHeatmapPalette palette, double normalized_t);

/* ========================================================================= */
/* 9. Chart Family I: Statistical Histogram (`CP_CHART_HISTOGRAM`)           */
/* ========================================================================= */

/**
 * @brief Statistical bin-width partitioning rule for continuous distributions.
 */
typedef enum CpHistogramBinRule {
    CP_HIST_BIN_STURGES = 0,           /**< Logarithmic rule: `k = ceil(log2(N)) + 1`. */
    CP_HIST_BIN_SCOTT = 1,             /**< Normal reference rule: `h = 3.49 * sigma * N^(-1/3)`. */
    CP_HIST_BIN_FREEDMAN_DIACONIS = 2, /**< Outlier-resistant IQR rule: `h = 2 * IQR * N^(-1/3)`. */
    CP_HIST_BIN_FIXED_COUNT = 3,       /**< Exact bin count specified by `m_fixed_bin_count`. */
    CP_HIST_BIN_MAX_ENUM = 0x7FFFFFFF
} CpHistogramBinRule;

/**
 * @brief Vertical axis scaling mode for histogram bin magnitudes.
 */
typedef enum CpHistogramNormalization {
    CP_HIST_NORM_COUNT = 0,       /**< Raw observation count per bin. */
    CP_HIST_NORM_PROBABILITY = 1, /**< Relative frequency per bin (`count / N`). */
    CP_HIST_NORM_DENSITY = 2,     /**< Probability density (`count / (N * bin_width)`). */
    CP_HIST_NORM_MAX_ENUM = 0x7FFFFFFF
} CpHistogramNormalization;

/**
 * @brief Computed interval edges and frequency metrics for a single histogram bin.
 */
typedef struct CpHistogramBin {
    double m_lower;            /**< Inclusive lower interval edge. */
    double m_upper;            /**< Exclusive upper interval edge (inclusive on final bin). */
    size_t m_count;            /**< Raw observation count inside this bin. */
    double m_normalized_value; /**< Plotted vertical magnitude under active normalization. */
} CpHistogramBin;

/**
 * @brief Binning, normalization, and styling options for @ref CP_CHART_HISTOGRAM.
 */
typedef struct CpHistogramOptions {
    const char *m_series_name;                /**< Legend label (may be NULL). */
    CpHistogramBinRule m_bin_rule;            /**< Bin partitioning rule. */
    CpHistogramNormalization m_normalization; /**< Y-axis count/probability/density mode. */
    size_t m_fixed_bin_count;                 /**< Bin count when `m_bin_rule == FIXED_COUNT`. */
    size_t m_max_bin_count;                   /**< Upper safety cap on automatic bin count. */
    double m_bin_gap_px;                      /**< Pixel gap between adjacent histogram bars. */
    bool m_has_custom_color;                  /**< Uses `m_custom_color` when `true`. */
    CpColorRgba m_custom_color;               /**< Custom histogram bar RGBA color. */
    bool m_show_bin_labels;                   /**< Draws frequency/density labels above bars. */
} CpHistogramOptions;

/** @brief Creates a new 2D/3D Statistical Histogram chart. */
CP_API CpStatus CP_CALL CpChartHistogramCreate(const CpChartConfig *config,
                                               const CpHistogramOptions *options,
                                               CpChartHandle *out_chart);

/** @brief Updates binning rule, normalization mode, and visual styling, recomputing bins. */
CP_API CpStatus CP_CALL CpChartHistogramSetOptions(CpChartHandle chart,
                                                   const CpHistogramOptions *options);

/** @brief Replaces raw numeric observations and recomputes histogram bins. */
CP_API CpStatus CP_CALL CpChartHistogramSetSamples(CpChartHandle chart,
                                                   const double *samples,
                                                   size_t sample_count);

/** @brief Appends a single finite observation and updates histogram bins. */
CP_API CpStatus CP_CALL CpChartHistogramAppendSample(CpChartHandle chart, double sample);

/** @brief Appends a batch of finite observations and recomputes histogram bins once. */
CP_API CpStatus CP_CALL CpChartHistogramAppendSamples(CpChartHandle chart,
                                                      const double *samples,
                                                      size_t sample_count);

/**
 * @brief Copies computed @ref CpHistogramBin intervals into a caller-supplied array.
 *
 * @param[in]  chart     Histogram chart handle.
 * @param[out] out_bins  Caller-supplied buffer (may be `NULL` to query bin count).
 * @param[in]  bin_cap   Capacity of @p out_bins in elements.
 * @param[out] out_count Receives total number of computed bins.
 */
CP_API CpStatus CP_CALL CpChartHistogramGetBins(CpChartHandle chart,
                                                CpHistogramBin *out_bins,
                                                size_t bin_cap,
                                                size_t *out_count);

/* ========================================================================= */
/* 10. Shared Data Reset Helper                                              */
/* ========================================================================= */

/**
 * @brief Clears all series, samples, slices, or matrix cells on any chart handle.
 */
CP_API CpStatus CP_CALL CpChartClearData(CpChartHandle chart);

CP_EXTERN_C_END

#endif /* CHARTPLUS_FFI_CP_CHARTS_H */
