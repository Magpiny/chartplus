// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_volume_profile.cpp
// Purpose:     Implementation of 2D & 3D Horizontal Financial Volume Profile
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_volume_profile.hpp"

#include "chartplus/ds/data_point.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/axis_scale.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <iterator>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

constexpr std::size_t MIN_PROFILE_ROWS = 2U;
constexpr std::size_t MAX_PROFILE_ROWS = 256U;
constexpr std::uint8_t OUT_OF_VA_ALPHA = 110U;
constexpr std::uint8_t IN_VA_ALPHA = 230U;

[[nodiscard]] render::ColorRgba resolve_up_color(const VolumeProfileOptions &options,
                                                 const ChartTheme &theme) noexcept {
    return options.m_up_color_override.value_or(theme.m_bullish_color);
}

[[nodiscard]] render::ColorRgba resolve_down_color(const VolumeProfileOptions &options,
                                                   const ChartTheme &theme) noexcept {
    return options.m_down_color_override.value_or(theme.m_bearish_color);
}

[[nodiscard]] render::ColorRgba resolve_poc_color(const VolumeProfileOptions &options,
                                                  const ChartTheme &theme) noexcept {
    return options.m_poc_color_override.value_or(theme.SeriesColor(2U));
}

[[nodiscard]] render::ColorRgba with_alpha(render::ColorRgba color, std::uint8_t alpha) noexcept {
    return render::ColorRgba::Rgba(color.m_red, color.m_green, color.m_blue, alpha);
}

