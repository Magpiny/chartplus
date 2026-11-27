// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ffi/cp_export.h
// Purpose:     Platform symbol visibility, calling conventions, and C++ guards
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#ifndef CHARTPLUS_FFI_CP_EXPORT_H
#define CHARTPLUS_FFI_CP_EXPORT_H

// SPDX-License-Identifier: Apache-2.0

/**
 * @file cp_export.h
 * @brief Cross-platform symbol export/import macros, calling conventions, and
 *        C/C++ linkage wrappers for the Chartplus flat C ABI.
 *
 * @details
 * Isolates all compiler- and platform-specific symbol decoration logic
 * (Windows DLL import/export, ELF/Mach-O default visibility under
 * `-fvisibility=hidden`, and Emscripten WebAssembly export retention) into a
 * single header so downstream FFI parsers (`bindgen`, `cgo`, `cffi`, `JNA`)
 * encounter clean, standard C11 declarations.
 *
 * @par Build Configuration Macros
 * - `CHARTPLUS_FFI_STATIC`: Define when linking `chartplus_ffi` as a static
 *   archive so `CP_API` expands to empty linkage decoration.
 * - `CHARTPLUS_FFI_EXPORTS`: Defined automatically by CMake while building
 *   the `chartplus_ffi` shared library target.
 */

#ifdef __cplusplus
#define CP_EXTERN_C_BEGIN extern "C" {
#define CP_EXTERN_C_END }
#else
#define CP_EXTERN_C_BEGIN
#define CP_EXTERN_C_END
#endif

#ifdef CHARTPLUS_FFI_STATIC
#define CP_API
#define CP_CALL
#else
#ifdef _WIN32
#define CP_CALL __cdecl
#ifdef CHARTPLUS_FFI_EXPORTS
#define CP_API __declspec(dllexport)
#else
#define CP_API __declspec(dllimport)
#endif
#else
#define CP_CALL
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define CP_API EMSCRIPTEN_KEEPALIVE __attribute__((visibility("default")))
#else
#define CP_API __attribute__((visibility("default")))
#endif
#endif
#endif

/**
 * @brief Declares an opaque, type-safe pointer handle across the C ABI.
 *
 * @details
 * Each handle wraps a distinct incomplete `struct` tag so C and C++ compilers
 * enforce strict type checking (preventing a `CpFrameListHandle` from being
 * accidentally passed where a `CpChartHandle` is expected).
 */
#define CP_DEFINE_HANDLE(name) typedef struct name##_T *name

#endif /* CHARTPLUS_FFI_CP_EXPORT_H */
