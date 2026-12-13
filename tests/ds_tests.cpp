// /////////////////////////////////////////////////////////////////////////////
// Name:        tests/ds_tests.cpp
// Purpose:     Unit and TSan concurrency verification for ds and utilities
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/data_point.hpp"
#include "chartplus/ds/ring_buffer.hpp"
#include "chartplus/ds/spsc_queue.hpp"
#include "chartplus/utilities/logger.hpp"
#include "chartplus/utilities/sanitize.hpp"

#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <source_location>
#include <span>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace {

using chartplus::ds::BufferError;
using chartplus::ds::DataPoint2D;
using chartplus::ds::OhlcPoint;
using chartplus::ds::OverflowPolicy;
using chartplus::ds::QueueError;
using chartplus::ds::RingBuffer;
using chartplus::ds::SpscTelemetryQueue;
using chartplus::utilities::checked_add_size;
using chartplus::utilities::checked_mul_size;
using chartplus::utilities::ColorMode;
using chartplus::utilities::Logger;
using chartplus::utilities::narrow_cast_checked;
using chartplus::utilities::SanitizeError;
using chartplus::utilities::validate_finite;
using chartplus::utilities::validate_non_negative_finite;

/// @brief Lightweight C++23 test assertion tracker with source-location reporting.
class TestRunner {
public:
    TestRunner() = default;
    ~TestRunner() = default;

    TestRunner(const TestRunner &) = delete;
    TestRunner &operator=(const TestRunner &) = delete;
    TestRunner(TestRunner &&) = delete;
    TestRunner &operator=(TestRunner &&) = delete;

    void Expect(bool condition,
                std::string_view description,
                std::source_location location = std::source_location::current()) {
        ++m_total_checks;
        if (!condition) [[unlikely]] {
            ++m_failed_checks;
            Logger::Error("FAIL [{}:{}]: {}", location.file_name(), location.line(), description);
        }
    }

    [[nodiscard]] std::size_t TotalChecks() const noexcept { return m_total_checks; }
    [[nodiscard]] std::size_t FailedChecks() const noexcept { return m_failed_checks; }

private:
    std::size_t m_total_checks{
        0U,
    };
    std::size_t m_failed_checks{
        0U,
    };
};

void test_sanitize_guards(TestRunner &runner) {
    constexpr double NAN_VAL = std::numeric_limits<double>::quiet_NaN();
    constexpr double INF_VAL = std::numeric_limits<double>::infinity();

    const auto FINITE_OK = validate_finite(120.5);
    runner.Expect(FINITE_OK.has_value(), "validate_finite accepts finite double");

    const auto FINITE_NAN = validate_finite(NAN_VAL);
    runner.Expect(!FINITE_NAN.has_value() && FINITE_NAN.error() == SanitizeError::NON_FINITE_VALUE,
                  "validate_finite rejects NaN");

    const auto FINITE_INF = validate_finite(INF_VAL);
    runner.Expect(!FINITE_INF.has_value() && FINITE_INF.error() == SanitizeError::NON_FINITE_VALUE,
                  "validate_finite rejects Infinity");

    const auto NON_NEG_OK = validate_non_negative_finite(0.0);
    runner.Expect(NON_NEG_OK.has_value(), "validate_non_negative_finite accepts zero");

    const auto NON_NEG_ERR = validate_non_negative_finite(-0.01);
    runner.Expect(!NON_NEG_ERR.has_value() && NON_NEG_ERR.error() == SanitizeError::NEGATIVE_VALUE,
                  "validate_non_negative_finite rejects negative values");

    const auto NARROW_OK = narrow_cast_checked<std::uint32_t>(4096U);
    runner.Expect(NARROW_OK.has_value() && *NARROW_OK == 4096U, "narrow_cast_checked valid range");

    const auto NARROW_ERR = narrow_cast_checked<std::uint32_t>(-1);
    runner.Expect(!NARROW_ERR.has_value() &&
                      NARROW_ERR.error() == SanitizeError::NARROWING_OUT_OF_RANGE,
                  "narrow_cast_checked rejects negative to unsigned conversion");

    const auto MUL_OK = checked_mul_size(1024U, sizeof(DataPoint2D));
    runner.Expect(MUL_OK.has_value(), "checked_mul_size allows valid byte product");

    const auto MUL_OVERFLOW = checked_mul_size(std::numeric_limits<std::size_t>::max(), 2U);
    runner.Expect(!MUL_OVERFLOW.has_value() &&
                      MUL_OVERFLOW.error() == SanitizeError::INTEGER_OVERFLOW,
                  "checked_mul_size catches unsigned multiplication overflow");

    const auto ADD_OK = checked_add_size(1024U, 2048U);
    runner.Expect(ADD_OK.has_value() && *ADD_OK == 3072U, "checked_add_size allows valid sum");

    const auto ADD_OVERFLOW = checked_add_size(std::numeric_limits<std::size_t>::max(), 1U);
    runner.Expect(!ADD_OVERFLOW.has_value() &&
                      ADD_OVERFLOW.error() == SanitizeError::INTEGER_OVERFLOW,
                  "checked_add_size catches unsigned addition overflow");
}

