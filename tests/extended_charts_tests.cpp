// /////////////////////////////////////////////////////////////////////////////
// Name:        tests/extended_charts_tests.cpp
// Purpose:     Comprehensive ASan/UBSan/TSan suite for Pie/Doughnut, 3D
//              Cylinder Candlesticks, core utilities, and 16 extended charts
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/kernel/chart_box_whisker.hpp"
#include "chartplus/kernel/chart_bubble.hpp"
#include "chartplus/kernel/chart_calendar_heatmap.hpp"
#include "chartplus/kernel/chart_candlestick.hpp"
#include "chartplus/kernel/chart_contour.hpp"
#include "chartplus/kernel/chart_error_bar.hpp"
#include "chartplus/kernel/chart_funnel.hpp"
#include "chartplus/kernel/chart_gantt.hpp"
#include "chartplus/kernel/chart_heikin_ashi.hpp"
#include "chartplus/kernel/chart_horizon.hpp"
#include "chartplus/kernel/chart_kagi.hpp"
#include "chartplus/kernel/chart_pie.hpp"
#include "chartplus/kernel/chart_polar.hpp"
#include "chartplus/kernel/chart_radar.hpp"
#include "chartplus/kernel/chart_renko.hpp"
#include "chartplus/kernel/chart_sankey.hpp"
#include "chartplus/kernel/chart_smith.hpp"
#include "chartplus/kernel/chart_treemap.hpp"
#include "chartplus/kernel/chart_violin.hpp"
#include "chartplus/kernel/chart_volume_profile.hpp"
#include "chartplus/kernel/chart_waterfall.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"
#include "chartplus/render/i_renderer.hpp"
#include "chartplus/utilities/color_ramp.hpp"
#include "chartplus/utilities/logger.hpp"
#include "chartplus/utilities/marching_squares.hpp"
#include "chartplus/utilities/rf_math.hpp"
#include "chartplus/utilities/statistics.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <expected>
#include <limits>
#include <numbers>
#include <optional>
#include <source_location>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace {

using chartplus::ds::DataPoint2D;
using chartplus::geometry::ScreenPoint;
using chartplus::geometry::Viewport;
using chartplus::kernel::BoxWhiskerOptions;
using chartplus::kernel::BubbleOptions;
using chartplus::kernel::BubblePoint;
using chartplus::kernel::BubbleSeriesSpec;
using chartplus::kernel::ChartBoxWhisker;
using chartplus::kernel::ChartBubble;
using chartplus::kernel::ChartCandlestick;
using chartplus::kernel::ChartConfig;
using chartplus::kernel::ChartContour;
using chartplus::kernel::ChartError;
using chartplus::kernel::ChartErrorBar;
using chartplus::kernel::ChartFunnel;
using chartplus::kernel::ChartGantt;
using chartplus::kernel::ChartHeikinAshi;
using chartplus::kernel::ChartHorizon;
using chartplus::kernel::ChartKagi;
using chartplus::kernel::ChartPie;
using chartplus::kernel::ChartPolar;
using chartplus::kernel::ChartRadar;
using chartplus::kernel::ChartRenko;
using chartplus::kernel::ChartSmith;
using chartplus::kernel::ChartViolin;
using chartplus::kernel::ChartVolumeProfile;
using chartplus::kernel::ChartWaterfall;
using chartplus::kernel::ContourOptions;
using chartplus::kernel::ContourRenderMode;
using chartplus::kernel::ErrorBarOptions;
using chartplus::kernel::ErrorBarPoint;
using chartplus::kernel::ErrorBarSeriesSpec;
using chartplus::kernel::Extrusion3DConfig;
using chartplus::kernel::FunnelOptions;
using chartplus::kernel::FunnelStageSpec;
using chartplus::kernel::FunnelStyle;
using chartplus::kernel::GanttOptions;
using chartplus::kernel::GanttTaskSpec;
using chartplus::kernel::HeikinAshiOptions;
using chartplus::kernel::HorizonNegativeMode;
using chartplus::kernel::HorizonOptions;
using chartplus::kernel::IChartBase;
using chartplus::kernel::KagiOptions;
using chartplus::kernel::KagiReversalMode;
using chartplus::kernel::OhlcSample;
using chartplus::kernel::OhlcVolumeSample;
using chartplus::kernel::PieChartOptions;
using chartplus::kernel::PieSliceSpec;
using chartplus::kernel::PolarAngleUnit;
using chartplus::kernel::PolarDirection;
using chartplus::kernel::PolarOptions;
using chartplus::kernel::PolarPoint;
using chartplus::kernel::PolarSeriesSpec;
using chartplus::kernel::RadarAxisSpec;
using chartplus::kernel::RadarGridShape;
using chartplus::kernel::RadarOptions;
using chartplus::kernel::RadarSeriesSpec;
using chartplus::kernel::RenderDimension;
using chartplus::kernel::RenkoOptions;
using chartplus::kernel::RenkoSizingMode;
using chartplus::kernel::SmithInputMode;
using chartplus::kernel::SmithOptions;
using chartplus::kernel::SmithPoint;
using chartplus::kernel::SmithTraceSpec;
using chartplus::kernel::ThemePreset;
using chartplus::kernel::ViolinOptions;
using chartplus::kernel::VolumeProfileAnchor;
using chartplus::kernel::VolumeProfileOptions;
using chartplus::kernel::WaterfallOptions;
using chartplus::kernel::WaterfallStep;
using chartplus::kernel::WaterfallStepKind;
using chartplus::render::ClearCmd;
using chartplus::render::DrawArcSectorCmd;
using chartplus::render::DrawCircleCmd;
using chartplus::render::DrawLineCmd;
using chartplus::render::DrawRectCmd;
using chartplus::render::DrawTextCmd;
using chartplus::render::FillStyle;
using chartplus::render::FrameList;
using chartplus::render::IRenderer;
using chartplus::render::RenderError;
using chartplus::render::SetClipCmd;
using chartplus::render::StrokeStyle;
using chartplus::utilities::ColorRampPreset;
using chartplus::utilities::ContourCellPolygon;
using chartplus::utilities::ContourSegment2D;
using chartplus::utilities::Logger;
using chartplus::utilities::ReflectionGamma;
using chartplus::utilities::RgbaColor;

class TestRunner {
public:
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
    std::size_t m_total_checks = 0U;
    std::size_t m_failed_checks = 0U;
};

struct RenderCounts {
    std::size_t m_line_count = 0U;
    std::size_t m_rect_count = 0U;
    std::size_t m_circle_count = 0U;
    std::size_t m_polyline_count = 0U;
    std::size_t m_polygon_count = 0U;
    std::size_t m_arc_count = 0U;
    std::size_t m_text_count = 0U;
    std::size_t m_zero_inner_arcs = 0U;
    std::size_t m_hollow_arcs = 0U;
};

