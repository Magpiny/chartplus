// /////////////////////////////////////////////////////////////////////////////
// Name:        tests/kernel_tests.cpp
// Purpose:     ASan/UBSan verification suite for all 10 v0.1.0 chart kernels
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/axis_scale.hpp"
#include "chartplus/kernel/categorical_series.hpp"
#include "chartplus/kernel/chart_bar_graph.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/kernel/chart_candlestick.hpp"
#include "chartplus/kernel/chart_column_graph.hpp"
#include "chartplus/kernel/chart_combo.hpp"
#include "chartplus/kernel/chart_heatmap.hpp"
#include "chartplus/kernel/chart_histogram.hpp"
#include "chartplus/kernel/chart_line.hpp"
#include "chartplus/kernel/chart_pie.hpp"
#include "chartplus/kernel/chart_scatter.hpp"
#include "chartplus/kernel/decimation.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"
#include "chartplus/render/i_renderer.hpp"
#include "chartplus/utilities/logger.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <expected>
#include <limits>
#include <numbers>
#include <optional>
#include <ranges>
#include <source_location>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using chartplus::ds::DataPoint2D;
using chartplus::geometry::ScaleType;
using chartplus::geometry::ScreenPoint;
using chartplus::geometry::Viewport;
using chartplus::kernel::AxisScale;
using chartplus::kernel::AxisScaleConfig;
using chartplus::kernel::BarGraphOptions;
using chartplus::kernel::CandlestickOptions;
using chartplus::kernel::CandleStyle;
using chartplus::kernel::CategoricalSeriesSpec;
using chartplus::kernel::CategoricalStackMode;
using chartplus::kernel::ChartBarGraph;
using chartplus::kernel::ChartCandlestick;
using chartplus::kernel::ChartColumnGraph;
using chartplus::kernel::ChartCombo;
using chartplus::kernel::ChartConfig;
using chartplus::kernel::ChartError;
using chartplus::kernel::ChartHeatmap;
using chartplus::kernel::ChartHistogram;
using chartplus::kernel::ChartLine;
using chartplus::kernel::ChartPie;
using chartplus::kernel::ChartScatter;
using chartplus::kernel::ChartTheme;
using chartplus::kernel::ColumnGraphOptions;
using chartplus::kernel::ComboLineSeriesSpec;
using chartplus::kernel::DecimationAlgorithm;
using chartplus::kernel::DecimationError;
using chartplus::kernel::Decimator;
using chartplus::kernel::Extrusion3DConfig;
using chartplus::kernel::HeatmapColorRamp;
using chartplus::kernel::HeatmapOptions;
using chartplus::kernel::HistogramBin;
using chartplus::kernel::HistogramBinMethod;
using chartplus::kernel::HistogramOptions;
using chartplus::kernel::HoverOverlay;
using chartplus::kernel::IChartBase;
using chartplus::kernel::LineSeriesMode;
using chartplus::kernel::LineSeriesSpec;
using chartplus::kernel::OhlcSample;
using chartplus::kernel::PieChartOptions;
using chartplus::kernel::PieSliceSpec;
using chartplus::kernel::RenderDimension;
using chartplus::kernel::ScatterSeriesSpec;
using chartplus::kernel::ThemePreset;
using chartplus::render::ClearCmd;
using chartplus::render::ColorRgba;
using chartplus::render::DrawArcSectorCmd;
using chartplus::render::DrawCircleCmd;
using chartplus::render::DrawLineCmd;
using chartplus::render::DrawRectCmd;
using chartplus::render::DrawTextCmd;
using chartplus::render::FillStyle;
using chartplus::render::FrameList;
using chartplus::render::IRenderer;
using chartplus::render::LineDashStyle;
using chartplus::render::RenderError;
using chartplus::render::SetClipCmd;
using chartplus::render::StrokeStyle;
using chartplus::utilities::Logger;

/// @brief Lightweight assertion tracker with source-location diagnostics.
class TestRunner {
public:
    TestRunner() = default;
    ~TestRunner() = default;

    TestRunner(const TestRunner &) = delete;
    TestRunner &operator=(const TestRunner &) = delete;
    TestRunner(TestRunner &&) = delete;
    TestRunner &operator=(TestRunner &&) = delete;

    /// @brief Records a single test assertion and logs file/line details on failure.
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

/// @brief Trivially copyable summary of draw primitives replayed by CountingRenderer.
struct RenderCounts {
    std::size_t m_begin_count = 0U;
    std::size_t m_end_count = 0U;
    std::size_t m_clear_count = 0U;
    std::size_t m_clip_count = 0U;
    std::size_t m_reset_clip_count = 0U;
    std::size_t m_line_count = 0U;
    std::size_t m_rect_count = 0U;
    std::size_t m_circle_count = 0U;
    std::size_t m_polyline_count = 0U;
    std::size_t m_polygon_count = 0U;
    std::size_t m_arc_count = 0U;
    std::size_t m_text_count = 0U;
};

/// @brief Headless primitive counter verifying FrameList arena resolution and replay.
class CountingRenderer final : public IRenderer {
public:
    CountingRenderer() = default;
    ~CountingRenderer() override = default;

    CountingRenderer(const CountingRenderer &) = delete;
    CountingRenderer &operator=(const CountingRenderer &) = delete;
    CountingRenderer(CountingRenderer &&) = delete;
    CountingRenderer &operator=(CountingRenderer &&) = delete;

    [[nodiscard]] auto BeginFrame(const Viewport &viewport)
        -> std::expected<void, RenderError> override {
        static_cast<void>(viewport);
        m_counts.m_begin_count += 1U;
        return {};
    }

