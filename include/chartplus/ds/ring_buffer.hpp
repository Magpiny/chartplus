// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ds/ring_buffer.hpp
// Purpose:     Thread-safe fixed-capacity ring buffer with zero runtime allocs
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-21
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/sanitize.hpp"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <mutex>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace chartplus::ds {

/// @brief Constrains element types stored in fixed-capacity ring buffers.
template<typename T>
concept Bufferable = std::movable<T> && std::default_initializable<T>;

/// @brief Behavior when pushing into a RingBuffer that has reached capacity.
enum class OverflowPolicy : std::uint8_t {
    OVERWRITE_OLDEST = 0,  ///< Evict oldest sample so live producers never stall.
    REJECT_NEW = 1,        ///< Reject incoming sample and return BufferError::FULL.
};

/// @brief Recoverable error states returned by RingBuffer operations.
enum class BufferError : std::uint8_t {
    FULL = 0,                   ///< Buffer reached capacity under OverflowPolicy::REJECT_NEW.
    EMPTY = 1,                  ///< Buffer contains zero elements.
    OUT_OF_RANGE = 2,           ///< Requested logical index >= current element count.
    DESTINATION_TOO_SMALL = 3,  ///< Caller-provided std::span cannot hold active elements.
};

/// @brief Thread-safe, fixed-capacity circular buffer with zero runtime allocations.
///
/// Allocates its backing storage once during construction. All ingestion, pop,
/// and span-snapshot operations execute in O(1) or O(N) time without touching
/// the system heap.
///
/// @tparam T Element type satisfying Bufferable.
///
/// Thread-safety: All public methods are thread-safe and guarded by m_mutex.
/// Invariant:     m_capacity > 0
/// Invariant:     m_count <= m_capacity
/// Invariant:     m_head < m_capacity && m_tail < m_capacity
template<Bufferable T>
class RingBuffer {
public:
    /// @brief Constructs a ring buffer with pre-allocated storage.
    /// @param capacity Maximum number of elements (must be > 0).
    /// @param policy   Overflow behavior when capacity is reached.
    /// @throws std::invalid_argument if capacity is 0 or overflows byte size limits.
    explicit RingBuffer(std::size_t capacity,
                        OverflowPolicy policy = OverflowPolicy::OVERWRITE_OLDEST)
        : m_capacity(capacity), m_policy(policy) {
        if (capacity == 0U) {
            throw std::invalid_argument("RingBuffer: capacity must be greater than zero");
        }
        if (capacity > (std::numeric_limits<std::size_t>::max() / 2U) ||
            !utilities::checked_mul_size(capacity, sizeof(T))) {
            throw std::invalid_argument("RingBuffer: capacity byte size overflow");
        }
        m_buffer.resize(capacity);
    }

    ~RingBuffer() = default;

    // Non-copyable and non-movable because m_mutex guards internal state
    RingBuffer(const RingBuffer &) = delete;
    RingBuffer &operator=(const RingBuffer &) = delete;
    RingBuffer(RingBuffer &&) = delete;
    RingBuffer &operator=(RingBuffer &&) = delete;

    /// @brief Inserts an element into the ring buffer.
    /// @param value Element to store (moved into slot).
    /// @return void on success, or BufferError::FULL when policy is REJECT_NEW.
    [[nodiscard]] auto TryPush(T value) noexcept -> std::expected<void, BufferError> {
        std::scoped_lock lock(m_mutex);
        return PushUnlocked(std::move(value));
    }

    /// @brief Removes and returns the oldest element in the buffer.
    /// @return Oldest element on success, or BufferError::EMPTY if buffer is empty.
    [[nodiscard]] auto TryPop() noexcept -> std::expected<T, BufferError> {
        std::scoped_lock lock(m_mutex);
        if (m_count == 0U) [[unlikely]] {
            return std::unexpected(BufferError::EMPTY);
        }
        T item = std::move(m_buffer[m_head]);
        m_head = AdvanceIndex(m_head);
        --m_count;
        return item;
    }

    /// @brief Reads an element by logical age (0 = oldest, Size() - 1 = newest).
    /// @param logical_index Zero-based offset from the oldest retained element.
    /// @return Copy of element at logical_index, or BufferError::OUT_OF_RANGE.
    [[nodiscard]] auto At(std::size_t logical_index) const -> std::expected<T, BufferError> {
        std::scoped_lock lock(m_mutex);
        if (logical_index >= m_count) [[unlikely]] {
            return std::unexpected(BufferError::OUT_OF_RANGE);
        }
        const std::size_t TAIL_SPAN = m_capacity - m_head;
        const std::size_t PHYSICAL_INDEX =
            (logical_index < TAIL_SPAN) ? (m_head + logical_index) : (logical_index - TAIL_SPAN);
        return m_buffer[PHYSICAL_INDEX];
    }