class InspectingRenderer final : public IRenderer {
public:
    auto BeginFrame(const Viewport &viewport) -> std::expected<void, RenderError> override {
        static_cast<void>(viewport);
        m_counts = RenderCounts{};
        return {};
    }
    auto EndFrame() -> std::expected<void, RenderError> override { return {}; }
    void Clear(const ClearCmd &cmd) override { static_cast<void>(cmd); }
    void SetClip(const SetClipCmd &cmd) override { static_cast<void>(cmd); }
    void ResetClip() override {}
    void DrawLine(const DrawLineCmd &cmd) override {
        static_cast<void>(cmd);
        ++m_counts.m_line_count;
    }
    void DrawRect(const DrawRectCmd &cmd) override {
        static_cast<void>(cmd);
        ++m_counts.m_rect_count;
    }
    void DrawCircle(const DrawCircleCmd &cmd) override {
        static_cast<void>(cmd);
        ++m_counts.m_circle_count;
    }
    void DrawPolyline(std::span<const ScreenPoint> points, const StrokeStyle &stroke) override {
        static_cast<void>(points);
        static_cast<void>(stroke);
        ++m_counts.m_polyline_count;
    }
    void DrawPolygon(std::span<const ScreenPoint> points,
                     const FillStyle &fill,
                     const StrokeStyle &stroke) override {
        static_cast<void>(points);
        static_cast<void>(fill);
        static_cast<void>(stroke);
        ++m_counts.m_polygon_count;
    }
    void DrawArcSector(const DrawArcSectorCmd &cmd) override {
        ++m_counts.m_arc_count;
        if (cmd.m_inner_radius <= 0.0) {
            ++m_counts.m_zero_inner_arcs;
        } else {
            ++m_counts.m_hollow_arcs;
        }
    }
    void DrawText(const DrawTextCmd &cmd, std::string_view label) override {
        static_cast<void>(cmd);
        static_cast<void>(label);
        ++m_counts.m_text_count;
    }

    [[nodiscard]] const RenderCounts &Counts() const noexcept { return m_counts; }

private:
    RenderCounts m_counts;
};

[[nodiscard]] ChartConfig make_cfg(std::string_view title,
                                   RenderDimension dim = RenderDimension::DIM_2D,
                                   ThemePreset preset = ThemePreset::MIDNIGHT_PRO) {
    ChartConfig cfg{};
    cfg.m_title = std::string{title};
    cfg.m_theme_preset = preset;
    cfg.m_projection_3d = Extrusion3DConfig{
        .m_dimension = dim,
        .m_depth_pixels = 20.0,
        .m_angle_deg = 32.0,
        .m_top_light_factor = 1.18,
        .m_side_shade_factor = 0.72,
    };
    return cfg;
}

[[nodiscard]] PieSliceSpec make_slice(std::string_view label, double val, bool exploded = false) {
    PieSliceSpec spec{};
    spec.m_label = std::string{label};
    spec.m_value = val;
    spec.m_exploded = exploded;
    return spec;
}

[[nodiscard]] BubblePoint make_bubble(double pos_x,
                                      double pos_y,
                                      double size,
                                      std::string_view label) {
    BubblePoint point{};
    point.m_x = pos_x;
    point.m_y = pos_y;
    point.m_size = size;
    point.m_label = std::string{label};
    return point;
}

[[nodiscard]] GanttTaskSpec make_gantt_task(std::string_view label,
                                            std::string_view group,
                                            double start,
                                            double end,
                                            double progress,
                                            bool milestone,
                                            std::vector<std::size_t> deps) {
    GanttTaskSpec task{};
    task.m_label = std::string{label};
    task.m_group = std::string{group};
    task.m_start = start;
    task.m_end = end;
    task.m_progress = progress;
    task.m_is_milestone = milestone;
    task.m_depends_on = std::move(deps);
    return task;
}

[[nodiscard]] ErrorBarPoint make_err_pt(
    double pos_x, double pos_y, double y_lo, double y_hi, double x_lo = 0.0, double x_hi = 0.0) {
    ErrorBarPoint point{};
    point.m_x = pos_x;
    point.m_y = pos_y;
    point.m_y_err_low = y_lo;
    point.m_y_err_high = y_hi;
    point.m_x_err_low = x_lo;
    point.m_x_err_high = x_hi;
    return point;
}

[[nodiscard]] WaterfallStep make_wf_step(std::string_view label,
                                         double val,
                                         WaterfallStepKind kind) {
    WaterfallStep step{};
    step.m_label = std::string{label};
    step.m_value = val;
    step.m_kind = kind;
    return step;
}

[[nodiscard]] SmithPoint make_smith_pt(double real_p, double imag_p, std::string_view freq = {}) {
    SmithPoint point{};
    point.m_real_part = real_p;
    point.m_imag_part = imag_p;
    point.m_freq_label = std::string{freq};
    return point;
}

[[nodiscard]] FunnelStageSpec make_funnel_stage(std::string_view label, double val) {
    FunnelStageSpec stage{};
    stage.m_label = std::string{label};
    stage.m_value = val;
    return stage;
}

[[nodiscard]] auto render_and_inspect(const IChartBase &chart,
                                      const Viewport &viewport,
                                      FrameList &frame) -> std::expected<RenderCounts, ChartError> {
    if (const auto BUILD_RES = chart.BuildFrame(viewport, frame); !BUILD_RES) {
        return std::unexpected(BUILD_RES.error());
    }
    InspectingRenderer renderer{};
    if (const auto REPLAY_RES = frame.ReplayTo(renderer); !REPLAY_RES) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return renderer.Counts();
}

void test_utilities(TestRunner &runner) {
    // 1. Color ramp & contrast
    const RgbaColor LOW_COL =
        chartplus::utilities::sample_color_ramp(ColorRampPreset::VIRIDIS, 0.0);
    const RgbaColor HI_COL = chartplus::utilities::sample_color_ramp(ColorRampPreset::VIRIDIS, 1.0);
    const RgbaColor NAN_COL =
        chartplus::utilities::sample_color_ramp(ColorRampPreset::CIVIDIS,
                                                std::numeric_limits<double>::quiet_NaN());
    runner.Expect(LOW_COL.m_red != HI_COL.m_red && NAN_COL.m_alpha == 255U,
                  "ColorRamp samples smoothly and clamps NaN safely");
    const RgbaColor ON_LIGHT = chartplus::utilities::contrasting_text_color(RgbaColor{
        .m_red = 240U,
        .m_green = 240U,
        .m_blue = 240U,
        .m_alpha = 255U,
    });
    const RgbaColor ON_DARK = chartplus::utilities::contrasting_text_color(RgbaColor{
        .m_red = 12U,
        .m_green = 16U,
        .m_blue = 24U,
        .m_alpha = 255U,
    });
    runner.Expect(ON_LIGHT.m_red < 40U && ON_DARK.m_red > 220U,
                  "contrasting_text_color selects readable dark/light foreground");

    // 2. Statistics (Boost.Math + Tukey + Silverman KDE)
    const std::array<double, 11U> SAMPLES{
        10.0,
        12.0,
        13.0,
        14.0,
        15.0,
        16.0,
        17.0,
        18.0,
        19.0,
        20.0,
        65.0,
    };
    const auto BOX_RES =
        chartplus::utilities::compute_box_summary(std::span<const double>{SAMPLES}, 1.5);
    runner.Expect(BOX_RES.has_value() && std::abs(BOX_RES->m_median - 16.0) < 1e-9 &&
                      BOX_RES->m_outliers.size() == 1U &&
                      std::abs(BOX_RES->m_outliers.front() - 65.0) < 1e-9,
                  "compute_box_summary computes exact median and Tukey outlier");

    std::array<double, 16U> grid_pts{};
    std::array<double, 16U> kde_out{};
    for (std::size_t idx = 0U; idx < grid_pts.size(); ++idx) {
        grid_pts.at(idx) = 5.0 + (static_cast<double>(idx) * 2.0);
    }
    const auto KDE_RES =
        chartplus::utilities::evaluate_gaussian_kde(std::span<const double>{SAMPLES},
                                                    std::span<const double>{grid_pts},
                                                    std::span<double>{kde_out});
    runner.Expect(KDE_RES.has_value() && *KDE_RES > 0.0,
                  "evaluate_gaussian_kde computes positive density into caller span");

    const std::array<double, 2U> BAD_SAMPLES{
        1.0,
        std::numeric_limits<double>::quiet_NaN(),
    };
    runner.Expect(!chartplus::utilities::compute_box_summary(std::span<const double>{BAD_SAMPLES})
                       .has_value(),
                  "compute_box_summary rejects NaN input");

    // 3. Marching Squares
    const std::array<double, 3U> AXIS_COORDS{
        0.0,
        1.0,
        2.0,
    };
    const std::array<double, 9U> FIELD{
        0.0,
        1.0,
        0.0,
        1.0,
        4.0,
        1.0,
        0.0,
        1.0,
        0.0,
    };
    std::vector<ContourSegment2D> segs{};
    std::vector<ContourCellPolygon> polys{};
    const auto SEG_RES =
        chartplus::utilities::extract_iso_segments(std::span<const double>{AXIS_COORDS},
                                                   std::span<const double>{AXIS_COORDS},
                                                   std::span<const double>{FIELD},
                                                   2.0,
                                                   segs);
    const auto POLY_RES =
        chartplus::utilities::extract_iso_band_polygons(std::span<const double>{AXIS_COORDS},
                                                        std::span<const double>{AXIS_COORDS},
                                                        std::span<const double>{FIELD},
                                                        1.0,
                                                        3.0,
                                                        polys);
    runner.Expect(SEG_RES.has_value() && *SEG_RES >= 4U && POLY_RES.has_value() && *POLY_RES >= 4U,
                  "Marching Squares extracts closed iso-segments and watertight iso-band polygons");

    // 4. RF Smith Math
    const auto MATCHED = chartplus::utilities::impedance_to_gamma(1.0, 0.0);
    const auto SHORT_CKT = chartplus::utilities::impedance_to_gamma(0.0, 0.0);
    const auto ROUNDTRIP_Z = chartplus::utilities::gamma_to_impedance(ReflectionGamma{
        .m_real = 0.2,
        .m_imag = 0.4,
    });
    const auto VSWR_RAD = chartplus::utilities::vswr_to_gamma_radius(2.0);
    const auto SINGULAR = chartplus::utilities::impedance_to_gamma(-1.0, 0.0);
    runner.Expect(MATCHED.has_value() && MATCHED->Magnitude() < 1e-12 && SHORT_CKT.has_value() &&
                      std::abs(SHORT_CKT->m_real + 1.0) < 1e-12 && ROUNDTRIP_Z.has_value() &&
                      VSWR_RAD.has_value() && std::abs(*VSWR_RAD - (1.0 / 3.0)) < 1e-12 &&
                      !SINGULAR.has_value(),
                  "RF Smith math matches exact impedance/Gamma/VSWR identities and guards poles");
}

