// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ffi/cp_types.h
// Purpose:     Plain-Old-Data (POD) geometry, color, and data-point primitives
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#ifndef CHARTPLUS_FFI_CP_TYPES_H
#define CHARTPLUS_FFI_CP_TYPES_H

// SPDX-License-Identifier: Apache-2.0

/**
 * @file cp_types.h
 * @brief Plain-Old-Data (POD) geometric primitives, RGBA colors, viewport
 *        descriptors, and validated sample structures shared across the C ABI.
 *
 * @details
 * Every structure in this file is standard-layout, trivially copyable, and
 * binary-compatible with its C++23 counterpart in `chartplus::ds` and
 * `chartplus::geometry`, allowing host bindings (Rust slices, NumPy arrays,
 * Go slices, Wasm typed arrays) to pass contiguous arrays with zero marshaling.
 */

#include "chartplus/ffi/cp_export.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

CP_EXTERN_C_BEGIN

/**
 * @brief 8-bit per channel RGBA color value in straight (non-premultiplied) alpha.
 */
typedef struct CpColorRgba {
    uint8_t m_red;   /**< Red channel [0, 255]. */
    uint8_t m_green; /**< Green channel [0, 255]. */
    uint8_t m_blue;  /**< Blue channel [0, 255]. */
    uint8_t m_alpha; /**< Alpha opacity channel (0 = transparent, 255 = opaque). */
} CpColorRgba;

/**
 * @brief 2D point in screen/pixel coordinates (origin at top-left, +Y downward).
 */
typedef struct CpScreenPoint {
    double m_x_coord; /**< Horizontal pixel coordinate. */
    double m_y_coord; /**< Vertical pixel coordinate. */
} CpScreenPoint;

/**
 * @brief Directed line segment connecting two screen-space pixel coordinates.
 */
typedef struct CpScreenSegment {
    CpScreenPoint m_start; /**< Starting pixel coordinate. */
    CpScreenPoint m_end;   /**< Ending pixel coordinate. */
} CpScreenSegment;

/**
 * @brief Axis-aligned bounding rectangle in screen pixel coordinates.
 */
typedef struct CpRectBounds {
    double m_left;   /**< Left edge X coordinate in pixels. */
    double m_top;    /**< Top edge Y coordinate in pixels. */
    double m_width;  /**< Horizontal extent in pixels (> 0.0). */
    double m_height; /**< Vertical extent in pixels (> 0.0). */
} CpRectBounds;

/**
 * @brief Pixel padding reserved around the inner plot area for axes and titles.
 */
typedef struct CpMargins {
    double m_left;   /**< Left margin in pixels (default: 56.0). */
    double m_right;  /**< Right padding in pixels (default: 20.0). */
    double m_top;    /**< Top margin in pixels (default: 24.0). */
    double m_bottom; /**< Bottom margin in pixels (default: 40.0). */
} CpMargins;

/**
 * @brief Outer surface dimensions and inner plot margins for rendering a chart frame.
 *
 * @par Invariants
 * - `m_total_width > 0.0` and `m_total_height > 0.0`.
 * - `m_total_width - (m_margins.m_left + m_margins.m_right) >= 1.0`.
 * - `m_total_height - (m_margins.m_top + m_margins.m_bottom) >= 1.0`.
 */
typedef struct CpViewport {
    double m_total_width;  /**< Outer rendering surface width in pixels. */
    double m_total_height; /**< Outer rendering surface height in pixels. */
    CpMargins m_margins;   /**< Axis and header margin insets. */
} CpViewport;

/**
 * @brief Validated 2D mathematical data-space domain `[m_min_x, m_max_x] x [m_min_y, m_max_y]`.
 */
typedef struct CpDataBounds {
    double m_min_x; /**< Minimum X domain value (must be `< m_max_x`). */
    double m_max_x; /**< Maximum X domain value. */
    double m_min_y; /**< Minimum Y domain value (must be `< m_max_y`). */
    double m_max_y; /**< Maximum Y domain value. */
} CpDataBounds;

/**
 * @brief Single double-precision 2D coordinate or time-series telemetry sample.
 *
 * @details
 * Uses IEEE-754 `double` precision so high-resolution Unix/nanosecond
 * timestamps (e.g., 1,000 Hz+ ECG telemetry or financial tick streams) never
 * experience single-precision mantissa quantization.
 */
typedef struct CpDataPoint2D {
    double m_x; /**< Independent variable (timestamp, sample index, or X coordinate). */
    double m_y; /**< Dependent variable (sensor amplitude, price, or Y coordinate). */
} CpDataPoint2D;

/**
 * @brief Single financial Open-High-Low-Close price candle with optional label.
 *
 * @par Mathematical Invariants
 * All four prices must be finite (`!isnan && !isinf`) and satisfy:
 * `m_high >= max(m_open, m_close) >= min(m_open, m_close) >= m_low`.
 */
typedef struct CpOhlcSample {
    double m_open;       /**< Period opening price. */
    double m_high;       /**< Period highest traded price. */
    double m_low;        /**< Period lowest traded price. */
    double m_close;      /**< Period closing price. */
    const char *m_label; /**< Optional null-terminated UTF-8 X-axis label (may be NULL). */
} CpOhlcSample;

/**
 * @brief Returns default viewport margins (`left=56, right=20, top=24, bottom=40`).
 */
CP_API CpMargins CP_CALL CpDefaultMargins(void);

/**
 * @brief Constructs a @ref CpViewport initialized with @ref CpDefaultMargins.
 *
 * @param[in] total_width  Outer surface width in pixels.
 * @param[in] total_height Outer surface height in pixels.
 * @return Populated @ref CpViewport descriptor.
 */
CP_API CpViewport CP_CALL CpMakeViewport(double total_width, double total_height);

CP_EXTERN_C_END

#endif /* CHARTPLUS_FFI_CP_TYPES_H */
