// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ffi/cp_config.h
// Purpose:     Shared chart styling, theme, 2D/3D, axis, and live stream PODs
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#ifndef CHARTPLUS_FFI_CP_CONFIG_H
#define CHARTPLUS_FFI_CP_CONFIG_H

// SPDX-License-Identifier: Apache-2.0

/**
 * @file cp_config.h
 * @brief Shared chart configuration, Material 3 / publication theme presets,
 *        2D/3D oblique extrusion settings, axis tick options, live sliding-window
 *        parameters, and interactive hover crosshair descriptors.
 */

#include "chartplus/ffi/cp_export.h"
#include "chartplus/ffi/cp_types.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

CP_EXTERN_C_BEGIN

/**
 * @brief Built-in publication-grade visual color and typography themes.
 */
typedef enum CpThemePreset {
    /** Deep slate dark mode with luminous cyan, emerald, and amber accents. */
    CP_THEME_MIDNIGHT_PRO = 0,

    /** Crisp daylight medical/scientific theme with high print legibility. */
    CP_THEME_CLINICAL_LIGHT = 1,

    /** Cool muted dark-blue analytics theme with soft pastel accents. */
    CP_THEME_NORDIC_SLATE = 2,

    /** High-contrast obsidian telemetry theme with phosphor accents. */
    CP_THEME_TERMINAL_AMBER = 3,

    CP_THEME_MAX_ENUM = 0x7FFFFFFF
} CpThemePreset;

/**
 * @brief Dimensional rendering mode supported across all 10 Chartplus kernels.
 */
typedef enum CpRenderDimension {
    /** Crisp flat 2D vector projection. */
    CP_DIM_2D = 0,

    /** Shaded isometric/oblique 3D extrusion with lit top and shaded side faces. */
    CP_DIM_3D = 1,

    CP_DIM_MAX_ENUM = 0x7FFFFFFF
} CpRenderDimension;

/**
 * @brief Axis coordinate mapping transformation mode.
 */
typedef enum CpScaleType {
    /** Standard affine linear mapping. */
    CP_SCALE_LINEAR = 0,

    /** Base-10 logarithmic mapping (requires strictly positive domain `> 0.0`). */
    CP_SCALE_LOGARITHMIC = 1,

    CP_SCALE_MAX_ENUM = 0x7FFFFFFF
} CpScaleType;

/**
 * @brief Selects static full-dataset bounds vs. live sliding-window scaling.
 */
typedef enum CpChartScaleMode {
    /** Fits entire dataset floor and ceiling on both X and Y axes. */
    CP_SCALE_MODE_STATIC_FIT = 0,

    /** Tracks a trailing X-window paired with a non-contracting session Y envelope. */
    CP_SCALE_MODE_LIVE_SLIDING = 1,

    CP_SCALE_MODE_MAX_ENUM = 0x7FFFFFFF
} CpChartScaleMode;

/**
 * @brief Horizontal window framing strategy during @ref CP_SCALE_MODE_LIVE_SLIDING.
 */
typedef enum CpLiveWindowMode {
    /** Trailing fixed duration in X-units: `[latest_x - m_window_duration, latest_x]`. */
    CP_LIVE_WINDOW_SLIDING_DURATION = 0,

    /** Trailing N most recent samples across visible series. */
    CP_LIVE_WINDOW_SLIDING_SAMPLE_COUNT = 1,

    /** Stationary oscilloscope/ICU-style page sweep advancing in discrete steps. */
    CP_LIVE_WINDOW_PAGED_SWEEP = 2,

    CP_LIVE_WINDOW_MAX_ENUM = 0x7FFFFFFF
} CpLiveWindowMode;

/**
 * @brief Parameters governing 3D oblique extrusion depth and face lighting contrast.
 */
typedef struct CpExtrusion3DConfig {
    CpRenderDimension m_dimension; /**< 2D flat or 3D extruded projection mode. */
    double m_depth_pixels;         /**< Extrusion depth along oblique Z-axis in pixels. */
    double m_angle_deg;            /**< Oblique extrusion angle in degrees (default: 32.0). */
    double m_top_light_factor;     /**< Brightness multiplier for top faces (default: 1.18). */
    double m_side_shade_factor;    /**< Brightness multiplier for right faces (default: 0.72). */
} CpExtrusion3DConfig;

/**
 * @brief Automatic axis tick density and domain rounding configuration.
 */
