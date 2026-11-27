// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ffi/cp_telemetry.h
// Purpose:     Lock-free SPSC telemetry queue & thread-safe ring buffer C ABI
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#ifndef CHARTPLUS_FFI_CP_TELEMETRY_H
#define CHARTPLUS_FFI_CP_TELEMETRY_H

// SPDX-License-Identifier: Apache-2.0

/**
 * @file cp_telemetry.h
 * @brief High-frequency real-time telemetry ingestion primitives exposed over
 *        the C ABI: wait-free SPSC queues and fixed-capacity ring buffers.
 *
 * @details
 * Enables background acquisition threads in Rust, Python, Go, or Kotlin to
 * stream 1,000 Hz+ sensor samples or financial market ticks into Chartplus
 * without heap allocations or lock contention on the hot path.
 */

#include "chartplus/ffi/cp_export.h"
#include "chartplus/ffi/cp_status.h"
#include "chartplus/ffi/cp_types.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

CP_EXTERN_C_BEGIN

/**
 * @brief Opaque handle to a wait-free Single-Producer Single-Consumer queue
 *        (`chartplus::ds::SpscTelemetryQueue`).
 */
CP_DEFINE_HANDLE(CpSpscQueueHandle);

/**
 * @brief Opaque handle to a mutex-guarded fixed-capacity circular buffer
 *        (`chartplus::ds::RingBuffer<chartplus::ds::DataPoint2D>`).
 */
CP_DEFINE_HANDLE(CpRingBufferHandle);

/**
 * @brief Overflow handling policy for bounded @ref CpRingBufferHandle instances.
 */
typedef enum CpOverflowPolicy {
    /** Evicts the oldest sample so real-time producers never stall. */
    CP_OVERFLOW_OVERWRITE_OLDEST = 0,

    /** Rejects incoming samples with @ref CP_STATUS_BUFFER_FULL when full. */
    CP_OVERFLOW_REJECT_NEW = 1,

    /** Forces 32-bit enum width across all target ABIs. */
    CP_OVERFLOW_MAX_ENUM = 0x7FFFFFFF
} CpOverflowPolicy;

/* ========================================================================= */
/* Wait-Free Single-Producer Single-Consumer (SPSC) Telemetry Queue          */
/* ========================================================================= */

/**
 * @brief Allocates a wait-free SPSC telemetry queue with fixed sample capacity.
 *
 * @param[in]  capacity  Maximum number of @ref CpDataPoint2D samples in flight (`> 0`).
 * @param[out] out_queue Receives the newly created queue handle on success.
 * @return @ref CP_STATUS_OK on success, or an error status on invalid capacity/OOM.
 *
 * @par Ownership & Lifetime
 * Caller owns `*out_queue` and must release it with @ref CpSpscQueueDestroy.
 * @par Thread Safety
 * Safe to call concurrently from any thread.
 */
CP_API CpStatus CP_CALL CpSpscQueueCreate(size_t capacity, CpSpscQueueHandle *out_queue);

/**
 * @brief Destroys an SPSC queue and frees its pre-allocated ring storage.
 *
 * @param[in] queue Handle to destroy (no-op if `NULL`).
 *
 * @warning Must only be called after both producer and consumer threads have
 *          stopped accessing @p queue.
 */
CP_API void CP_CALL CpSpscQueueDestroy(CpSpscQueueHandle queue);

/**
 * @brief Enqueues a single validated telemetry sample (Producer thread only).
 *
 * @param[in] queue Target SPSC queue handle.
 * @param[in] point Sample to enqueue (rejected if `m_x` or `m_y` is NaN/Inf).
 * @retval CP_STATUS_OK               Sample enqueued without heap allocation.
 * @retval CP_STATUS_NULL_POINTER     @p queue was `NULL`.
 * @retval CP_STATUS_NON_FINITE_DATA  @p point contained NaN or Infinity.
 * @retval CP_STATUS_BUFFER_FULL      Queue had no available write slots.
 *
 * @par Thread Safety
 * Wait-free for a single dedicated producer thread concurrent with a single
 * consumer thread calling @ref CpSpscQueueTryPop or @ref CpSpscQueueDrainTo.
 * @par Complexity
 * O(1), zero heap allocations.
 */
CP_API CpStatus CP_CALL CpSpscQueueTryPush(CpSpscQueueHandle queue, CpDataPoint2D point);

/**
 * @brief Dequeues a single telemetry sample (Consumer thread only).
 *
 * @param[in]  queue     Target SPSC queue handle.
 * @param[out] out_point Receives the oldest queued sample on success.
 * @retval CP_STATUS_OK           Sample popped into `*out_point`.
 * @retval CP_STATUS_NULL_POINTER @p queue or @p out_point was `NULL`.
 * @retval CP_STATUS_BUFFER_EMPTY Queue contained zero readable samples.
 *
 * @par Complexity
 * O(1), zero heap allocations.
 */
CP_API CpStatus CP_CALL CpSpscQueueTryPop(CpSpscQueueHandle queue, CpDataPoint2D *out_point);