    /// @brief Copies all active elements in chronological order into a pre-allocated span.
    ///
    /// Zero-allocation hot-path helper for rendering frames without heap churn.
    ///
    /// @param destination Caller-owned buffer receiving oldest-to-newest elements.
    /// @return Number of elements written, or BufferError::DESTINATION_TOO_SMALL.
    [[nodiscard]] auto CopySnapshotTo(std::span<T> destination) const noexcept
        -> std::expected<std::size_t, BufferError> {
        std::scoped_lock lock(m_mutex);
        if (destination.size() < m_count) [[unlikely]] {
            return std::unexpected(BufferError::DESTINATION_TOO_SMALL);
        }
        CopyChronologicalUnlocked(destination);
        return m_count;
    }

    /// @brief Returns an owned chronological vector copy of all active elements.
    /// @return Vector ordered from oldest element to newest element.
    [[nodiscard]] auto GetSnapshot() const -> std::vector<T> {
        std::scoped_lock lock(m_mutex);
        std::vector<T> snapshot(m_count);
        CopyChronologicalUnlocked(std::span<T>{
            snapshot,
        });
        return snapshot;
    }

    /// @brief Checks whether the buffer currently holds zero elements.
    /// @return true if empty.
    [[nodiscard]] bool IsEmpty() const noexcept {
        std::scoped_lock lock(m_mutex);
        return m_count == 0U;
    }

    /// @brief Checks whether the buffer has reached its fixed capacity.
    /// @return true if Size() == Capacity().
    [[nodiscard]] bool IsFull() const noexcept {
        std::scoped_lock lock(m_mutex);
        return m_count == m_capacity;
    }

    /// @brief Returns the number of elements currently stored.
    /// @return Active element count.
    [[nodiscard]] std::size_t Size() const noexcept {
        std::scoped_lock lock(m_mutex);
        return m_count;
    }

    /// @brief Returns the fixed maximum capacity of the buffer.
    /// @return Maximum number of elements.
    [[nodiscard]] std::size_t Capacity() const noexcept { return m_capacity; }

    /// @brief Resets indices and logical element count to zero without freeing memory.
    void Clear() noexcept {
        std::scoped_lock lock(m_mutex);
        m_head = 0U;
        m_tail = 0U;
        m_count = 0U;
    }

private:
    [[nodiscard]] std::size_t AdvanceIndex(std::size_t index) const noexcept {
        // Branchless conditional wrap avoids slow integer division instructions
        const std::size_t NEXT_INDEX = index + 1U;
        return (NEXT_INDEX == m_capacity) ? 0U : NEXT_INDEX;
    }

    [[nodiscard]] auto PushUnlocked(T value) noexcept -> std::expected<void, BufferError> {
        if (m_count == m_capacity) {
            if (m_policy == OverflowPolicy::REJECT_NEW) [[unlikely]] {
                return std::unexpected(BufferError::FULL);
            }
            // Advance head to evict oldest sample so real-time producers never block
            m_head = AdvanceIndex(m_head);
        } else {
            ++m_count;
        }
        m_buffer[m_tail] = std::move(value);
        m_tail = AdvanceIndex(m_tail);
        return {};
    }

    void CopyChronologicalUnlocked(std::span<T> destination) const noexcept {
        if (m_count == 0U) {
            return;
        }
        const std::size_t FIRST_CHUNK = std::min(m_count, m_capacity - m_head);
        const auto START_IT = m_buffer.begin() + static_cast<std::ptrdiff_t>(m_head);
        std::copy_n(START_IT, FIRST_CHUNK, destination.begin());

        const std::size_t REMAINING = m_count - FIRST_CHUNK;
        if (REMAINING > 0U) {
            const auto DEST_SECOND = destination.begin() + static_cast<std::ptrdiff_t>(FIRST_CHUNK);
            std::copy_n(m_buffer.begin(), REMAINING, DEST_SECOND);
        }
    }

    std::vector<T> m_buffer;
    std::size_t m_capacity{
        0U,
    };
    std::size_t m_head{
        0U,
    };
    std::size_t m_tail{
        0U,
    };
    std::size_t m_count{
        0U,
    };
    OverflowPolicy m_policy{
        OverflowPolicy::OVERWRITE_OLDEST,
    };
    mutable std::mutex m_mutex;
};

}  // namespace chartplus::ds