void test_data_points(TestRunner &runner) {
    constexpr double NAN_VAL = std::numeric_limits<double>::quiet_NaN();

    const auto POINT_OK = DataPoint2D::Create(1000.0, 98.6);
    runner.Expect(POINT_OK.has_value() && POINT_OK->IsFinite(),
                  "DataPoint2D::Create accepts valid");

    const auto POINT_BAD = DataPoint2D::Create(1000.0, NAN_VAL);
    runner.Expect(!POINT_BAD.has_value(), "DataPoint2D::Create rejects NaN coordinate");

    const OhlcPoint CANDLE_OK{
        .m_timestamp = 1700000000.0,
        .m_open = 150.0,
        .m_high = 155.5,
        .m_low = 148.2,
        .m_close = 153.0,
    };
    runner.Expect(CANDLE_OK.IsValid(), "OhlcPoint::IsValid accepts well-formed candle");

    const OhlcPoint CANDLE_BAD{
        .m_timestamp = 1700000000.0,
        .m_open = 150.0,
        .m_high = 145.0,
        .m_low = 148.2,
        .m_close = 153.0,
    };
    runner.Expect(!CANDLE_BAD.IsValid(), "OhlcPoint::IsValid rejects inverted high/low");
}

void test_ring_buffer_overwrite_policy(TestRunner &runner) {
    bool threw_on_zero = false;
    try {
        const RingBuffer<DataPoint2D> INVALID_RING(0U);
        static_cast<void>(INVALID_RING.Capacity());
    } catch (const std::invalid_argument &err) {
        static_cast<void>(err);
        threw_on_zero = true;
    }
    runner.Expect(threw_on_zero, "RingBuffer throws std::invalid_argument on zero capacity");

    RingBuffer<DataPoint2D> ring(4U, OverflowPolicy::OVERWRITE_OLDEST);
    runner.Expect(ring.IsEmpty() && ring.Capacity() == 4U, "RingBuffer initializes empty");

    for (std::size_t idx = 1U; idx <= 6U; ++idx) {
        const double COORD_VAL = static_cast<double>(idx) * 10.0;
        const auto PUSH_RES = ring.TryPush(DataPoint2D{
            .m_x = COORD_VAL,
            .m_y = COORD_VAL,
        });
        runner.Expect(PUSH_RES.has_value(), "OVERWRITE_OLDEST push succeeds");
    }

    runner.Expect(ring.Size() == 4U && ring.IsFull(), "RingBuffer holds 4 newest elements");

    const auto FIRST_ELEM = ring.At(0U);
    const auto LAST_ELEM = ring.At(3U);
    runner.Expect(FIRST_ELEM.has_value() && std::abs(FIRST_ELEM->m_x - 30.0) < 1e-9,
                  "Oldest retained sample is 30.0 after wrap");
    runner.Expect(LAST_ELEM.has_value() && std::abs(LAST_ELEM->m_x - 60.0) < 1e-9,
                  "Newest retained sample is 60.0 after wrap");

    std::array<DataPoint2D, 2> small_buf{};
    const auto SMALL_RES = ring.CopySnapshotTo(std::span<DataPoint2D>{small_buf});
    runner.Expect(!SMALL_RES.has_value() && SMALL_RES.error() == BufferError::DESTINATION_TOO_SMALL,
                  "CopySnapshotTo rejects undersized destination span");

    std::array<DataPoint2D, 4> snap_buf{};
    const auto SNAP_RES = ring.CopySnapshotTo(std::span<DataPoint2D>{snap_buf});
    runner.Expect(SNAP_RES.has_value() && *SNAP_RES == 4U &&
                      std::abs(snap_buf.at(0U).m_x - 30.0) < 1e-9,
                  "CopySnapshotTo copies chronological snapshot without heap allocation");

    ring.Clear();
    runner.Expect(ring.IsEmpty() && ring.Size() == 0U, "RingBuffer::Clear resets count to zero");
}