void test_pie_doughnut_and_cylinder_candlestick(TestRunner &runner,
                                                const Viewport &viewport,
                                                FrameList &frame) {
    // 1. Confirm ChartPie supports BOTH solid closed pie AND hollow doughnut (2D & 3D)
    const std::array<PieSliceSpec, 4U> SLICES{
        make_slice("Compute", 42.0),
        make_slice("Storage", 28.0),
        make_slice("Network", 18.0, true),
        make_slice("Other", 12.0),
    };

    PieChartOptions closed_opts{};
    closed_opts.m_inner_radius_ratio = 0.0;
    ChartPie closed_pie(make_cfg("Closed Pie 3D", RenderDimension::DIM_3D), closed_opts);
    runner.Expect(closed_pie.SetSlices(std::span<const PieSliceSpec>{SLICES}).has_value(),
                  "Closed ChartPie accepts slices");
    const auto CLOSED_COUNTS = render_and_inspect(closed_pie, viewport, frame);
    runner.Expect(CLOSED_COUNTS.has_value() && CLOSED_COUNTS->m_zero_inner_arcs == 4U &&
                      CLOSED_COUNTS->m_hollow_arcs == 0U && CLOSED_COUNTS->m_polygon_count > 16U,
                  "Closed ChartPie emits 4 solid arcs (inner_radius == 0) + 3D shaded walls");

    PieChartOptions donut_opts{};
    donut_opts.m_inner_radius_ratio = 0.56;
    ChartPie hollow_donut(make_cfg("Hollow Doughnut 3D", RenderDimension::DIM_3D), donut_opts);
    hollow_donut.SetCenterLabels("99.98%", "Uptime");
    runner.Expect(hollow_donut.SetSlices(std::span<const PieSliceSpec>{SLICES}).has_value(),
                  "Hollow Doughnut accepts slices");
    const auto DONUT_COUNTS = render_and_inspect(hollow_donut, viewport, frame);
    runner.Expect(
        DONUT_COUNTS.has_value() && DONUT_COUNTS->m_hollow_arcs == 4U &&
            DONUT_COUNTS->m_zero_inner_arcs == 0U && CLOSED_COUNTS.has_value() &&
            DONUT_COUNTS->m_polygon_count > CLOSED_COUNTS->m_polygon_count &&
            DONUT_COUNTS->m_text_count >= CLOSED_COUNTS->m_text_count + 2U,
        "Hollow Doughnut emits 4 annular arcs (inner_radius > 0) + inner 3D walls + KPI center");

    // 2. Verify 3D Candlestick emits smooth shaded cylinders (not flat rectangular prisms)
    const std::array<OhlcSample, 6U> CANDLES{
        OhlcSample{
            .m_open = 100.0,
            .m_high = 106.0,
            .m_low = 98.0,
            .m_close = 104.0,
            .m_label = "09:30",
        },
        OhlcSample{
            .m_open = 104.0,
            .m_high = 109.0,
            .m_low = 102.0,
            .m_close = 107.5,
            .m_label = "10:00",
        },
        OhlcSample{
            .m_open = 107.5,
            .m_high = 108.5,
            .m_low = 101.0,
            .m_close = 102.0,
            .m_label = "10:30",
        },
        OhlcSample{
            .m_open = 102.0,
            .m_high = 105.0,
            .m_low = 99.5,
            .m_close = 104.5,
            .m_label = "11:00",
        },
        OhlcSample{
            .m_open = 104.5,
            .m_high = 111.0,
            .m_low = 104.0,
            .m_close = 110.0,
            .m_label = "11:30",
        },
        OhlcSample{
            .m_open = 110.0,
            .m_high = 112.0,
            .m_low = 106.0,
            .m_close = 108.0,
            .m_label = "12:00",
        },
    };
    ChartCandlestick cyl_candle(make_cfg("3D Smooth Cylinder Candles", RenderDimension::DIM_3D));
    runner.Expect(cyl_candle.SetSamples(std::span<const OhlcSample>{CANDLES}).has_value(),
                  "3D Cylinder Candlestick accepts OHLC bars");
    const auto CYL_COUNTS = render_and_inspect(cyl_candle, viewport, frame);
    // 6 candles * (12 curved barrel strips + 1 elliptical top cap) = 78+ polygons (vs 12 for boxes)
    runner.Expect(
        CYL_COUNTS.has_value() && CYL_COUNTS->m_polygon_count >= 78U &&
            CYL_COUNTS->m_line_count >= 12U,
        "3D Candlestick renders smooth 12-strip shaded cylinders + elliptical top caps + wicks");
}