[[nodiscard]] auto emit_volume_rect(const geometry::RectBounds &rect,
                                    render::ColorRgba color,
                                    const ChartFrameContext &ctx,
                                    render::FrameList &frame) -> std::expected<void, ChartError> {
    if (rect.m_width < 0.5 || rect.m_height < 0.5) {
        return {};
    }

    if (ctx.m_projection.Is3D()) {
        const double TOTAL_DEPTH = ctx.m_projection.Config().m_depth_pixels;
        const Prism3DFaces PRISM =
            ctx.m_projection.BuildPrismFaces(rect, TOTAL_DEPTH * 0.14, TOTAL_DEPTH * 0.55, color);
        const render::StrokeStyle EDGE{
            .m_color = ChartTheme::AdjustBrightness(color, 0.65),
            .m_width = 0.75,
            .m_dash = render::LineDashStyle::SOLID,
        };
        const render::FillStyle RIGHT_F{
            .m_color = PRISM.m_right_color,
            .m_mode = render::FillMode::SOLID,
        };
        const render::FillStyle TOP_F{
            .m_color = PRISM.m_top_color,
            .m_mode = render::FillMode::SOLID,
        };
        const render::FillStyle FRONT_F{
            .m_color = PRISM.m_front_color,
            .m_mode = render::FillMode::SOLID,
        };
        if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{PRISM.m_right_quad},
                               RIGHT_F,
                               EDGE) ||
            !frame.PushPolygon(std::span<const geometry::ScreenPoint>{PRISM.m_top_quad},
                               TOP_F,
                               EDGE) ||
            !frame.PushRect(PRISM.m_front_rect, FRONT_F, EDGE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        return {};
    }

    const render::FillStyle FILL{
        .m_color = color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle STROKE{
        .m_color = ChartTheme::AdjustBrightness(color, 1.15),
        .m_width = 0.8,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushRect(rect, FILL, STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] auto emit_reference_line(double price,
                                       std::string_view tag,
                                       render::ColorRgba color,
                                       double width_px,
                                       const ChartFrameContext &ctx,
                                       render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const auto LINE_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = ctx.m_primary_bounds.MinX(),
        .m_y = price,
    });
    if (!LINE_PT) {
        return {};
    }

    const render::StrokeStyle REF_STROKE{
        .m_color = color,
        .m_width = width_px,
        .m_dash = render::LineDashStyle::DASHED,
    };
    if (!frame.PushLine(
            geometry::ScreenSegment{
                .m_start =
                    {
                        .m_x_coord = PLOT_RECT.m_left,
                        .m_y_coord = LINE_PT->m_y_coord,
                    },
                .m_end =
                    {
                        .m_x_coord = PLOT_RECT.Right(),
                        .m_y_coord = LINE_PT->m_y_coord,
                    },
            },
            REF_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    std::array<char, 48> badge_buf{};
    std::array<char, 32> price_buf{};
    const std::string_view PRICE_VIEW =
        AxisScale::FormatTickValueTo(std::span<char>{price_buf}, price, ctx.m_y_axis.m_tick_step);
    const auto FMT_RES =
        std::format_to_n(badge_buf.data(), badge_buf.size(), "{} {}", tag, PRICE_VIEW);
    const auto WRITTEN = static_cast<std::size_t>(std::distance(badge_buf.data(), FMT_RES.out));
    const std::string_view BADGE_VIEW{badge_buf.data(), WRITTEN};

    if (!frame.PushText(
            geometry::ScreenPoint{
                .m_x_coord = PLOT_RECT.Right() - 6.0,
                .m_y_coord = LINE_PT->m_y_coord - 8.0,
            },
            BADGE_VIEW,
            ctx.m_theme.m_axis_label_font_pt,
            color,
            render::TextAlign::RIGHT,
            render::TextBaseline::BOTTOM)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

}  // namespace

bool OhlcVolumeSample::IsValid() const noexcept {
    if (!std::isfinite(m_open) || !std::isfinite(m_high) || !std::isfinite(m_low) ||
        !std::isfinite(m_close) || !std::isfinite(m_volume) || m_volume < 0.0) {
        return false;
    }
    const double BODY_HI = std::max(m_open, m_close);
    const double BODY_LO = std::min(m_open, m_close);
    return (m_high >= BODY_HI) && (m_low <= BODY_LO);
}

ChartVolumeProfile::ChartVolumeProfile(ChartConfig config, VolumeProfileOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {
    RebuildLegendEntries();
}

auto ChartVolumeProfile::SetOptions(VolumeProfileOptions options)
    -> std::expected<void, ChartError> {
    if (options.m_row_count < MIN_PROFILE_ROWS || options.m_row_count > MAX_PROFILE_ROWS ||
        !std::isfinite(options.m_value_area_ratio) || options.m_value_area_ratio <= 0.0 ||
        options.m_value_area_ratio > 1.0) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_options = options;
    RebuildLegendEntries();
    if (!m_bars.empty()) {
        std::vector<OhlcVolumeSample> cached_bars = m_bars;
        return SetBars(std::span<const OhlcVolumeSample>{cached_bars});
    }
    if (!m_bins.empty()) {
        RecomputePocAndValueArea();
    }
    return {};
}

auto ChartVolumeProfile::SetBars(std::span<const OhlcVolumeSample> bars)
    -> std::expected<void, ChartError> {
    if (!std::ranges::all_of(bars, &OhlcVolumeSample::IsValid)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_bars.assign(bars.begin(), bars.end());
    m_bins.clear();
    m_stats = VolumeProfileStats{};
    if (m_bars.empty()) {
        return {};
    }

    double min_price = m_bars.front().m_low;
    double max_price = m_bars.front().m_high;
    for (const OhlcVolumeSample &bar : m_bars) {
        min_price = std::min(min_price, bar.m_low);
        max_price = std::max(max_price, bar.m_high);
    }

    if (max_price <= min_price) {
        min_price -= 1.0;
        max_price += 1.0;
    }

    const std::size_t ROW_COUNT =
        std::clamp(m_options.m_row_count, MIN_PROFILE_ROWS, MAX_PROFILE_ROWS);
    const double BIN_HEIGHT = (max_price - min_price) / static_cast<double>(ROW_COUNT);
    if (!std::isfinite(BIN_HEIGHT) || BIN_HEIGHT <= 0.0) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    m_bins.resize(ROW_COUNT);
    for (std::size_t idx = 0U; idx < ROW_COUNT; ++idx) {
        m_bins.at(idx) = VolumeProfileBin{
            .m_price_low = min_price + (static_cast<double>(idx) * BIN_HEIGHT),
            .m_price_high = min_price + (static_cast<double>(idx + 1U) * BIN_HEIGHT),
            .m_up_volume = 0.0,
            .m_down_volume = 0.0,
            .m_in_value_area = false,
        };
    }

    for (const OhlcVolumeSample &bar : m_bars) {
        if (bar.m_volume <= 0.0) {
            continue;
        }
        const auto LOW_IDX =
            static_cast<std::size_t>(std::clamp(std::floor((bar.m_low - min_price) / BIN_HEIGHT),
                                                0.0,
                                                static_cast<double>(ROW_COUNT - 1U)));
        const auto HIGH_IDX =
            static_cast<std::size_t>(std::clamp(std::floor((bar.m_high - min_price) / BIN_HEIGHT),
                                                0.0,
                                                static_cast<double>(ROW_COUNT - 1U)));
        const std::size_t SPAN_BINS = (HIGH_IDX >= LOW_IDX) ? (HIGH_IDX - LOW_IDX + 1U) : 1U;
        const double VOL_PER_BIN = bar.m_volume / static_cast<double>(SPAN_BINS);
        const bool IS_UP = (bar.m_close >= bar.m_open);

        for (std::size_t bin_idx = LOW_IDX; bin_idx <= HIGH_IDX; ++bin_idx) {
            if (IS_UP) {
                m_bins.at(bin_idx).m_up_volume += VOL_PER_BIN;
            } else {
                m_bins.at(bin_idx).m_down_volume += VOL_PER_BIN;
            }
        }
    }

    RecomputePocAndValueArea();
    return {};
}

auto ChartVolumeProfile::SetBins(std::span<const VolumeProfileBin> bins)
    -> std::expected<void, ChartError> {
    const bool ALL_OK = std::ranges::all_of(bins, [](const VolumeProfileBin &bin) noexcept {
        return std::isfinite(bin.m_price_low) && std::isfinite(bin.m_price_high) &&
               (bin.m_price_high > bin.m_price_low) && std::isfinite(bin.m_up_volume) &&
               std::isfinite(bin.m_down_volume) && (bin.m_up_volume >= 0.0) &&
               (bin.m_down_volume >= 0.0);
    });
    if (!ALL_OK) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_bars.clear();
    m_bins.assign(bins.begin(), bins.end());
    RecomputePocAndValueArea();
    return {};
}

void ChartVolumeProfile::ClearData() noexcept {
    m_bars.clear();
    m_bins.clear();
    m_stats = VolumeProfileStats{};
}

void ChartVolumeProfile::RecomputePocAndValueArea() noexcept {
    m_stats = VolumeProfileStats{};
    if (m_bins.empty()) {
        return;
    }

    double total_vol = 0.0;
    double max_vol = -1.0;
    std::size_t poc_idx = 0U;

    for (std::size_t idx = 0U; idx < m_bins.size(); ++idx) {
        m_bins.at(idx).m_in_value_area = false;
        const double BIN_VOL = m_bins.at(idx).TotalVolume();
        total_vol += BIN_VOL;
        if (BIN_VOL > max_vol) {
            max_vol = BIN_VOL;
            poc_idx = idx;
        }
    }

    m_stats.m_poc_bin_idx = poc_idx;
    m_stats.m_poc_price = 0.5 * (m_bins.at(poc_idx).m_price_low + m_bins.at(poc_idx).m_price_high);
    m_stats.m_max_bin_volume = std::max(0.0, max_vol);
    m_stats.m_total_volume = total_vol;

    // Expand Value Area symmetrically outward from POC until covering target volume ratio
    const double TARGET_VA_VOL = total_vol * std::clamp(m_options.m_value_area_ratio, 0.1, 1.0);
    std::size_t low_idx = poc_idx;
    std::size_t high_idx = poc_idx;
    m_bins.at(poc_idx).m_in_value_area = true;
    double covered_vol = m_bins.at(poc_idx).TotalVolume();

    while (covered_vol < TARGET_VA_VOL && (low_idx > 0U || high_idx + 1U < m_bins.size())) {
        const double BELOW_VOL = (low_idx > 0U) ? m_bins.at(low_idx - 1U).TotalVolume() : -1.0;
        const double ABOVE_VOL =
            (high_idx + 1U < m_bins.size()) ? m_bins.at(high_idx + 1U).TotalVolume() : -1.0;
        if (ABOVE_VOL >= BELOW_VOL && high_idx + 1U < m_bins.size()) {
            ++high_idx;
            m_bins.at(high_idx).m_in_value_area = true;
            covered_vol += m_bins.at(high_idx).TotalVolume();
        } else if (low_idx > 0U) {
            --low_idx;
            m_bins.at(low_idx).m_in_value_area = true;
            covered_vol += m_bins.at(low_idx).TotalVolume();
        }
    }

    m_stats.m_value_area_low = m_bins.at(low_idx).m_price_low;
    m_stats.m_value_area_high = m_bins.at(high_idx).m_price_high;
}

void ChartVolumeProfile::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(3U);
    m_legend_entries.push_back(LegendEntry{
        .m_label = "Buy Volume",
        .m_color = resolve_up_color(m_options, THEME),
        .m_visible = true,
    });
    if (m_options.m_split_up_down_volume) {
        m_legend_entries.push_back(LegendEntry{
            .m_label = "Sell Volume",
            .m_color = resolve_down_color(m_options, THEME),
            .m_visible = true,
        });
    }
    if (m_options.m_show_poc_line) {
        m_legend_entries.push_back(LegendEntry{
            .m_label = "POC",
            .m_color = resolve_poc_color(m_options, THEME),
            .m_visible = true,
        });
    }
}

auto ChartVolumeProfile::ComputePrimaryBounds() const
    -> std::expected<geometry::DataBounds, ChartError> {
    if (m_bins.empty() || m_stats.m_max_bin_volume <= 0.0) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    double min_price = m_bins.front().m_price_low;
    double max_price = m_bins.front().m_price_high;
    for (const VolumeProfileBin &bin : m_bins) {
        min_price = std::min(min_price, bin.m_price_low);
        max_price = std::max(max_price, bin.m_price_high);
    }

    const double MAX_VOL_X = m_stats.m_max_bin_volume * 1.12;
    const auto BOUNDS_RES = geometry::DataBounds::Create(0.0, MAX_VOL_X, min_price, max_price);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

[[nodiscard]] static auto emit_single_profile_bin(const VolumeProfileBin &bin,
                                                  double max_x_data,
                                                  double fill_ratio,
                                                  const VolumeProfileOptions &options,
                                                  render::ColorRgba up_base,
                                                  render::ColorRgba down_base,
                                                  const ChartFrameContext &ctx,
                                                  render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const double TOTAL = bin.TotalVolume();
    if (TOTAL <= 0.0) {
        return {};
    }
    const auto TOP_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = 0.0,
        .m_y = bin.m_price_high,
    });
    const auto BOT_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
        .m_x = 0.0,
        .m_y = bin.m_price_low,
    });
    if (!TOP_PT || !BOT_PT) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const double SLOT_H = std::max(1.5, std::abs(BOT_PT->m_y_coord - TOP_PT->m_y_coord));
    const double BAR_H = std::max(1.5, SLOT_H * fill_ratio);
    const double BAR_TOP = TOP_PT->m_y_coord + (0.5 * (SLOT_H - BAR_H));
    const double TOTAL_W = (TOTAL / max_x_data) * PLOT_RECT.m_width;
    const std::uint8_t ALPHA = bin.m_in_value_area ? IN_VA_ALPHA : OUT_OF_VA_ALPHA;
    const double START_X = (options.m_anchor == VolumeProfileAnchor::LEFT)
                               ? PLOT_RECT.m_left
                               : (PLOT_RECT.Right() - TOTAL_W);

    if (!options.m_split_up_down_volume) {
        return emit_volume_rect(
            geometry::RectBounds{
                .m_left = START_X,
                .m_top = BAR_TOP,
                .m_width = TOTAL_W,
                .m_height = BAR_H,
            },
            with_alpha(up_base, ALPHA),
            ctx,
            frame);
    }

    const double UP_W = (bin.m_up_volume / max_x_data) * PLOT_RECT.m_width;
    const double DOWN_W = (bin.m_down_volume / max_x_data) * PLOT_RECT.m_width;
    if (const auto RES_U = emit_volume_rect(
            geometry::RectBounds{
                .m_left = START_X,
                .m_top = BAR_TOP,
                .m_width = UP_W,
                .m_height = BAR_H,
            },
            with_alpha(up_base, ALPHA),
            ctx,
            frame);
        !RES_U) [[unlikely]] {
        return std::unexpected(RES_U.error());
    }
    return emit_volume_rect(
        geometry::RectBounds{
            .m_left = START_X + UP_W,
            .m_top = BAR_TOP,
            .m_width = DOWN_W,
            .m_height = BAR_H,
        },
        with_alpha(down_base, ALPHA),
        ctx,
        frame);
}

auto ChartVolumeProfile::RenderPlotContent(const ChartFrameContext &ctx,
                                           render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_bins.empty() || m_stats.m_max_bin_volume <= 0.0) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const render::ColorRgba UP_BASE = resolve_up_color(m_options, ctx.m_theme);
    const render::ColorRgba DOWN_BASE = resolve_down_color(m_options, ctx.m_theme);
    const render::ColorRgba POC_COLOR = resolve_poc_color(m_options, ctx.m_theme);
    const double FILL_RATIO = std::clamp(m_options.m_bar_fill_ratio, 0.25, 0.98);
    const double MAX_X_DATA = ctx.m_primary_bounds.MaxX();

    for (const VolumeProfileBin &bin : m_bins) {
        if (const auto RES = emit_single_profile_bin(
                bin, MAX_X_DATA, FILL_RATIO, m_options, UP_BASE, DOWN_BASE, ctx, frame);
            !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }

    if (m_options.m_show_value_area_lines) {
        const render::ColorRgba VA_COLOR = ctx.m_theme.SeriesColor(0U);
        if (const auto VAH_RES =
                emit_reference_line(m_stats.m_value_area_high, "VAH", VA_COLOR, 1.2, ctx, frame);
            !VAH_RES) [[unlikely]] {
            return std::unexpected(VAH_RES.error());
        }
        if (const auto VAL_RES =
                emit_reference_line(m_stats.m_value_area_low, "VAL", VA_COLOR, 1.2, ctx, frame);
            !VAL_RES) [[unlikely]] {
            return std::unexpected(VAL_RES.error());
        }
    }

    if (m_options.m_show_poc_line) {
        if (const auto POC_RES =
                emit_reference_line(m_stats.m_poc_price, "POC", POC_COLOR, 1.8, ctx, frame);
            !POC_RES) [[unlikely]] {
            return std::unexpected(POC_RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
