// /////////////////////////////////////////////////////////////////////////////
// Name:        tests/geometry_render_tests.cpp
// Purpose:     Verification tests for Viewport, CoordinateTransform, and FrameList
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/transform.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"
#include "chartplus/render/i_renderer.hpp"
#include "chartplus/utilities/logger.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <expected>
#include <limits>
#include <source_location>
#include <span>
#include <string>
#include <string_view>

namespace {

using chartplus::ds::DataPoint2D;
using chartplus::geometry::CoordinateTransform;
using chartplus::geometry::DataBounds;
using chartplus::geometry::GeometryError;
using chartplus::geometry::Margins;
using chartplus::geometry::RectBounds;
using chartplus::geometry::ScaleType;
using chartplus::geometry::ScreenPoint;
using chartplus::geometry::ScreenSegment;
using chartplus::geometry::Viewport;
using chartplus::render::ClearCmd;
using chartplus::render::ColorRgba;
using chartplus::render::DrawArcSectorCmd;
using chartplus::render::DrawCircleCmd;
using chartplus::render::DrawLineCmd;
using chartplus::render::DrawRectCmd;
using chartplus::render::DrawTextCmd;
using chartplus::render::FillMode;
using chartplus::render::FillStyle;
using chartplus::render::FrameList;
using chartplus::render::IRenderer;
using chartplus::render::LineDashStyle;
using chartplus::render::RenderError;
using chartplus::render::SetClipCmd;
using chartplus::render::StrokeStyle;
using chartplus::render::TextAlign;
using chartplus::render::TextBaseline;
using chartplus::utilities::Logger;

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

/// @brief Headless mock renderer recording command execution counts and resolved slices.
class MockRenderer final : public IRenderer {
public:
    MockRenderer() = default;
    ~MockRenderer() override = default;

    MockRenderer(const MockRenderer &) = delete;
    MockRenderer &operator=(const MockRenderer &) = delete;
    MockRenderer(MockRenderer &&) = delete;
    MockRenderer &operator=(MockRenderer &&) = delete;

    [[nodiscard]] auto BeginFrame(const Viewport &viewport)
        -> std::expected<void, RenderError> override {
        static_cast<void>(viewport);
        m_begin_called = true;
        return {};
    }

    [[nodiscard]] auto EndFrame() -> std::expected<void, RenderError> override {
        m_end_called = true;
        return {};
    }

    void Clear(const ClearCmd &cmd) override {
        static_cast<void>(cmd);
        ++m_clear_count;
    }

    void SetClip(const SetClipCmd &cmd) override {
        static_cast<void>(cmd);
        ++m_clip_count;
    }

    void ResetClip() override { ++m_reset_clip_count; }

    void DrawLine(const DrawLineCmd &cmd) override {
        static_cast<void>(cmd);
        ++m_line_count;
    }

    void DrawRect(const DrawRectCmd &cmd) override {
        static_cast<void>(cmd);
        ++m_rect_count;
    }

    void DrawCircle(const DrawCircleCmd &cmd) override {
        static_cast<void>(cmd);
        ++m_circle_count;
    }

    void DrawPolyline(std::span<const ScreenPoint> points, const StrokeStyle &stroke) override {
        static_cast<void>(stroke);
        m_last_polyline_vertices = points.size();
        ++m_polyline_count;
    }

    void DrawPolygon(std::span<const ScreenPoint> points,
                     const FillStyle &fill,
                     const StrokeStyle &stroke) override {
        static_cast<void>(fill);
        static_cast<void>(stroke);
        m_last_polygon_vertices = points.size();
        ++m_polygon_count;
    }

    void DrawArcSector(const DrawArcSectorCmd &cmd) override {
        static_cast<void>(cmd);
        ++m_arc_count;
    }

    void DrawText(const DrawTextCmd &cmd, std::string_view label) override {
        static_cast<void>(cmd);
        m_last_text = std::string(label);
        ++m_text_count;
    }