void test_financial_charts(TestRunner &runner, const Viewport &viewport, FrameList &frame) {
    const std::array<OhlcSample, 8U> RAW_OHLC{
        OhlcSample{
            .m_open = 100.0,
            .m_high = 104.0,
            .m_low = 99.0,
            .m_close = 103.0,
            .m_label = "D1",
        },
        OhlcSample{
            .m_open = 103.0,
            .m_high = 108.0,
            .m_low = 102.0,
            .m_close = 107.0,
            .m_label = "D2",
        },
        OhlcSample{
            .m_open = 107.0,
            .m_high = 111.0,
            .m_low = 105.0,
            .m_close = 110.0,
            .m_label = "D3",
        },
        OhlcSample{
            .m_open = 110.0,
            .m_high = 112.0,
            .m_low = 106.0,
            .m_close = 107.0,
            .m_label = "D4",
        },
        OhlcSample{
            .m_open = 107.0,
            .m_high = 108.0,
            .m_low = 101.0,
            .m_close = 102.0,
            .m_label = "D5",
        },
        OhlcSample{
            .m_open = 102.0,
            .m_high = 103.5,
            .m_low = 97.0,
            .m_close = 98.0,
            .m_label = "D6",
        },
        OhlcSample{
            .m_open = 98.0,
            .m_high = 105.0,
            .m_low = 97.5,
            .m_close = 104.0,
            .m_label = "D7",
        },
        OhlcSample{
            .m_open = 104.0,
            .m_high = 112.0,
            .m_low = 103.0,
            .m_close = 111.0,
            .m_label = "D8",
        },
    };

    // 1. Heikin-Ashi (2D + 3D smooth cylinders)
    ChartHeikinAshi ha_chart(make_cfg("Heikin-Ashi 3D", RenderDimension::DIM_3D),
                             HeikinAshiOptions{});
    runner.Expect(ha_chart.SetSamples(std::span<const OhlcSample>{RAW_OHLC}).has_value() &&
                      ha_chart.SampleCount() == 8U,
                  "ChartHeikinAshi derives 8 smoothed candles");
    const auto HA_BARS = ha_chart.ComputedCandles();
    runner.Expect(std::abs(HA_BARS.front().m_close - 101.5) < 1e-9 &&
                      std::abs(std::next(HA_BARS.begin(), 1)->m_open - 101.5) < 1e-9,
                  "ChartHeikinAshi satisfies exact recursive HA formula");
    const auto HA_COUNTS = render_and_inspect(ha_chart, viewport, frame);
    runner.Expect(HA_COUNTS.has_value() && HA_COUNTS->m_polygon_count >= 104U,
                  "ChartHeikinAshi renders smooth 3D cylinders cleanly");

    // 2. Renko (fixed & ATR)
    RenkoOptions renko_opts{};
    renko_opts.m_sizing_mode = RenkoSizingMode::FIXED_BRICK_SIZE;
    renko_opts.m_brick_size = 2.0;
    ChartRenko renko(make_cfg("Renko 3D", RenderDimension::DIM_3D), renko_opts);
    runner.Expect(renko.SetSamples(std::span<const OhlcSample>{RAW_OHLC}).has_value() &&
                      renko.BrickCount() >= 5U,
                  "ChartRenko synthesizes bricks from OHLC series");
    const auto RENKO_COUNTS = render_and_inspect(renko, viewport, frame);
    runner.Expect(RENKO_COUNTS.has_value() && RENKO_COUNTS->m_polygon_count >= 10U,
                  "ChartRenko renders 3D bricks cleanly");

    renko_opts.m_sizing_mode = RenkoSizingMode::ATR_PERIOD;
    renko_opts.m_atr_period = 5U;
    runner.Expect(renko.SetOptions(renko_opts).has_value() && renko.EffectiveBrickSize() > 0.0,
                  "ChartRenko ATR auto-sizing computes positive brick height");

    // 3. Kagi (Yang/Yin reversal)
    const std::array<double, 12U> KAGI_PRICES{
        100.0,
        106.0,
        112.0,
        105.0,
        99.0,
        94.0,
        101.0,
        109.0,
        116.0,
        108.0,
        100.0,
        115.0,
    };
    KagiOptions kagi_opts{};
    kagi_opts.m_reversal_mode = KagiReversalMode::FIXED_AMOUNT;
    kagi_opts.m_reversal_value = 5.0;
    ChartKagi kagi(make_cfg("Kagi Reversal"), kagi_opts);
    runner.Expect(kagi.SetPrices(std::span<const double>{KAGI_PRICES}).has_value() &&
                      kagi.SegmentCount() >= 4U,
                  "ChartKagi synthesizes Yang/Yin reversal legs");
    const auto KAGI_COUNTS = render_and_inspect(kagi, viewport, frame);
    runner.Expect(KAGI_COUNTS.has_value() && KAGI_COUNTS->m_line_count >= 8U,
                  "ChartKagi renders Yang/Yin legs and inflection connectors");

    // 4. Horizontal Volume Profile (POC + Value Area)
    const std::array<OhlcVolumeSample, 6U> VOL_BARS{
        OhlcVolumeSample{
            .m_open = 100.0,
            .m_high = 104.0,
            .m_low = 99.0,
            .m_close = 103.0,
            .m_volume = 1200.0,
        },
        OhlcVolumeSample{
            .m_open = 103.0,
            .m_high = 106.0,
            .m_low = 102.0,
            .m_close = 105.0,
            .m_volume = 3500.0,
        },
        OhlcVolumeSample{
            .m_open = 105.0,
            .m_high = 106.5,
            .m_low = 103.5,
            .m_close = 104.0,
            .m_volume = 5200.0,
        },
        OhlcVolumeSample{
            .m_open = 104.0,
            .m_high = 105.5,
            .m_low = 102.5,
            .m_close = 105.0,
            .m_volume = 4800.0,
        },
        OhlcVolumeSample{
            .m_open = 105.0,
            .m_high = 109.0,
            .m_low = 104.5,
            .m_close = 108.0,
            .m_volume = 1600.0,
        },
        OhlcVolumeSample{
            .m_open = 108.0,
            .m_high = 110.0,
            .m_low = 107.0,
            .m_close = 107.5,
            .m_volume = 900.0,
        },
    };
    VolumeProfileOptions vp_opts{};
    vp_opts.m_row_count = 16U;
    vp_opts.m_anchor = VolumeProfileAnchor::RIGHT;
    ChartVolumeProfile vp_chart(make_cfg("Volume Profile"), vp_opts);
    runner.Expect(vp_chart.SetBars(std::span<const OhlcVolumeSample>{VOL_BARS}).has_value() &&
                      vp_chart.BinCount() == 16U &&
                      vp_chart.Stats().m_value_area_low <= vp_chart.Stats().m_poc_price &&
                      vp_chart.Stats().m_poc_price <= vp_chart.Stats().m_value_area_high,
                  "ChartVolumeProfile computes ordered VAL <= POC <= VAH");
    const auto VP_COUNTS = render_and_inspect(vp_chart, viewport, frame);
    runner.Expect(VP_COUNTS.has_value() && VP_COUNTS->m_rect_count >= 16U,
                  "ChartVolumeProfile renders horizontal Buy/Sell bars + POC/VA lines");
}

