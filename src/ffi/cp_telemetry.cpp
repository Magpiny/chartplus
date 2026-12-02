// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ffi/cp_telemetry.cpp
// Purpose:     C ABI wrappers for wait-free SpscTelemetryQueue & RingBuffer
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ffi/cp_telemetry.h"

#include "ffi/ffi_bridge.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/ds/ring_buffer.hpp"
#include "chartplus/ds/spsc_queue.hpp"

#include <cstddef>
#include <expected>
#include <memory>
#include <span>
#include <stdexcept>
#include <type_traits>

static_assert(sizeof(CpDataPoint2D) == sizeof(chartplus::ds::DataPoint2D),
              "CpDataPoint2D and DataPoint2D must share identical byte size.");
static_assert(alignof(CpDataPoint2D) == alignof(chartplus::ds::DataPoint2D),
              "CpDataPoint2D and DataPoint2D must share identical alignment.");
static_assert(offsetof(CpDataPoint2D, m_x) == offsetof(chartplus::ds::DataPoint2D, m_x) &&
                  offsetof(CpDataPoint2D, m_y) == offsetof(chartplus::ds::DataPoint2D, m_y),
              "CpDataPoint2D and DataPoint2D field offsets must match.");
static_assert(
    std::is_standard_layout_v<chartplus::ds::DataPoint2D> &&
        std::is_trivially_copyable_v<chartplus::ds::DataPoint2D>,
    "DataPoint2D must be standard-layout and trivially copyable for zero-copy FFI spans.");

struct CpSpscQueueHandle_T {
    explicit CpSpscQueueHandle_T(std::size_t capacity) : m_queue(capacity) {}

    chartplus::ds::SpscTelemetryQueue m_queue;
};

struct CpRingBufferHandle_T {
    CpRingBufferHandle_T(std::size_t capacity, chartplus::ds::OverflowPolicy policy)
        : m_buffer(capacity, policy) {}

    chartplus::ds::RingBuffer<chartplus::ds::DataPoint2D> m_buffer;
};

namespace {

constexpr const char *NULL_HANDLE_MSG = "Telemetry handle must not be null.";
constexpr const char *NULL_OUT_MSG = "Output pointer must not be null.";
constexpr const char *ZERO_CAPACITY_MSG = "Capacity must be greater than zero.";
constexpr const char *INVALID_POLICY_MSG = "Invalid CpOverflowPolicy enumerator.";
constexpr const char *NON_FINITE_SAMPLE_MSG = "Telemetry sample contains NaN or Infinity.";
constexpr const char *QUEUE_FULL_MSG = "Queue full.";
constexpr const char *QUEUE_EMPTY_MSG = "Queue empty.";
constexpr const char *BUFFER_FULL_MSG = "Buffer full.";
constexpr const char *BUFFER_TOO_SMALL_MSG = "Dest too small.";

[[nodiscard]] auto parse_overflow_policy(CpOverflowPolicy policy) noexcept
    -> std::expected<chartplus::ds::OverflowPolicy, CpStatus> {
    switch (policy) {
        case CP_OVERFLOW_OVERWRITE_OLDEST:
            return chartplus::ds::OverflowPolicy::OVERWRITE_OLDEST;
        case CP_OVERFLOW_REJECT_NEW:
            return chartplus::ds::OverflowPolicy::REJECT_NEW;
        case CP_OVERFLOW_MAX_ENUM:
            break;
    }
    return std::unexpected(
        chartplus::ffi_internal::record_error(CP_STATUS_INVALID_ARGUMENT, INVALID_POLICY_MSG));
}

}  // namespace

