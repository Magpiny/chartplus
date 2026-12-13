// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_funnel.cpp
// Purpose:     Implementation of 2D & 3D Operations & Conversion Funnel kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_funnel.hpp"

#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/axis_scale.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/utilities/color_ramp.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <iterator>
#include <ranges>
#include <string_view>
#include <utility>

namespace chartplus::kernel {

namespace {

[[nodiscard]] render::ColorRgba resolve_stage_color(const FunnelStageSpec &stage,
                                                    const ChartTheme &theme,
                                                    std::size_t idx) noexcept {
    return stage.m_custom_color.value_or(theme.SeriesColor(idx));
}

[[nodiscard]] render::ColorRgba to_render_rgba(utilities::RgbaColor util_color) noexcept {
    return render::ColorRgba::Rgba(util_color.m_red,
                                   util_color.m_green,
                                   util_color.m_blue,
                                   util_color.m_alpha);
}

[[nodiscard]] double compute_stage_width_ratio(double value,
                                               double max_val,
                                               double min_neck_ratio) noexcept {
    const double RAW_RATIO = (max_val > 1e-12) ? std::clamp(value / max_val, 0.0, 1.0) : 0.0;
    return min_neck_ratio + (RAW_RATIO * (1.0 - min_neck_ratio));
}

}  // namespace

ChartFunnel::ChartFunnel(ChartConfig config, FunnelOptions options) noexcept
    : IChartBase(std::move(config)), m_options(options) {
    ChartConfig adjusted = GetConfig();
    adjusted.m_show_grid = false;
    ChartBase::SetConfig(std::move(adjusted));
}

void ChartFunnel::SetConfig(ChartConfig config) noexcept {
    config.m_show_grid = false;
    ChartBase::SetConfig(std::move(config));
    RebuildLegendEntries();
}

auto ChartFunnel::SetOptions(FunnelOptions options) -> std::expected<void, ChartError> {
    if (!std::isfinite(options.m_min_neck_ratio) || options.m_min_neck_ratio < 0.05 ||
        options.m_min_neck_ratio > 0.50 || !std::isfinite(options.m_stage_gap_px) ||
        options.m_stage_gap_px < 0.0) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_options = options;
    return {};
}

auto ChartFunnel::SetStages(std::span<const FunnelStageSpec> stages)
    -> std::expected<void, ChartError> {
    if (!std::ranges::all_of(stages, &FunnelStageSpec::IsValid)) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_stages.assign(stages.begin(), stages.end());
    m_stage_visible.assign(m_stages.size(), 1U);
    RebuildLegendEntries();
    return {};
}

auto ChartFunnel::AddStage(FunnelStageSpec stage) -> std::expected<std::size_t, ChartError> {
    if (!stage.IsValid()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    const std::size_t NEW_IDX = m_stages.size();
    m_stages.push_back(std::move(stage));
    m_stage_visible.push_back(1U);
    RebuildLegendEntries();
    return NEW_IDX;
}

auto ChartFunnel::SetStageVisible(std::size_t stage_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    if (stage_idx >= m_stages.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    if (m_stage_visible.size() < m_stages.size()) {
        m_stage_visible.resize(m_stages.size(), 1U);
    }
    m_stage_visible.at(stage_idx) = visible ? 1U : 0U;
    if (stage_idx < m_legend_entries.size()) {
        m_legend_entries.at(stage_idx).m_visible = visible;
    }
    return {};
}

void ChartFunnel::ClearStages() noexcept {
    m_stages.clear();
    m_stage_visible.clear();
    m_legend_entries.clear();
}

void ChartFunnel::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    if (m_stage_visible.size() < m_stages.size()) {
        m_stage_visible.resize(m_stages.size(), 1U);
    }
    m_legend_entries.clear();
    m_legend_entries.reserve(m_stages.size());
    for (std::size_t idx = 0U; idx < m_stages.size(); ++idx) {
        const FunnelStageSpec &stage = m_stages.at(idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = stage.m_label,
            .m_color = resolve_stage_color(stage, THEME, idx),
            .m_visible = m_stage_visible.at(idx) != 0U,
        });
    }
}

auto ChartFunnel::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    if (m_stages.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    double max_val = 0.0;
    for (std::size_t idx = 0U; idx < m_stages.size(); ++idx) {
        const bool IS_VIS = (idx >= m_stage_visible.size()) || (m_stage_visible.at(idx) != 0U);
        if (IS_VIS) {
            max_val = std::max(max_val, m_stages.at(idx).m_value);
        }
    }
    if (max_val <= 0.0) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    const auto BOUNDS_RES = geometry::DataBounds::Create(-1.0, 1.0, -1.0, 1.0);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

[[nodiscard]] static auto emit_funnel_stage_3d_bevels(const geometry::ScreenPoint &top_l,
                                                      const geometry::ScreenPoint &top_r,
                                                      const geometry::ScreenPoint &bot_r,
                                                      render::ColorRgba color,
                                                      const Projection3D &projection,
                                                      render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const double DEPTH = projection.Config().m_depth_pixels * 0.45;
    const geometry::ScreenPoint BACK_TR = projection.ProjectPoint(top_r, DEPTH);
    const geometry::ScreenPoint BACK_BR = projection.ProjectPoint(bot_r, DEPTH);
    const geometry::ScreenPoint BACK_TL = projection.ProjectPoint(top_l, DEPTH);

    const std::array<geometry::ScreenPoint, 4U> SIDE_QUAD{
        top_r,
        BACK_TR,
        BACK_BR,
        bot_r,
    };
    const std::array<geometry::ScreenPoint, 4U> TOP_QUAD{
        top_l,
        BACK_TL,
        BACK_TR,
        top_r,
    };
    const render::FillStyle SIDE_FILL{
        .m_color = ChartTheme::AdjustBrightness(color, 0.70),
        .m_mode = render::FillMode::SOLID,
    };
    const render::FillStyle TOP_FILL{
        .m_color = ChartTheme::AdjustBrightness(color, 1.18),
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle EDGE{
        .m_color = ChartTheme::AdjustBrightness(color, 0.55),
        .m_width = 0.85,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{SIDE_QUAD}, SIDE_FILL, EDGE) ||
        !frame.PushPolygon(std::span<const geometry::ScreenPoint>{TOP_QUAD}, TOP_FILL, EDGE))
        [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

[[nodiscard]] static auto emit_funnel_stage_label(const FunnelStageSpec &stage,
                                                  double top_value,
                                                  double max_val,
                                                  double mid_width_px,
                                                  geometry::ScreenPoint center_pt,
                                                  render::ColorRgba stage_color,
                                                  const FunnelOptions &options,
                                                  const ChartFrameContext &ctx,
                                                  render::FrameList &frame)
    -> std::expected<void, ChartError> {
    std::array<char, 128> text_buf{};
    std::array<char, 32> val_buf{};
    const double PCT = (stage.m_value / top_value) * 100.0;
    const std::string_view VAL_VIEW =
        AxisScale::FormatTickValueTo(std::span<char>{val_buf}, stage.m_value, max_val * 0.1);
    std::string_view label_view{};
    if (options.m_show_values && options.m_show_conversion_pct) {
        const auto FMT = std::format_to_n(
            text_buf.data(), text_buf.size(), "{}  {} ({:.1f}%)", stage.m_label, VAL_VIEW, PCT);
        const auto LEN = static_cast<std::size_t>(std::distance(text_buf.data(), FMT.out));
        label_view = std::string_view{text_buf.data(), LEN};
    } else if (options.m_show_values) {
        const auto FMT =
            std::format_to_n(text_buf.data(), text_buf.size(), "{}  {}", stage.m_label, VAL_VIEW);
        const auto LEN = static_cast<std::size_t>(std::distance(text_buf.data(), FMT.out));
        label_view = std::string_view{text_buf.data(), LEN};
    } else {
        label_view = stage.m_label;
    }

    if (label_view.empty()) {
        return {};
    }

    // Scale font down slightly if narrow bottom trapezoid neck would crowd long stage text
    double font_pt = ctx.m_theme.m_axis_label_font_pt;
    const double EST_CHAR_PX = (font_pt * (96.0 / 72.0)) * 0.56;
    const double EST_TEXT_W = static_cast<double>(label_view.size()) * EST_CHAR_PX;
    const double SAFE_NECK_W = std::max(24.0, mid_width_px * 0.86);
    if (EST_TEXT_W > SAFE_NECK_W) {
        font_pt = std::max(7.2, font_pt * (SAFE_NECK_W / EST_TEXT_W));
    }

    const render::ColorRgba TEXT_COLOR =
        to_render_rgba(utilities::contrasting_text_color(utilities::RgbaColor{
            .m_red = stage_color.m_red,
            .m_green = stage_color.m_green,
            .m_blue = stage_color.m_blue,
            .m_alpha = 255U,
        }));
    if (!frame.PushText(center_pt,
                        label_view,
                        font_pt,
                        TEXT_COLOR,
                        render::TextAlign::CENTER,
                        render::TextBaseline::MIDDLE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

auto ChartFunnel::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_stages.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    std::vector<std::size_t> visible_indices;
    visible_indices.reserve(m_stages.size());
    double max_val = 0.0;
    for (std::size_t idx = 0U; idx < m_stages.size(); ++idx) {
        const bool IS_VIS = (idx >= m_stage_visible.size()) || (m_stage_visible.at(idx) != 0U);
        if (!IS_VIS) {
            continue;
        }
        visible_indices.push_back(idx);
        max_val = std::max(max_val, m_stages.at(idx).m_value);
    }
    if (visible_indices.empty() || max_val <= 0.0) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();

    const std::size_t STAGE_COUNT = visible_indices.size();
    const double PAD_X = 24.0;
    const double PAD_Y = 14.0;
    double bevel_dx = 0.0;
    double bevel_dy = 0.0;
    if (ctx.m_projection.Is3D()) {
        const double BEVEL_DEPTH = ctx.m_projection.Config().m_depth_pixels * 0.45;
        const geometry::ScreenPoint SHIFT_PT =
            ctx.m_projection.ProjectPoint(geometry::ScreenPoint{.m_x_coord = 0.0, .m_y_coord = 0.0},
                                          BEVEL_DEPTH);
        bevel_dx = std::max(0.0, SHIFT_PT.m_x_coord);
        bevel_dy = std::max(0.0, -SHIFT_PT.m_y_coord);
    }
    const double MAX_W = std::max(40.0, PLOT_RECT.m_width - (2.0 * PAD_X) - bevel_dx);
    const double AVAIL_H = std::max(24.0, PLOT_RECT.m_height - (2.0 * PAD_Y) - bevel_dy);
    const double TOTAL_GAPS =
        m_options.m_stage_gap_px * static_cast<double>(STAGE_COUNT > 0U ? STAGE_COUNT - 1U : 0U);
    const double STAGE_H = std::max(8.0, (AVAIL_H - TOTAL_GAPS) / static_cast<double>(STAGE_COUNT));
    const double CENTER_X = PLOT_RECT.m_left + (0.5 * (PLOT_RECT.m_width - bevel_dx));
    const double STAGE_ORIGIN_Y = PLOT_RECT.m_top + PAD_Y + bevel_dy;
    const FunnelStageSpec &first_vis = m_stages.at(visible_indices.front());
    const double TOP_VALUE = (first_vis.m_value > 0.0) ? first_vis.m_value : max_val;

    for (std::size_t vis_pos = 0U; vis_pos < STAGE_COUNT; ++vis_pos) {
        const std::size_t ORIG_IDX = visible_indices.at(vis_pos);
        const FunnelStageSpec &stage = m_stages.at(ORIG_IDX);
        const double TOP_W =
            MAX_W * compute_stage_width_ratio(stage.m_value, max_val, m_options.m_min_neck_ratio);
        double bot_w = TOP_W;
        if (m_options.m_style == FunnelStyle::TAPERED) {
            if (vis_pos + 1U < STAGE_COUNT) {
                bot_w =
                    MAX_W *
                    compute_stage_width_ratio(m_stages.at(visible_indices.at(vis_pos + 1U)).m_value,
                                              max_val,
                                              m_options.m_min_neck_ratio);
            } else {
                bot_w = std::max(MAX_W * m_options.m_min_neck_ratio, TOP_W * 0.78);
            }
        }

        const double Y_TOP =
            STAGE_ORIGIN_Y + (static_cast<double>(vis_pos) * (STAGE_H + m_options.m_stage_gap_px));
        const double Y_BOT = Y_TOP + STAGE_H;

        const geometry::ScreenPoint TOP_L{
            .m_x_coord = CENTER_X - (0.5 * TOP_W),
            .m_y_coord = Y_TOP,
        };
        const geometry::ScreenPoint TOP_R{
            .m_x_coord = CENTER_X + (0.5 * TOP_W),
            .m_y_coord = Y_TOP,
        };
        const geometry::ScreenPoint BOT_R{
            .m_x_coord = CENTER_X + (0.5 * bot_w),
            .m_y_coord = Y_BOT,
        };
        const geometry::ScreenPoint BOT_L{
            .m_x_coord = CENTER_X - (0.5 * bot_w),
            .m_y_coord = Y_BOT,
        };

        const render::ColorRgba COLOR = resolve_stage_color(stage, ctx.m_theme, ORIG_IDX);

        if (ctx.m_projection.Is3D()) {
            if (const auto BEVEL_RES = emit_funnel_stage_3d_bevels(
                    TOP_L, TOP_R, BOT_R, COLOR, ctx.m_projection, frame);
                !BEVEL_RES) [[unlikely]] {
                return std::unexpected(BEVEL_RES.error());
            }
        }

        const std::array<geometry::ScreenPoint, 4U> STAGE_QUAD{
            TOP_L,
            TOP_R,
            BOT_R,
            BOT_L,
        };
        const render::FillStyle STAGE_FILL{
            .m_color = COLOR,
            .m_mode = render::FillMode::SOLID,
        };
        const render::StrokeStyle STAGE_STROKE{
            .m_color = ChartTheme::AdjustBrightness(COLOR, 1.22),
            .m_width = 1.2,
            .m_dash = render::LineDashStyle::SOLID,
        };
        if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{STAGE_QUAD},
                               STAGE_FILL,
                               STAGE_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }

        const geometry::ScreenPoint LABEL_PT{
            .m_x_coord = CENTER_X,
            .m_y_coord = Y_TOP + (0.5 * STAGE_H),
        };
        const double MID_WIDTH_PX = 0.5 * (TOP_W + bot_w);
        if (const auto LBL_RES = emit_funnel_stage_label(
                stage, TOP_VALUE, max_val, MID_WIDTH_PX, LABEL_PT, COLOR, m_options, ctx, frame);
            !LBL_RES) [[unlikely]] {
            return std::unexpected(LBL_RES.error());
        }
    }

    return {};
}

}  // namespace chartplus::kernel