void test_statistical_charts(TestRunner &runner, const Viewport &viewport, FrameList &frame) {
    const std::array<double, 12U> DIST_A{
        18.0,
        20.0,
        21.0,
        22.0,
        22.5,
        23.0,
        24.0,
        24.5,
        25.0,
        26.0,
        27.0,
        42.0,
    };
    const std::array<double, 12U> DIST_B{
        25.0,
        27.0,
        29.0,
        30.0,
        31.0,
        31.5,
        32.0,
        33.0,
        34.0,
        35.0,
        37.0,
        39.0,
    };

    // 1. Box-and-Whisker (notched + outliers)
    BoxWhiskerOptions box_opts{};
    box_opts.m_notched = true;
    ChartBoxWhisker box(make_cfg("Box & Whisker"), box_opts);
    runner.Expect(
        box.AddGroupFromSamples("Control", std::span<const double>{DIST_A}).has_value() &&
            box.AddGroupFromSamples("Variant", std::span<const double>{DIST_B}).has_value(),
        "ChartBoxWhisker computes Tukey groups from raw samples");
    const auto BOX_COUNTS = render_and_inspect(box, viewport, frame);
    runner.Expect(BOX_COUNTS.has_value() && BOX_COUNTS->m_polygon_count >= 4U &&
                      BOX_COUNTS->m_circle_count >= 1U,
                  "ChartBoxWhisker renders notched polygons, mean diamonds, and outliers");

    // 2. Violin (KDE + inner box + 3D)
    ChartViolin violin(make_cfg("Violin KDE 3D", RenderDimension::DIM_3D), ViolinOptions{});
    runner.Expect(
        violin.AddGroupFromSamples("Cluster A", std::span<const double>{DIST_A}).has_value() &&
            violin.AddGroupFromSamples("Cluster B", std::span<const double>{DIST_B}).has_value(),
        "ChartViolin computes Silverman Gaussian KDE curves");
    const auto VIOLIN_COUNTS = render_and_inspect(violin, viewport, frame);
    runner.Expect(VIOLIN_COUNTS.has_value() && VIOLIN_COUNTS->m_polygon_count >= 4U &&
                      VIOLIN_COUNTS->m_circle_count >= 2U,
                  "ChartViolin renders 3D mirrored KDE polygons + inner box + median dots");

    // 3. 3-Variable Bubble (3D glossy spheres)
    BubbleOptions bub_opts{};
    bub_opts.m_color_by_size = true;
    bub_opts.m_show_labels = true;
    ChartBubble bubble(make_cfg("3-Var Bubble 3D", RenderDimension::DIM_3D), bub_opts);
    const std::array<BubblePoint, 5U> BUBBLES{
        make_bubble(1.0, 2.0, 15.0, "A"),
        make_bubble(2.5, 5.0, 80.0, "B"),
        make_bubble(4.0, 3.5, 45.0, "C"),
        make_bubble(6.0, 7.2, 120.0, "D"),
        make_bubble(7.5, 4.0, 30.0, "E"),
    };
    BubbleSeriesSpec bub_spec{};
    bub_spec.m_name = "Markets";
    runner.Expect(bubble.AddSeries(bub_spec, std::span<const BubblePoint>{BUBBLES}).has_value(),
                  "ChartBubble accepts 3-variable bubble series");
    const auto BUB_COUNTS = render_and_inspect(bubble, viewport, frame);
    runner.Expect(BUB_COUNTS.has_value() && BUB_COUNTS->m_circle_count >= 15U,
                  "ChartBubble renders 3D layered glossy spheres");

    // 4. Contour (Marching Squares filled iso-bands + iso-lines)
    constexpr std::size_t GRID_N = 12U;
    std::vector<double> z_field(GRID_N * GRID_N, 0.0);
    for (std::size_t row = 0U; row < GRID_N; ++row) {
        for (std::size_t col = 0U; col < GRID_N; ++col) {
            const double NORM_X = (static_cast<double>(col) / 5.5) - 1.0;
            const double NORM_Y = (static_cast<double>(row) / 5.5) - 1.0;
            z_field.at((row * GRID_N) + col) = std::exp(-((NORM_X * NORM_X) + (NORM_Y * NORM_Y)));
        }
    }
    ContourOptions cnt_opts{};
    cnt_opts.m_level_count = 8U;
    cnt_opts.m_render_mode = ContourRenderMode::FILLED_AND_LINES;
    ChartContour contour(make_cfg("Gaussian Contour"), cnt_opts);
    runner.Expect(contour.SetUniformGrid(GRID_N, GRID_N, -2.0, 2.0, -2.0, 2.0, z_field).has_value(),
                  "ChartContour accepts 12x12 scalar field");
    const auto CNT_COUNTS = render_and_inspect(contour, viewport, frame);
    runner.Expect(CNT_COUNTS.has_value() && CNT_COUNTS->m_polygon_count >= 50U &&
                      CNT_COUNTS->m_line_count >= 40U,
                  "ChartContour emits filled Marching Squares bands + crisp iso-lines");

    // 5. Radar / Spider
    RadarOptions radar_opts{};
    radar_opts.m_grid_shape = RadarGridShape::POLYGON;
    ChartRadar radar(make_cfg("Radar Spider"), radar_opts);
    const std::array<RadarAxisSpec, 5U> AXES{
        RadarAxisSpec{
            .m_label = "Speed",
            .m_min_value = 0.0,
            .m_max_value = 100.0,
        },
        RadarAxisSpec{
            .m_label = "Security",
            .m_min_value = 0.0,
            .m_max_value = 100.0,
        },
        RadarAxisSpec{
            .m_label = "Memory",
            .m_min_value = 0.0,
            .m_max_value = 100.0,
        },
        RadarAxisSpec{
            .m_label = "Aesthetics",
            .m_min_value = 0.0,
            .m_max_value = 100.0,
        },
        RadarAxisSpec{
            .m_label = "Portability",
            .m_min_value = 0.0,
            .m_max_value = 100.0,
        },
    };
    runner.Expect(radar.SetAxes(std::span<const RadarAxisSpec>{AXES}).has_value(),
                  "ChartRadar accepts 5 spoke axes");
    RadarSeriesSpec radar_ser{};
    radar_ser.m_name = "Chartplus";
    radar_ser.m_values = {
        96.0,
        98.0,
        95.0,
        94.0,
        97.0,
    };
    runner.Expect(radar.AddSeries(std::move(radar_ser)).has_value(),
                  "ChartRadar accepts multivariate series");
    const auto RADAR_COUNTS = render_and_inspect(radar, viewport, frame);
    runner.Expect(RADAR_COUNTS.has_value() && RADAR_COUNTS->m_polygon_count >= 6U &&
                      RADAR_COUNTS->m_circle_count == 5U,
                  "ChartRadar emits spider web rings, spoke axes, and series polygon");
}