/**
 * @brief Bulk-drains up to @p max_count samples into a caller-owned array
 *        (Consumer thread only).
 *
 * @param[in]  queue       Target SPSC queue handle.
 * @param[out] out_buffer  Pre-allocated destination array of length >= @p max_count.
 * @param[in]  max_count   Maximum number of elements to drain.
 * @param[out] out_drained Receives the actual number of elements written.
 * @return @ref CP_STATUS_OK on success, or @ref CP_STATUS_NULL_POINTER.
 *
 * @par Complexity
 * O(K) where K is `*out_drained`, zero heap allocations.
 */
CP_API CpStatus CP_CALL CpSpscQueueDrainTo(CpSpscQueueHandle queue,
                                           CpDataPoint2D *out_buffer,
                                           size_t max_count,
                                           size_t *out_drained);

/**
 * @brief Returns the approximate number of samples ready to be read.
 *
 * @param[in] queue Target SPSC queue handle (returns `0` if `NULL`).
 * @return Approximate readable sample count.
 */
CP_API size_t CP_CALL CpSpscQueueReadAvailable(CpSpscQueueHandle queue);

/**
 * @brief Returns the approximate number of free write slots remaining.
 *
 * @param[in] queue Target SPSC queue handle (returns `0` if `NULL`).
 * @return Approximate writable sample count.
 */
CP_API size_t CP_CALL CpSpscQueueWriteAvailable(CpSpscQueueHandle queue);

/**
 * @brief Resets read/write cursors to empty without freeing backing storage.
 *
 * @param[in] queue Target SPSC queue handle (no-op if `NULL`).
 *
 * @warning NOT thread-safe. Call only while producer and consumer are idle.
 */
CP_API void CP_CALL CpSpscQueueReset(CpSpscQueueHandle queue);

/* ========================================================================= */
/* Thread-Safe Fixed-Capacity Ring Buffer                                    */
/* ========================================================================= */

/**
 * @brief Allocates a thread-safe fixed-capacity circular buffer of @ref CpDataPoint2D.
 *
 * @param[in]  capacity   Maximum retained sample count (`> 0`).
 * @param[in]  policy     Behavior when pushing into a full buffer.
 * @param[out] out_buffer Receives the newly created ring buffer handle.
 * @return @ref CP_STATUS_OK on success, or error status on invalid arguments/OOM.
 *
 * @par Ownership & Lifetime
 * Caller owns `*out_buffer` and must release it with @ref CpRingBufferDestroy.
 */
CP_API CpStatus CP_CALL CpRingBufferCreate(size_t capacity,
                                           CpOverflowPolicy policy,
                                           CpRingBufferHandle *out_buffer);

/**
 * @brief Destroys a ring buffer and releases its backing memory.
 *
 * @param[in] buffer Handle to destroy (no-op if `NULL`).
 */
CP_API void CP_CALL CpRingBufferDestroy(CpRingBufferHandle buffer);

/**
 * @brief Pushes a validated sample into the ring buffer.
 *
 * @param[in] buffer Target ring buffer handle.
 * @param[in] point  Sample to insert (rejected if non-finite).
 * @return @ref CP_STATUS_OK on success, or @ref CP_STATUS_BUFFER_FULL / error status.
 *
 * @par Thread Safety
 * Fully thread-safe across multiple concurrent producers and consumers.
 */
CP_API CpStatus CP_CALL CpRingBufferTryPush(CpRingBufferHandle buffer, CpDataPoint2D point);

/**
 * @brief Copies all active samples in chronological order (oldest to newest)
 *        into a caller-supplied destination buffer without heap allocation.
 *
 * @param[in]  buffer      Target ring buffer handle.
 * @param[out] out_dest    Caller-owned destination array.
 * @param[in]  dest_cap    Capacity of @p out_dest in elements.
 * @param[out] out_written Receives the number of samples copied.
 * @retval CP_STATUS_OK               Snapshot copied into @p out_dest.
 * @retval CP_STATUS_BUFFER_TOO_SMALL @p dest_cap was smaller than `CpRingBufferSize(buffer)`.
 */
CP_API CpStatus CP_CALL CpRingBufferCopySnapshotTo(CpRingBufferHandle buffer,
                                                   CpDataPoint2D *out_dest,
                                                   size_t dest_cap,
                                                   size_t *out_written);

/**
 * @brief Returns the active number of samples currently stored in the ring buffer.
 */
CP_API size_t CP_CALL CpRingBufferSize(CpRingBufferHandle buffer);

/**
 * @brief Returns the fixed maximum capacity of the ring buffer.
 */
CP_API size_t CP_CALL CpRingBufferCapacity(CpRingBufferHandle buffer);

/**
 * @brief Clears all logical elements in the ring buffer without freeing storage.
 */
CP_API void CP_CALL CpRingBufferClear(CpRingBufferHandle buffer);

CP_EXTERN_C_END

#endif /* CHARTPLUS_FFI_CP_TELEMETRY_H */
