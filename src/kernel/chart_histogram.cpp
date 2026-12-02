// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_histogram.cpp
// Purpose:     Implementation of 2D & 3D Statistical Histogram chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_histogram.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <iterator>
#include <numeric>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

constexpr std::size_t MIN_BIN_COUNT = 1U;
constexpr std::size_t MAX_BIN_COUNT = 256U;

[[nodiscard]] bool are_samples_finite(std::span<const double> samples) noexcept {
    return std::ranges::all_of(samples, [](double val) noexcept { return std::isfinite(val); });
}

[[nodiscard]] double compute_sample_stddev(std::span<const double> samples) noexcept {
    if (samples.size() < 2U) {
        return 0.0;
    }
    const auto COUNT_REAL = static_cast<double>(samples.size());
    const double SUM = std::accumulate(samples.begin(), samples.end(), 0.0);
    const double MEAN = SUM / COUNT_REAL;

    double sq_diff_sum = 0.0;
    for (const double SAMPLE : samples) {
        const double DIFF = SAMPLE - MEAN;
        sq_diff_sum += DIFF * DIFF;
    }
    return std::sqrt(sq_diff_sum / static_cast<double>(samples.size() - 1U));
}

[[nodiscard]] double compute_sample_iqr(std::span<const double> samples,
                                        std::vector<double> &scratch) {
    if (samples.size() < 4U) {
        return 0.0;
    }
    scratch.assign(samples.begin(), samples.end());
    const std::size_t Q1_IDX = scratch.size() / 4U;
    const std::size_t Q3_IDX = (scratch.size() * 3U) / 4U;

    const auto Q1_IT = scratch.begin() + static_cast<std::ptrdiff_t>(Q1_IDX);
    std::ranges::nth_element(scratch, Q1_IT);
    const double Q1_VAL = *Q1_IT;

    const auto Q3_IT = scratch.begin() + static_cast<std::ptrdiff_t>(Q3_IDX);
    std::ranges::nth_element(Q1_IT, scratch.end(), Q3_IT);
    const double Q3_VAL = *Q3_IT;
    return Q3_VAL - Q1_VAL;
}

[[nodiscard]] std::size_t resolve_bin_count(std::span<const double> samples,
                                            double domain_span,
                                            const HistogramOptions &options,
                                            std::vector<double> &iqr_scratch) {
    if (domain_span <= 0.0) {
        return 1U;
    }

    const auto COUNT_REAL = static_cast<double>(samples.size());
    const double CUBE_ROOT_N = std::cbrt(COUNT_REAL);
    std::size_t raw_bins = 1U;

    switch (options.m_bin_method) {
        case HistogramBinMethod::STURGES: {
            raw_bins = static_cast<std::size_t>(std::ceil(std::log2(COUNT_REAL))) + 1U;
            break;
        }
        case HistogramBinMethod::SCOTT: {
            const double SIGMA = compute_sample_stddev(samples);
            const double BIN_WIDTH = (3.49 * SIGMA) / CUBE_ROOT_N;
            raw_bins = (BIN_WIDTH > 0.0)
                           ? static_cast<std::size_t>(std::ceil(domain_span / BIN_WIDTH))
                           : 1U;
            break;
        }
        case HistogramBinMethod::FREEDMAN_DIACONIS: {
            const double IQR = compute_sample_iqr(samples, iqr_scratch);
            const double BIN_WIDTH = (2.0 * IQR) / CUBE_ROOT_N;
            raw_bins = (BIN_WIDTH > 0.0)
                           ? static_cast<std::size_t>(std::ceil(domain_span / BIN_WIDTH))
                           : 1U;
            break;
        }
        case HistogramBinMethod::FIXED_COUNT: {
            raw_bins = options.m_fixed_bin_count;
            break;
        }
    }

    return std::clamp(raw_bins, MIN_BIN_COUNT, MAX_BIN_COUNT);
}

[[nodiscard]] auto project_histogram_bar(const geometry::CoordinateTransform &transform,
                                         double x_low,
                                         double x_high,
                                         double y_low,
                                         double y_high) noexcept
    -> std::expected<geometry::RectBounds, ChartError> {
    const auto TOP_LEFT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = x_low,
        .m_y = y_high,
    });
    const auto BOT_RIGHT = transform.DataToScreen(ds::DataPoint2D{
        .m_x = x_high,
        .m_y = y_low,
    });
    if (!TOP_LEFT || !BOT_RIGHT) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    return geometry::RectBounds{
        .m_left = std::min(TOP_LEFT->m_x_coord, BOT_RIGHT->m_x_coord),
        .m_top = std::min(TOP_LEFT->m_y_coord, BOT_RIGHT->m_y_coord),
        .m_width = std::max(1.0, std::abs(BOT_RIGHT->m_x_coord - TOP_LEFT->m_x_coord)),
        .m_height = std::max(1.0, std::abs(BOT_RIGHT->m_y_coord - TOP_LEFT->m_y_coord)),
    };
}