void test_engineering_charts(TestRunner &runner, const Viewport &viewport, FrameList &frame) {
    // 1. Gantt Timeline
    GanttOptions gantt_opts{};
    gantt_opts.m_now_marker_x = 12.0;
    ChartGantt gantt(make_cfg("Project Gantt"), gantt_opts);
    const std::array<GanttTaskSpec, 4U> TASKS{
        make_gantt_task("Architecture", "Core", 0.0, 6.0, 1.0, false, {}),
        make_gantt_task("Kernels",
                        "Core",
                        5.0,
                        15.0,
                        0.75,
                        false,
                        {
                            0U,
                        }),
        make_gantt_task("Sanitizers",
                        "QA",
                        13.0,
                        20.0,
                        0.40,
                        false,
                        {
                            1U,
                        }),
        make_gantt_task("v0.2 Release",
                        "QA",
                        20.0,
                        20.0,
                        1.0,
                        true,
                        {
                            2U,
                        }),
    };
    runner.Expect(gantt.SetTasks(std::span<const GanttTaskSpec>{TASKS}).has_value(),
                  "ChartGantt accepts tasks, dependencies, and milestone");
    const auto GANTT_COUNTS = render_and_inspect(gantt, viewport, frame);
    runner.Expect(GANTT_COUNTS.has_value() && GANTT_COUNTS->m_rect_count >= 6U &&
                      GANTT_COUNTS->m_polyline_count >= 3U && GANTT_COUNTS->m_polygon_count >= 1U,
                  "ChartGantt renders progress bars, dependency elbows, and milestone diamond");

    // 2. Error-Bar + Confidence Band
    ChartErrorBar err_chart(make_cfg("Measurement Error Bars"), ErrorBarOptions{});
    const std::array<ErrorBarPoint, 5U> ERR_PTS{
        make_err_pt(1.0, 10.0, 1.2, 1.5, 0.1, 0.1),
        make_err_pt(2.0, 14.0, 1.8, 1.4),
        make_err_pt(3.0, 13.0, 1.0, 2.0),
        make_err_pt(4.0, 18.0, 2.1, 1.6),
        make_err_pt(5.0, 21.0, 1.5, 1.9),
    };
    ErrorBarSeriesSpec err_spec{};
    err_spec.m_name = "Sensor A";
    err_spec.m_connect_line = true;
    err_spec.m_show_confidence_band = true;
    runner.Expect(
        err_chart.AddSeries(err_spec, std::span<const ErrorBarPoint>{ERR_PTS}).has_value(),
        "ChartErrorBar accepts asymmetric X/Y error points");
    const auto ERR_COUNTS = render_and_inspect(err_chart, viewport, frame);
    runner.Expect(ERR_COUNTS.has_value() && ERR_COUNTS->m_polygon_count >= 1U &&
                      ERR_COUNTS->m_circle_count == 5U && ERR_COUNTS->m_line_count >= 18U,
                  "ChartErrorBar emits confidence ribbon, whiskers with T-caps, and markers");

    // 3. Horizon (multi-lane folded bands)
    HorizonOptions hor_opts{};
    hor_opts.m_band_count = 4U;
    hor_opts.m_negative_mode = HorizonNegativeMode::MIRROR;
    ChartHorizon horizon(make_cfg("Telemetry Horizon"), hor_opts);
    std::vector<DataPoint2D> wave_a{};
    std::vector<DataPoint2D> wave_b{};
    for (std::size_t idx = 0U; idx < 40U; ++idx) {
        const auto TIME_VAL = static_cast<double>(idx);
        wave_a.push_back(DataPoint2D{
            .m_x = TIME_VAL,
            .m_y = std::sin(TIME_VAL * 0.25) * 10.0,
        });
        wave_b.push_back(DataPoint2D{
            .m_x = TIME_VAL,
            .m_y = std::cos(TIME_VAL * 0.20) * 8.0,
        });
    }
    runner.Expect(horizon.AddSeries("CPU Drift", wave_a).has_value() &&
                      horizon.AddSeries("Net Latency", wave_b).has_value(),
                  "ChartHorizon accepts multiple telemetry lanes");
    const auto HOR_COUNTS = render_and_inspect(horizon, viewport, frame);
    runner.Expect(HOR_COUNTS.has_value() && HOR_COUNTS->m_polygon_count >= 8U,
                  "ChartHorizon emits folded positive/negative intensity bands");

    // 4. Waterfall (3D variance bridge)
    ChartWaterfall waterfall(make_cfg("EBITDA Waterfall 3D", RenderDimension::DIM_3D),
                             WaterfallOptions{});
    const std::array<WaterfallStep, 6U> WF_STEPS{
        make_wf_step("Revenue", 120.0, WaterfallStepKind::DELTA),
        make_wf_step("COGS", -42.0, WaterfallStepKind::DELTA),
        make_wf_step("Gross", 0.0, WaterfallStepKind::SUBTOTAL),
        make_wf_step("R&D", -18.0, WaterfallStepKind::DELTA),
        make_wf_step("Grant", 9.0, WaterfallStepKind::DELTA),
        make_wf_step("Net", 0.0, WaterfallStepKind::TOTAL),
    };
    runner.Expect(waterfall.SetSteps(std::span<const WaterfallStep>{WF_STEPS}).has_value(),
                  "ChartWaterfall accepts delta/subtotal/total steps");
    const auto WF_COUNTS = render_and_inspect(waterfall, viewport, frame);
    runner.Expect(WF_COUNTS.has_value() && WF_COUNTS->m_polygon_count >= 12U,
                  "ChartWaterfall renders 3D variance bars + dashed connectors");

    // 5. Polar (antenna cardioid pattern)
    PolarOptions pol_opts{};
    pol_opts.m_angle_unit = PolarAngleUnit::DEGREES;
    pol_opts.m_direction = PolarDirection::CLOCKWISE;
    pol_opts.m_zero_angle_deg = -90.0;
    ChartPolar polar(make_cfg("Antenna Polar Pattern"), pol_opts);
    std::vector<PolarPoint> cardioid{};
    for (std::size_t deg = 0U; deg < 360U; deg += 15U) {
        const auto ANG = static_cast<double>(deg);
        const double RAD = 1.0 + std::cos(ANG * (std::numbers::pi / 180.0));
        cardioid.push_back(PolarPoint{
            .m_angle = ANG,
            .m_radius = RAD,
        });
    }
    PolarSeriesSpec pol_spec{};
    pol_spec.m_name = "Gain dBi";
    pol_spec.m_close_loop = true;
    pol_spec.m_fill_area = true;
    runner.Expect(polar.AddSeries(pol_spec, cardioid).has_value(),
                  "ChartPolar accepts polar pattern series");
    const auto POL_COUNTS = render_and_inspect(polar, viewport, frame);
    runner.Expect(POL_COUNTS.has_value() && POL_COUNTS->m_circle_count >= 5U &&
                      POL_COUNTS->m_polygon_count >= 1U,
                  "ChartPolar renders concentric range rings, spokes, and filled lobe");

    // 6. Smith Chart (RF S11 sweep + Admittance overlay + VSWR circles)
    SmithOptions smith_opts{};
    smith_opts.m_show_admittance_grid = true;
    smith_opts.m_vswr_circles = {
        1.5,
        2.0,
    };
    ChartSmith smith(make_cfg("RF S11 Smith Chart"), smith_opts);
    const std::array<SmithPoint, 5U> S11_SWEEP{
        make_smith_pt(0.5, -0.8, "1.0G"),
        make_smith_pt(0.8, -0.3),
        make_smith_pt(1.0, 0.0, "2.4G"),
        make_smith_pt(1.4, 0.5),
        make_smith_pt(2.0, 1.1, "5.0G"),
    };
    SmithTraceSpec smith_spec{};
    smith_spec.m_name = "S11 Match";
    smith_spec.m_input_mode = SmithInputMode::NORMALIZED_IMPEDANCE;
    runner.Expect(smith.AddTrace(smith_spec, std::span<const SmithPoint>{S11_SWEEP}).has_value(),
                  "ChartSmith accepts normalized impedance S11 sweep");
    const auto SMITH_COUNTS = render_and_inspect(smith, viewport, frame);
    runner.Expect(
        SMITH_COUNTS.has_value() && SMITH_COUNTS->m_circle_count >= 13U &&
            SMITH_COUNTS->m_polyline_count >= 21U,
        "ChartSmith renders constant-r circles, constant-x arcs, VSWR circles, and S11 trace");

    // 7. Funnel (3D tapered conversion pipeline)
    FunnelOptions fun_opts{};
    fun_opts.m_style = FunnelStyle::TAPERED;
    ChartFunnel funnel(make_cfg("Sales Pipeline 3D", RenderDimension::DIM_3D), fun_opts);
    const std::array<FunnelStageSpec, 4U> STAGES{
        make_funnel_stage("Visits", 10000.0),
        make_funnel_stage("Signups", 3400.0),
        make_funnel_stage("Trials", 1450.0),
        make_funnel_stage("Paid", 520.0),
    };
    runner.Expect(funnel.SetStages(std::span<const FunnelStageSpec>{STAGES}).has_value(),
                  "ChartFunnel accepts conversion stages");
    const auto FUN_COUNTS = render_and_inspect(funnel, viewport, frame);
    runner.Expect(FUN_COUNTS.has_value() && FUN_COUNTS->m_polygon_count >= 12U,
                  "ChartFunnel renders 3D tapered stage trapezoids and conversion labels");
}