typedef struct CpAxisScaleConfig {
    CpScaleType m_scale_type;    /**< Linear or base-10 logarithmic axis mapping. */
    size_t m_target_tick_count;  /**< Desired major tick count (default: 6). */
    bool m_snap_bounds_to_ticks; /**< Rounds domain bounds outward to nice tick intervals. */
    bool m_anchor_zero;          /**< Forces `0.0` to remain included in the axis domain. */
} CpAxisScaleConfig;

/**
 * @brief Live streaming sliding X-window and adaptive grid scaling parameters.
 */
typedef struct CpLiveStreamConfig {
    CpLiveWindowMode m_window_mode; /**< Duration, sample-count, or paged-sweep X window. */
    double m_window_duration; /**< Trailing X span when using `SLIDING_DURATION`/`PAGED_SWEEP`. */
    size_t m_window_sample_count; /**< Trailing sample count when using `SLIDING_SAMPLE_COUNT`. */
    double m_y_headroom_ratio;    /**< Fractional vertical padding above/below Y extremes. */
    bool m_include_zero_origin;   /**< Keeps `y = 0` visible inside the session envelope. */
    bool m_adaptive_grid_density; /**< Scales grid ticks and font sizes with stream density. */
    double m_min_label_font_pt;   /**< Minimum axis label font size floor in points. */
    double m_page_advance_ratio;  /**< Fraction of window to advance per page in `PAGED_SWEEP`
                                     (0..1]. */
} CpLiveStreamConfig;

/**
 * @brief Visual and structural configuration shared across all Chartplus chart types.
 *
 * @par String Ownership
 * All `const char *` title fields are borrowed synchronously during
 * @ref CpChartSetConfig (or chart creation) and may be `NULL` or empty.
 */
typedef struct CpChartConfig {
    const char *m_title;                  /**< Primary chart title (may be NULL). */
    const char *m_subtitle;               /**< Optional chart subtitle (may be NULL). */
    const char *m_x_axis_title;           /**< Horizontal X-axis title (may be NULL). */
    const char *m_y_axis_title;           /**< Primary left Y-axis title (may be NULL). */
    const char *m_secondary_y_axis_title; /**< Secondary right Y-axis title (may be NULL). */

    bool m_has_secondary_y_axis;  /**< Enables right-hand secondary Y-axis chrome. */
    bool m_show_grid;             /**< Renders major grid lines behind plot geometry. */
    bool m_show_legend;           /**< Renders responsive wrapped legend header bar. */
    bool m_highlight_zero_origin; /**< Emphasizes `y = 0` baseline when zero is in range. */

    CpChartScaleMode m_scale_mode;           /**< Static full-fit vs. live sliding window mode. */
    CpLiveStreamConfig m_live_stream_config; /**< Live sliding-window settings. */

    CpThemePreset m_theme_preset;                /**< Active built-in visual theme preset. */
    CpExtrusion3DConfig m_projection_3d;         /**< 2D/3D projection and lighting parameters. */
    CpAxisScaleConfig m_x_axis_config;           /**< Horizontal X-axis tick configuration. */
    CpAxisScaleConfig m_y_axis_config;           /**< Primary vertical Y-axis tick configuration. */
    CpAxisScaleConfig m_secondary_y_axis_config; /**< Secondary Y-axis tick configuration. */
} CpChartConfig;

/**
 * @brief Interactive hover crosshair and floating tooltip overlay descriptor.
 */
typedef struct CpHoverOverlay {
    bool m_active;              /**< Enables crosshair and tooltip rendering when `true`. */
    CpScreenPoint m_cursor_pos; /**< Active pointer position in screen pixels. */
    const char *m_readout_text; /**< Optional formatted UTF-8 tooltip readout (may be NULL). */
} CpHoverOverlay;

/**
 * @brief Resolved legend item metadata and screen-space hit-testing bounds.
 */
typedef struct CpLegendItemInfo {
    size_t m_series_idx;        /**< Zero-based series or slice index. */
    CpRectBounds m_swatch_rect; /**< Screen bounds of the colored legend swatch. */
    CpRectBounds m_hit_rect;    /**< Combined clickable bounding box for legend toggling. */
    CpColorRgba m_color;        /**< Active series/slice swatch color. */
    bool m_visible;             /**< Current visibility state of the series/slice. */
} CpLegendItemInfo;

/**
 * @brief Initializes a @ref CpChartConfig with production-ready defaults
 *        (`MIDNIGHT_PRO`, `DIM_2D`, `STATIC_FIT`, grid & legend enabled).
 */
CP_API CpChartConfig CP_CALL CpDefaultChartConfig(void);

CP_EXTERN_C_END

#endif /* CHARTPLUS_FFI_CP_CONFIG_H */
