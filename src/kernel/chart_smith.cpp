// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_smith.cpp
// Purpose:     Implementation of RF / Microwave Engineering Smith Chart kernel
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_smith.hpp"

#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/theme.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <iterator>
#include <numbers>
#include <ranges>
#include <utility>

namespace chartplus::kernel {

namespace {

constexpr std::array<double, 5U> RESISTANCE_CIRCLES{
    0.2,
    0.5,
    1.0,
    2.0,
    5.0,
};
constexpr std::array<double, 5U> REACTANCE_ARCS{
    0.2,
    0.5,
    1.0,
    2.0,
    5.0,
};
constexpr std::size_t REACTANCE_ARC_SAMPLES = 36U;

[[nodiscard]] render::ColorRgba resolve_trace_color(const SmithTraceSpec &spec,
                                                    const ChartTheme &theme,
                                                    std::size_t idx) noexcept {
    return spec.m_custom_color.value_or(theme.SeriesColor(idx));
}

[[nodiscard]] geometry::ScreenPoint gamma_to_screen(const geometry::ScreenPoint &center,
                                                    double disk_radius,
                                                    utilities::ReflectionGamma gamma) noexcept {
    // Upper half-disk = inductive (+jx, +Gamma_imag); screen Y increases downward
    return geometry::ScreenPoint{
        .m_x_coord = center.m_x_coord + (disk_radius * gamma.m_real),
        .m_y_coord = center.m_y_coord - (disk_radius * gamma.m_imag),
    };
}

[[nodiscard]] auto emit_constant_reactance_arc(const geometry::ScreenPoint &center,
                                               double disk_radius,
                                               double reactance_val,
                                               bool invert_admittance,
                                               const render::StrokeStyle &stroke,
                                               std::vector<geometry::ScreenPoint> &arc_scratch,
                                               render::FrameList &frame)
    -> std::expected<void, ChartError> {
    arc_scratch.clear();
    arc_scratch.reserve(REACTANCE_ARC_SAMPLES + 1U);

    const double ABS_X = std::abs(reactance_val);
    for (std::size_t step_idx = 0U; step_idx < REACTANCE_ARC_SAMPLES; ++step_idx) {
        const double PARAM =
            static_cast<double>(step_idx) / static_cast<double>(REACTANCE_ARC_SAMPLES);
        const double TAN_ARG = 0.5 * std::numbers::pi * (PARAM * 0.992);
        const double TANGENT = std::tan(TAN_ARG);
        const double RES_R = ABS_X * TANGENT * TANGENT;

        const auto GAMMA_RES = utilities::impedance_to_gamma(RES_R, reactance_val);
        if (!GAMMA_RES) {
            continue;
        }
        utilities::ReflectionGamma gamma = *GAMMA_RES;
        if (invert_admittance) {
            gamma.m_real = -gamma.m_real;
            gamma.m_imag = -gamma.m_imag;
        }
        arc_scratch.push_back(gamma_to_screen(center, disk_radius, gamma));
    }

    // Exact endpoint at open-circuit (+1, 0) or short-circuit (-1, 0) for admittance
    arc_scratch.push_back(gamma_to_screen(center,
                                          disk_radius,
                                          utilities::ReflectionGamma{
                                              .m_real = invert_admittance ? -1.0 : 1.0,
                                              .m_imag = 0.0,
                                          }));

    if (arc_scratch.size() >= 2U) {
        if (!frame.PushPolyline(std::span<const geometry::ScreenPoint>{arc_scratch}, stroke))
            [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

[[nodiscard]] auto emit_admittance_overlay(const geometry::ScreenPoint &center,
                                           double disk_radius,
                                           const ChartTheme &theme,
                                           std::vector<geometry::ScreenPoint> &arc_scratch,
                                           render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const render::FillStyle NO_FILL{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_mode = render::FillMode::NONE,
    };
    const render::ColorRgba ADM_COL = theme.SeriesColor(1U);
    const render::StrokeStyle ADM_STROKE{
        .m_color = render::ColorRgba::Rgba(ADM_COL.m_red, ADM_COL.m_green, ADM_COL.m_blue, 64U),
        .m_width = 0.85,
        .m_dash = render::LineDashStyle::DOTTED,
    };
    for (const double COND_G : RESISTANCE_CIRCLES) {
        const double RAD = disk_radius / (1.0 + COND_G);
        const double OFF_X = -disk_radius * (COND_G / (1.0 + COND_G));
        if (!frame.PushCircle(
                geometry::ScreenPoint{
                    .m_x_coord = center.m_x_coord + OFF_X,
                    .m_y_coord = center.m_y_coord,
                },
                RAD,
                NO_FILL,
                ADM_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    for (const double SUSC_B : REACTANCE_ARCS) {
        if (!emit_constant_reactance_arc(
                center, disk_radius, SUSC_B, true, ADM_STROKE, arc_scratch, frame) ||
            !emit_constant_reactance_arc(
                center, disk_radius, -SUSC_B, true, ADM_STROKE, arc_scratch, frame)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

[[nodiscard]] auto emit_reactance_grid_and_labels(const geometry::ScreenPoint &center,
                                                  double disk_radius,
                                                  bool show_labels,
                                                  const ChartTheme &theme,
                                                  std::vector<geometry::ScreenPoint> &arc_scratch,
                                                  render::FrameList &frame)
    -> std::expected<void, ChartError> {
    std::array<char, 24> label_buf{};
    for (const double REACT_X : REACTANCE_ARCS) {
        if (!emit_constant_reactance_arc(center,
                                         disk_radius,
                                         REACT_X,
                                         false,
                                         theme.m_major_grid_stroke,
                                         arc_scratch,
                                         frame) ||
            !emit_constant_reactance_arc(center,
                                         disk_radius,
                                         -REACT_X,
                                         false,
                                         theme.m_major_grid_stroke,
                                         arc_scratch,
                                         frame)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        if (!show_labels) {
            continue;
        }
        for (const double SIGNED_X : std::array<double, 2U>{
                 REACT_X,
                 -REACT_X,
             }) {
            const auto RIM_G = utilities::impedance_to_gamma(0.0, SIGNED_X);
            if (!RIM_G) {
                continue;
            }
            const geometry::ScreenPoint RIM_PT =
                gamma_to_screen(center, disk_radius + 12.0, *RIM_G);
            const auto FMT =
                (SIGNED_X > 0.0)
                    ? std::format_to_n(label_buf.data(), label_buf.size(), "+j{:.1f}", SIGNED_X)
                    : std::format_to_n(label_buf.data(),
                                       label_buf.size(),
                                       "-j{:.1f}",
                                       std::abs(SIGNED_X));
            const auto LEN = static_cast<std::size_t>(std::distance(label_buf.data(), FMT.out));
            if (!frame.PushText(RIM_PT,
                                std::string_view{label_buf.data(), LEN},
                                std::max(7.0, theme.m_axis_label_font_pt * 0.82),
                                theme.m_axis_label_color,
                                render::TextAlign::CENTER,
                                render::TextBaseline::MIDDLE)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }
    return {};
}

[[nodiscard]] auto emit_smith_grid(const geometry::ScreenPoint &center,
                                   double disk_radius,
                                   const SmithOptions &options,
                                   const ChartTheme &theme,
                                   std::vector<geometry::ScreenPoint> &arc_scratch,
                                   render::FrameList &frame) -> std::expected<void, ChartError> {
    const render::FillStyle DISK_FILL{
        .m_color = theme.m_plot_background_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::FillStyle NO_FILL{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_mode = render::FillMode::NONE,
    };
    const render::StrokeStyle RIM_STROKE{
        .m_color = theme.m_axis_stroke.m_color,
        .m_width = 1.6,
        .m_dash = render::LineDashStyle::SOLID,
    };

    if (!frame.PushCircle(center, disk_radius, DISK_FILL, RIM_STROKE) ||
        !frame.PushLine(
            geometry::ScreenSegment{
                .m_start =
                    {
                        .m_x_coord = center.m_x_coord - disk_radius,
                        .m_y_coord = center.m_y_coord,
                    },
                .m_end =
                    {
                        .m_x_coord = center.m_x_coord + disk_radius,
                        .m_y_coord = center.m_y_coord,
                    },
            },
            theme.m_major_grid_stroke)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    if (options.m_show_admittance_grid) {
        if (const auto ADM_RES =
                emit_admittance_overlay(center, disk_radius, theme, arc_scratch, frame);
            !ADM_RES) [[unlikely]] {
            return std::unexpected(ADM_RES.error());
        }
    }

    std::array<char, 24> label_buf{};
    for (const double RES_R : RESISTANCE_CIRCLES) {
        const double RAD = disk_radius / (1.0 + RES_R);
        const double CIRCLE_X = center.m_x_coord + (disk_radius * (RES_R / (1.0 + RES_R)));
        const render::StrokeStyle R_STROKE =
            (std::abs(RES_R - 1.0) < 1e-6) ? theme.m_axis_stroke : theme.m_major_grid_stroke;
        if (!frame.PushCircle(
                geometry::ScreenPoint{
                    .m_x_coord = CIRCLE_X,
                    .m_y_coord = center.m_y_coord,
                },
                RAD,
                NO_FILL,
                R_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }

        if (options.m_show_grid_labels) {
            const double LEFT_X = CIRCLE_X - RAD;
            const auto FMT = std::format_to_n(label_buf.data(), label_buf.size(), "{:.1f}", RES_R);
            const auto LEN = static_cast<std::size_t>(std::distance(label_buf.data(), FMT.out));
            if (!frame.PushText(
                    geometry::ScreenPoint{
                        .m_x_coord = LEFT_X + 3.0,
                        .m_y_coord = center.m_y_coord - 4.0,
                    },
                    std::string_view{label_buf.data(), LEN},
                    std::max(7.0, theme.m_axis_label_font_pt * 0.82),
                    theme.m_axis_label_color,
                    render::TextAlign::LEFT,
                    render::TextBaseline::BOTTOM)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
    }

    if (const auto REACT_RES = emit_reactance_grid_and_labels(
            center, disk_radius, options.m_show_grid_labels, theme, arc_scratch, frame);
        !REACT_RES) [[unlikely]] {
        return std::unexpected(REACT_RES.error());
    }

    const render::ColorRgba VSWR_COL = theme.SeriesColor(2U);
    const render::StrokeStyle VSWR_STROKE{
        .m_color = render::ColorRgba::Rgba(VSWR_COL.m_red, VSWR_COL.m_green, VSWR_COL.m_blue, 145U),
        .m_width = 1.15,
        .m_dash = render::LineDashStyle::DASHED,
    };
    for (const double VSWR_VAL : options.m_vswr_circles) {
        const auto RAD_RES = utilities::vswr_to_gamma_radius(VSWR_VAL);
        if (!RAD_RES || *RAD_RES <= 0.0) {
            continue;
        }
        if (!frame.PushCircle(center, disk_radius * (*RAD_RES), NO_FILL, VSWR_STROKE))
            [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

}  // namespace

ChartSmith::ChartSmith(ChartConfig config, SmithOptions options) noexcept
    : IChartBase(std::move(config)), m_options(std::move(options)) {
    ChartConfig adjusted = GetConfig();
    adjusted.m_show_grid = false;
    SetConfig(std::move(adjusted));
}

auto ChartSmith::SetOptions(SmithOptions options) -> std::expected<void, ChartError> {
    if (!std::isfinite(options.m_trace_width_px) || options.m_trace_width_px <= 0.0) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    for (const double VSWR_VAL : options.m_vswr_circles) {
        if (!std::isfinite(VSWR_VAL) || VSWR_VAL < 1.0) [[unlikely]] {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }
    }
    m_options = std::move(options);
    return {};
}

auto ChartSmith::AddTrace(SmithTraceSpec spec, std::span<const SmithPoint> points)
    -> std::expected<std::size_t, ChartError> {
    if (points.empty()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }

    std::vector<utilities::ReflectionGamma> gammas{};
    std::vector<std::string> labels{};
    gammas.reserve(points.size());
    labels.reserve(points.size());

    for (const SmithPoint &sample : points) {
        if (!sample.IsValid()) [[unlikely]] {
            return std::unexpected(ChartError::INVALID_CONFIG);
        }

        if (spec.m_input_mode == SmithInputMode::NORMALIZED_IMPEDANCE) {
            const auto G_RES =
                utilities::impedance_to_gamma(sample.m_real_part, sample.m_imag_part);
            if (!G_RES) [[unlikely]] {
                return std::unexpected(ChartError::INVALID_CONFIG);
            }
            gammas.push_back(*G_RES);
        } else if (spec.m_input_mode == SmithInputMode::NORMALIZED_ADMITTANCE) {
            const auto G_RES =
                utilities::admittance_to_gamma(sample.m_real_part, sample.m_imag_part);
            if (!G_RES) [[unlikely]] {
                return std::unexpected(ChartError::INVALID_CONFIG);
            }
            gammas.push_back(*G_RES);
        } else {
            gammas.push_back(utilities::ReflectionGamma{
                .m_real = sample.m_real_part,
                .m_imag = sample.m_imag_part,
            });
        }
        labels.push_back(sample.m_freq_label);
    }

    const std::size_t NEW_IDX = m_traces.size();
    m_traces.push_back(TraceStorage{
        .m_spec = std::move(spec),
        .m_gammas = std::move(gammas),
        .m_labels = std::move(labels),
    });
    RebuildLegendEntries();
    return NEW_IDX;
}

void ChartSmith::ClearTraces() noexcept {
    m_traces.clear();
    m_legend_entries.clear();
}

void ChartSmith::RebuildLegendEntries() {
    const ChartTheme THEME = ChartTheme::FromPreset(GetConfig().m_theme_preset);
    m_legend_entries.clear();
    m_legend_entries.reserve(m_traces.size());
    for (std::size_t idx = 0U; idx < m_traces.size(); ++idx) {
        const TraceStorage &storage = m_traces.at(idx);
        m_legend_entries.push_back(LegendEntry{
            .m_label = storage.m_spec.m_name,
            .m_color = resolve_trace_color(storage.m_spec, THEME, idx),
            .m_visible = storage.m_spec.m_visible,
        });
    }
}

auto ChartSmith::ComputePrimaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    const bool HAS_DATA = std::ranges::any_of(m_traces, [](const TraceStorage &storage) noexcept {
        return storage.m_spec.m_visible && !storage.m_gammas.empty();
    });
    if (!HAS_DATA) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }
    const auto BOUNDS_RES = geometry::DataBounds::Create(-1.0, 1.0, -1.0, 1.0);
    if (!BOUNDS_RES) [[unlikely]] {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *BOUNDS_RES;
}

[[nodiscard]] static auto emit_smith_trace_markers(
    std::span<const geometry::ScreenPoint> screen_pts,
    std::span<const std::string> labels,
    render::ColorRgba color,
    const ChartTheme &theme,
    render::FrameList &frame) -> std::expected<void, ChartError> {
    const render::FillStyle DOT_FILL{
        .m_color = theme.m_plot_background_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle DOT_STROKE{
        .m_color = color,
        .m_width = 1.6,
        .m_dash = render::LineDashStyle::SOLID,
    };
    std::size_t idx = 0U;
    for (const geometry::ScreenPoint &vtx_pt : screen_pts) {
        if (!frame.PushCircle(vtx_pt, 3.2, DOT_FILL, DOT_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        if (idx < labels.size()) {
            const std::string &freq_lbl =
                *std::next(labels.begin(), static_cast<std::ptrdiff_t>(idx));
            if (!freq_lbl.empty() && !frame.PushText(
                                         geometry::ScreenPoint{
                                             .m_x_coord = vtx_pt.m_x_coord + 6.0,
                                             .m_y_coord = vtx_pt.m_y_coord - 5.0,
                                         },
                                         freq_lbl,
                                         std::max(7.5, theme.m_axis_label_font_pt * 0.85),
                                         color,
                                         render::TextAlign::LEFT,
                                         render::TextBaseline::BOTTOM)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }
        ++idx;
    }
    return {};
}

auto ChartSmith::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_traces.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const render::FillStyle CANVAS_FILL{
        .m_color = ctx.m_theme.m_background_color,
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle NO_STROKE{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_width = 0.0,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushRect(PLOT_RECT, CANVAS_FILL, NO_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    const double LABEL_PAD = m_options.m_show_grid_labels ? 36.0 : 14.0;
    const double DISK_RADIUS = std::max(24.0,
                                        std::min((PLOT_RECT.m_width * 0.5) - LABEL_PAD,
                                                 (PLOT_RECT.m_height * 0.5) - 24.0));
    const geometry::ScreenPoint CENTER{
        .m_x_coord = PLOT_RECT.m_left + (PLOT_RECT.m_width * 0.5),
        .m_y_coord = PLOT_RECT.m_top + (PLOT_RECT.m_height * 0.5),
    };

    if (const auto GRID_RES =
            emit_smith_grid(CENTER, DISK_RADIUS, m_options, ctx.m_theme, m_arc_scratch, frame);
        !GRID_RES) [[unlikely]] {
        return std::unexpected(GRID_RES.error());
    }

    for (std::size_t trace_idx = 0U; trace_idx < m_traces.size(); ++trace_idx) {
        const TraceStorage &storage = m_traces.at(trace_idx);
        if (!storage.m_spec.m_visible || storage.m_gammas.empty()) {
            continue;
        }
        const render::ColorRgba COLOR = resolve_trace_color(storage.m_spec, ctx.m_theme, trace_idx);

        m_arc_scratch.clear();
        m_arc_scratch.reserve(storage.m_gammas.size());
        for (const utilities::ReflectionGamma &gamma : storage.m_gammas) {
            m_arc_scratch.push_back(gamma_to_screen(CENTER, DISK_RADIUS, gamma));
        }

        if (m_arc_scratch.size() >= 2U) {
            const render::StrokeStyle TRACE_STROKE{
                .m_color = COLOR,
                .m_width = m_options.m_trace_width_px,
                .m_dash = render::LineDashStyle::SOLID,
            };
            if (!frame.PushPolyline(std::span<const geometry::ScreenPoint>{m_arc_scratch},
                                    TRACE_STROKE)) [[unlikely]] {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }

        if (storage.m_spec.m_show_markers) {
            if (const auto MK_RES =
                    emit_smith_trace_markers(std::span<const geometry::ScreenPoint>{m_arc_scratch},
                                             std::span<const std::string>{storage.m_labels},
                                             COLOR,
                                             ctx.m_theme,
                                             frame);
                !MK_RES) [[unlikely]] {
                return std::unexpected(MK_RES.error());
            }
        }
    }

    return {};
}

}  // namespace chartplus::kernel
