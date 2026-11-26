// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/chart_10_live_telemetry.cpp
// Purpose:     Implementation of Showcase Chart #10 (1 kHz Live Sliding Stream)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chart_10_live_telemetry.hpp"

#include "material3_tokens.hpp"

#include <chrono>
#include <cmath>
#include <format>
#include <ranges>
#include <span>
#include <vector>

namespace chartplus::showcase {

namespace {

constexpr double SAMPLE_RATE_HZ = 1000.0;
constexpr double SAMPLE_PERIOD_SEC = 1.0 / SAMPLE_RATE_HZ;
constexpr double SLIDING_WINDOW_SEC = 12.0;
constexpr int UI_POLL_INTERVAL_MS = 16;
constexpr double TWO_PI = 6.283185307179586;

[[nodiscard]] double EvaluateBipolarTelemetryMv(double time_sec) noexcept {
    // Composite 1 kHz cardiac-style pulse + slow bipolar excursion down to -380 mV
    const double BEAT_PHASE = std::fmod(time_sec * 1.35, 1.0);
    const double R_PEAK = 115.0 * std::exp(-std::pow((BEAT_PHASE - 0.18) / 0.022, 2.0));
    const double S_DIP = -52.0 * std::exp(-std::pow((BEAT_PHASE - 0.23) / 0.026, 2.0));
    const double T_WAVE = 28.0 * std::exp(-std::pow((BEAT_PHASE - 0.46) / 0.065, 2.0));
    const double DRIFT_WAVE = -135.0 + (185.0 * std::sin((time_sec / 9.0) * TWO_PI)) +
                              (48.0 * std::cos((time_sec / 2.3) * TWO_PI));
    const double HIGH_FREQ_RIPPLE = 4.5 * std::sin(time_sec * 42.0 * TWO_PI);
    return R_PEAK + S_DIP + T_WAVE + DRIFT_WAVE + HIGH_FREQ_RIPPLE;
}

[[nodiscard]] kernel::ChartConfig BuildLiveStreamChartConfig(kernel::ThemePreset preset,
                                                             kernel::RenderDimension dimension) {
    kernel::ChartConfig config;
    config.m_title = "1,000 Hz Live SPSC Sensor Stream (Sliding 12s Window)";
    config.m_subtitle =
        "Wait-Free SpscTelemetryQueue + LTTB Decimation  •  Drag/Wheel-Zoom to Pause-on-Inspect";
    config.m_x_axis_title = "Elapsed Stream Time (s)";
    config.m_y_axis_title = "Signal Potential (mV)";
    config.m_has_secondary_y_axis = false;
    config.m_show_grid = true;
    config.m_show_legend = true;
    config.m_highlight_zero_origin = true;
    config.m_scale_mode = kernel::ChartScaleMode::LIVE_SLIDING;
    config.m_live_stream_config = kernel::LiveStreamConfig{
        .m_window_mode = kernel::LiveWindowMode::SLIDING_DURATION,
        .m_window_duration = SLIDING_WINDOW_SEC,
        .m_window_sample_count = 12000U,
        .m_y_headroom_ratio = 0.06,
        .m_include_zero_origin = true,
        .m_adaptive_grid_density = true,
        .m_min_label_font_pt = 7.5,
    };
    config.m_theme_preset = preset;
    config.m_projection_3d.m_dimension = dimension;
    config.m_projection_3d.m_depth_pixels = 18.0;
    config.m_projection_3d.m_angle_deg = 32.0;
    return config;
}

}  // namespace

LiveTelemetryShowcasePage::LiveTelemetryShowcasePage(wxWindow *parent)
    : m_chart(std::make_shared<kernel::ChartLine>()),
      m_ctrl(new ui::wx::WxChartCtrl(parent, wxID_ANY)) {
    m_poll_timer.SetOwner(this);
    Bind(wxEVT_TIMER, &LiveTelemetryShowcasePage::OnPollTimer, this);

    m_ctrl->SetChart(m_chart);
    m_ctrl->SetReadoutFormatter([this](double data_x, double data_y, double norm_x, double norm_y)
                                    -> std::string {
        static_cast<void>(norm_x);
        static_cast<void>(norm_y);
        const char *mode_tag =
            m_ctrl->IsLiveFollowPaused() ? "PAUSED (Dbl-Click/Esc to Resume)" : "LIVE FOLLOW";
        return std::format("t = {:.3f} s  |  Signal = {:+.1f} mV  |  {}", data_x, data_y, mode_tag);
    });

    ApplyAppearance(m_preset, m_dimension);
    SeedInitialWindow();

    m_producer_thread = std::jthread([this](std::stop_token token) { ProducerLoop(token); });
    m_poll_timer.Start(UI_POLL_INTERVAL_MS);
}

LiveTelemetryShowcasePage::~LiveTelemetryShowcasePage() {
    m_poll_timer.Stop();
    m_producer_thread.request_stop();
    if (m_producer_thread.joinable()) {
        m_producer_thread.join();
    }
}

void LiveTelemetryShowcasePage::ApplyAppearance(kernel::ThemePreset preset,
                                                kernel::RenderDimension dimension) {
    m_preset = preset;
    m_dimension = dimension;

    m_chart->SetConfig(BuildLiveStreamChartConfig(m_preset, m_dimension));
    if (m_chart->SeriesCount() == 0U) {
        kernel::LineSeriesSpec spec;
        spec.m_name = "Channel 0 (1 kHz SPSC / LTTB)";
        spec.m_custom_color = Material3Tokens::AccentColor(m_preset, 1U);
        spec.m_mode = kernel::LineSeriesMode::AREA_FILLED;
        spec.m_line_width = 2.0;
        spec.m_show_markers = false;
        spec.m_visible = true;
        spec.m_decimation = kernel::DecimationAlgorithm::LTTB;
        spec.m_max_render_points = 1800U;
        spec.m_max_retained_samples = 24000U;
        static_cast<void>(m_chart->AddSeries(spec, std::span<const ds::DataPoint2D>{}));
    }
    m_ctrl->RefreshChart();
}

void LiveTelemetryShowcasePage::ResetSessionEnvelope() {
    m_chart->ResetLiveSessionYBounds();
    m_ctrl->ResetZoom();
}

void LiveTelemetryShowcasePage::SeedInitialWindow() {
    constexpr std::size_t SEED_COUNT = 2000U;
    std::vector<ds::DataPoint2D> seed_points;
    seed_points.reserve(SEED_COUNT);

    for (const std::size_t IDX : std::views::iota(0UZ, SEED_COUNT)) {
        const double TIME_SEC = static_cast<double>(IDX) * SAMPLE_PERIOD_SEC;
        seed_points.push_back(ds::DataPoint2D{
            .m_x = TIME_SEC,
            .m_y = EvaluateBipolarTelemetryMv(TIME_SEC),
        });
    }
    m_total_samples_ingested = SEED_COUNT;
    static_cast<void>(m_chart->PushLiveSamples(0U, std::span<const ds::DataPoint2D>{seed_points}));
    m_ctrl->RefreshChart();
}

void LiveTelemetryShowcasePage::ProducerLoop(std::stop_token stop_token) {
    using Clock = std::chrono::steady_clock;
    constexpr auto TICK_PERIOD = std::chrono::microseconds{1000};

    std::size_t sample_index = m_total_samples_ingested;
    auto next_tick = Clock::now();

    while (!stop_token.stop_requested()) {
        next_tick += TICK_PERIOD;
        std::this_thread::sleep_until(next_tick);
        if (stop_token.stop_requested()) {
            break;
        }

        const double TIME_SEC = static_cast<double>(sample_index) * SAMPLE_PERIOD_SEC;
        const ds::DataPoint2D SAMPLE{
            .m_x = TIME_SEC,
            .m_y = EvaluateBipolarTelemetryMv(TIME_SEC),
        };
        if (m_queue.TryPush(SAMPLE).has_value()) {
            ++sample_index;
        }
    }
}

void LiveTelemetryShowcasePage::OnPollTimer(wxTimerEvent &evt) {
    static_cast<void>(evt);
    const std::size_t DRAINED = m_queue.DrainTo(std::span<ds::DataPoint2D>{m_drain_buffer});
    if (DRAINED == 0U) {
        return;
    }

    m_total_samples_ingested += DRAINED;
    static_cast<void>(
        m_chart->PushLiveSamples(0U,
                                 std::span<const ds::DataPoint2D>{m_drain_buffer.data(), DRAINED}));
    m_ctrl->RefreshChart();
}

}  // namespace chartplus::showcase
