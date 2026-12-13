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
constexpr std::size_t REACTANCE_ARC_SAMPLES = 48U;

[[nodiscard]] render::TextAlign select_smith_rim_align(double cos_val) noexcept {
    if (cos_val > 0.22) {
        return render::TextAlign::LEFT;
    }
    if (cos_val < -0.22) {
        return render::TextAlign::RIGHT;
    }
    return render::TextAlign::CENTER;
}

[[nodiscard]] render::TextBaseline select_smith_rim_baseline(double screen_sin_val) noexcept {
    if (screen_sin_val > 0.30) {
        return render::TextBaseline::TOP;
    }
    if (screen_sin_val < -0.30) {
        return render::TextBaseline::BOTTOM;
    }
    return render::TextBaseline::MIDDLE;
}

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

struct CanonicalReactanceTable {
    std::array<std::array<utilities::ReflectionGamma, REACTANCE_ARC_SAMPLES + 1U>,
               REACTANCE_ARCS.size()>
        m_arcs{};
};

[[nodiscard]] const CanonicalReactanceTable &canonical_reactance_table() noexcept {
    static const CanonicalReactanceTable TABLE = []() noexcept {
        CanonicalReactanceTable tbl{};
        for (std::size_t arc_idx = 0U; arc_idx < REACTANCE_ARCS.size(); ++arc_idx) {
            const double ABS_X = REACTANCE_ARCS[arc_idx];
            const double RADIUS_X = 1.0 / ABS_X;
            const double X_SQ_PLUS_ONE = (ABS_X * ABS_X) + 1.0;
            const double DELTA_U0 = -2.0 / X_SQ_PLUS_ONE;
            const double DELTA_V0 = ((ABS_X * ABS_X) - 1.0) / (ABS_X * X_SQ_PLUS_ONE);
            double phi_start = std::atan2(DELTA_V0, DELTA_U0);
            if (phi_start > 0.0) {
                phi_start -= 2.0 * std::numbers::pi;
            }
            const double PHI_END = -0.5 * std::numbers::pi;
            for (std::size_t step_idx = 0U; step_idx <= REACTANCE_ARC_SAMPLES; ++step_idx) {
                const double FRAC =
                    static_cast<double>(step_idx) / static_cast<double>(REACTANCE_ARC_SAMPLES);
                const double PHI = phi_start + (FRAC * (PHI_END - phi_start));
                tbl.m_arcs[arc_idx][step_idx] = utilities::ReflectionGamma{
                    .m_real = 1.0 + (RADIUS_X * std::cos(PHI)),
                    .m_imag = RADIUS_X + (RADIUS_X * std::sin(PHI)),
                };
            }
        }
        return tbl;
    }();
    return TABLE;
}