    [[nodiscard]] auto EndFrame() -> std::expected<void, RenderError> override {
        m_counts.m_end_count += 1U;
        return {};
    }

    void Clear(const ClearCmd &cmd) override {
        static_cast<void>(cmd);
        m_counts.m_clear_count += 1U;
    }

    void SetClip(const SetClipCmd &cmd) override {
        static_cast<void>(cmd);
        m_counts.m_clip_count += 1U;
    }

    void ResetClip() override { m_counts.m_reset_clip_count += 1U; }

    void DrawLine(const DrawLineCmd &cmd) override {
        static_cast<void>(cmd);
        m_counts.m_line_count += 1U;
    }

    void DrawRect(const DrawRectCmd &cmd) override {
        static_cast<void>(cmd);
        m_counts.m_rect_count += 1U;
    }

    void DrawCircle(const DrawCircleCmd &cmd) override {
        static_cast<void>(cmd);
        m_counts.m_circle_count += 1U;
    }

    void DrawPolyline(std::span<const ScreenPoint> points, const StrokeStyle &stroke) override {
        static_cast<void>(stroke);
        if (!points.empty()) {
            m_counts.m_polyline_count += 1U;
        }
    }

    void DrawPolygon(std::span<const ScreenPoint> points,
                     const FillStyle &fill,
                     const StrokeStyle &stroke) override {
        static_cast<void>(fill);
        static_cast<void>(stroke);
        if (!points.empty()) {
            m_counts.m_polygon_count += 1U;
        }
    }

    void DrawArcSector(const DrawArcSectorCmd &cmd) override {
        static_cast<void>(cmd);
        m_counts.m_arc_count += 1U;
    }

    void DrawText(const DrawTextCmd &cmd, std::string_view label) override {
        static_cast<void>(cmd);
        if (!label.empty()) {
            m_counts.m_text_count += 1U;
        }
    }