extern "C" {

/* ========================================================================= */
/* Wait-Free Single-Producer Single-Consumer (SPSC) Telemetry Queue          */
/* ========================================================================= */

CpStatus CpSpscQueueCreate(size_t capacity, CpSpscQueueHandle *out_queue) {
    if (out_queue == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_OUT_MSG);
    }
    *out_queue = nullptr;

    if (capacity == 0U || capacity > chartplus::ffi_internal::MAX_FFI_ELEMENT_CAPACITY)
        [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_INVALID_ARGUMENT, ZERO_CAPACITY_MSG);
    }

    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        try {
            auto queue_ptr = std::make_unique<CpSpscQueueHandle_T>(capacity);
            *out_queue = queue_ptr.release();
            return CP_STATUS_OK;
        } catch (const std::invalid_argument &err) {
            return chartplus::ffi_internal::record_error(CP_STATUS_INVALID_ARGUMENT, err.what());
        }
    });
}

void CpSpscQueueDestroy(CpSpscQueueHandle queue) {
    delete queue;
}

CpStatus CpSpscQueueTryPush(CpSpscQueueHandle queue, CpDataPoint2D point) {
    if (queue == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_HANDLE_MSG);
    }

    const chartplus::ds::DataPoint2D SAMPLE{
        .m_x = point.m_x,
        .m_y = point.m_y,
    };
    const auto PUSH_RES = queue->m_queue.TryPush(SAMPLE);
    if (!PUSH_RES) [[unlikely]] {
        switch (PUSH_RES.error()) {
            case chartplus::ds::QueueError::INVALID_SAMPLE:
                return chartplus::ffi_internal::record_error(CP_STATUS_NON_FINITE_DATA,
                                                             NON_FINITE_SAMPLE_MSG);
            case chartplus::ds::QueueError::FULL:
                return chartplus::ffi_internal::record_error(CP_STATUS_BUFFER_FULL, QUEUE_FULL_MSG);
            case chartplus::ds::QueueError::EMPTY:
                return chartplus::ffi_internal::record_error(CP_STATUS_BUFFER_EMPTY,
                                                             QUEUE_EMPTY_MSG);
        }
    }
    return CP_STATUS_OK;
}

CpStatus CpSpscQueueTryPop(CpSpscQueueHandle queue, CpDataPoint2D *out_point) {
    if (queue == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_HANDLE_MSG);
    }
    if (out_point == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_OUT_MSG);
    }

    const auto POP_RES = queue->m_queue.TryPop();
    if (!POP_RES) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_BUFFER_EMPTY, QUEUE_EMPTY_MSG);
    }

    out_point->m_x = POP_RES->m_x;
    out_point->m_y = POP_RES->m_y;
    return CP_STATUS_OK;
}

CpStatus CpSpscQueueDrainTo(CpSpscQueueHandle queue,
                            CpDataPoint2D *out_buffer,
                            size_t max_count,
                            size_t *out_drained) {
    if (queue == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_HANDLE_MSG);
    }
    if (out_drained == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_OUT_MSG);
    }
    *out_drained = 0U;

    if (max_count == 0U) [[unlikely]] {
        return CP_STATUS_OK;
    }
    if (max_count > chartplus::ffi_internal::MAX_FFI_ELEMENT_CAPACITY) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_INVALID_ARGUMENT,
                                                     "max_count exceeds safety limit.");
    }
    if (out_buffer == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(
            CP_STATUS_NULL_POINTER, "Destination buffer must not be null when max_count > 0.");
    }

    const std::span<chartplus::ds::DataPoint2D> DEST_SPAN{
        reinterpret_cast<chartplus::ds::DataPoint2D *>(out_buffer),
        max_count,
    };
    const std::size_t DRAINED_COUNT = queue->m_queue.DrainTo(DEST_SPAN);
    *out_drained = DRAINED_COUNT;
    return CP_STATUS_OK;
}

size_t CpSpscQueueReadAvailable(CpSpscQueueHandle queue) {
    if (queue == nullptr) [[unlikely]] {
        return 0U;
    }
    return queue->m_queue.ReadAvailable();
}

size_t CpSpscQueueWriteAvailable(CpSpscQueueHandle queue) {
    if (queue == nullptr) [[unlikely]] {
        return 0U;
    }
    return queue->m_queue.WriteAvailable();
}