void test_security_and_invalid_inputs(TestRunner &runner) {
    const double NAN_VAL = std::numeric_limits<double>::quiet_NaN();

    // Renko micro-brick OOM cap guard
    RenkoOptions tiny_renko{};
    tiny_renko.m_brick_size = 1e-6;
    ChartRenko renko_guard(make_cfg("Renko Guard"), tiny_renko);
    const std::array<double, 2U> HUGE_JUMP{
        0.0,
        1000.0,
    };
    runner.Expect(!renko_guard.SetPrices(std::span<const double>{HUGE_JUMP}).has_value(),
                  "ChartRenko rejects pathological micro-brick OOM explosion");

    // Contour rows * cols overflow guard
    ChartContour cnt_guard(make_cfg("Contour Guard"));
    constexpr std::size_t HALF_MAX = (std::numeric_limits<std::size_t>::max() / 2U) + 1U;
    const std::array<double, 4U> DUMMY_Z{
        1.0,
        2.0,
        3.0,
        4.0,
    };
    runner.Expect(!cnt_guard.SetUniformGrid(HALF_MAX, 2U, 0.0, 1.0, 0.0, 1.0, DUMMY_Z).has_value(),
                  "ChartContour rejects rows * cols integer overflow");

    // Radar < 3 axes guard
    ChartRadar radar_guard(make_cfg("Radar Guard"));
    const std::array<RadarAxisSpec, 2U> TOO_FEW_AXES{
        RadarAxisSpec{
            .m_label = "A",
            .m_min_value = 0.0,
            .m_max_value = 10.0,
        },
        RadarAxisSpec{
            .m_label = "B",
            .m_min_value = 0.0,
            .m_max_value = 10.0,
        },
    };
    runner.Expect(!radar_guard.SetAxes(std::span<const RadarAxisSpec>{TOO_FEW_AXES}).has_value(),
                  "ChartRadar rejects fewer than 3 spoke axes");

    // Smith invalid VSWR < 1.0 guard & pole z = -1 guard
    ChartSmith smith_guard(make_cfg("Smith Guard"));
    SmithOptions bad_vswr{};
    bad_vswr.m_vswr_circles = {
        0.5,
    };
    runner.Expect(!smith_guard.SetOptions(bad_vswr).has_value(),
                  "ChartSmith rejects VSWR circle < 1.0");
    const std::array<SmithPoint, 1U> POLE_PT{
        make_smith_pt(-1.0, 0.0),
    };
    SmithTraceSpec pole_spec{};
    pole_spec.m_name = "Pole";
    runner.Expect(
        !smith_guard.AddTrace(pole_spec, std::span<const SmithPoint>{POLE_PT}).has_value(),
        "ChartSmith rejects singular impedance z = -1");

    // Gantt invalid end <= start and Bubble negative size / NaN guards
    ChartGantt gantt_guard(make_cfg("Gantt Guard"));
    runner.Expect(
        !gantt_guard.AddTask(make_gantt_task("Bad", "X", 10.0, 5.0, 0.5, false, {})).has_value(),
        "ChartGantt rejects non-milestone task with end <= start");

    ChartBubble bub_guard(make_cfg("Bubble Guard"));
    const std::array<BubblePoint, 1U> NEG_BUB{
        make_bubble(1.0, 2.0, -5.0, "Neg"),
    };
    runner.Expect(
        !bub_guard.AddSeries(BubbleSeriesSpec{}, std::span<const BubblePoint>{NEG_BUB}).has_value(),
        "ChartBubble rejects negative bubble size");

    ChartErrorBar err_guard(make_cfg("Error Guard"));
    const std::array<ErrorBarPoint, 1U> BAD_ERR{
        make_err_pt(1.0, NAN_VAL, 1.0, 1.0),
    };
    runner.Expect(!err_guard
                       .AddSeries(ErrorBarSeriesSpec{}, std::span<const ErrorBarPoint>{BAD_ERR})
                       .has_value(),
                  "ChartErrorBar rejects NaN coordinate");

    ChartFunnel fun_guard(make_cfg("Funnel Guard"));
    runner.Expect(!fun_guard.AddStage(make_funnel_stage("Negative", -10.0)).has_value(),
                  "ChartFunnel rejects negative stage value");
}

