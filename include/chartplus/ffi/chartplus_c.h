// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ffi/chartplus_c.h
// Purpose:     Chartplus flat C ABI
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#ifndef CHARTPLUS_FFI_CHARTPLUS_C_H
#define CHARTPLUS_FFI_CHARTPLUS_C_H

// SPDX-License-Identifier: Apache-2.0

/**
 * @file chartplus_c.h
 * @brief Primary umbrella header for the Chartplus flat C11 Application Binary
 *        Interface (`chartplus_ffi`).
 *
 * @details
 * Including `<chartplus/ffi/chartplus_c.h>` pulls in the entire public C ABI
 * in deterministic dependency order, making it the single entry point for:
 * - **Rust:** `bindgen::Builder::default().header("chartplus/ffi/chartplus_c.h")`
 * - **Python:** `cffi.FFI().cdef(...)` / `ctypes` bindings with zero-copy NumPy buffers
 * - **Go:** `#include <chartplus/ffi/chartplus_c.h>` inside `import "C"` (`cgo`)
 * - **Kotlin / Android NDK:** JNI or JNA bridges over `libchartplus.so`
 * - **WebAssembly (JS/TS):** Emscripten (`emcmake cmake`) exports to HTML5 `<canvas>` / WebGL
 *
 * @par Included Single-Responsibility Sub-Headers
 * - @ref cp_export.h — Platform visibility macros (`CP_API`), calling conventions (`CP_CALL`), and
 * opaque handle declarations
 * - @ref cp_status.h — @ref CpStatus error codes, @ref CpAbiVersion runtime checks, and
 * thread-local error messages
 * - @ref cp_types.h — POD geometry, RGBA colors, viewports, @ref CpDataPoint2D, and @ref
 * CpOhlcSample
 * - @ref cp_telemetry.h — Wait-free @ref CpSpscQueueHandle and thread-safe @ref CpRingBufferHandle
 * - @ref cp_render.h — Reusable @ref CpFrameListHandle and zero-copy @ref CpDrawCommand / vertex /
 * text arenas
 * - @ref cp_config.h — @ref CpChartConfig, Material 3 themes, 2D/3D projection, axis scaling, and
 * hover overlays
 * - @ref cp_charts.h — Polymorphic @ref CpChartHandle operations, LTTB/Min-Max decimation, and all
 * 10 chart families
 *
 * @par Minimal End-to-End C11 Example
 * @code{.c}
 * #include <chartplus/ffi/chartplus_c.h>
 * #include <stdio.h>
 *
 * int main(void) {
 *     CpChartConfig cfg = CpDefaultChartConfig();
 *     cfg.m_title = "ECG Lead II";
 *     cfg.m_theme_preset = CP_THEME_MIDNIGHT_PRO;
 *
 *     CpChartHandle chart = NULL;
 *     if (CpChartLineCreate(&cfg, &chart) != CP_STATUS_OK) {
 *         fprintf(stderr, "Create failed: %s\n", CpGetLastErrorMessage());
 *         return 1;
 *     }
 *
 *     const CpDataPoint2D samples[3] = {
 *         {0.0, 0.12},
 *         {1.0, 0.95},
 *         {2.0, -0.24},
 *     };
 *     CpLineSeriesSpec spec = {0};
 *     spec.m_name = "mV";
 *     spec.m_mode = CP_LINE_MODE_LINE_ONLY;
 *     spec.m_visible = true;
 *
 *     size_t series_idx = 0;
 *     CpChartLineAddSeries(chart, &spec, samples, 3, &series_idx);
 *
 *     CpViewport vp = CpMakeViewport(1280.0, 720.0);
 *     CpFrameListHandle frame = NULL;
 *     CpFrameListCreate(vp, &frame);
 *
 *     if (CpChartBuildFrame(chart, vp, frame) == CP_STATUS_OK) {
 *         const CpDrawCommand *cmds = NULL;
 *         size_t cmd_count = 0;
 *         CpFrameListGetCommands(frame, &cmds, &cmd_count);
 *         printf("Generated %zu zero-copy draw commands.\n", cmd_count);
 *     }
 *
 *     CpFrameListDestroy(frame);
 *     CpChartDestroy(chart);
 *     return 0;
 * }
 * @endcode
 */

#include "chartplus/ffi/cp_charts.h"
#include "chartplus/ffi/cp_charts_ext.h"
#include "chartplus/ffi/cp_config.h"
#include "chartplus/ffi/cp_export.h"
#include "chartplus/ffi/cp_exporter.h"
#include "chartplus/ffi/cp_render.h"
#include "chartplus/ffi/cp_status.h"
#include "chartplus/ffi/cp_telemetry.h"
#include "chartplus/ffi/cp_types.h"

#endif /* CHARTPLUS_FFI_CHARTPLUS_C_H */
