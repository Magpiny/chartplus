// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ffi/cp_status.h
// Purpose:     C ABI status codes, semantic versioning, and error diagnostics
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#ifndef CHARTPLUS_FFI_CP_STATUS_H
#define CHARTPLUS_FFI_CP_STATUS_H

// SPDX-License-Identifier: Apache-2.0

/**
 * @file cp_status.h
 * @brief Unified status codes, ABI version descriptors, and thread-local
 *        diagnostic error retrieval for the Chartplus C ABI.
 *
 * @details
 * Because C++ exceptions cannot unwind safely across `extern "C"` boundaries
 * into Rust, Go, Python, or JVM runtimes, every Chartplus FFI entry point
 * acts as a strict exception firewall and returns a @ref CpStatus code.
 * Whenever a call returns a value other than @ref CP_STATUS_OK, detailed
 * context is recorded in thread-local storage and may be queried via
 * @ref CpGetLastErrorMessage.
 *
 * @par Thread Safety
 * Error messages are stored per-thread (`thread_local`). Concurrent calls on
 * separate threads never overwrite one another's diagnostic strings.
 */

#include "chartplus/ffi/cp_export.h"

#include <stddef.h>
#include <stdint.h>

CP_EXTERN_C_BEGIN

/**
 * @brief Compile-time C ABI version constants encoded in the public headers.
 *
 * @details
 * Host language bindings should compare these constants against the runtime
 * values returned by @ref CpGetAbiVersion during initialization to detect
 * header/binary mismatches early.
 */
enum {
    CP_ABI_VERSION_MAJOR = 0, /**< Major version (incremented on breaking ABI changes). */
    CP_ABI_VERSION_MINOR = 1, /**< Minor version (incremented on additive ABI features). */
    CP_ABI_VERSION_PATCH = 9  /**< Patch version (incremented on bug-fix releases). */
};

/**
 * @brief Semantic version descriptor returned at runtime by @ref CpGetAbiVersion.
 */
typedef struct CpAbiVersion {
    uint32_t m_major;      /**< Runtime library major version. */
    uint32_t m_minor;      /**< Runtime library minor version. */
    uint32_t m_patch;      /**< Runtime library patch version. */
    uint32_t m_struct_abi; /**< Monotonic binary layout revision counter. */
} CpAbiVersion;

/**
 * @brief Uniform status codes returned by all fallible Chartplus C ABI functions.
 *
 * @par ABI Guarantee
 * Enumerators use explicit values and a `0x7FFFFFFF` sentinel to guarantee a
 * 32-bit signed representation across all compilers and platforms, including
 * ARM64 Android NDK builds compiled with `-fshort-enums`.
 */
typedef enum CpStatus {
    /** Operation completed successfully. */
    CP_STATUS_OK = 0,

    /** A required pointer parameter was NULL or a handle was invalid. */
    CP_STATUS_NULL_POINTER = 1,

    /** A configuration parameter, dimension, or enum discriminator was out of range. */
    CP_STATUS_INVALID_ARGUMENT = 2,

    /** An index (series, slice, row, column, or command) exceeded valid bounds. */
    CP_STATUS_OUT_OF_RANGE = 3,

    /** External input contained NaN, +Inf, -Inf, or violated OHLC price invariants. */
    CP_STATUS_NON_FINITE_DATA = 4,

    /** Chart or dataset contained no visible series or samples to render. */
    CP_STATUS_EMPTY_DATA = 5,

    /** Viewport dimensions, margins, or logarithmic domain failed validation. */
    CP_STATUS_GEOMETRY_ERROR = 6,

    /** FrameList command construction or backend replay reported an error. */
    CP_STATUS_RENDER_ERROR = 7,

    /** Bounded ring buffer or lock-free SPSC queue has no remaining capacity. */
    CP_STATUS_BUFFER_FULL = 8,

    /** Bounded ring buffer or lock-free SPSC queue contains zero elements. */
    CP_STATUS_BUFFER_EMPTY = 9,

    /** Caller-supplied output buffer or span was smaller than required. */
    CP_STATUS_BUFFER_TOO_SMALL = 10,

    /** Requested operation is not supported by the target chart handle's concrete type. */
    CP_STATUS_UNSUPPORTED_OPERATION = 11,

    /** Host memory allocation failed (`std::bad_alloc` caught at ABI boundary). */
    CP_STATUS_OUT_OF_MEMORY = 12,

    /** Unexpected internal C++ exception caught and contained at the ABI boundary. */
    CP_STATUS_INTERNAL_ERROR = 13,

    /** Forces 32-bit enum width across all target ABIs. */
    CP_STATUS_MAX_ENUM = 0x7FFFFFFF
} CpStatus;

/**
 * @brief Queries the runtime binary version of the loaded `chartplus_ffi` library.
 *
 * @return Populated @ref CpAbiVersion structure.
 *
 * @par Thread Safety
 * Thread-safe and lock-free.
 * @par Complexity
 * O(1).
 */
CP_API CpAbiVersion CP_CALL CpGetAbiVersion(void);

/**
 * @brief Returns a human-readable UTF-8 description for a @ref CpStatus code.
 *
 * @param[in] status Status code to translate.
 * @return Static null-terminated UTF-8 string (never NULL).
 *
 * @par Ownership & Lifetime
 * Returned pointer refers to static read-only storage and must never be freed.
 * @par Thread Safety
 * Thread-safe and reentrant.
 */
CP_API const char *CP_CALL CpStatusToString(CpStatus status);

/**
 * @brief Retrieves the detailed diagnostic message from the last failed FFI call
 *        on the calling thread.
 *
 * @return Null-terminated UTF-8 diagnostic string, or `""` if no error has
 *         occurred since thread creation or the last @ref CpClearLastError call.
 *
 * @par Ownership & Lifetime
 * Returned pointer remains valid on the calling thread until the next Chartplus
 * FFI call on that same thread. Copy the string if long-term retention is needed.
 * @par Thread Safety
 * Thread-safe (backed by `thread_local` storage).
 */
CP_API const char *CP_CALL CpGetLastErrorMessage(void);

/**
 * @brief Clears the calling thread's stored diagnostic error message.
 *
 * @par Thread Safety
 * Thread-safe (operates solely on calling thread's `thread_local` state).
 */
CP_API void CP_CALL CpClearLastError(void);

CP_EXTERN_C_END

#endif /* CHARTPLUS_FFI_CP_STATUS_H */