[[nodiscard]] auto emit_precomputed_reactance_arc(
    const geometry::ScreenPoint &center,
    double disk_radius,
    std::span<const utilities::ReflectionGamma> canonical_arc,
    double sign_x,
    bool invert_admittance,
    const render::StrokeStyle &stroke,
    std::vector<geometry::ScreenPoint> &arc_scratch,
    render::FrameList &frame) -> std::expected<void, ChartError> {
    arc_scratch.clear();
    arc_scratch.reserve(canonical_arc.size());
    const double U_SIGN = invert_admittance ? -1.0 : 1.0;
    const double V_SIGN = (invert_admittance ? -1.0 : 1.0) * sign_x;
    for (const utilities::ReflectionGamma &pt : canonical_arc) {
        arc_scratch.push_back(gamma_to_screen(center,
                                              disk_radius,
                                              utilities::ReflectionGamma{
                                                  .m_real = U_SIGN * pt.m_real,
                                                  .m_imag = V_SIGN * pt.m_imag,
                                              }));
    }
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
    const auto &ARC_TBL = canonical_reactance_table();
    for (std::size_t arc_idx = 0U; arc_idx < REACTANCE_ARCS.size(); ++arc_idx) {
        const std::span<const utilities::ReflectionGamma> CANONICAL{ARC_TBL.m_arcs[arc_idx]};
        if (!emit_precomputed_reactance_arc(
                center, disk_radius, CANONICAL, 1.0, true, ADM_STROKE, arc_scratch, frame) ||
            !emit_precomputed_reactance_arc(
                center, disk_radius, CANONICAL, -1.0, true, ADM_STROKE, arc_scratch, frame))
            [[unlikely]] {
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
    const auto &ARC_TBL = canonical_reactance_table();
    for (std::size_t arc_idx = 0U; arc_idx < REACTANCE_ARCS.size(); ++arc_idx) {
        const double REACT_X = REACTANCE_ARCS[arc_idx];
        const std::span<const utilities::ReflectionGamma> CANONICAL{ARC_TBL.m_arcs[arc_idx]};
        if (!emit_precomputed_reactance_arc(center,
                                            disk_radius,
                                            CANONICAL,
                                            1.0,
                                            false,
                                            theme.m_major_grid_stroke,
                                            arc_scratch,
                                            frame) ||
            !emit_precomputed_reactance_arc(center,
                                            disk_radius,
                                            CANONICAL,
                                            -1.0,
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
            const geometry::ScreenPoint RIM_PT = gamma_to_screen(center, disk_radius + 6.0, *RIM_G);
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
                                select_smith_rim_align(RIM_G->m_real),
                                select_smith_rim_baseline(-RIM_G->m_imag))) [[unlikely]] {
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

    if (options.m_show_grid_labels) {
        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = center.m_x_coord - disk_radius - 5.0,
                    .m_y_coord = center.m_y_coord,
                },
                "0.0",
                std::max(7.0, theme.m_axis_label_font_pt * 0.82),
                theme.m_axis_label_color,
                render::TextAlign::RIGHT,
                render::TextBaseline::MIDDLE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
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
    ChartBase::SetConfig(std::move(adjusted));
}

void ChartSmith::SetConfig(ChartConfig config) noexcept {
    config.m_show_grid = false;
    ChartBase::SetConfig(std::move(config));
    RebuildLegendEntries();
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

auto ChartSmith::SetTraceVisible(std::size_t trace_idx, bool visible) noexcept
    -> std::expected<void, ChartError> {
    if (trace_idx >= m_traces.size()) [[unlikely]] {
        return std::unexpected(ChartError::INVALID_CONFIG);
    }
    m_traces.at(trace_idx).m_spec.m_visible = visible;
    if (trace_idx < m_legend_entries.size()) {
        m_legend_entries.at(trace_idx).m_visible = visible;
    }
    return {};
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
    for (std::size_t idx = 0U; idx < screen_pts.size(); ++idx) {
        const geometry::ScreenPoint &vtx_pt = screen_pts[idx];
        if (!frame.PushCircle(vtx_pt, 3.2, DOT_FILL, DOT_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        if (idx < labels.size()) {
            const std::string &freq_lbl = labels[idx];
            if (!freq_lbl.empty()) {
                double offset_x = 6.0;
                double offset_y = -5.0;
                render::TextAlign align = render::TextAlign::LEFT;
                render::TextBaseline baseline = render::TextBaseline::BOTTOM;
                if ((idx + 1U) < screen_pts.size()) {
                    const geometry::ScreenPoint &next_pt = screen_pts[idx + 1U];
                    const double DX = next_pt.m_x_coord - vtx_pt.m_x_coord;
                    const double DY = next_pt.m_y_coord - vtx_pt.m_y_coord;
                    if (DX > 0.0 && std::abs(DY) < 28.0) {
                        // Next marker lies directly to the right — place label above-left
                        offset_x = -5.0;
                        offset_y = -6.0;
                        align = render::TextAlign::RIGHT;
                        baseline = render::TextBaseline::BOTTOM;
                    } else if (DX > 0.0 && DY < 0.0) {
                        // Trace moves up-right — place label below-right clear of the chord
                        offset_x = 7.0;
                        offset_y = 3.0;
                        align = render::TextAlign::LEFT;
                        baseline = render::TextBaseline::TOP;
                    }
                }
                if (!frame.PushText(
                        geometry::ScreenPoint{
                            .m_x_coord = vtx_pt.m_x_coord + offset_x,
                            .m_y_coord = vtx_pt.m_y_coord + offset_y,
                        },
                        freq_lbl,
                        std::max(7.5, theme.m_axis_label_font_pt * 0.85),
                        color,
                        align,
                        baseline)) [[unlikely]] {
                    return std::unexpected(ChartError::RENDER_FAILURE);
                }
            }
        }
    }
    return {};
}

auto ChartSmith::RenderPlotContent(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_traces.empty()) [[unlikely]] {
        return std::unexpected(ChartError::EMPTY_SERIES);
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();

    const double LABEL_PAD = m_options.m_show_grid_labels ? 46.0 : 14.0;
    const double DISK_RADIUS = std::max(24.0,
                                        std::min((PLOT_RECT.m_width * 0.5) - LABEL_PAD,
                                                 (PLOT_RECT.m_height * 0.5) - 28.0));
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
