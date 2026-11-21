// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ds/spsc_queue.hpp
// Purpose:     Wait-free single-producer single-consumer telemetry queue
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-21
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/data_point.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <span>

namespace chartplus::ds {

/// @brief Recoverable error states for SpscTelemetryQueue operations.
enum class QueueError : std::uint8_t {
    FULL = 0,            ///< Queue has no available write slots.
    EMPTY = 1,           ///< Queue contains no readable samples.
    INVALID_SAMPLE = 2,  ///< Rejected DataPoint2D containing NaN or Infinity.
};

/// @brief Wait-free Single-Producer Single-Consumer (SPSC) telemetry queue.
///
/// Backed internally by boost::lockfree::spsc_queue inside the compiled library
/// so Boost headers remain strictly isolated from public SDK interfaces and FFI.
/// Ideal for piping 1000Hz+ medical sensors or stock ticks from a background
/// std::jthread into the chart rendering pipeline with zero mutex contention.
///
/// Thread-safety: Wait-free for exactly ONE producer thread calling TryPush()
///                and ONE consumer thread calling TryPop() / DrainTo().
///                Reset() is NOT thread-safe and must only be called while idle.
class SpscTelemetryQueue {
public:
    /// @brief Constructs a lock-free SPSC queue with fixed element capacity.
    /// @param capacity Maximum number of DataPoint2D samples held in flight.
    /// @throws std::invalid_argument if capacity is 0 or exceeds safe bounds.
    explicit SpscTelemetryQueue(std::size_t capacity);
    ~SpscTelemetryQueue();

    SpscTelemetryQueue(const SpscTelemetryQueue &) = delete;
    SpscTelemetryQueue &operator=(const SpscTelemetryQueue &) = delete;
    SpscTelemetryQueue(SpscTelemetryQueue &&) noexcept;
    SpscTelemetryQueue &operator=(SpscTelemetryQueue &&) noexcept;

    /// @brief Enqueues a single validated telemetry point (Producer thread only).
    /// @param point Sample to push (rejected if NaN/Inf or queue is full).
    /// @return void on success, or QueueError::INVALID_SAMPLE / QueueError::FULL.
    [[nodiscard]] auto TryPush(const DataPoint2D &point) noexcept
        -> std::expected<void, QueueError>;

    /// @brief Dequeues a single telemetry point (Consumer thread only).
    /// @return Next DataPoint2D on success, or QueueError::EMPTY.
    [[nodiscard]] auto TryPop() noexcept -> std::expected<DataPoint2D, QueueError>;

    /// @brief Bulk-drains up to destination.size() points (Consumer thread only).
    /// @param destination Pre-allocated output buffer receiving drained samples.
    /// @return Number of DataPoint2D elements popped into destination.
    [[nodiscard]] std::size_t DrainTo(std::span<DataPoint2D> destination) noexcept;

    /// @brief Returns approximate number of samples ready to read.
    /// @return Available sample count.
    [[nodiscard]] std::size_t ReadAvailable() const noexcept;

    /// @brief Returns approximate number of free slots available for writing.
    /// @return Available write capacity.
    [[nodiscard]] std::size_t WriteAvailable() const noexcept;

    /// @brief Clears all queued items (must only be called when both threads are stopped).
    void Reset() noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

}  // namespace chartplus::ds