[[nodiscard]] auto emit_histogram_bar_box(const geometry::RectBounds &front_rect,
                                          render::ColorRgba fill_color,
                                          const ChartFrameContext &ctx,
                                          double z_depth,
                                          render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const render::StrokeStyle STROKE{
        .m_color = ChartTheme::AdjustBrightness(fill_color, 1.22),
        .m_width = 1.0,
        .m_dash = render::LineDashStyle::SOLID,
    };

    if (!ctx.m_projection.Is3D()) {
        const render::FillStyle FILL{
            .m_color = fill_color,
            .m_mode = render::FillMode::SOLID,
        };
        if (!frame.PushRect(front_rect, FILL, STROKE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        return {};
    }

    const Prism3DFaces PRISM =
        ctx.m_projection.BuildPrismFaces(front_rect, 0.0, z_depth, fill_color);

    const render::FillStyle RIGHT_FILL{
        .m_color = PRISM.m_right_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::FillStyle TOP_FILL{
        .m_color = PRISM.m_top_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::FillStyle FRONT_FILL{
        .m_color = PRISM.m_front_color,
        .m_mode = render::FillMode::SOLID,
    };

    if (!frame.PushPolygon(PRISM.m_right_quad, RIGHT_FILL, STROKE) ||
        !frame.PushPolygon(PRISM.m_top_quad, TOP_FILL, STROKE) ||
        !frame.PushRect(PRISM.m_front_rect, FRONT_FILL, STROKE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto emit_histogram_bin_label(const geometry::RectBounds &front_rect,
                                            const HistogramBin &bin,
                                            bool normalize_density,
                                            const ChartTheme &theme,
                                            render::FrameList &frame)
    -> std::expected<void, ChartError> {
    if ((bin.m_count == 0U) || (front_rect.m_width < 18.0)) {
        return {};
    }
    std::array<char, 48> label_buf{};
    const auto FMT_RES =
        normalize_density
            ? std::format_to_n(label_buf.data(), label_buf.size(), "{:.2f}", bin.m_density)
            : std::format_to_n(label_buf.data(), label_buf.size(), "{}", bin.m_count);
    const auto WRITTEN = static_cast<std::size_t>(std::distance(label_buf.data(), FMT_RES.out));
    const std::string_view LABEL{label_buf.data(), WRITTEN};
    const geometry::ScreenPoint ANCHOR_PT{
        .m_x_coord = front_rect.m_left + (front_rect.m_width * 0.5),
        .m_y_coord = front_rect.m_top - 4.0,
    };
    if (!frame.PushText(ANCHOR_PT,
                        LABEL,
                        std::max(7.5, theme.m_axis_label_font_pt - 1.0),
                        theme.m_axis_label_color,
                        render::TextAlign::CENTER,
                        render::TextBaseline::BOTTOM)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

}  // namespace

ChartHistogram::ChartHistogram(ChartConfig config, HistogramOptions options) noexcept
    : IChartBase(std::move(config)), m_options(std::move(options)) {
    RebuildLegendEntries();
}

void ChartHistogram::SetOptions(HistogramOptions options) {
    m_options = std::move(options);
    RebuildLegendEntries();
    if (!m_samples.empty()) {
        RecomputeBins();
    }
}

auto ChartHistogram::SetSamples(std::span<const double> samples)
    -> std::expected<void, ChartError> {
    if (samples.empty() || !are_samples_finite(samples)) {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_samples.assign(samples.begin(), samples.end());
    RecomputeBins();
    return {};
}

auto ChartHistogram::AppendSample(double sample) -> std::expected<void, ChartError> {
    if (!std::isfinite(sample)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_samples.push_back(sample);
    RecomputeBins();
    return {};
}

auto ChartHistogram::AppendSamples(std::span<const double> samples)
    -> std::expected<void, ChartError> {
    if (samples.empty()) {
        return {};
    }
    if (!are_samples_finite(samples)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_samples.insert(m_samples.end(), samples.begin(), samples.end());
    RecomputeBins();
    return {};
}

void ChartHistogram::ClearSamples() noexcept {
    m_samples.clear();
    m_bins.clear();
    m_iqr_scratch.clear();
}

void ChartHistogram::RebuildLegendEntries() {
    m_legend_entries.clear();
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    const render::ColorRgba COLOR = m_options.m_custom_color.value_or(THEME.SeriesColor(0U));
    m_legend_entries.push_back(LegendEntry{
        .m_label = m_options.m_series_name.empty() ? "Distribution" : m_options.m_series_name,
        .m_color = COLOR,
        .m_visible = true,
    });
}

void ChartHistogram::RecomputeBins() {
    m_bins.clear();
    if (m_samples.empty()) {
        return;
    }

    const auto [MIN_IT, MAX_IT] = std::ranges::minmax_element(m_samples);
    const double RAW_MIN = *MIN_IT;
    const double RAW_MAX = *MAX_IT;
    const double RAW_SPAN = RAW_MAX - RAW_MIN;

    if (RAW_SPAN <= 0.0) {
        constexpr double DEGENERATE_WIDTH = 1.0;
        const auto TOTAL_SAMPLES = static_cast<double>(m_samples.size());
        m_bins.push_back(HistogramBin{
            .m_lower_bound = RAW_MIN - 0.5,
            .m_upper_bound = RAW_MIN + 0.5,
            .m_count = m_samples.size(),
            .m_density = TOTAL_SAMPLES / DEGENERATE_WIDTH,
        });
        return;
    }

    const std::size_t BIN_COUNT = resolve_bin_count(m_samples, RAW_SPAN, m_options, m_iqr_scratch);
    const double BIN_WIDTH = RAW_SPAN / static_cast<double>(BIN_COUNT);
    m_bins.reserve(BIN_COUNT);

    for (const std::size_t BIN_IDX : std::views::iota(0UZ, BIN_COUNT)) {
        const double LOW = RAW_MIN + (static_cast<double>(BIN_IDX) * BIN_WIDTH);
        const double HIGH = (BIN_IDX + 1U == BIN_COUNT) ? RAW_MAX : (LOW + BIN_WIDTH);
        m_bins.push_back(HistogramBin{
            .m_lower_bound = LOW,
            .m_upper_bound = HIGH,
            .m_count = 0U,
            .m_density = 0.0,
        });
    }

    for (const double SAMPLE : m_samples) {
        const double OFFSET_RATIO = (SAMPLE - RAW_MIN) / BIN_WIDTH;
        const auto RAW_IDX = static_cast<std::size_t>(std::floor(OFFSET_RATIO));
        const std::size_t TARGET_IDX = std::min(RAW_IDX, BIN_COUNT - 1U);
        m_bins.at(TARGET_IDX).m_count += 1U;
    }

    const auto TOTAL_SAMPLES = static_cast<double>(m_samples.size());
    for (HistogramBin &bin : m_bins) {
        bin.m_density = static_cast<double>(bin.m_count) / (TOTAL_SAMPLES * BIN_WIDTH);
    }
}

auto ChartHistogram::ComputePrimaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    if (m_bins.empty()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const double MIN_X = m_bins.front().m_lower_bound;
    const double MAX_X = m_bins.back().m_upper_bound;

    double peak_height = 0.0;
    for (const HistogramBin &bin : m_bins) {
        const double HEIGHT =
            m_options.m_normalize_density ? bin.m_density : static_cast<double>(bin.m_count);
        peak_height = std::max(peak_height, HEIGHT);
    }

    const double MAX_Y = (peak_height > 0.0) ? (peak_height * 1.08) : 1.0;
    const auto BOUNDS_RES = geometry::DataBounds::Create(MIN_X, MAX_X, 0.0, MAX_Y);
    if (!BOUNDS_RES) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

auto ChartHistogram::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_bins.empty()) {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const double GAP_RATIO = std::clamp(m_options.m_bar_gap_ratio, 0.0, 0.45);
    const double Z_DEPTH = ctx.m_projection.Config().m_depth_pixels * 0.78;
    const render::ColorRgba BAR_COLOR =
        m_options.m_custom_color.value_or(ctx.m_theme.SeriesColor(0U));

    for (const HistogramBin &bin : m_bins) {
        const double BIN_SPAN = bin.m_upper_bound - bin.m_lower_bound;
        const double INSET = BIN_SPAN * GAP_RATIO * 0.5;
        const double X_LOW = bin.m_lower_bound + INSET;
        const double X_HIGH = bin.m_upper_bound - INSET;
        const double Y_HIGH =
            m_options.m_normalize_density ? bin.m_density : static_cast<double>(bin.m_count);

        const auto RECT_RES =
            project_histogram_bar(ctx.m_primary_transform, X_LOW, X_HIGH, 0.0, Y_HIGH);
        if (!RECT_RES) {
            return std::unexpected(RECT_RES.error());
        }

        if (const auto BAR_RES = emit_histogram_bar_box(*RECT_RES, BAR_COLOR, ctx, Z_DEPTH, frame);
            !BAR_RES) {
            return std::unexpected(BAR_RES.error());
        }

        if (m_options.m_show_bin_labels) {
            if (const auto LABEL_RES = emit_histogram_bin_label(
                    *RECT_RES, bin, m_options.m_normalize_density, ctx.m_theme, frame);
                !LABEL_RES) {
                return std::unexpected(LABEL_RES.error());
            }
        }
    }

    return {};
}

}  // namespace chartplus::kernel
