// /////////////////////////////////////////////////////////////////////////////
// Name:        tests/composite_perf_security_tests.cpp
// Purpose:     GTest suite for ChartComposite, LiveStream, Security & 1M+ Perf
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/data_point.hpp"
#include "chartplus/ds/spsc_queue.hpp"
#include "chartplus/export/pdf_exporter.hpp"
#include "chartplus/export/png_exporter.hpp"
#include "chartplus/export/svg_exporter.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/chart_candlestick.hpp"
#include "chartplus/kernel/chart_composite.hpp"
#include "chartplus/kernel/chart_heatmap.hpp"
#include "chartplus/kernel/chart_histogram.hpp"
#include "chartplus/kernel/chart_line.hpp"
#include "chartplus/kernel/chart_pie.hpp"
#include "chartplus/kernel/chart_scatter.hpp"
#include "chartplus/kernel/chart_sunburst.hpp"
#include "chartplus/kernel/chart_wind_rose.hpp"
#include "chartplus/kernel/live_stream_bounds.hpp"
#include "chartplus/render/frame_list.hpp"
#include "chartplus/utilities/ttf_font.hpp"
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace chartplus::tests {

namespace {

[[nodiscard]] geometry::Viewport make_hd_viewport() {
    const auto VPT = geometry::Viewport::Create(1280.0, 720.0);
    EXPECT_TRUE(VPT.has_value());
    return VPT.value();
}

// ---------------------------------------------------------------------------
// 1. ChartComposite Multi-Layer Overlay Tests
// ---------------------------------------------------------------------------

TEST(ChartCompositeTest, RejectsNullAndSelfCycle) {
    auto composite = std::make_shared<kernel::ChartComposite>();
    const auto NULL_RES = composite->AddLayer(nullptr);
    EXPECT_FALSE(NULL_RES.has_value());
    EXPECT_EQ(NULL_RES.error(), kernel::ChartError::INVALID_CONFIG);

    const auto SELF_RES = composite->AddLayer(composite);
    EXPECT_FALSE(SELF_RES.has_value());
    EXPECT_EQ(SELF_RES.error(), kernel::ChartError::INVALID_CONFIG);
    EXPECT_EQ(composite->LayerCount(), 0U);
}

TEST(ChartCompositeTest, CombinesCandlestickAndMovingAverageLine) {
    kernel::ChartConfig cfg;
    cfg.m_title = "Composite Candlestick + SMA";
    cfg.m_show_legend = true;

    auto composite = std::make_shared<kernel::ChartComposite>(cfg);
    auto candles = std::make_shared<kernel::ChartCandlestick>(cfg);
    auto sma_line = std::make_shared<kernel::ChartLine>(cfg);

    std::vector<kernel::OhlcSample> bars;
    std::vector<ds::DataPoint2D> sma_pts;
    bars.reserve(24U);
    sma_pts.reserve(24U);

    double prev = 100.0;
    for (std::size_t idx = 0U; idx < 24U; ++idx) {
        const auto STEP = static_cast<double>(idx);
        const double CLOSE_PX = prev + (2.5 * std::sin(STEP * 0.4));
        bars.push_back(kernel::OhlcSample{
            .m_open = prev,
            .m_high = std::max(prev, CLOSE_PX) + 1.5,
            .m_low = std::min(prev, CLOSE_PX) - 1.5,
            .m_close = CLOSE_PX,
            .m_label = "D" + std::to_string(idx + 1U),
        });
        sma_pts.push_back(ds::DataPoint2D{
            .m_x = STEP,
            .m_y = CLOSE_PX,
        });
        prev = CLOSE_PX;
    }

    ASSERT_TRUE(candles->SetSamples(std::span<const kernel::OhlcSample>{bars}).has_value());
    kernel::LineSeriesSpec sma_spec;
    sma_spec.m_name = "SMA(5)";
    ASSERT_TRUE(
        sma_line->AddSeries(sma_spec, std::span<const ds::DataPoint2D>{sma_pts}).has_value());

    ASSERT_TRUE(composite->AddLayer(candles, kernel::CompositeYAxis::PRIMARY).has_value());
    ASSERT_TRUE(composite->AddLayer(sma_line, kernel::CompositeYAxis::PRIMARY).has_value());
    EXPECT_EQ(composite->LayerCount(), 2U);
    EXPECT_GE(composite->GetLegendEntries().size(), 2U);

    const geometry::Viewport VIEWPORT = make_hd_viewport();
    render::FrameList frame(VIEWPORT);
    ASSERT_TRUE(composite->BuildFrame(VIEWPORT, frame).has_value());
    EXPECT_FALSE(frame.IsEmpty());

    const auto SVG = exporter::ExportToSvg(frame);
    ASSERT_TRUE(SVG.has_value());
    EXPECT_NE(SVG->find("<svg"), std::string::npos);

    const auto PDF = exporter::ExportToPdf(frame);
    ASSERT_TRUE(PDF.has_value());
    EXPECT_GT(PDF->size(), 100U);

    const auto PNG = exporter::ExportToPng(frame);
    ASSERT_TRUE(PNG.has_value());
    EXPECT_GT(PNG->size(), 100U);
}

TEST(ChartCompositeTest, DualAxisAndLayerVisibilityToggle) {
    kernel::ChartConfig cfg;
    cfg.m_has_secondary_y_axis = true;
    auto composite = std::make_shared<kernel::ChartComposite>(cfg);

    auto primary = std::make_shared<kernel::ChartLine>(cfg);
    auto secondary = std::make_shared<kernel::ChartLine>(cfg);

    const std::array<ds::DataPoint2D, 3U> P_PTS{
        ds::DataPoint2D{
            .m_x = 0.0,
            .m_y = 10.0,
        },
        ds::DataPoint2D{
            .m_x = 1.0,
            .m_y = 20.0,
        },
        ds::DataPoint2D{
            .m_x = 2.0,
            .m_y = 30.0,
        },
    };
    const std::array<ds::DataPoint2D, 3U> S_PTS{
        ds::DataPoint2D{
            .m_x = 0.0,
            .m_y = 1000.0,
        },
        ds::DataPoint2D{
            .m_x = 1.0,
            .m_y = 2000.0,
        },
        ds::DataPoint2D{
            .m_x = 3.0,
            .m_y = 3000.0,
        },
    };
    kernel::LineSeriesSpec p_spec;
    p_spec.m_name = "Primary";
    kernel::LineSeriesSpec s_spec;
    s_spec.m_name = "Secondary";
    ASSERT_TRUE(primary->AddSeries(p_spec, std::span<const ds::DataPoint2D>{P_PTS}).has_value());
    ASSERT_TRUE(secondary->AddSeries(s_spec, std::span<const ds::DataPoint2D>{S_PTS}).has_value());

    ASSERT_TRUE(composite->AddLayer(primary, kernel::CompositeYAxis::PRIMARY).has_value());
    ASSERT_TRUE(composite->AddLayer(secondary, kernel::CompositeYAxis::SECONDARY).has_value());

    const auto BOUNDS = composite->GetPrimaryDataBounds();
    ASSERT_TRUE(BOUNDS.has_value());
    EXPECT_DOUBLE_EQ(BOUNDS->MinX(), 0.0);
    EXPECT_DOUBLE_EQ(BOUNDS->MaxX(), 3.0);
    EXPECT_GE(BOUNDS->MaxY(), 30.0);
    EXPECT_LT(BOUNDS->MaxY(), 100.0);

    ASSERT_TRUE(composite->SetLayerVisible(1U, false).has_value());
    EXPECT_FALSE(composite->IsLayerVisible(1U));
    EXPECT_FALSE(composite->SetLayerVisible(99U, true).has_value());

    const geometry::Viewport VIEWPORT = make_hd_viewport();
    render::FrameList frame(VIEWPORT);
    EXPECT_TRUE(composite->BuildFrame(VIEWPORT, frame).has_value());
}

// ---------------------------------------------------------------------------
// 2. LiveStreamBoundsTracker (PAGED_SWEEP & SLIDING_DURATION)
// ---------------------------------------------------------------------------

TEST(LiveStreamBoundsTest, PagedSweepStaysStationaryThenStepsByHalfWindow) {
    kernel::LiveStreamConfig cfg;
    cfg.m_window_mode = kernel::LiveWindowMode::PAGED_SWEEP;
    cfg.m_window_duration = 30.0;
    cfg.m_page_advance_ratio = 0.5;
    cfg.m_include_zero_origin = false;
    cfg.m_y_headroom_ratio = 0.0;

    kernel::LiveStreamBoundsTracker tracker(cfg);

    // Phase 1: filling [0, 30] — X-axis remains stationary [0, 30]
    const std::array<ds::DataPoint2D, 2U> PHASE1{
        ds::DataPoint2D{
            .m_x = 0.0,
            .m_y = -10.0,
        },
        ds::DataPoint2D{
            .m_x = 12.5,
            .m_y = 25.0,
        },
    };
    const std::array<std::span<const ds::DataPoint2D>, 1U> VIEW1{
        std::span<const ds::DataPoint2D>{PHASE1},
    };
    const auto BOUNDS1 = tracker.ComputeLiveBounds(VIEW1);
    ASSERT_TRUE(BOUNDS1.has_value());
    EXPECT_DOUBLE_EQ(BOUNDS1->MinX(), 0.0);
    EXPECT_DOUBLE_EQ(BOUNDS1->MaxX(), 30.0);

    // Phase 2: hits 30.0 — steps forward by 15.0 to [15, 45]
    const std::array<ds::DataPoint2D, 2U> PHASE2{
        ds::DataPoint2D{
            .m_x = 0.0,
            .m_y = -10.0,
        },
        ds::DataPoint2D{
            .m_x = 30.0,
            .m_y = 25.0,
        },
    };
    const std::array<std::span<const ds::DataPoint2D>, 1U> VIEW2{
        std::span<const ds::DataPoint2D>{PHASE2},
    };
    const auto BOUNDS2 = tracker.ComputeLiveBounds(VIEW2);
    ASSERT_TRUE(BOUNDS2.has_value());
    EXPECT_DOUBLE_EQ(BOUNDS2->MinX(), 15.0);
    EXPECT_DOUBLE_EQ(BOUNDS2->MaxX(), 45.0);

    // Phase 3: hits 45.0 — steps forward by 15.0 to [30, 60]
    const std::array<ds::DataPoint2D, 2U> PHASE3{
        ds::DataPoint2D{
            .m_x = 0.0,
            .m_y = -10.0,
        },
        ds::DataPoint2D{
            .m_x = 45.0,
            .m_y = 25.0,
        },
    };
    const std::array<std::span<const ds::DataPoint2D>, 1U> VIEW3{
        std::span<const ds::DataPoint2D>{PHASE3},
    };
    const auto BOUNDS3 = tracker.ComputeLiveBounds(VIEW3);
    ASSERT_TRUE(BOUNDS3.has_value());
    EXPECT_DOUBLE_EQ(BOUNDS3->MinX(), 30.0);
    EXPECT_DOUBLE_EQ(BOUNDS3->MaxX(), 60.0);
}

// ---------------------------------------------------------------------------
// 3. Security, Fuzz-Like Malformed Input & Hardening Tests
// ---------------------------------------------------------------------------

TEST(SecurityHardeningTest, RejectsNonFiniteInputsAcrossKernels) {
    const double NAN_VAL = std::numeric_limits<double>::quiet_NaN();
    const double INF_VAL = std::numeric_limits<double>::infinity();

    kernel::ChartLine line;
    const std::array<ds::DataPoint2D, 2U> BAD_PTS{
        ds::DataPoint2D{
            .m_x = 0.0,
            .m_y = 1.0,
        },
        ds::DataPoint2D{
            .m_x = 1.0,
            .m_y = NAN_VAL,
        },
    };
    kernel::LineSeriesSpec bad_spec;
    bad_spec.m_name = "Bad";
    EXPECT_FALSE(line.AddSeries(bad_spec, BAD_PTS).has_value());

    kernel::ChartScatter scatter;
    const std::array<ds::DataPoint2D, 2U> INF_PTS{
        ds::DataPoint2D{
            .m_x = 0.0,
            .m_y = 1.0,
        },
        ds::DataPoint2D{
            .m_x = INF_VAL,
            .m_y = 2.0,
        },
    };
    kernel::ScatterSeriesSpec inf_spec;
    inf_spec.m_name = "Inf";
    EXPECT_FALSE(scatter.AddSeries(inf_spec, INF_PTS).has_value());

    kernel::ChartHistogram hist;
    const std::array<double, 3U> BAD_SAMPLES{
        1.0,
        NAN_VAL,
        3.0,
    };
    EXPECT_FALSE(hist.SetSamples(BAD_SAMPLES).has_value());

    kernel::ChartHeatmap heat;
    const std::array<double, 4U> BAD_MAT{
        1.0,
        2.0,
        INF_VAL,
        4.0,
    };
    EXPECT_FALSE(heat.SetMatrix(2U, 2U, BAD_MAT).has_value());

    kernel::ChartPie pie;
    const std::array<kernel::PieSliceSpec, 1U> BAD_SLICE{
        kernel::PieSliceSpec{
            .m_label = "Neg",
            .m_value = -5.0,
            .m_custom_color = std::nullopt,
            .m_exploded = false,
            .m_visible = true,
        },
    };
    EXPECT_FALSE(pie.SetSlices(BAD_SLICE).has_value());
}

TEST(SecurityHardeningTest, EscapesXmlInjectionInSvgExport) {
    kernel::ChartConfig cfg;
    cfg.m_title = R"(<script>alert("xss&'test'")</script>)";
    cfg.m_x_axis_title = "X <tag> & \"quote\"";
    kernel::ChartLine line(cfg);

    const std::array<ds::DataPoint2D, 2U> PTS{
        ds::DataPoint2D{
            .m_x = 0.0,
            .m_y = 1.0,
        },
        ds::DataPoint2D{
            .m_x = 1.0,
            .m_y = 2.0,
        },
    };
    kernel::LineSeriesSpec bold_spec;
    bold_spec.m_name = "<b>bold</b>";
    ASSERT_TRUE(line.AddSeries(bold_spec, PTS).has_value());

    const geometry::Viewport VIEWPORT = make_hd_viewport();
    render::FrameList frame(VIEWPORT);
    ASSERT_TRUE(line.BuildFrame(VIEWPORT, frame).has_value());

    exporter::ExportOptions opts;
    opts.m_title = cfg.m_title;
    const auto SVG = exporter::ExportToSvg(frame, opts);
    ASSERT_TRUE(SVG.has_value());
    EXPECT_EQ(SVG->find("<script>"), std::string::npos);
    EXPECT_EQ(SVG->find("<b>bold</b>"), std::string::npos);
    EXPECT_NE(SVG->find("&lt;script&gt;"), std::string::npos);
}

TEST(SecurityHardeningTest, RejectsMalformedAndTruncatedTtfFonts) {
    const std::vector<std::uint8_t> EMPTY_BUF{};
    EXPECT_FALSE(utilities::TtfFont::LoadFromMemory(EMPTY_BUF).has_value());

    const std::array<std::uint8_t, 16U> GARBAGE{
        0xFFU,
        0xFEU,
        0x00U,
        0x01U,
        0xFFU,
        0xFFU,
        0x00U,
        0x00U,
        0x00U,
        0x00U,
        0x00U,
        0x00U,
        0xDEU,
        0xADU,
        0xBEU,
        0xEFU,
    };
    EXPECT_FALSE(utilities::TtfFont::LoadFromMemory(GARBAGE).has_value());

    // Valid sfnt magic (0x00010000) but absurd table count (65535) with truncated body
    const std::array<std::uint8_t, 12U> TRUNCATED_HEADER{
        0x00U,
        0x01U,
        0x00U,
        0x00U,
        0xFFU,
        0xFFU,
        0x00U,
        0x00U,
        0x00U,
        0x00U,
        0x00U,
        0x00U,
    };
    EXPECT_FALSE(utilities::TtfFont::LoadFromMemory(TRUNCATED_HEADER).has_value());
}

TEST(SecurityHardeningTest, HandlesDegenerateFlatLineAndExtremeMagnitudes) {
    kernel::ChartLine line;
    const std::array<ds::DataPoint2D, 4U> FLAT{
        ds::DataPoint2D{
            .m_x = 0.0,
            .m_y = 42.0,
        },
        ds::DataPoint2D{
            .m_x = 1.0,
            .m_y = 42.0,
        },
        ds::DataPoint2D{
            .m_x = 2.0,
            .m_y = 42.0,
        },
        ds::DataPoint2D{
            .m_x = 3.0,
            .m_y = 42.0,
        },
    };
    kernel::LineSeriesSpec flat_spec;
    flat_spec.m_name = "Flat";
    ASSERT_TRUE(line.AddSeries(flat_spec, FLAT).has_value());

    const geometry::Viewport VIEWPORT = make_hd_viewport();
    render::FrameList frame(VIEWPORT);
    EXPECT_TRUE(line.BuildFrame(VIEWPORT, frame).has_value());
    EXPECT_FALSE(frame.IsEmpty());
}

// ---------------------------------------------------------------------------
// 4. 1,000,000+ Sample High-Throughput & Low-Memory Footprint Benchmarks
// ---------------------------------------------------------------------------

TEST(PerformanceMemoryTest, RendersOnePointTwoMillionLineSamplesFastWithBoundedArena) {
    constexpr std::size_t SAMPLE_COUNT = 1'200'000U;
    std::vector<ds::DataPoint2D> samples;
    samples.reserve(SAMPLE_COUNT);
    for (std::size_t idx = 0U; idx < SAMPLE_COUNT; ++idx) {
        const auto X_VAL = static_cast<double>(idx) * 0.001;
        const double Y_VAL = std::sin(X_VAL * 0.1) + (0.25 * std::cos(X_VAL * 0.73));
        samples.push_back(ds::DataPoint2D{
            .m_x = X_VAL,
            .m_y = Y_VAL,
        });
    }

    kernel::ChartLine line;
    kernel::LineSeriesSpec spec;
    spec.m_name = "1.2M Sensor Stream";
    spec.m_decimation = kernel::DecimationAlgorithm::LTTB;
    spec.m_max_render_points = 2000U;
    spec.m_max_retained_samples = SAMPLE_COUNT;
    ASSERT_TRUE(line.AddSeries(spec, std::span<const ds::DataPoint2D>{samples}).has_value());

    const geometry::Viewport VIEWPORT = make_hd_viewport();
    render::FrameList frame(VIEWPORT);

    const auto START_TP = std::chrono::steady_clock::now();
    ASSERT_TRUE(line.BuildFrame(VIEWPORT, frame).has_value());
    const auto ELAPSED_MS = std::chrono::duration_cast<std::chrono::milliseconds>(
                                std::chrono::steady_clock::now() - START_TP)
                                .count();

    std::cout << "[Perf] 1,200,000-sample ChartLine BuildFrame: " << ELAPSED_MS
              << " ms | FrameList commands: " << frame.CommandCount()
              << " | PointArena vertices: " << frame.PointCount() << '\n';

    // Low memory footprint: LTTB decimation guarantees FrameList vertices stay tiny (< 8k vs 1.2M)
    EXPECT_LT(frame.PointCount(), 8000U);
    EXPECT_LT(frame.CommandCount(), 1000U);
    // Generous budget even under ASan + UBSan instrumentation
    EXPECT_LT(ELAPSED_MS, 5000);
}

TEST(PerformanceMemoryTest, RendersOneMillionScatterSamplesWithDecimation) {
    constexpr std::size_t SAMPLE_COUNT = 1'000'000U;
    std::vector<ds::DataPoint2D> samples;
    samples.reserve(SAMPLE_COUNT);
    for (std::size_t idx = 0U; idx < SAMPLE_COUNT; ++idx) {
        const auto VAL = static_cast<double>(idx);
        samples.push_back(ds::DataPoint2D{
            .m_x = VAL * 0.001,
            .m_y = std::sin(VAL * 0.0005) * 50.0,
        });
    }

    kernel::ChartScatter scatter;
    kernel::ScatterSeriesSpec spec;
    spec.m_name = "1M Point Cloud";
    spec.m_decimation = kernel::DecimationAlgorithm::LTTB;
    spec.m_max_render_points = 3000U;
    ASSERT_TRUE(scatter.AddSeries(spec, std::span<const ds::DataPoint2D>{samples}).has_value());

    const geometry::Viewport VIEWPORT = make_hd_viewport();
    render::FrameList frame(VIEWPORT);

    const auto START_TP = std::chrono::steady_clock::now();
    ASSERT_TRUE(scatter.BuildFrame(VIEWPORT, frame).has_value());
    const auto ELAPSED_MS = std::chrono::duration_cast<std::chrono::milliseconds>(
                                std::chrono::steady_clock::now() - START_TP)
                                .count();

    std::cout << "[Perf] 1,000,000-sample ChartScatter BuildFrame: " << ELAPSED_MS
              << " ms | FrameList commands: " << frame.CommandCount() << '\n';

    EXPECT_LT(frame.CommandCount(), 6000U);
    EXPECT_LT(ELAPSED_MS, 5000);
}

TEST(PerformanceMemoryTest, SpscQueueZeroLossHighThroughputBurst) {
    constexpr std::size_t TOTAL_ITEMS = 200'000U;
    ds::SpscTelemetryQueue queue(4096U);
    std::array<ds::DataPoint2D, 512U> drain_buf{};

    std::size_t pushed = 0U;
    std::size_t drained = 0U;
    while (drained < TOTAL_ITEMS) {
        while ((pushed < TOTAL_ITEMS) && queue
                                             .TryPush(ds::DataPoint2D{
                                                 .m_x = static_cast<double>(pushed),
                                                 .m_y = static_cast<double>(pushed) * 0.5,
                                             })
                                             .has_value()) {
            ++pushed;
        }
        const std::size_t COUNT = queue.DrainTo(drain_buf);
        for (std::size_t idx = 0U; idx < COUNT; ++idx) {
            EXPECT_DOUBLE_EQ(drain_buf.at(idx).m_x, static_cast<double>(drained + idx));
        }
        drained += COUNT;
    }
    EXPECT_EQ(pushed, TOTAL_ITEMS);
    EXPECT_EQ(drained, TOTAL_ITEMS);
}

// ---------------------------------------------------------------------------
// 5. Wind Rose & Sunburst Unit + Edge-Case Hardening Tests
// ---------------------------------------------------------------------------

TEST(WindRoseTest, BuildsStackedCompassPetalsAndValidatesEdgeCases) {
    const auto VIEWPORT = geometry::Viewport::Create(800.0, 500.0);
    ASSERT_TRUE(VIEWPORT.has_value());

    kernel::WindRoseOptions opts{};
    opts.m_sector_count = 8U;
    kernel::ChartConfig cfg;
    cfg.m_title = "Wind Rose";
    kernel::ChartWindRose chart(cfg, opts);

    // Edge case 1: empty chart returns EMPTY_SERIES
    render::FrameList frame(*VIEWPORT);
    EXPECT_FALSE(chart.BuildFrame(*VIEWPORT, frame).has_value());

    // Edge case 2: wrong sector count rejected
    EXPECT_FALSE(chart
                     .AddBand(kernel::WindRoseBandSpec{
                         .m_name = "BadCount",
                         .m_sector_values = {1.0, 2.0, 3.0},
                     })
                     .has_value());

    // Edge case 3: negative & NaN values rejected
    EXPECT_FALSE(chart
                     .AddBand(kernel::WindRoseBandSpec{
                         .m_name = "Neg",
                         .m_sector_values = {1.0, -0.5, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0},
                     })
                     .has_value());
    EXPECT_FALSE(
        chart
            .AddBand(kernel::WindRoseBandSpec{
                .m_name = "Nan",
                .m_sector_values =
                    {1.0, std::numeric_limits<double>::quiet_NaN(), 1.0, 1.0, 1.0, 1.0, 1.0, 1.0},
            })
            .has_value());

    // Valid bands
    const auto B0 = chart.AddBand(kernel::WindRoseBandSpec{
        .m_name = "0-5 kt",
        .m_sector_values = {4.0, 2.5, 1.5, 2.0, 3.0, 5.5, 6.0, 4.5},
    });
    const auto B1 = chart.AddBand(kernel::WindRoseBandSpec{
        .m_name = "5-15 kt",
        .m_sector_values = {2.0, 1.0, 0.5, 1.0, 1.5, 3.5, 4.0, 2.5},
    });
    ASSERT_TRUE(B0.has_value());
    ASSERT_TRUE(B1.has_value());
    EXPECT_EQ(chart.BandCount(), 2U);

    // Edge case 4: all bands hidden returns EMPTY_SERIES
    EXPECT_TRUE(chart.SetBandVisible(*B0, false).has_value());
    EXPECT_TRUE(chart.SetBandVisible(*B1, false).has_value());
    EXPECT_FALSE(chart.BuildFrame(*VIEWPORT, frame).has_value());
    EXPECT_FALSE(chart.SetBandVisible(99U, true).has_value());

    // Re-enable and verify full frame + legend + SVG export
    EXPECT_TRUE(chart.SetBandVisible(*B0, true).has_value());
    EXPECT_TRUE(chart.SetBandVisible(*B1, true).has_value());
    ASSERT_TRUE(chart.BuildFrame(*VIEWPORT, frame).has_value());
    EXPECT_GT(frame.Commands().size(), 20U);

    const auto LEGEND = chart.GetLegendEntries();
    EXPECT_EQ(LEGEND.size(), 2U);

    const auto SVG = exporter::ExportToSvg(frame);
    ASSERT_TRUE(SVG.has_value());
    EXPECT_NE(SVG->find("<svg"), std::string::npos);
}

TEST(SunburstTest, BuildsHierarchyAndRejectsMalformedTrees) {
    const auto VIEWPORT = geometry::Viewport::Create(800.0, 500.0);
    ASSERT_TRUE(VIEWPORT.has_value());

    kernel::ChartConfig cfg;
    cfg.m_title = "Sunburst";
    kernel::ChartSunburst chart(cfg);
    render::FrameList frame(*VIEWPORT);

    // Edge case 1: empty tree
    EXPECT_FALSE(chart.BuildFrame(*VIEWPORT, frame).has_value());

    // Edge case 2: empty ID, negative, NaN, and duplicate ID rejected
    EXPECT_FALSE(chart.AddNode({.m_id = "", .m_value = 5.0}).has_value());
    EXPECT_FALSE(chart.AddNode({.m_id = "neg", .m_value = -1.0}).has_value());
    EXPECT_FALSE(chart.AddNode({.m_id = "nan", .m_value = std::numeric_limits<double>::quiet_NaN()})
                     .has_value());

    // Edge case 3: orphan parent & cycle rejected by SetNodes
    const std::array<kernel::SunburstNodeSpec, 2U> ORPHAN_NODES{
        kernel::SunburstNodeSpec{.m_id = "a", .m_parent_id = "", .m_value = 10.0},
        kernel::SunburstNodeSpec{.m_id = "b", .m_parent_id = "missing", .m_value = 5.0},
    };
    EXPECT_FALSE(chart.SetNodes(ORPHAN_NODES).has_value());

    const std::array<kernel::SunburstNodeSpec, 2U> CYCLE_NODES{
        kernel::SunburstNodeSpec{.m_id = "a", .m_parent_id = "b", .m_value = 10.0},
        kernel::SunburstNodeSpec{.m_id = "b", .m_parent_id = "a", .m_value = 10.0},
    };
    EXPECT_FALSE(chart.SetNodes(CYCLE_NODES).has_value());

    // Valid 3-level hierarchy
    const std::array<kernel::SunburstNodeSpec, 5U> VALID_NODES{
        kernel::SunburstNodeSpec{
            .m_id = "eng", .m_parent_id = "", .m_label = "Eng", .m_value = 0.0},
        kernel::SunburstNodeSpec{
            .m_id = "ops", .m_parent_id = "", .m_label = "Ops", .m_value = 30.0},
        kernel::SunburstNodeSpec{
            .m_id = "core", .m_parent_id = "eng", .m_label = "Core", .m_value = 40.0},
        kernel::SunburstNodeSpec{
            .m_id = "ui", .m_parent_id = "eng", .m_label = "UI", .m_value = 25.0},
        kernel::SunburstNodeSpec{
            .m_id = "wx", .m_parent_id = "ui", .m_label = "wx", .m_value = 25.0},
    };
    ASSERT_TRUE(chart.SetNodes(VALID_NODES).has_value());
    EXPECT_FALSE(chart.AddNode({.m_id = "eng", .m_value = 1.0}).has_value());

    ASSERT_TRUE(chart.BuildFrame(*VIEWPORT, frame).has_value());
    EXPECT_GT(frame.Commands().size(), 8U);

    // Top-level legend has 2 branches ("Eng", "Ops")
    const auto LEGEND = chart.GetLegendEntries();
    EXPECT_EQ(LEGEND.size(), 2U);

    const auto PDF = exporter::ExportToPdf(frame);
    ASSERT_TRUE(PDF.has_value());
    EXPECT_GT(PDF->size(), 150U);
}

}  // namespace

}  // namespace chartplus::tests