    bool m_begin_called{
        false,
    };
    bool m_end_called{
        false,
    };
    std::size_t m_clear_count{
        0U,
    };
    std::size_t m_clip_count{
        0U,
    };
    std::size_t m_reset_clip_count{
        0U,
    };
    std::size_t m_line_count{
        0U,
    };
    std::size_t m_rect_count{
        0U,
    };
    std::size_t m_circle_count{
        0U,
    };
    std::size_t m_polyline_count{
        0U,
    };
    std::size_t m_polygon_count{
        0U,
    };
    std::size_t m_arc_count{
        0U,
    };
    std::size_t m_text_count{
        0U,
    };
    std::size_t m_last_polyline_vertices{
        0U,
    };
    std::size_t m_last_polygon_vertices{
        0U,
    };
    std::string m_last_text;
};

void test_viewport_and_bounds(TestRunner &runner) {
    const Margins VALID_MARGINS{
        .m_left = 60.0,
        .m_right = 20.0,
        .m_top = 30.0,
        .m_bottom = 50.0,
    };
    const auto VIEWPORT_RES = Viewport::Create(800.0, 600.0, VALID_MARGINS);
    runner.Expect(VIEWPORT_RES.has_value(), "Viewport::Create succeeds for 800x600");

    const RectBounds PLOT_RECT = VIEWPORT_RES->GetPlotRect();
    runner.Expect(std::abs(PLOT_RECT.m_width - 720.0) < 1e-9 &&
                      std::abs(PLOT_RECT.m_height - 520.0) < 1e-9,
                  "Viewport computes inner plot dimensions accurately");

    const auto COLLAPSED_RES = Viewport::Create(70.0, 600.0, VALID_MARGINS);
    runner.Expect(!COLLAPSED_RES.has_value() &&
                      COLLAPSED_RES.error() == GeometryError::INVALID_DIMENSIONS,
                  "Viewport::Create rejects collapsed plot width");

    const std::array<DataPoint2D, 3> FLAT_SAMPLES{
        DataPoint2D{
            .m_x = 1.0,
            .m_y = 42.0,
        },
        DataPoint2D{
            .m_x = 2.0,
            .m_y = 42.0,
        },
        DataPoint2D{
            .m_x = 3.0,
            .m_y = 42.0,
        },
    };
    const auto FLAT_BOUNDS = DataBounds::FromPoints(std::span<const DataPoint2D>{FLAT_SAMPLES});
    runner.Expect(FLAT_BOUNDS.has_value() && (FLAT_BOUNDS->SpanY() > 0.0),
                  "DataBounds::FromPoints pads flat-line Y series so SpanY > 0");

    const auto OVERFLOW_BOUNDS = DataBounds::Create(-1.0e308, 1.0e308, 0.0, 10.0);
    runner.Expect(!OVERFLOW_BOUNDS.has_value() &&
                      OVERFLOW_BOUNDS.error() == GeometryError::NON_FINITE_COORDINATE,
                  "DataBounds::Create rejects finite endpoints whose span overflows to +Inf");

    const std::array<DataPoint2D, 2> EXTREME_PTS{
        DataPoint2D{
            .m_x = -1.0e308,
            .m_y = 0.0,
        },
        DataPoint2D{
            .m_x = 1.0e308,
            .m_y = 1.0,
        },
    };
    const auto EXTREME_FROM_PTS = DataBounds::FromPoints(std::span<const DataPoint2D>{EXTREME_PTS});
    runner.Expect(!EXTREME_FROM_PTS.has_value(),
                  "DataBounds::FromPoints rejects span overflowing double max");
}

void test_coordinate_transforms(TestRunner &runner) {
    const Margins ZERO_MARGINS{
        .m_left = 0.0,
        .m_right = 0.0,
        .m_top = 0.0,
        .m_bottom = 0.0,
    };
    const auto VIEWPORT_RES = Viewport::Create(1000.0, 500.0, ZERO_MARGINS);
    const auto BOUNDS_RES = DataBounds::Create(0.0, 100.0, 0.0, 50.0);
    runner.Expect(VIEWPORT_RES.has_value() && BOUNDS_RES.has_value(), "Setup viewport and bounds");

    const auto TRANSFORM_RES = CoordinateTransform::Create(*VIEWPORT_RES, *BOUNDS_RES);
    runner.Expect(TRANSFORM_RES.has_value(), "Linear CoordinateTransform::Create succeeds");

    const auto PIXEL_MID = TRANSFORM_RES->DataToScreen(DataPoint2D{
        .m_x = 50.0,
        .m_y = 25.0,
    });
    runner.Expect(PIXEL_MID.has_value() && std::abs(PIXEL_MID->m_x_coord - 500.0) < 1e-9 &&
                      std::abs(PIXEL_MID->m_y_coord - 250.0) < 1e-9,
                  "DataToScreen maps domain midpoint to screen center");

    const auto ROUNDTRIP_DATA = TRANSFORM_RES->ScreenToData(*PIXEL_MID);
    runner.Expect(ROUNDTRIP_DATA.has_value() && std::abs(ROUNDTRIP_DATA->m_x - 50.0) < 1e-9 &&
                      std::abs(ROUNDTRIP_DATA->m_y - 25.0) < 1e-9,
                  "ScreenToData inverse projection matches original data point");

    const auto LOG_BOUNDS = DataBounds::Create(1.0, 1000.0, 10.0, 1000.0);
    const auto LOG_TRANSFORM = CoordinateTransform::Create(*VIEWPORT_RES,
                                                           *LOG_BOUNDS,
                                                           ScaleType::LOGARITHMIC,
                                                           ScaleType::LINEAR);
    runner.Expect(LOG_TRANSFORM.has_value(), "Logarithmic X CoordinateTransform succeeds");

    const auto LOG_DECADE_PT = LOG_TRANSFORM->DataToScreen(DataPoint2D{
        .m_x = 10.0,
        .m_y = 10.0,
    });
    runner.Expect(LOG_DECADE_PT.has_value() &&
                      std::abs(LOG_DECADE_PT->m_x_coord - (1000.0 / 3.0)) < 1e-6,
                  "Logarithmic X maps 10^1 inside [10^0, 10^3] to one-third plot width");

    const auto LOG_OVERFLOW_UNPROJ = LOG_TRANSFORM->ScreenToData(ScreenPoint{
        .m_x_coord = 200000.0,
        .m_y_coord = 250.0,
    });
    runner.Expect(!LOG_OVERFLOW_UNPROJ.has_value() &&
                      LOG_OVERFLOW_UNPROJ.error() == GeometryError::NON_FINITE_COORDINATE,
                  "ScreenToData catches pow(10, x) overflow on logarithmic axis");

    constexpr std::size_t BATCH_LEN = 64U;
    std::array<DataPoint2D, BATCH_LEN> batch_src{};
    std::array<ScreenPoint, BATCH_LEN> batch_dst{};
    for (std::size_t idx = 0U; idx < BATCH_LEN; ++idx) {
        batch_src.at(idx) = DataPoint2D{
            .m_x = 1.0 + (static_cast<double>(idx) * 1.5),
            .m_y = 10.0 + (static_cast<double>(idx) * 0.5),
        };
    }
    const auto LIN_BATCH = TRANSFORM_RES->ProjectBatch(std::span<const DataPoint2D>{batch_src},
                                                       std::span<ScreenPoint>{batch_dst});
    runner.Expect(LIN_BATCH.has_value() && *LIN_BATCH == BATCH_LEN,
                  "Linear ProjectBatch projects all 64 samples");

    bool batch_matches_scalar = true;
    for (std::size_t idx = 0U; idx < BATCH_LEN; ++idx) {
        const auto SINGLE_PT = TRANSFORM_RES->DataToScreen(batch_src.at(idx));
        if (!SINGLE_PT.has_value() ||
            std::abs(SINGLE_PT->m_x_coord - batch_dst.at(idx).m_x_coord) > 1e-12 ||
            std::abs(SINGLE_PT->m_y_coord - batch_dst.at(idx).m_y_coord) > 1e-12) {
            batch_matches_scalar = false;
        }
    }
    runner.Expect(batch_matches_scalar,
                  "Vectorized linear ProjectBatch matches scalar DataToScreen bit-accurately");
}

void test_clipping_and_hit_testing(TestRunner &runner) {
    const Margins MARGINS{
        .m_left = 100.0,
        .m_right = 100.0,
        .m_top = 100.0,
        .m_bottom = 100.0,
    };
    const auto VIEWPORT_RES = Viewport::Create(500.0, 500.0, MARGINS);
    const auto BOUNDS_RES = DataBounds::Create(0.0, 10.0, 0.0, 10.0);
    const auto TRANSFORM_RES = CoordinateTransform::Create(*VIEWPORT_RES, *BOUNDS_RES);
    runner.Expect(TRANSFORM_RES.has_value(), "Setup transform for clipping & hit-testing");

    const ScreenSegment OVERSHOOT_SEG{
        .m_start =
            ScreenPoint{
                .m_x_coord = 0.0,
                .m_y_coord = 250.0,
            },
        .m_end =
            ScreenPoint{
                .m_x_coord = 500.0,
                .m_y_coord = 250.0,
            },
    };
    const auto CLIPPED_SEG = TRANSFORM_RES->ClipSegmentToPlot(OVERSHOOT_SEG);
    runner.Expect(CLIPPED_SEG.has_value() &&
                      std::abs(CLIPPED_SEG->m_start.m_x_coord - 100.0) < 1e-9 &&
                      std::abs(CLIPPED_SEG->m_end.m_x_coord - 400.0) < 1e-9,
                  "ClipSegmentToPlot clamps overshooting horizontal segment to [100, 400]");

    if (CLIPPED_SEG.has_value()) {
        const ScreenPoint CURSOR_PT{
            .m_x_coord = 250.0,
            .m_y_coord = 254.0,
        };
        const double DIST_SQ =
            CoordinateTransform::SquaredDistanceToSegment(CURSOR_PT, *CLIPPED_SEG);
        runner.Expect(std::abs(DIST_SQ - 16.0) < 1e-9,
                      "Boost.Geometry SquaredDistanceToSegment returns exact 4px^2 = 16.0");
    }
}

void test_frame_list_replay(TestRunner &runner) {
    const auto VIEWPORT_RES = Viewport::Create(800.0, 600.0);
    runner.Expect(VIEWPORT_RES.has_value(), "Setup FrameList viewport");

    FrameList frame(*VIEWPORT_RES);
    frame.Reserve(16U, 64U, 128U);
    frame.PushClear(ColorRgba::Rgb(15U, 23U, 42U));
    frame.PushClip(VIEWPORT_RES->GetPlotRect());

    const StrokeStyle LINE_STROKE{
        .m_color = ColorRgba::Rgb(56U, 189U, 248U),
        .m_width = 2.0,
        .m_dash = LineDashStyle::SOLID,
    };
    const FillStyle BAR_FILL{
        .m_color = ColorRgba::Rgba(56U, 189U, 248U, 96U),
        .m_mode = FillMode::SOLID,
    };

    const std::array<ScreenPoint, 3> POLY_PTS{
        ScreenPoint{
            .m_x_coord = 100.0,
            .m_y_coord = 400.0,
        },
        ScreenPoint{
            .m_x_coord = 250.0,
            .m_y_coord = 220.0,
        },
        ScreenPoint{
            .m_x_coord = 400.0,
            .m_y_coord = 310.0,
        },
    };
    runner.Expect(
        frame.PushPolyline(std::span<const ScreenPoint>{POLY_PTS}, LINE_STROKE).has_value(),
        "FrameList::PushPolyline records 3 vertices");
    runner.Expect(frame.PushPolygon(std::span<const ScreenPoint>{POLY_PTS}, BAR_FILL, LINE_STROKE)
                      .has_value(),
                  "FrameList::PushPolygon records closed area polygon");
    runner.Expect(frame
                      .PushText(
                          ScreenPoint{
                              .m_x_coord = 400.0,
                              .m_y_coord = 16.0,
                          },
                          "Telemetry Stream",
                          12.0,
                          ColorRgba::WHITE,
                          TextAlign::CENTER,
                          TextBaseline::MIDDLE)
                      .has_value(),
                  "FrameList::PushText records UTF-8 title in arena");
    frame.PushResetClip();

    MockRenderer mock{};
    const auto REPLAY_RES = frame.ReplayTo(mock);
    runner.Expect(REPLAY_RES.has_value(), "FrameList::ReplayTo completes without error");
    runner.Expect(mock.m_begin_called && mock.m_end_called && mock.m_clear_count == 1U &&
                      mock.m_polyline_count == 1U && mock.m_last_polyline_vertices == 3U &&
                      mock.m_polygon_count == 1U && mock.m_last_polygon_vertices == 3U &&
                      mock.m_text_count == 1U && mock.m_last_text == "Telemetry Stream",
                  "MockRenderer received all resolved commands and arenas accurately");

    frame.Reset(*VIEWPORT_RES);
    runner.Expect(frame.IsEmpty() && frame.FrameIndex() == 1U,
                  "FrameList::Reset increments frame index and clears command list");
}

}  // namespace

int main() {
    Logger::Info("Starting Chartplus Phase 2 geometry & render test suite...");

    TestRunner runner{};
    test_viewport_and_bounds(runner);
    test_coordinate_transforms(runner);
    test_clipping_and_hit_testing(runner);
    test_frame_list_replay(runner);

    if (runner.FailedChecks() == 0U) {
        Logger::Info("All {} checks passed.", runner.TotalChecks());
        return 0;
    }

    Logger::Error("{} of {} checks failed.", runner.FailedChecks(), runner.TotalChecks());
    return 1;
}
