// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_10_live_telemetry.hpp
// Purpose:     Showcase Chart #10: 1,000 Hz SPSC Live Sliding Telemetry Stream
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/data_point.hpp"
#include "chartplus/ds/spsc_queue.hpp"
#include "chartplus/kernel/chart_line.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/ui/wx/wx_chart_ctrl.hpp"
#include <wx/event.h>
#include <wx/timer.h>
#include <wx/window.h>

#include <array>
#include <cstddef>
#include <memory>
#include <stop_token>
#include <thread>

namespace chartplus::showcase {

/// @brief Manages Chart #10: 1,000 Hz Lock-Free SPSC Live Telemetry Streaming.
/// @details A background std::jthread synthesizes 1 kHz bipolar waveform ticks
///          (spanning +120 mV across 0 mV down to -380 mV) into a wait-free
///          SpscTelemetryQueue, drained at 60 Hz on the UI thread into ChartLine
///          configured with ChartScaleMode::LIVE_SLIDING and LTTB decimation.
class LiveTelemetryShowcasePage final : public wxEvtHandler {
public:
    explicit LiveTelemetryShowcasePage(wxWindow *parent);
    ~LiveTelemetryShowcasePage() override;

    LiveTelemetryShowcasePage(const LiveTelemetryShowcasePage &) = delete;
    LiveTelemetryShowcasePage &operator=(const LiveTelemetryShowcasePage &) = delete;
    LiveTelemetryShowcasePage(LiveTelemetryShowcasePage &&) = delete;
    LiveTelemetryShowcasePage &operator=(LiveTelemetryShowcasePage &&) = delete;

    [[nodiscard]] ui::wx::WxChartCtrl *GetControl() const noexcept { return m_ctrl; }

    void ApplyAppearance(kernel::ThemePreset preset, kernel::RenderDimension dimension);
    void ResetSessionEnvelope();

private:
    static constexpr std::size_t QUEUE_CAPACITY = 8192U;
    static constexpr std::size_t DRAIN_BATCH_SIZE = 512U;

    void ProducerLoop(std::stop_token stop_token);
    void OnPollTimer(wxTimerEvent &evt);
    void SeedInitialWindow();

    std::shared_ptr<kernel::ChartLine> m_chart;
    ui::wx::WxChartCtrl *m_ctrl = nullptr;
    kernel::ThemePreset m_preset = kernel::ThemePreset::MIDNIGHT_PRO;
    kernel::RenderDimension m_dimension = kernel::RenderDimension::DIM_2D;

    ds::SpscTelemetryQueue m_queue{QUEUE_CAPACITY};
    std::array<ds::DataPoint2D, DRAIN_BATCH_SIZE> m_drain_buffer{};
    std::size_t m_total_samples_ingested = 0U;
    wxTimer m_poll_timer;
    std::jthread m_producer_thread;
};

}  // namespace chartplus::showcase