void test_sankey_treemap_and_calendar_heatmap(TestRunner &runner,
                                              const Viewport &vp,
                                              FrameList &frame) {
    using namespace chartplus::kernel;
    // 1. ChartSankey
    {
        ChartSankey sankey(make_cfg("Energy Flow Sankey"));
        runner.Expect(!sankey.HasCartesianAxes(), "ChartSankey has no Cartesian axes");

        const std::array<SankeyNodeSpec, 6U> NODES{
            SankeyNodeSpec{.m_id = "solar", .m_label = "Solar"},
            SankeyNodeSpec{.m_id = "wind", .m_label = "Wind"},
            SankeyNodeSpec{.m_id = "grid", .m_label = "Grid"},
            SankeyNodeSpec{.m_id = "battery", .m_label = "Storage"},
            SankeyNodeSpec{.m_id = "homes", .m_label = "Residential"},
            SankeyNodeSpec{.m_id = "industry", .m_label = "Industrial"},
        };
        const std::array<SankeyLinkSpec, 7U> LINKS{
            SankeyLinkSpec{.m_source_id = "solar", .m_target_id = "grid", .m_value = 42.0},
            SankeyLinkSpec{.m_source_id = "solar", .m_target_id = "battery", .m_value = 18.0},
            SankeyLinkSpec{.m_source_id = "wind", .m_target_id = "grid", .m_value = 35.0},
            SankeyLinkSpec{.m_source_id = "wind", .m_target_id = "battery", .m_value = 15.0},
            SankeyLinkSpec{.m_source_id = "battery", .m_target_id = "grid", .m_value = 25.0},
            SankeyLinkSpec{.m_source_id = "grid", .m_target_id = "homes", .m_value = 58.0},
            SankeyLinkSpec{.m_source_id = "grid", .m_target_id = "industry", .m_value = 44.0},
        };
        runner.Expect(sankey.SetGraph(NODES, LINKS).has_value(), "ChartSankey accepts valid DAG");
        runner.Expect(sankey.GetLegendEntries().size() == 2U,
                      "ChartSankey exposes layer-0 source nodes in legend");
        runner.Expect(sankey.BuildFrame(vp, frame).has_value() && !frame.IsEmpty(),
                      "ChartSankey renders non-empty frame");

        // Color modes & legend toggle
        SankeyOptions opts = sankey.GetOptions();
        opts.m_color_mode = SankeyLinkColorMode::GRADIENT_MIDPOINT;
        sankey.SetOptions(opts);
        runner.Expect(sankey.BuildFrame(vp, frame).has_value(),
                      "ChartSankey renders GRADIENT_MIDPOINT links");
        runner.Expect(sankey.SetLegendItemVisible(0U, false).has_value(),
                      "ChartSankey toggles legend item visibility");
        runner.Expect(!sankey.GetLegendEntries()[0U].m_visible,
                      "ChartSankey legend reflects hidden source node");
        runner.Expect(sankey.BuildFrame(vp, frame).has_value(),
                      "ChartSankey renders with hidden source node");

        // Cycle & invalid link guards
        ChartSankey bad_sankey(make_cfg("Bad Sankey"));
        const std::array<SankeyNodeSpec, 2U> CYC_NODES{
            SankeyNodeSpec{.m_id = "a"},
            SankeyNodeSpec{.m_id = "b"},
        };
        const std::array<SankeyLinkSpec, 2U> CYC_LINKS{
            SankeyLinkSpec{.m_source_id = "a", .m_target_id = "b", .m_value = 5.0},
            SankeyLinkSpec{.m_source_id = "b", .m_target_id = "a", .m_value = 3.0},
        };
        runner.Expect(!bad_sankey.SetGraph(CYC_NODES, CYC_LINKS).has_value(),
                      "ChartSankey rejects cyclic graphs");
        runner.Expect(
            !bad_sankey
                 .AddLink(SankeyLinkSpec{.m_source_id = "a", .m_target_id = "a", .m_value = 1.0})
                 .has_value(),
            "ChartSankey rejects self-loop link");
        runner.Expect(
            !bad_sankey
                 .AddLink(SankeyLinkSpec{.m_source_id = "a", .m_target_id = "b", .m_value = -2.0})
                 .has_value(),
            "ChartSankey rejects non-positive flow link");
    }

    // 2. ChartTreemap
    {
        ChartTreemap treemap(make_cfg("Cloud Spend Treemap"));
        runner.Expect(!treemap.HasCartesianAxes(), "ChartTreemap has no Cartesian axes");

        const std::array<TreemapNodeSpec, 7U> NODES{
            TreemapNodeSpec{.m_id = "compute", .m_label = "Compute"},
            TreemapNodeSpec{.m_id = "storage", .m_label = "Storage"},
            TreemapNodeSpec{.m_id = "network", .m_label = "Network", .m_value = 18.0},
            TreemapNodeSpec{
                .m_id = "k8s", .m_parent_id = "compute", .m_label = "K8s", .m_value = 45.0},
            TreemapNodeSpec{
                .m_id = "gpu", .m_parent_id = "compute", .m_label = "GPU", .m_value = 32.0},
            TreemapNodeSpec{
                .m_id = "obj", .m_parent_id = "storage", .m_label = "Object", .m_value = 24.0},
            TreemapNodeSpec{
                .m_id = "sql", .m_parent_id = "storage", .m_label = "SQL", .m_value = 16.0},
        };
        runner.Expect(treemap.SetNodes(NODES).has_value(), "ChartTreemap accepts valid hierarchy");
        runner.Expect(treemap.GetLegendEntries().size() == 3U,
                      "ChartTreemap exposes top-level roots in legend");
        runner.Expect(treemap.BuildFrame(vp, frame).has_value() && !frame.IsEmpty(),
                      "ChartTreemap renders non-empty squarified frame");
        runner.Expect(treemap.SetLegendItemVisible(1U, false).has_value(),
                      "ChartTreemap toggles root branch visibility via legend");
        runner.Expect(!treemap.GetLegendEntries()[1U].m_visible,
                      "ChartTreemap legend reflects hidden root branch");
        runner.Expect(treemap.BuildFrame(vp, frame).has_value(),
                      "ChartTreemap renders cleanly with hidden root branch");

        // Cycle & negative guards
        ChartTreemap bad_tm(make_cfg("Bad Treemap"));
        const std::array<TreemapNodeSpec, 2U> CYC_TM{
            TreemapNodeSpec{.m_id = "x", .m_parent_id = "y", .m_value = 10.0},
            TreemapNodeSpec{.m_id = "y", .m_parent_id = "x", .m_value = 10.0},
        };
        runner.Expect(!bad_tm.SetNodes(CYC_TM).has_value(),
                      "ChartTreemap rejects cyclic hierarchy");
        runner.Expect(!bad_tm.AddNode(TreemapNodeSpec{.m_id = "neg", .m_value = -1.0}).has_value(),
                      "ChartTreemap rejects negative values");
    }

    // 3. ChartCalendarHeatmap
    {
        ChartCalendarHeatmap cal(make_cfg("2026 Activity Calendar"));
        runner.Expect(!cal.HasCartesianAxes(), "ChartCalendarHeatmap has no Cartesian axes");

        std::vector<CalendarDaySample> samples;
        samples.reserve(90U);
        for (std::uint8_t month = 1U; month <= 3U; ++month) {
            const std::uint8_t DAYS_IN_M = (month == 2U) ? 28U : 31U;
            for (std::uint8_t day = 1U; day <= DAYS_IN_M; ++day) {
                samples.push_back(CalendarDaySample{
                    .m_year = 2026,
                    .m_month = month,
                    .m_day = day,
                    .m_value = static_cast<double>((static_cast<int>(month) * 7 + day) % 15),
                });
            }
        }
        runner.Expect(cal.SetSamples(samples).has_value(),
                      "ChartCalendarHeatmap accepts valid Gregorian dates");
        runner.Expect(cal.GetLegendEntries().size() == 5U,
                      "ChartCalendarHeatmap provides 5-step intensity legend");
        runner.Expect(cal.BuildFrame(vp, frame).has_value() && !frame.IsEmpty(),
                      "ChartCalendarHeatmap renders non-empty grid");

        CalendarHeatmapOptions mon_opts = cal.GetOptions();
        mon_opts.m_week_starts_monday = true;
        mon_opts.m_color_ramp = CalendarColorRamp::VIRIDIS;
        cal.SetOptions(mon_opts);
        runner.Expect(cal.BuildFrame(vp, frame).has_value(),
                      "ChartCalendarHeatmap renders Monday-first Viridis ramp");

        // Leap-year & invalid date guards
        ChartCalendarHeatmap leap_cal(make_cfg("Leap Calendar"));
        runner.Expect(leap_cal
                          .AddSample(CalendarDaySample{
                              .m_year = 2024, .m_month = 2U, .m_day = 29U, .m_value = 5.0})
                          .has_value(),
                      "ChartCalendarHeatmap accepts valid leap day 2024-02-29");
        runner.Expect(!leap_cal
                           .AddSample(CalendarDaySample{
                               .m_year = 2025, .m_month = 2U, .m_day = 29U, .m_value = 5.0})
                           .has_value(),
                      "ChartCalendarHeatmap rejects invalid non-leap day 2025-02-29");
        runner.Expect(!leap_cal
                           .AddSample(CalendarDaySample{
                               .m_year = 2026, .m_month = 13U, .m_day = 1U, .m_value = 1.0})
                           .has_value(),
                      "ChartCalendarHeatmap rejects invalid month 13");
    }
}

}  // namespace

int main() {
    Logger::Info("Starting Chartplus extended 16-chart + utilities test suite...");

    const auto VP_RES = Viewport::Create(1024.0, 768.0);
    if (!VP_RES) {
        Logger::Error("Failed to create viewport for extended chart tests.");
        return 1;
    }

    FrameList frame(*VP_RES);
    frame.Reserve(2048U, 16384U, 8192U);

    TestRunner runner{};
    test_utilities(runner);
    test_pie_doughnut_and_cylinder_candlestick(runner, *VP_RES, frame);
    test_financial_charts(runner, *VP_RES, frame);
    test_statistical_charts(runner, *VP_RES, frame);
    test_engineering_charts(runner, *VP_RES, frame);
    test_sankey_treemap_and_calendar_heatmap(runner, *VP_RES, frame);
    test_security_and_invalid_inputs(runner);

    if (runner.FailedChecks() == 0U) {
        Logger::Info("All {} extended chart checks passed.", runner.TotalChecks());
        return 0;
    }
    Logger::Error("{} of {} extended chart checks failed.",
                  runner.FailedChecks(),
                  runner.TotalChecks());
    return 1;
}
