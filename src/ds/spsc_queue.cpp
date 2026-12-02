// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ds/spsc_queue.cpp
// Purpose:     Boost 1.92 lockfree::spsc_queue implementation for telemetry
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-21
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/spsc_queue.hpp"

#include "chartplus/utilities/sanitize.hpp"
#include <boost/lockfree/spsc_queue.hpp>

#include <limits>
#include <stdexcept>

namespace chartplus::ds {

struct SpscTelemetryQueue::Impl {
    explicit Impl(std::size_t capacity) : m_queue(capacity) {}

    boost::lockfree::spsc_queue<DataPoint2D> m_queue;
};

SpscTelemetryQueue::SpscTelemetryQueue(std::size_t capacity) {
    if (capacity == 0U) {
        throw std::invalid_argument("SpscTelemetryQueue: capacity must be greater than zero");
    }
    const auto RING_SLOTS = utilities::checked_add_size(capacity, 1U);
    if (!RING_SLOTS || capacity > (std::numeric_limits<std::size_t>::max() / 2U) ||
        !utilities::checked_mul_size(*RING_SLOTS, sizeof(DataPoint2D))) {
        throw std::invalid_argument("SpscTelemetryQueue: capacity byte size overflow");
    }
    m_impl = std::make_unique<Impl>(capacity);
}

SpscTelemetryQueue::~SpscTelemetryQueue() = default;
SpscTelemetryQueue::SpscTelemetryQueue(SpscTelemetryQueue &&) noexcept = default;
SpscTelemetryQueue &SpscTelemetryQueue::operator=(SpscTelemetryQueue &&) noexcept = default;

auto SpscTelemetryQueue::TryPush(const DataPoint2D &point) noexcept
    -> std::expected<void, QueueError> {
    if (!point.IsFinite()) [[unlikely]] {
        return std::unexpected(QueueError::INVALID_SAMPLE);
    }
    if (m_impl == nullptr || !m_impl->m_queue.push(point)) [[unlikely]] {
        return std::unexpected(QueueError::FULL);
    }
    return {};
}

auto SpscTelemetryQueue::TryPop() noexcept -> std::expected<DataPoint2D, QueueError> {
    if (m_impl == nullptr) [[unlikely]] {
        return std::unexpected(QueueError::EMPTY);
    }
    DataPoint2D sample{};
    if (!m_impl->m_queue.pop(sample)) [[unlikely]] {
        return std::unexpected(QueueError::EMPTY);
    }
    return sample;
}

std::size_t SpscTelemetryQueue::DrainTo(std::span<DataPoint2D> destination) noexcept {
    if (m_impl == nullptr || destination.empty()) [[unlikely]] {
        return 0U;
    }
    return m_impl->m_queue.pop(destination.data(), destination.size());
}

std::size_t SpscTelemetryQueue::ReadAvailable() const noexcept {
    if (m_impl == nullptr) [[unlikely]] {
        return 0U;
    }
    return m_impl->m_queue.read_available();
}

std::size_t SpscTelemetryQueue::WriteAvailable() const noexcept {
    if (m_impl == nullptr) [[unlikely]] {
        return 0U;
    }
    return m_impl->m_queue.write_available();
}

void SpscTelemetryQueue::Reset() noexcept {
    if (m_impl != nullptr) {
        m_impl->m_queue.reset();
    }
}

}  // namespace chartplus::ds