void test_ring_buffer_reject_policy(TestRunner &runner) {
    RingBuffer<std::uint32_t> ring(3U, OverflowPolicy::REJECT_NEW);

    runner.Expect(ring.TryPush(100U).has_value(), "REJECT_NEW accepts item 1");
    runner.Expect(ring.TryPush(200U).has_value(), "REJECT_NEW accepts item 2");
    runner.Expect(ring.TryPush(300U).has_value(), "REJECT_NEW accepts item 3");

    const auto FULL_RES = ring.TryPush(400U);
    runner.Expect(!FULL_RES.has_value() && FULL_RES.error() == BufferError::FULL,
                  "REJECT_NEW returns BufferError::FULL at capacity");

    const auto POP_ONE = ring.TryPop();
    const auto POP_TWO = ring.TryPop();
    const auto POP_THREE = ring.TryPop();
    const auto POP_EMPTY = ring.TryPop();

    runner.Expect(POP_ONE.has_value() && *POP_ONE == 100U, "TryPop returns 100U first");
    runner.Expect(POP_TWO.has_value() && *POP_TWO == 200U, "TryPop returns 200U second");
    runner.Expect(POP_THREE.has_value() && *POP_THREE == 300U, "TryPop returns 300U third");
    runner.Expect(!POP_EMPTY.has_value() && POP_EMPTY.error() == BufferError::EMPTY,
                  "TryPop returns BufferError::EMPTY when drained");
}

void test_spsc_queue_validation(TestRunner &runner) {
    constexpr double NAN_VAL = std::numeric_limits<double>::quiet_NaN();
    SpscTelemetryQueue queue(8U);

    const auto BAD_RES = queue.TryPush(DataPoint2D{
        .m_x = 1.0,
        .m_y = NAN_VAL,
    });
    runner.Expect(!BAD_RES.has_value() && BAD_RES.error() == QueueError::INVALID_SAMPLE,
                  "SpscTelemetryQueue rejects NaN sample");

    for (std::size_t idx = 0U; idx < 4U; ++idx) {
        const auto PUSH_RES = queue.TryPush(DataPoint2D{
            .m_x = static_cast<double>(idx),
            .m_y = static_cast<double>(idx) * 2.0,
        });
        runner.Expect(PUSH_RES.has_value(), "SpscTelemetryQueue enqueues finite sample");
    }

    std::array<DataPoint2D, 8> drain_buf{};
    const std::size_t DRAINED = queue.DrainTo(std::span<DataPoint2D>{drain_buf});
    runner.Expect(DRAINED == 4U && std::abs(drain_buf.at(3U).m_y - 6.0) < 1e-9,
                  "SpscTelemetryQueue::DrainTo extracts all queued samples in order");

    bool threw_on_max_cap = false;
    try {
        const SpscTelemetryQueue OVERFLOW_QUEUE(std::numeric_limits<std::size_t>::max());
        static_cast<void>(OVERFLOW_QUEUE.ReadAvailable());
    } catch (const std::invalid_argument &err) {
        static_cast<void>(err);
        threw_on_max_cap = true;
    }
    runner.Expect(threw_on_max_cap,
                  "SpscTelemetryQueue rejects SIZE_MAX sentinel-overflow capacity");

    SpscTelemetryQueue moved_dest = std::move(queue);
    runner.Expect(moved_dest.WriteAvailable() > 0U, "Moved-to SpscTelemetryQueue remains usable");
    // NOLINTBEGIN(bugprone-use-after-move)
    const auto MOVED_FROM_PUSH = queue.TryPush(DataPoint2D{
        .m_x = 1.0,
        .m_y = 2.0,
    });
    const auto MOVED_FROM_POP = queue.TryPop();
    runner.Expect(!MOVED_FROM_PUSH.has_value() && MOVED_FROM_PUSH.error() == QueueError::FULL,
                  "Moved-from SpscTelemetryQueue::TryPush fails safely without null deref");
    runner.Expect(!MOVED_FROM_POP.has_value() && MOVED_FROM_POP.error() == QueueError::EMPTY,
                  "Moved-from SpscTelemetryQueue::TryPop fails safely without null deref");
    runner.Expect(queue.ReadAvailable() == 0U && queue.WriteAvailable() == 0U &&
                      queue.DrainTo(std::span<DataPoint2D>{drain_buf}) == 0U,
                  "Moved-from SpscTelemetryQueue queries return zero safely");
    queue.Reset();
    // NOLINTEND(bugprone-use-after-move)

    Logger::SetColorMode(ColorMode::NEVER);
    Logger::Info("Sanitized control test: {}", "series\033[31m_escape\r\n[INFO] forged_line");
    Logger::SetColorMode(ColorMode::AUTO);
}