void CpSpscQueueReset(CpSpscQueueHandle queue) {
    if (queue != nullptr) {
        queue->m_queue.Reset();
    }
}

/* ========================================================================= */
/* Thread-Safe Fixed-Capacity Ring Buffer                                    */
/* ========================================================================= */

CpStatus CpRingBufferCreate(size_t capacity,
                            CpOverflowPolicy policy,
                            CpRingBufferHandle *out_buffer) {
    if (out_buffer == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_OUT_MSG);
    }
    *out_buffer = nullptr;

    if (capacity == 0U || capacity > chartplus::ffi_internal::MAX_FFI_ELEMENT_CAPACITY)
        [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_INVALID_ARGUMENT, ZERO_CAPACITY_MSG);
    }

    const auto POLICY_RES = parse_overflow_policy(policy);
    if (!POLICY_RES) [[unlikely]] {
        return POLICY_RES.error();
    }

    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        try {
            auto buffer_ptr = std::make_unique<CpRingBufferHandle_T>(capacity, *POLICY_RES);
            *out_buffer = buffer_ptr.release();
            return CP_STATUS_OK;
        } catch (const std::invalid_argument &err) {
            return chartplus::ffi_internal::record_error(CP_STATUS_INVALID_ARGUMENT, err.what());
        }
    });
}

void CpRingBufferDestroy(CpRingBufferHandle buffer) {
    delete buffer;
}

CpStatus CpRingBufferTryPush(CpRingBufferHandle buffer, CpDataPoint2D point) {
    if (buffer == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_HANDLE_MSG);
    }

    const auto POINT_RES = chartplus::ds::DataPoint2D::Create(point.m_x, point.m_y);
    if (!POINT_RES) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NON_FINITE_DATA,
                                                     NON_FINITE_SAMPLE_MSG);
    }

    const auto PUSH_RES = buffer->m_buffer.TryPush(*POINT_RES);
    if (!PUSH_RES) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_BUFFER_FULL, BUFFER_FULL_MSG);
    }
    return CP_STATUS_OK;
}

CpStatus CpRingBufferCopySnapshotTo(CpRingBufferHandle buffer,
                                    CpDataPoint2D *out_dest,
                                    size_t dest_cap,
                                    size_t *out_written) {
    if (buffer == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_HANDLE_MSG);
    }
    if (out_written == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_OUT_MSG);
    }
    *out_written = 0U;

    if (dest_cap > chartplus::ffi_internal::MAX_FFI_ELEMENT_CAPACITY) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_INVALID_ARGUMENT,
                                                     "dest_cap exceeds safety limit.");
    }
    if (dest_cap > 0U && out_dest == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(
            CP_STATUS_NULL_POINTER, "Destination array must not be null when dest_cap > 0.");
    }

    const std::span<chartplus::ds::DataPoint2D> DEST_SPAN =
        (dest_cap == 0U) ? std::span<chartplus::ds::DataPoint2D>{}
                         : std::span<chartplus::ds::DataPoint2D>{
                               reinterpret_cast<chartplus::ds::DataPoint2D *>(out_dest),
                               dest_cap,
                           };

    const auto COPY_RES = buffer->m_buffer.CopySnapshotTo(DEST_SPAN);
    if (!COPY_RES) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_BUFFER_TOO_SMALL,
                                                     BUFFER_TOO_SMALL_MSG);
    }

    *out_written = *COPY_RES;
    return CP_STATUS_OK;
}

size_t CpRingBufferSize(CpRingBufferHandle buffer) {
    if (buffer == nullptr) [[unlikely]] {
        return 0U;
    }
    return buffer->m_buffer.Size();
}

size_t CpRingBufferCapacity(CpRingBufferHandle buffer) {
    if (buffer == nullptr) [[unlikely]] {
        return 0U;
    }
    return buffer->m_buffer.Capacity();
}

void CpRingBufferClear(CpRingBufferHandle buffer) {
    if (buffer != nullptr) {
        buffer->m_buffer.Clear();
    }
}

}  // extern "C"