    RenderCounts m_counts{};
};

/// @brief Builds and replays a chart frame, returning recorded primitive counts.
[[nodiscard]] auto render_and_replay(const IChartBase &chart,
                                     const Viewport &viewport,
                                     FrameList &frame) -> std::expected<RenderCounts, ChartError> {
    frame.Reset(viewport);
    const auto BUILD_RES = chart.BuildFrame(viewport, frame);
    if (!BUILD_RES) {
        return std::unexpected(BUILD_RES.error());
    }

    CountingRenderer renderer{};
    const auto REPLAY_RES = frame.ReplayTo(renderer);
    if (!REPLAY_RES) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return renderer.m_counts;
}

/// @brief Constructs a fully initialized AxisScaleConfig without omitted members.
[[nodiscard]] constexpr AxisScaleConfig make_axis_config(ScaleType scale_type = ScaleType::LINEAR,
                                                         std::size_t target_ticks = 6U) noexcept {
    return AxisScaleConfig{
        .m_scale_type = scale_type,
        .m_target_tick_count = target_ticks,
        .m_snap_bounds_to_ticks = true,
        .m_anchor_zero = false,
    };
}

/// @brief Constructs a fully initialized ChartConfig with optional 3D extrusion.
[[nodiscard]] ChartConfig make_chart_config(std::string title,
                                            RenderDimension dim,
                                            ThemePreset theme = ThemePreset::MIDNIGHT_PRO,
                                            bool secondary_y = false) {
    return ChartConfig{
        .m_title = std::move(title),
        .m_subtitle = "Verification Pass",
        .m_x_axis_title = "Domain X",
        .m_y_axis_title = "Primary Y",
        .m_secondary_y_axis_title = "Secondary Y",
        .m_has_secondary_y_axis = secondary_y,
        .m_show_grid = true,
        .m_show_legend = true,
        .m_highlight_zero_origin = true,
        .m_scale_mode = chartplus::kernel::ChartScaleMode::STATIC_FIT,
        .m_live_stream_config = chartplus::kernel::LiveStreamConfig{},
        .m_theme_preset = theme,
        .m_projection_3d =
            Extrusion3DConfig{
                .m_dimension = dim,
                .m_depth_pixels = 18.0,
                .m_angle_deg = 32.0,
                .m_top_light_factor = 1.18,
                .m_side_shade_factor = 0.72,
            },
        .m_x_axis_config = make_axis_config(),
        .m_y_axis_config = make_axis_config(),
        .m_secondary_y_axis_config = make_axis_config(),
    };
}

/// @brief Constructs a fully initialized LineSeriesSpec without omitted members.
[[nodiscard]] LineSeriesSpec make_line_spec(std::string name,
                                            LineSeriesMode mode,
                                            bool show_markers,
                                            DecimationAlgorithm decimation,
                                            std::size_t max_points = 4000U,
                                            std::optional<ColorRgba> custom_color = std::nullopt) {
    return LineSeriesSpec{
        .m_name = std::move(name),
        .m_custom_color = custom_color,
        .m_mode = mode,
        .m_dash_style = LineDashStyle::SOLID,
        .m_line_width = 0.0,
        .m_show_markers = show_markers,
        .m_visible = true,
        .m_decimation = decimation,
        .m_max_render_points = max_points,
    };
}

/// @brief Constructs a fully initialized ScatterSeriesSpec without omitted members.
[[nodiscard]] ScatterSeriesSpec make_scatter_spec(
    std::string name,
    double point_radius = 4.0,
    bool show_stems_3d = true,
    std::optional<ColorRgba> custom_color = std::nullopt) {
    return ScatterSeriesSpec{
        .m_name = std::move(name),
        .m_custom_color = custom_color,
        .m_point_radius = point_radius,
        .m_fill_alpha = 205U,
        .m_show_drop_stems_in_3d = show_stems_3d,
        .m_visible = true,
        .m_decimation = DecimationAlgorithm::NONE,
        .m_max_render_points = 10000U,
    };
}

/// @brief Constructs a fully initialized CategoricalSeriesSpec without omitted members.
[[nodiscard]] CategoricalSeriesSpec make_categorical_spec(
    std::string name,
    std::span<const double> values,
    std::optional<ColorRgba> custom_color = std::nullopt) {
    return CategoricalSeriesSpec{
        .m_name = std::move(name),
        .m_custom_color = custom_color,
        .m_visible = true,
        .m_values = std::vector<double>(values.begin(), values.end()),
    };
}

/// @brief Constructs a fully initialized ComboLineSeriesSpec without omitted members.
[[nodiscard]] ComboLineSeriesSpec make_combo_line_spec(
    std::string name,
    std::span<const double> values,
    bool use_secondary_y = true,
    std::optional<ColorRgba> custom_color = std::nullopt) {
    return ComboLineSeriesSpec{
        .m_name = std::move(name),
        .m_custom_color = custom_color,
        .m_mode = LineSeriesMode::LINE_ONLY,
        .m_dash_style = LineDashStyle::SOLID,
        .m_line_width = 0.0,
        .m_show_markers = true,
        .m_use_secondary_y_axis = use_secondary_y,
        .m_visible = true,
        .m_values = std::vector<double>(values.begin(), values.end()),
    };
}

/// @brief Constructs a fully initialized PieSliceSpec without omitted members.
[[nodiscard]] PieSliceSpec make_pie_slice(std::string label,
                                          double value,
                                          bool exploded = false,
                                          std::optional<ColorRgba> custom_color = std::nullopt) {
    return PieSliceSpec{
        .m_label = std::move(label),
        .m_value = value,
        .m_custom_color = custom_color,
        .m_exploded = exploded,
        .m_visible = true,
    };
}

/// @brief Tests built-in theme palettes, brightness scaling, and AxisScale tick generation.
void test_theme_and_axis_scale(TestRunner &runner) {
    const std::array<ThemePreset, 4> PRESETS{
        ThemePreset::MIDNIGHT_PRO,
        ThemePreset::CLINICAL_LIGHT,
        ThemePreset::NORDIC_SLATE,
        ThemePreset::TERMINAL_AMBER,
    };

    for (const ThemePreset PRESET : PRESETS) {
        const ChartTheme THEME = ChartTheme::FromPreset(PRESET);
        const ColorRgba C_0 = THEME.SeriesColor(0U);
        const ColorRgba C_8 = THEME.SeriesColor(ChartTheme::PALETTE_SIZE);
        const ColorRgba C_9 = THEME.SeriesColor(ChartTheme::PALETTE_SIZE + 1U);
        const bool DIFFERS_FROM_BASE =
            (C_8.m_red != C_0.m_red) || (C_8.m_green != C_0.m_green) || (C_8.m_blue != C_0.m_blue);
        const bool DIFFERS_FROM_NEXT =
            (C_8.m_red != C_9.m_red) || (C_8.m_green != C_9.m_green) || (C_8.m_blue != C_9.m_blue);
        runner.Expect(
            DIFFERS_FROM_BASE && DIFFERS_FROM_NEXT,
            "ChartTheme::SeriesColor generates distinct Golden-Angle colors beyond PALETTE_SIZE");
    }
    const auto LINEAR_AXIS = AxisScale::Compute(0.13, 9.87);
    runner.Expect(LINEAR_AXIS.has_value() && (LINEAR_AXIS->m_axis_min <= 0.13) &&
                      (LINEAR_AXIS->m_axis_max >= 9.87) && (LINEAR_AXIS->m_ticks.size() >= 3U),
                  "AxisScale::Compute generates nice linear bounds and ticks");

    const AxisScaleConfig LOG_CFG = make_axis_config(ScaleType::LOGARITHMIC, 4U);
    const auto LOG_AXIS = AxisScale::Compute(1.0, 1000.0, LOG_CFG);
    runner.Expect(LOG_AXIS.has_value() && (LOG_AXIS->m_ticks.size() >= 4U),
                  "AxisScale::Compute generates decade ticks on logarithmic domains");

    const std::string ZERO_LABEL = AxisScale::FormatTickValue(-1e-15, 0.5);
    runner.Expect(ZERO_LABEL == "0.0" || ZERO_LABEL == "0",
                  "AxisScale::FormatTickValue suppresses negative-zero formatting");
}

/// @brief Tests zero-allocation LTTB, Min-Max decimation, and Boost.Accumulators statistics.
void test_decimator_and_stats(TestRunner &runner) {
    constexpr std::size_t SAMPLE_COUNT = 5000U;
    constexpr std::size_t SPIKE_INDEX = 2500U;
    constexpr double SPIKE_HEIGHT = 42.5;

    std::vector<DataPoint2D> samples{};
    samples.reserve(SAMPLE_COUNT);
    for (const std::size_t IDX : std::views::iota(0UZ, SAMPLE_COUNT)) {
        const double X_VAL = static_cast<double>(IDX) * 0.01;
        const double Y_VAL = (IDX == SPIKE_INDEX) ? SPIKE_HEIGHT : std::sin(X_VAL * 0.5);
        samples.push_back(DataPoint2D{
            .m_x = X_VAL,
            .m_y = Y_VAL,
        });
    }

    std::array<DataPoint2D, 120> lttb_out{};
    const auto LTTB_RES = Decimator::DecimateLttb(std::span<const DataPoint2D>{samples},
                                                  std::span<DataPoint2D>{lttb_out},
                                                  lttb_out.size());
    runner.Expect(LTTB_RES.has_value() && (*LTTB_RES == lttb_out.size()),
                  "Decimator::DecimateLttb writes exact target point count");

    if (LTTB_RES.has_value()) {
        double max_retained = -1000.0;
        for (const DataPoint2D &p_t : lttb_out) {
            max_retained = std::max(max_retained, p_t.m_y);
        }
        runner.Expect(std::abs(lttb_out.front().m_x - samples.front().m_x) < 1e-12 &&
                          std::abs(lttb_out.back().m_x - samples.back().m_x) < 1e-12 &&
                          std::abs(max_retained - SPIKE_HEIGHT) < 1e-9,
                      "Decimator::DecimateLttb preserves endpoints and dominant transient spike");
    }

    std::array<DataPoint2D, 120> minmax_out{};
    const auto MINMAX_RES = Decimator::DecimateMinMax(std::span<const DataPoint2D>{samples},
                                                      std::span<DataPoint2D>{minmax_out},
                                                      60U);
    runner.Expect(MINMAX_RES.has_value() && (*MINMAX_RES == 120U),
                  "Decimator::DecimateMinMax emits 2 extrema per bucket");

    const auto TOO_SMALL_ERR = Decimator::DecimateLttb(std::span<const DataPoint2D>{samples},
                                                       std::span<DataPoint2D>{lttb_out}.first(10U),
                                                       50U);
    runner.Expect(!TOO_SMALL_ERR.has_value() &&
                      (TOO_SMALL_ERR.error() == DecimationError::DESTINATION_TOO_SMALL),
                  "Decimator::DecimateLttb rejects undersized destination buffers");

    const auto STATS_RES = Decimator::ComputeSeriesStats(std::span<const DataPoint2D>{samples});
    runner.Expect(STATS_RES.has_value() && (STATS_RES->m_count == SAMPLE_COUNT) &&
                      (std::abs(STATS_RES->m_max_y - SPIKE_HEIGHT) < 1e-9) &&
                      (STATS_RES->m_std_dev_y > 0.0),
                  "Decimator::ComputeSeriesStats computes Boost.Accumulators summary");

    const auto EMPTY_ERR = Decimator::ComputeSeriesStats(std::span<const DataPoint2D>{});
    runner.Expect(!EMPTY_ERR.has_value() && (EMPTY_ERR.error() == DecimationError::EMPTY_INPUT),
                  "Decimator::ComputeSeriesStats rejects empty spans");
}

/// @brief Tests LineChart (2D/3D, Area fill, LTTB, hover, hit-test) and ScatterChart (2D/3D).
void test_line_area_and_scatter(TestRunner &runner, const Viewport &viewport, FrameList &frame) {
    std::vector<DataPoint2D> wave{};
    wave.reserve(600U);
    for (const std::size_t IDX : std::views::iota(0UZ, 600U)) {
        const double X_VAL = static_cast<double>(IDX) * 0.1;
        wave.push_back(DataPoint2D{
            .m_x = X_VAL,
            .m_y = 20.0 + (10.0 * std::sin(X_VAL * 0.25)),
        });
    }

    ChartLine line_chart(make_chart_config("ECG & Area Telemetry", RenderDimension::DIM_2D));
    const auto S_0 = line_chart.AddSeries(make_line_spec("Primary Line",
                                                         LineSeriesMode::LINE_ONLY,
                                                         true,
                                                         DecimationAlgorithm::LTTB,
                                                         150U,
                                                         ColorRgba::Rgb(56U, 189U, 248U)),
                                          std::span<const DataPoint2D>{wave});
    const auto S_1 = line_chart.AddSeries(make_line_spec("Filled Envelope",
                                                         LineSeriesMode::AREA_FILLED,
                                                         false,
                                                         DecimationAlgorithm::NONE),
                                          std::span<const DataPoint2D>{wave});
    runner.Expect(S_0.has_value() && S_1.has_value(), "LineChart adds Line and Area series");

    line_chart.SetHoverOverlay(HoverOverlay{
        .m_active = true,
        .m_cursor_pos =
            ScreenPoint{
                .m_x_coord = 400.0,
                .m_y_coord = 300.0,
            },
        .m_readout_text = "t=30.0s | y=24.2",
    });

    const auto LINE_2D = render_and_replay(line_chart, viewport, frame);
    runner.Expect(LINE_2D.has_value() && (LINE_2D->m_polyline_count >= 2U) &&
                      (LINE_2D->m_polygon_count >= 1U) && (LINE_2D->m_circle_count > 0U),
                  "LineChart 2D emits polylines, area polygon, markers, and hover crosshair");

    const auto HIT_RES = line_chart.FindNearestPoint(viewport,
                                                     ScreenPoint{
                                                         .m_x_coord = 400.0,
                                                         .m_y_coord = 300.0,
                                                     },
                                                     250.0);
    runner.Expect(HIT_RES.has_value(), "LineChart::FindNearestPoint locates closest sample");

    line_chart.SetConfig(make_chart_config("3D Ribbon Line", RenderDimension::DIM_3D));
    const auto LINE_3D = render_and_replay(line_chart, viewport, frame);
    runner.Expect(LINE_3D.has_value() && (LINE_3D->m_polygon_count > LINE_2D->m_polygon_count),
                  "LineChart 3D emits extruded ribbon quads");

    runner.Expect(line_chart.SetSeriesVisible(0U, false).has_value() &&
                      line_chart.SetSeriesVisible(1U, false).has_value(),
                  "LineChart toggles all series invisible");
    const auto HIDDEN_RES = render_and_replay(line_chart, viewport, frame);
    runner.Expect(!HIDDEN_RES.has_value() && (HIDDEN_RES.error() == ChartError::EMPTY_SERIES),
                  "LineChart returns EMPTY_SERIES when all series are hidden");

    ChartScatter scatter(make_chart_config("Phase Scatter", RenderDimension::DIM_3D));
    const auto SCAT_RES = scatter.AddSeries(
        make_scatter_spec("Cluster A", 4.5, true, ColorRgba::Rgb(52U, 211U, 153U)),
        std::span<const DataPoint2D>{wave}.first(80U));
    runner.Expect(SCAT_RES.has_value(), "ScatterChart adds point cloud series");

    const auto SCAT_3D = render_and_replay(scatter, viewport, frame);
    runner.Expect(SCAT_3D.has_value() && (SCAT_3D->m_circle_count == 80U) &&
                      (SCAT_3D->m_line_count > 80U),
                  "ScatterChart 3D emits 80 sample circles plus depth drop-stems");
}

/// @brief Tests ChartColumnGraph, ChartBarGraph, and dual-axis ChartCombo in 2D and 3D.
void test_column_bar_and_combo(TestRunner &runner, const Viewport &viewport, FrameList &frame) {
    const std::array<std::string, 4> QUARTERS{
        "Q1",
        "Q2",
        "Q3",
        "Q4",
    };
    const std::array<double, 4> REV_A{
        120.0,
        145.0,
        138.0,
        172.0,
    };
    const std::array<double, 4> REV_B{
        85.0,
        92.0,
        110.0,
        125.0,
    };
    const std::array<double, 4> MARGIN_PCT{
        18.5,
        21.0,
        19.8,
        24.2,
    };

    const ColumnGraphOptions COL_OPTS{
        .m_stack_mode = CategoricalStackMode::STACKED,
        .m_category_fill_ratio = 0.72,
        .m_group_gap_ratio = 0.12,
        .m_show_category_labels = true,
        .m_show_value_labels = true,
    };
    ChartColumnGraph col_chart(make_chart_config("Quarterly Revenue", RenderDimension::DIM_3D),
                               COL_OPTS);
    col_chart.SetCategories(std::span<const std::string>{QUARTERS});
    runner.Expect(col_chart
                          .AddSeries(make_categorical_spec("Cloud",
                                                           std::span<const double>{REV_A},
                                                           ColorRgba::Rgb(99U, 102U, 241U)))
                          .has_value() &&
                      col_chart
                          .AddSeries(make_categorical_spec("Edge", std::span<const double>{REV_B}))
                          .has_value(),
                  "ChartColumnGraph adds stacked series");

    const auto COL_3D = render_and_replay(col_chart, viewport, frame);
    runner.Expect(COL_3D.has_value() && (COL_3D->m_rect_count >= 8U) &&
                      (COL_3D->m_polygon_count >= 16U),
                  "ChartColumnGraph 3D emits front rects plus top and side prism quads");

    const BarGraphOptions BAR_OPTS{
        .m_stack_mode = CategoricalStackMode::GROUPED,
        .m_category_fill_ratio = 0.72,
        .m_group_gap_ratio = 0.12,
        .m_show_category_labels = true,
        .m_show_value_labels = false,
    };
    ChartBarGraph bar_chart(make_chart_config("Latency Breakdown", RenderDimension::DIM_2D),
                            BAR_OPTS);
    bar_chart.SetCategories(std::span<const std::string>{QUARTERS});
    runner.Expect(bar_chart.AddSeries(make_categorical_spec("P95", std::span<const double>{REV_A}))
                      .has_value(),
                  "ChartBarGraph adds horizontal series");

    const auto BAR_2D = render_and_replay(bar_chart, viewport, frame);
    runner.Expect(BAR_2D.has_value() && (BAR_2D->m_rect_count >= 4U),
                  "ChartBarGraph 2D emits horizontal bars cleanly");

    ChartCombo combo(make_chart_config("Volume & Margin Combo",
                                       RenderDimension::DIM_2D,
                                       ThemePreset::NORDIC_SLATE,
                                       true),
                     CategoricalStackMode::GROUPED);
    combo.SetCategories(std::span<const std::string>{QUARTERS});
    const auto COMBO_COL =
        combo.AddColumnSeries(make_categorical_spec("Units", std::span<const double>{REV_A}));
    const auto COMBO_LINE = combo.AddLineSeries(
        make_combo_line_spec("Margin %", std::span<const double>{MARGIN_PCT}, true));
    runner.Expect(COMBO_COL.has_value() && COMBO_LINE.has_value(),
                  "ChartCombo adds dual-axis series");

    const auto COMBO_2D = render_and_replay(combo, viewport, frame);
    runner.Expect(COMBO_2D.has_value() && (COMBO_2D->m_rect_count >= 4U) &&
                      (COMBO_2D->m_polyline_count >= 1U) && (COMBO_2D->m_circle_count == 4U),
                  "ChartCombo 2D renders primary columns with secondary Y-axis line and markers");

    combo.SetConfig(make_chart_config(
        "Volume & Margin Combo 3D", RenderDimension::DIM_3D, ThemePreset::NORDIC_SLATE, true));
    const auto COMBO_3D = render_and_replay(combo, viewport, frame);
    runner.Expect(COMBO_3D.has_value() && (COMBO_3D->m_rect_count >= 4U) &&
                      (COMBO_3D->m_polygon_count >= 11U),
                  "ChartCombo 3D renders shaded column prisms and extruded line ribbon quads");
}

/// @brief Tests ChartCandlestick (CANDLESTICK & OHLC_BAR, 2D & 3D) and ChartPie (Pie & Doughnut).
void test_candlestick_and_pie(TestRunner &runner, const Viewport &viewport, FrameList &frame) {
    const std::array<OhlcSample, 4> OHLC_DATA{
        OhlcSample{
            .m_open = 100.0,
            .m_high = 106.0,
            .m_low = 98.5,
            .m_close = 104.5,
            .m_label = "D1",
        },
        OhlcSample{
            .m_open = 104.5,
            .m_high = 107.0,
            .m_low = 101.0,
            .m_close = 102.0,
            .m_label = "D2",
        },
        OhlcSample{
            .m_open = 102.0,
            .m_high = 109.5,
            .m_low = 101.5,
            .m_close = 108.0,
            .m_label = "D3",
        },
        OhlcSample{
            .m_open = 108.0,
            .m_high = 110.0,
            .m_low = 105.0,
            .m_close = 106.0,
            .m_label = "D4",
        },
    };

    const CandlestickOptions CANDLE_OPTS{
        .m_style = CandleStyle::CANDLESTICK,
        .m_body_width_ratio = 0.64,
        .m_wick_width_px = 1.5,
        .m_hollow_bullish = false,
        .m_show_category_labels = true,
        .m_bullish_color_override = std::nullopt,
        .m_bearish_color_override = std::nullopt,
    };
    ChartCandlestick candle_chart(make_chart_config("BTC/USD 3D Candles", RenderDimension::DIM_3D),
                                  CANDLE_OPTS);
    runner.Expect(candle_chart.SetSamples(std::span<const OhlcSample>{OHLC_DATA}).has_value(),
                  "ChartCandlestick accepts valid OHLC series");

    const OhlcSample INVALID_BAR{
        .m_open = 105.0,
        .m_high = 102.0,
        .m_low = 100.0,
        .m_close = 104.0,
        .m_label = "BAD",
    };
    runner.Expect(!candle_chart.AppendSample(INVALID_BAR).has_value(),
                  "ChartCandlestick rejects bar where High < Open");

    const auto CANDLE_3D = render_and_replay(candle_chart, viewport, frame);
    runner.Expect(CANDLE_3D.has_value() && (CANDLE_3D->m_polygon_count >= 52U) &&
                      (CANDLE_3D->m_line_count >= 8U),
                  "ChartCandlestick 3D emits smooth shaded cylinders and wicks");

    const CandlestickOptions OHLC_OPTS{
        .m_style = CandleStyle::OHLC_BAR,
        .m_body_width_ratio = 0.64,
        .m_wick_width_px = 1.5,
        .m_hollow_bullish = false,
        .m_show_category_labels = true,
        .m_bullish_color_override = std::nullopt,
        .m_bearish_color_override = std::nullopt,
    };
    candle_chart.SetOptions(OHLC_OPTS);
    candle_chart.SetConfig(make_chart_config("2D OHLC Bars", RenderDimension::DIM_2D));
    const auto OHLC_2D = render_and_replay(candle_chart, viewport, frame);
    runner.Expect(OHLC_2D.has_value() && (OHLC_2D->m_line_count >= 12U),
                  "ChartCandlestick 2D OHLC_BAR mode emits High-Low stems plus Open/Close ticks");

    const std::array<PieSliceSpec, 3> SLICES{
        make_pie_slice("Compute", 52.0, true, ColorRgba::Rgb(14U, 165U, 233U)),
        make_pie_slice("Storage", 31.0, false),
        make_pie_slice("Network", 17.0, false),
    };
    const PieChartOptions PIE_OPTS{
        .m_inner_radius_ratio = 0.48,
        .m_start_angle_deg = -90.0,
        .m_explode_offset_px = 12.0,
        .m_extrude_depth_px = 18.0,
        .m_show_slice_labels = true,
        .m_show_percentages = true,
    };
    ChartPie pie_chart(make_chart_config("Resource Allocation", RenderDimension::DIM_2D), PIE_OPTS);
    runner.Expect(pie_chart.SetSlices(std::span<const PieSliceSpec>{SLICES}).has_value(),
                  "ChartPie accepts positive slice weights");

    const auto PIE_2D = render_and_replay(pie_chart, viewport, frame);
    runner.Expect(PIE_2D.has_value() && (PIE_2D->m_arc_count == 3U) &&
                      (PIE_2D->m_polygon_count == 0U),
                  "ChartPie 2D annular doughnut emits 3 flat arc sectors");

    pie_chart.SetConfig(make_chart_config("Resource Allocation 3D", RenderDimension::DIM_3D));
    const auto PIE_3D = render_and_replay(pie_chart, viewport, frame);
    runner.Expect(
        PIE_3D.has_value() && (PIE_3D->m_arc_count == 3U) && (PIE_3D->m_polygon_count >= 12U),
        "ChartPie 3D annular doughnut emits extruded depth wall quads and top arc sectors");
}

/// @brief Tests ChartHeatmap (2D/3D ramps) and ChartHistogram (binning rules & PDF density).
void test_heatmap_and_histogram(TestRunner &runner, const Viewport &viewport, FrameList &frame) {
    const std::array<double, 6> MATRIX{
        1.0,
        4.5,
        9.0,
        2.5,
        7.0,
        3.2,
    };
    const std::array<std::string, 3> X_COLS{
        "Node-A",
        "Node-B",
        "Node-C",
    };
    const std::array<std::string, 2> Y_ROWS{
        "AM",
        "PM",
    };

    const HeatmapOptions HEAT_OPTS{
        .m_color_ramp = HeatmapColorRamp::PLASMA,
        .m_cell_gap_px = 1.0,
        .m_max_extrude_depth_px = 28.0,
        .m_show_cell_values = true,
        .m_show_axis_labels = true,
        .m_min_value_override = std::nullopt,
        .m_max_value_override = std::nullopt,
    };
    ChartHeatmap heatmap(make_chart_config("Thermal Matrix", RenderDimension::DIM_3D), HEAT_OPTS);
    heatmap.SetXLabels(std::span<const std::string>{X_COLS});
    heatmap.SetYLabels(std::span<const std::string>{Y_ROWS});
    runner.Expect(heatmap.SetMatrix(2U, 3U, std::span<const double>{MATRIX}).has_value() &&
                      heatmap.UpdateCell(0U, 2U, 10.0).has_value(),
                  "ChartHeatmap loads 2x3 matrix and updates cell in-place");

    const auto HEAT_3D = render_and_replay(heatmap, viewport, frame);
    runner.Expect(HEAT_3D.has_value() && (HEAT_3D->m_rect_count >= 6U) &&
                      (HEAT_3D->m_polygon_count >= 12U),
                  "ChartHeatmap 3D emits height-modulated surface prisms");

    std::vector<double> dist_samples{};
    dist_samples.reserve(200U);
    for (const std::size_t IDX : std::views::iota(0UZ, 200U)) {
        const double U_VAL = (static_cast<double>(IDX) + 0.5) / 200.0;
        const double BELL = std::sin(U_VAL * std::numbers::pi) * 50.0;
        dist_samples.push_back(BELL);
    }

    const HistogramOptions HIST_OPTS{
        .m_bin_method = HistogramBinMethod::FREEDMAN_DIACONIS,
        .m_fixed_bin_count = 10U,
        .m_normalize_density = true,
        .m_bar_gap_ratio = 0.04,
        .m_show_bin_labels = true,
        .m_custom_color = ColorRgba::Rgb(16U, 185U, 129U),
        .m_series_name = "Latency PDF",
    };
    ChartHistogram hist_chart(make_chart_config("Latency Histogram",
                                                RenderDimension::DIM_2D,
                                                ThemePreset::CLINICAL_LIGHT),
                              HIST_OPTS);
    runner.Expect(hist_chart.SetSamples(std::span<const double>{dist_samples}).has_value(),
                  "ChartHistogram partitions samples via Freedman-Diaconis rule");

    const std::span<const HistogramBin> BINS = hist_chart.GetBins();
    std::size_t total_binned = 0U;
    double integrated_density = 0.0;
    for (const HistogramBin &bin : BINS) {
        total_binned += bin.m_count;
        integrated_density += bin.m_density * (bin.m_upper_bound - bin.m_lower_bound);
    }
    runner.Expect((!BINS.empty()) && (total_binned == dist_samples.size()) &&
                      (std::abs(integrated_density - 1.0) < 1e-6),
                  "ChartHistogram conserves total sample count and integrates PDF density to 1.0");

    const auto HIST_2D = render_and_replay(hist_chart, viewport, frame);
    runner.Expect(HIST_2D.has_value() && (HIST_2D->m_rect_count >= BINS.size()),
                  "ChartHistogram 2D emits contiguous bin rectangles");

    hist_chart.SetConfig(make_chart_config("3D Histogram", RenderDimension::DIM_3D));
    const auto HIST_3D = render_and_replay(hist_chart, viewport, frame);
    runner.Expect(HIST_3D.has_value() && (HIST_3D->m_polygon_count >= (BINS.size() * 2U)),
                  "ChartHistogram 3D emits shaded 3D bin prisms");
}

/// @brief Regression tests for integer-overflow guards, sliding live compaction, and hit-testing.
void test_security_and_perf_regressions(TestRunner &runner,
                                        const Viewport &viewport,
                                        FrameList &frame) {
    // 1. DecimateMinMax bucket_count * 2 overflow guard
    const std::array<DataPoint2D, 8> SMALL_SERIES{
        DataPoint2D{
            .m_x = 0.0,
            .m_y = 1.0,
        },
        DataPoint2D{
            .m_x = 1.0,
            .m_y = 5.0,
        },
        DataPoint2D{
            .m_x = 2.0,
            .m_y = -2.0,
        },
        DataPoint2D{
            .m_x = 3.0,
            .m_y = 4.0,
        },
        DataPoint2D{
            .m_x = 4.0,
            .m_y = 0.0,
        },
        DataPoint2D{
            .m_x = 5.0,
            .m_y = 3.0,
        },
        DataPoint2D{
            .m_x = 6.0,
            .m_y = -1.0,
        },
        DataPoint2D{
            .m_x = 7.0,
            .m_y = 2.0,
        },
    };
    std::array<DataPoint2D, 4> tiny_dest{};
    constexpr std::size_t HALF_MAX_PLUS_ONE = (std::numeric_limits<std::size_t>::max() / 2U) + 1U;
    const auto OVERFLOW_MINMAX =
        Decimator::DecimateMinMax(std::span<const DataPoint2D>{SMALL_SERIES},
                                  std::span<DataPoint2D>{tiny_dest},
                                  HALF_MAX_PLUS_ONE);
    runner.Expect(!OVERFLOW_MINMAX.has_value() &&
                      OVERFLOW_MINMAX.error() == DecimationError::INVALID_TARGET_COUNT,
                  "DecimateMinMax rejects bucket_count * 2 unsigned overflow");

    // 2. ChartHeatmap rows * cols overflow guard
    ChartHeatmap heatmap_guard{};
    const std::array<double, 4> DUMMY_CELLS{
        1.0,
        2.0,
        3.0,
        4.0,
    };
    const auto OVERFLOW_MATRIX =
        heatmap_guard.SetMatrix(HALF_MAX_PLUS_ONE, 2U, std::span<const double>{DUMMY_CELLS});
    runner.Expect(!OVERFLOW_MATRIX.has_value() &&
                      OVERFLOW_MATRIX.error() == ChartError::INVALID_CONFIG,
                  "ChartHeatmap::SetMatrix rejects rows * cols unsigned overflow");

    // 3. AxisScale::FormatTickValueTo zero-alloc stack formatting parity
    std::array<char, 64> fmt_buf{};
    const std::string_view STACK_LABEL =
        AxisScale::FormatTickValueTo(std::span<char>{fmt_buf}, -1e-15, 0.05);
    const std::string HEAP_LABEL = AxisScale::FormatTickValue(-1e-15, 0.05);
    runner.Expect(STACK_LABEL == HEAP_LABEL && STACK_LABEL == "0.00",
                  "AxisScale::FormatTickValueTo matches FormatTickValue without -0.00");

    // 4. ChartLine amortized O(1) sliding compaction + O(log N) snapped/log FindNearestPoint
    ChartConfig live_cfg = make_chart_config("Sliding Compaction", RenderDimension::DIM_2D);
    ChartLine live_line(live_cfg);
    LineSeriesSpec spec = make_line_spec(
        "Sensor", LineSeriesMode::AREA_FILLED, false, DecimationAlgorithm::LTTB, 512U);
    spec.m_max_retained_samples = 128U;

    const auto SER_RES = live_line.AddSeries(spec, {});
    runner.Expect(SER_RES.has_value(), "Add empty live series");

    for (std::size_t step_idx = 0U; step_idx < 1500U; ++step_idx) {
        const DataPoint2D SAMPLE{
            .m_x = static_cast<double>(step_idx) + 1.0,
            .m_y = 10.0 + (std::sin(static_cast<double>(step_idx) * 0.05) * 5.0),
        };
        if (!live_line.PushLiveSample(*SER_RES, SAMPLE).has_value()) {
            runner.Expect(false, "PushLiveSample failed during sliding compaction");
            break;
        }
    }
    const auto SLIDING_FRAME = render_and_replay(live_line, viewport, frame);
    runner.Expect(SLIDING_FRAME.has_value() && SLIDING_FRAME->m_polygon_count >= 1U &&
                      SLIDING_FRAME->m_polyline_count >= 1U,
                  "ChartLine renders area+polyline cleanly after multiple window compactions");

    // Verify FindNearestPoint aligns with snapped axes on > 32 sorted samples
    const auto HIT_QUERY_PT = live_line.FindNearestPoint(viewport,
                                                         ScreenPoint{
                                                             .m_x_coord = 512.0,
                                                             .m_y_coord = 384.0,
                                                         },
                                                         400.0);
    runner.Expect(HIT_QUERY_PT.has_value() && HIT_QUERY_PT->m_sample_idx < 128U &&
                      HIT_QUERY_PT->m_data_point.m_x >= (1500.0 - 128.0 + 1.0),
                  "ChartLine::FindNearestPoint binary-searches retained sorted window accurately");

    // 5. ChartHistogram incremental AppendSample / AppendSamples parity
    ChartHistogram hist_inc{};
    const std::array<double, 6> INITIAL_HIST{
        2.0,
        4.0,
        6.0,
        8.0,
        10.0,
        12.0,
    };
    const std::array<double, 3> BATCH_HIST{
        14.0,
        16.0,
        18.0,
    };
    runner.Expect(hist_inc.SetSamples(std::span<const double>{INITIAL_HIST}).has_value(),
                  "ChartHistogram initial SetSamples");
    runner.Expect(hist_inc.AppendSample(20.0).has_value(), "ChartHistogram AppendSample");
    runner.Expect(hist_inc.AppendSamples(std::span<const double>{BATCH_HIST}).has_value(),
                  "ChartHistogram AppendSamples");
    runner.Expect(hist_inc.SampleCount() == 10U, "ChartHistogram SampleCount == 10 after appends");
}

}  // namespace

int main() {
    Logger::Info("Starting Chartplus Phase 3 all-10-kernels test suite...");

    const auto VIEWPORT_RES = Viewport::Create(1024.0, 768.0);
    if (!VIEWPORT_RES) {
        Logger::Error("Failed to initialize baseline test viewport.");
        return 1;
    }

    FrameList frame(*VIEWPORT_RES);
    frame.Reserve(512U, 4096U, 2048U);

    TestRunner runner{};
    test_theme_and_axis_scale(runner);
    test_decimator_and_stats(runner);
    test_line_area_and_scatter(runner, *VIEWPORT_RES, frame);
    test_column_bar_and_combo(runner, *VIEWPORT_RES, frame);
    test_candlestick_and_pie(runner, *VIEWPORT_RES, frame);
    test_heatmap_and_histogram(runner, *VIEWPORT_RES, frame);
    test_security_and_perf_regressions(runner, *VIEWPORT_RES, frame);

    if (runner.FailedChecks() == 0U) {
        Logger::Info("All {} kernel checks passed.", runner.TotalChecks());
        return 0;
    }

    Logger::Error("{} of {} kernel checks failed.", runner.FailedChecks(), runner.TotalChecks());
    return 1;
}