void test_spsc_queue_tsan_concurrency(TestRunner &runner) {
    constexpr std::size_t TOTAL_SAMPLES = 50000U;
    constexpr std::size_t QUEUE_CAP = 1024U;
    constexpr std::size_t BATCH_SIZE = 128U;

    SpscTelemetryQueue queue(QUEUE_CAP);
    std::atomic<std::size_t> produced_count{0U};

    std::jthread producer([&queue, &produced_count](std::stop_token stop_tok) {
        std::size_t sample_idx = 0U;
        while (sample_idx < TOTAL_SAMPLES && !stop_tok.stop_requested()) {
            const DataPoint2D SAMPLE{
                .m_x = static_cast<double>(sample_idx),
                .m_y = static_cast<double>(sample_idx) * 0.5,
            };
            if (queue.TryPush(SAMPLE).has_value()) {
                ++sample_idx;
                produced_count.fetch_add(1U, std::memory_order_release);
            } else {
                std::this_thread::yield();
            }
        }
    });

    std::array<DataPoint2D, BATCH_SIZE> drain_buf{};
    std::size_t consumed_count = 0U;
    bool sequence_valid = true;

    while (consumed_count < TOTAL_SAMPLES) {
        const std::size_t POPPED = queue.DrainTo(std::span<DataPoint2D>{drain_buf});
        if (POPPED == 0U) {
            std::this_thread::yield();
            continue;
        }
        for (std::size_t batch_idx = 0U; batch_idx < POPPED; ++batch_idx) {
            const auto EXPECTED_X = static_cast<double>(consumed_count);
            const double EXPECTED_Y = EXPECTED_X * 0.5;
            const DataPoint2D &current_pt = drain_buf.at(batch_idx);
            if (std::abs(current_pt.m_x - EXPECTED_X) > 1e-9 ||
                std::abs(current_pt.m_y - EXPECTED_Y) > 1e-9) {
                sequence_valid = false;
            }
            ++consumed_count;
        }
    }

    producer.join();

    runner.Expect(produced_count.load(std::memory_order_acquire) == TOTAL_SAMPLES,
                  "SPSC producer streamed all 50,000 samples");
    runner.Expect(consumed_count == TOTAL_SAMPLES && sequence_valid,
                  "SPSC consumer received all 50,000 samples in strict order without data races");
}

void test_ring_buffer_tsan_concurrency(TestRunner &runner) {
    constexpr std::size_t RING_CAP = 256U;
    constexpr std::size_t STREAM_COUNT = 25000U;

    RingBuffer<DataPoint2D> ring(RING_CAP, OverflowPolicy::OVERWRITE_OLDEST);
    std::atomic<bool> producer_done{false};
    std::atomic<std::size_t> snapshots_checked{0U};

    std::jthread producer([&ring, &producer_done, &snapshots_checked](std::stop_token stop_tok) {
        std::size_t sample_idx = 0U;
        while ((sample_idx < STREAM_COUNT ||
                snapshots_checked.load(std::memory_order_acquire) == 0U) &&
               !stop_tok.stop_requested()) {
            const auto PUSH_RES = ring.TryPush(DataPoint2D{
                .m_x = static_cast<double>(sample_idx),
                .m_y = static_cast<double>(sample_idx),
            });
            if (!PUSH_RES.has_value()) {
                break;
            }
            ++sample_idx;
            if ((sample_idx % 4096U == 0U) &&
                snapshots_checked.load(std::memory_order_acquire) == 0U) {
                std::this_thread::yield();
            }
        }
        producer_done.store(true, std::memory_order_release);
    });

    std::array<DataPoint2D, RING_CAP> snap_buf{};
    bool monotonic_snapshots = true;

    const auto CHECK_SNAPSHOT = [&]() {
        const auto SNAP_RES = ring.CopySnapshotTo(std::span<DataPoint2D>{snap_buf});
        if (SNAP_RES.has_value() && *SNAP_RES > 1U) {
            for (std::size_t idx = 1U; idx < *SNAP_RES; ++idx) {
                if (snap_buf.at(idx).m_x <= snap_buf.at(idx - 1U).m_x) {
                    monotonic_snapshots = false;
                }
            }
            snapshots_checked.fetch_add(1U, std::memory_order_release);
        }
    };

    while (!producer_done.load(std::memory_order_acquire)) {
        CHECK_SNAPSHOT();
        std::this_thread::yield();
    }
    producer.join();
    CHECK_SNAPSHOT();

    runner.Expect(snapshots_checked.load(std::memory_order_acquire) > 0U && monotonic_snapshots,
                  "Concurrent RingBuffer snapshots remain strictly monotonic under contention");
}

}  // namespace

int main() {
    Logger::Info("Starting Chartplus Phase 1 data-structure & concurrency test suite...");

    TestRunner runner{};
    test_sanitize_guards(runner);
    test_data_points(runner);
    test_ring_buffer_overwrite_policy(runner);
    test_ring_buffer_reject_policy(runner);
    test_spsc_queue_validation(runner);
    test_spsc_queue_tsan_concurrency(runner);
    test_ring_buffer_tsan_concurrency(runner);

    if (runner.FailedChecks() == 0U) {
        Logger::Info("All {} checks passed.", runner.TotalChecks());
        return 0;
    }

    Logger::Error("{} of {} checks failed.", runner.FailedChecks(), runner.TotalChecks());
    return 1;
}
