// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/chart_base.cpp
// Purpose:     Implementation of ChartBase frame orchestration & 2D/3D stage
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/chart_base.hpp"

#include <algorithm>
#include <array>
#include <utility>

namespace chartplus::kernel {

namespace {

[[nodiscard]] geometry::RectBounds expand_clip_for_3d(const geometry::RectBounds &plot_rect,
                                                      const Projection3D &projection) noexcept {
    if (!projection.Is3D()) {
        return plot_rect;
    }
    const geometry::ScreenPoint SHIFT = projection.TotalDepthShift();
    return geometry::RectBounds{
        .m_left = plot_rect.m_left,
        .m_top = std::max(0.0, plot_rect.m_top - SHIFT.m_y_coord),
        .m_width = plot_rect.m_width + SHIFT.m_x_coord,
        .m_height = plot_rect.m_height + SHIFT.m_y_coord,
    };
}

[[nodiscard]] auto render_3d_stage_walls(const geometry::RectBounds &plot_rect,
                                         const Projection3D &projection,
                                         const ChartTheme &theme,
                                         render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const double DEPTH = projection.Config().m_depth_pixels;
    const geometry::ScreenPoint FTL{
        .m_x_coord = plot_rect.m_left,
        .m_y_coord = plot_rect.m_top,
    };
    const geometry::ScreenPoint FBL{
        .m_x_coord = plot_rect.m_left,
        .m_y_coord = plot_rect.Bottom(),
    };
    const geometry::ScreenPoint FBR{
        .m_x_coord = plot_rect.Right(),
        .m_y_coord = plot_rect.Bottom(),
    };

    const geometry::ScreenPoint BTL = projection.ProjectPoint(FTL, DEPTH);
    const geometry::ScreenPoint BBL = projection.ProjectPoint(FBL, DEPTH);
    const geometry::ScreenPoint BBR = projection.ProjectPoint(FBR, DEPTH);

    // Back wall
    const geometry::RectBounds BACK_WALL{
        .m_left = BTL.m_x_coord,
        .m_top = BTL.m_y_coord,
        .m_width = plot_rect.m_width,
        .m_height = plot_rect.m_height,
    };
    const render::FillStyle BACK_FILL{
        .m_color = theme.m_plot_background_color,
        .m_mode = render::FillMode::SOLID,
    };
    if (!frame.PushRect(BACK_WALL, BACK_FILL, theme.m_plot_border_stroke)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    // Shaded left wall & floor plane
    const std::array<geometry::ScreenPoint, 4> LEFT_WALL{
        FTL,
        BTL,
        BBL,
        FBL,
    };
    const render::FillStyle LEFT_FILL{
        .m_color = ChartTheme::AdjustBrightness(theme.m_plot_background_color, 0.85),
        .m_mode = render::FillMode::SOLID,
    };
    if (!frame.PushPolygon(LEFT_WALL, LEFT_FILL, theme.m_plot_border_stroke)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    const std::array<geometry::ScreenPoint, 4> FLOOR_QUAD{
        FBL,
        BBL,
        BBR,
        FBR,
    };
    const render::FillStyle FLOOR_FILL{
        .m_color = ChartTheme::AdjustBrightness(theme.m_plot_background_color, 0.72),
        .m_mode = render::FillMode::SOLID,
    };
    if (!frame.PushPolygon(FLOOR_QUAD, FLOOR_FILL, theme.m_plot_border_stroke)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    return {};
}

[[nodiscard]] auto render_x_ticks(const ChartFrameContext &ctx, render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const double DEPTH = ctx.m_projection.Config().m_depth_pixels;
    constexpr double TICK_LEN = 5.0;
    constexpr double LABEL_OFFSET = 14.0;

    for (const AxisTick &tick : ctx.m_x_axis.m_ticks) {
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = tick.m_data_value,
            .m_y = ctx.m_primary_bounds.MinY(),
        });
        if (!SCREEN_PT) {
            continue;
        }
        const double TICK_X = SCREEN_PT->m_x_coord;
        if (TICK_X < (PLOT_RECT.m_left - 0.5) || TICK_X > (PLOT_RECT.Right() + 0.5)) {
            continue;
        }

        const geometry::ScreenPoint FRONT_BOT{
            .m_x_coord = TICK_X,
            .m_y_coord = PLOT_RECT.Bottom(),
        };
        const geometry::ScreenPoint TICK_END{
            .m_x_coord = TICK_X,
            .m_y_coord = PLOT_RECT.Bottom() + TICK_LEN,
        };
        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start = FRONT_BOT,
                    .m_end = TICK_END,
                },
                ctx.m_theme.m_axis_stroke)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }

        if (ctx.m_projection.Is3D()) {
            const geometry::ScreenPoint BACK_BOT = ctx.m_projection.ProjectPoint(FRONT_BOT, DEPTH);
            const geometry::ScreenPoint BACK_TOP{
                .m_x_coord = BACK_BOT.m_x_coord,
                .m_y_coord = BACK_BOT.m_y_coord - PLOT_RECT.m_height,
            };
            if (!frame.PushLine(
                    geometry::ScreenSegment{
                        .m_start = BACK_BOT,
                        .m_end = BACK_TOP,
                    },
                    ctx.m_theme.m_major_grid_stroke)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        } else {
            const geometry::ScreenPoint TOP_PT{
                .m_x_coord = TICK_X,
                .m_y_coord = PLOT_RECT.m_top,
            };
            if (!frame.PushLine(
                    geometry::ScreenSegment{
                        .m_start = FRONT_BOT,
                        .m_end = TOP_PT,
                    },
                    ctx.m_theme.m_major_grid_stroke)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }

        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = TICK_X,
                    .m_y_coord = PLOT_RECT.Bottom() + LABEL_OFFSET,
                },
                tick.m_label,
                ctx.m_theme.m_axis_label_font_pt,
                ctx.m_theme.m_axis_label_color,
                render::TextAlign::CENTER,
                render::TextBaseline::TOP)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

[[nodiscard]] auto render_y_ticks(const ChartFrameContext &ctx, render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const double DEPTH = ctx.m_projection.Config().m_depth_pixels;
    constexpr double TICK_LEN = 5.0;
    constexpr double LABEL_GAP = 8.0;

    for (const AxisTick &tick : ctx.m_y_axis.m_ticks) {
        const auto SCREEN_PT = ctx.m_primary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = ctx.m_primary_bounds.MinX(),
            .m_y = tick.m_data_value,
        });
        if (!SCREEN_PT) {
            continue;
        }
        const double TICK_Y = SCREEN_PT->m_y_coord;
        if (TICK_Y < (PLOT_RECT.m_top - 0.5) || TICK_Y > (PLOT_RECT.Bottom() + 0.5)) {
            continue;
        }

        const geometry::ScreenPoint FRONT_LEFT{
            .m_x_coord = PLOT_RECT.m_left,
            .m_y_coord = TICK_Y,
        };
        const geometry::ScreenPoint TICK_OUT{
            .m_x_coord = PLOT_RECT.m_left - TICK_LEN,
            .m_y_coord = TICK_Y,
        };
        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start = FRONT_LEFT,
                    .m_end = TICK_OUT,
                },
                ctx.m_theme.m_axis_stroke)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }

        if (ctx.m_projection.Is3D()) {
            const geometry::ScreenPoint BACK_LEFT =
                ctx.m_projection.ProjectPoint(FRONT_LEFT, DEPTH);
            const geometry::ScreenPoint BACK_RIGHT{
                .m_x_coord = BACK_LEFT.m_x_coord + PLOT_RECT.m_width,
                .m_y_coord = BACK_LEFT.m_y_coord,
            };
            if (!frame.PushLine(
                    geometry::ScreenSegment{
                        .m_start = FRONT_LEFT,
                        .m_end = BACK_LEFT,
                    },
                    ctx.m_theme.m_major_grid_stroke) ||
                !frame.PushLine(
                    geometry::ScreenSegment{
                        .m_start = BACK_LEFT,
                        .m_end = BACK_RIGHT,
                    },
                    ctx.m_theme.m_major_grid_stroke)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        } else {
            const geometry::ScreenPoint FRONT_RIGHT{
                .m_x_coord = PLOT_RECT.Right(),
                .m_y_coord = TICK_Y,
            };
            if (!frame.PushLine(
                    geometry::ScreenSegment{
                        .m_start = FRONT_LEFT,
                        .m_end = FRONT_RIGHT,
                    },
                    ctx.m_theme.m_major_grid_stroke)) {
                return std::unexpected(ChartError::RENDER_FAILURE);
            }
        }

        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = PLOT_RECT.m_left - LABEL_GAP,
                    .m_y_coord = TICK_Y,
                },
                tick.m_label,
                ctx.m_theme.m_axis_label_font_pt,
                ctx.m_theme.m_axis_label_color,
                render::TextAlign::RIGHT,
                render::TextBaseline::MIDDLE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

[[nodiscard]] auto render_secondary_y_ticks(const ChartFrameContext &ctx, render::FrameList &frame)
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    constexpr double TICK_LEN = 5.0;
    constexpr double LABEL_GAP = 8.0;

    for (const AxisTick &tick : ctx.m_secondary_y_axis.m_ticks) {
        const auto SCREEN_PT = ctx.m_secondary_transform.DataToScreen(ds::DataPoint2D{
            .m_x = ctx.m_secondary_bounds.MinX(),
            .m_y = tick.m_data_value,
        });
        if (!SCREEN_PT) {
            continue;
        }
        const double TICK_Y = SCREEN_PT->m_y_coord;
        if (TICK_Y < (PLOT_RECT.m_top - 0.5) || TICK_Y > (PLOT_RECT.Bottom() + 0.5)) {
            continue;
        }

        const geometry::ScreenPoint RIGHT_EDGE{
            .m_x_coord = PLOT_RECT.Right(),
            .m_y_coord = TICK_Y,
        };
        const geometry::ScreenPoint TICK_OUT{
            .m_x_coord = PLOT_RECT.Right() + TICK_LEN,
            .m_y_coord = TICK_Y,
        };
        if (!frame.PushLine(
                geometry::ScreenSegment{
                    .m_start = RIGHT_EDGE,
                    .m_end = TICK_OUT,
                },
                ctx.m_theme.m_axis_stroke) ||
            !frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = PLOT_RECT.Right() + LABEL_GAP,
                    .m_y_coord = TICK_Y,
                },
                tick.m_label,
                ctx.m_theme.m_axis_label_font_pt,
                ctx.m_theme.m_axis_label_color,
                render::TextAlign::LEFT,
                render::TextBaseline::MIDDLE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

}  // namespace

IChartBase::IChartBase(ChartConfig config) noexcept : m_config(std::move(config)) {}

auto IChartBase::ComputeSecondaryBounds() const -> std::expected<geometry::DataBounds, ChartError> {
    const auto DEFAULT_BOUNDS = geometry::DataBounds::Create(0.0, 1.0, 0.0, 1.0);
    if (!DEFAULT_BOUNDS) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *DEFAULT_BOUNDS;
}

auto IChartBase::ComputeEffectiveViewport(const geometry::Viewport &base_viewport,
                                          const Projection3D &projection) const noexcept
    -> std::expected<geometry::Viewport, ChartError> {
    geometry::Margins margins = base_viewport.GetMargins();
    if (!m_config.m_title.empty()) {
        margins.m_top += 20.0;
    }
    if (!m_config.m_subtitle.empty()) {
        margins.m_top += 14.0;
    }
    if (m_config.m_show_legend && !GetLegendEntries().empty()) {
        margins.m_top += 22.0;
    }
    if (m_config.m_has_secondary_y_axis) {
        margins.m_right = std::max(margins.m_right, 56.0);
    }
    if (!m_config.m_x_axis_title.empty()) {
        margins.m_bottom += 16.0;
    }
    if (!m_config.m_y_axis_title.empty()) {
        margins.m_left += 16.0;
    }

    const geometry::ScreenPoint DEPTH_SHIFT = projection.TotalDepthShift();
    margins.m_right += DEPTH_SHIFT.m_x_coord;
    margins.m_top += DEPTH_SHIFT.m_y_coord;

    const auto EFFECTIVE = geometry::Viewport::Create(base_viewport.TotalWidth(),
                                                      base_viewport.TotalHeight(),
                                                      margins);
    if (!EFFECTIVE) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    return *EFFECTIVE;
}

auto IChartBase::BuildFrame(const geometry::Viewport &base_viewport, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const ChartTheme THEME = ChartTheme::FromPreset(m_config.m_theme_preset);
    const Projection3D PROJECTION(m_config.m_projection_3d);

    const auto EFFECTIVE_VP = ComputeEffectiveViewport(base_viewport, PROJECTION);
    if (!EFFECTIVE_VP) {
        return std::unexpected(EFFECTIVE_VP.error());
    }

    const auto RAW_PRIMARY = ComputePrimaryBounds();
    if (!RAW_PRIMARY) {
        return std::unexpected(RAW_PRIMARY.error());
    }

    const auto X_AXIS =
        AxisScale::Compute(RAW_PRIMARY->MinX(), RAW_PRIMARY->MaxX(), m_config.m_x_axis_config);
    const auto Y_AXIS =
        AxisScale::Compute(RAW_PRIMARY->MinY(), RAW_PRIMARY->MaxY(), m_config.m_y_axis_config);
    if (!X_AXIS || !Y_AXIS) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const auto NICE_PRIMARY = geometry::DataBounds::Create(X_AXIS->m_axis_min,
                                                           X_AXIS->m_axis_max,
                                                           Y_AXIS->m_axis_min,
                                                           Y_AXIS->m_axis_max);
    if (!NICE_PRIMARY) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const auto RAW_SECONDARY = ComputeSecondaryBounds();
    if (!RAW_SECONDARY) {
        return std::unexpected(RAW_SECONDARY.error());
    }
    const auto SEC_Y_AXIS = AxisScale::Compute(RAW_SECONDARY->MinY(),
                                               RAW_SECONDARY->MaxY(),
                                               m_config.m_secondary_y_axis_config);
    if (!SEC_Y_AXIS) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }
    const auto NICE_SECONDARY = geometry::DataBounds::Create(X_AXIS->m_axis_min,
                                                             X_AXIS->m_axis_max,
                                                             SEC_Y_AXIS->m_axis_min,
                                                             SEC_Y_AXIS->m_axis_max);
    if (!NICE_SECONDARY) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const auto PRIMARY_XFORM =
        geometry::CoordinateTransform::Create(*EFFECTIVE_VP,
                                              *NICE_PRIMARY,
                                              m_config.m_x_axis_config.m_scale_type,
                                              m_config.m_y_axis_config.m_scale_type);
    const auto SECONDARY_XFORM =
        geometry::CoordinateTransform::Create(*EFFECTIVE_VP,
                                              *NICE_SECONDARY,
                                              m_config.m_x_axis_config.m_scale_type,
                                              m_config.m_secondary_y_axis_config.m_scale_type);
    if (!PRIMARY_XFORM || !SECONDARY_XFORM) {
        return std::unexpected(ChartError::GEOMETRY_FAILURE);
    }

    const ChartFrameContext CTX{
        .m_effective_viewport = *EFFECTIVE_VP,
        .m_primary_bounds = *NICE_PRIMARY,
        .m_secondary_bounds = *NICE_SECONDARY,
        .m_primary_transform = *PRIMARY_XFORM,
        .m_secondary_transform = *SECONDARY_XFORM,
        .m_x_axis = *X_AXIS,
        .m_y_axis = *Y_AXIS,
        .m_secondary_y_axis = *SEC_Y_AXIS,
        .m_theme = THEME,
        .m_projection = PROJECTION,
    };

    frame.Reset(base_viewport);
    frame.PushClear(THEME.m_background_color);

    if (const auto STAGE_RES = RenderStageAndGrid(CTX, frame); !STAGE_RES) {
        return std::unexpected(STAGE_RES.error());
    }
    if (const auto AXES_RES = RenderAxesAndTicks(CTX, frame); !AXES_RES) {
        return std::unexpected(AXES_RES.error());
    }

    frame.PushClip(expand_clip_for_3d(EFFECTIVE_VP->GetPlotRect(), PROJECTION));
    if (const auto PLOT_RES = RenderPlotContent(CTX, frame); !PLOT_RES) {
        frame.PushResetClip();
        return std::unexpected(PLOT_RES.error());
    }
    frame.PushResetClip();

    if (const auto HEADER_RES = RenderHeaderAndLegend(base_viewport, THEME, frame); !HEADER_RES) {
        return std::unexpected(HEADER_RES.error());
    }
    return RenderHoverOverlay(CTX, frame);
}

auto IChartBase::RenderStageAndGrid(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    if (ctx.m_projection.Is3D()) {
        return render_3d_stage_walls(PLOT_RECT, ctx.m_projection, ctx.m_theme, frame);
    }

    const render::FillStyle PLOT_FILL{
        .m_color = ctx.m_theme.m_plot_background_color,
        .m_mode = render::FillMode::SOLID,
    };
    if (!frame.PushRect(PLOT_RECT, PLOT_FILL, ctx.m_theme.m_plot_border_stroke)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }
    return {};
}

auto IChartBase::RenderAxesAndTicks(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (m_config.m_show_grid) {
        if (const auto X_RES = render_x_ticks(ctx, frame); !X_RES) {
            return std::unexpected(X_RES.error());
        }
        if (const auto Y_RES = render_y_ticks(ctx, frame); !Y_RES) {
            return std::unexpected(Y_RES.error());
        }
        if (m_config.m_has_secondary_y_axis) {
            if (const auto SEC_RES = render_secondary_y_ticks(ctx, frame); !SEC_RES) {
                return std::unexpected(SEC_RES.error());
            }
        }
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const geometry::ScreenPoint ORIGIN_PT{
        .m_x_coord = PLOT_RECT.m_left,
        .m_y_coord = PLOT_RECT.Bottom(),
    };
    const geometry::ScreenPoint X_END_PT{
        .m_x_coord = PLOT_RECT.Right(),
        .m_y_coord = PLOT_RECT.Bottom(),
    };
    const geometry::ScreenPoint Y_TOP_PT{
        .m_x_coord = PLOT_RECT.m_left,
        .m_y_coord = PLOT_RECT.m_top,
    };

    if (!frame.PushLine(
            geometry::ScreenSegment{
                .m_start = ORIGIN_PT,
                .m_end = X_END_PT,
            },
            ctx.m_theme.m_axis_stroke) ||
        !frame.PushLine(
            geometry::ScreenSegment{
                .m_start = ORIGIN_PT,
                .m_end = Y_TOP_PT,
            },
            ctx.m_theme.m_axis_stroke)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    if (!m_config.m_x_axis_title.empty()) {
        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = PLOT_RECT.m_left + (PLOT_RECT.m_width * 0.5),
                    .m_y_coord = PLOT_RECT.Bottom() + 34.0,
                },
                m_config.m_x_axis_title,
                ctx.m_theme.m_axis_title_font_pt,
                ctx.m_theme.m_axis_title_color,
                render::TextAlign::CENTER,
                render::TextBaseline::TOP)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    if (!m_config.m_y_axis_title.empty()) {
        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = 16.0,
                    .m_y_coord = PLOT_RECT.m_top + (PLOT_RECT.m_height * 0.5),
                },
                m_config.m_y_axis_title,
                ctx.m_theme.m_axis_title_font_pt,
                ctx.m_theme.m_axis_title_color,
                render::TextAlign::CENTER,
                render::TextBaseline::MIDDLE,
                -90.0)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

auto IChartBase::RenderHeaderAndLegend(const geometry::Viewport &base_viewport,
                                       const ChartTheme &theme,
                                       render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    double cursor_y = 14.0;
    const double CENTER_X = base_viewport.TotalWidth() * 0.5;

    if (!m_config.m_title.empty()) {
        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = CENTER_X,
                    .m_y_coord = cursor_y,
                },
                m_config.m_title,
                theme.m_title_font_pt,
                theme.m_title_color,
                render::TextAlign::CENTER,
                render::TextBaseline::TOP)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        cursor_y += 20.0;
    }

    if (!m_config.m_subtitle.empty()) {
        if (!frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = CENTER_X,
                    .m_y_coord = cursor_y,
                },
                m_config.m_subtitle,
                theme.m_subtitle_font_pt,
                theme.m_subtitle_color,
                render::TextAlign::CENTER,
                render::TextBaseline::TOP)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        cursor_y += 16.0;
    }

    const std::span<const LegendEntry> ENTRIES = GetLegendEntries();
    if (!m_config.m_show_legend || ENTRIES.empty()) {
        return {};
    }

    double swatch_x = base_viewport.GetMargins().m_left;
    constexpr double SWATCH_SIZE = 10.0;
    constexpr double ENTRY_STRIDE = 110.0;

    for (const LegendEntry &entry : ENTRIES) {
        if (!entry.m_visible) {
            continue;
        }
        const render::FillStyle SWATCH_FILL{
            .m_color = entry.m_color,
            .m_mode = render::FillMode::SOLID,
        };
        const render::StrokeStyle NO_STROKE{
            .m_color = render::ColorRgba::TRANSPARENT,
            .m_width = 0.0,
            .m_dash = render::LineDashStyle::SOLID,
        };
        if (!frame.PushRect(
                geometry::RectBounds{
                    .m_left = swatch_x,
                    .m_top = cursor_y,
                    .m_width = SWATCH_SIZE,
                    .m_height = SWATCH_SIZE,
                },
                SWATCH_FILL,
                NO_STROKE) ||
            !frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = swatch_x + SWATCH_SIZE + 6.0,
                    .m_y_coord = cursor_y + (SWATCH_SIZE * 0.5),
                },
                entry.m_label,
                theme.m_legend_font_pt,
                theme.m_legend_text_color,
                render::TextAlign::LEFT,
                render::TextBaseline::MIDDLE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
        swatch_x += ENTRY_STRIDE;
    }
    return {};
}

auto IChartBase::RenderHoverOverlay(const ChartFrameContext &ctx, render::FrameList &frame) const
    -> std::expected<void, ChartError> {
    if (!m_hover.m_active || !ctx.m_effective_viewport.ContainsPlotPoint(m_hover.m_cursor_pos)) {
        return {};
    }

    const geometry::RectBounds PLOT_RECT = ctx.m_effective_viewport.GetPlotRect();
    const render::StrokeStyle CROSSHAIR_STROKE{
        .m_color = ctx.m_theme.m_tooltip_border_stroke.m_color,
        .m_width = 1.0,
        .m_dash = render::LineDashStyle::DASHED,
    };

    if (!frame.PushLine(
            geometry::ScreenSegment{
                .m_start =
                    geometry::ScreenPoint{
                        .m_x_coord = m_hover.m_cursor_pos.m_x_coord,
                        .m_y_coord = PLOT_RECT.m_top,
                    },
                .m_end =
                    geometry::ScreenPoint{
                        .m_x_coord = m_hover.m_cursor_pos.m_x_coord,
                        .m_y_coord = PLOT_RECT.Bottom(),
                    },
            },
            CROSSHAIR_STROKE) ||
        !frame.PushLine(
            geometry::ScreenSegment{
                .m_start =
                    geometry::ScreenPoint{
                        .m_x_coord = PLOT_RECT.m_left,
                        .m_y_coord = m_hover.m_cursor_pos.m_y_coord,
                    },
                .m_end =
                    geometry::ScreenPoint{
                        .m_x_coord = PLOT_RECT.Right(),
                        .m_y_coord = m_hover.m_cursor_pos.m_y_coord,
                    },
            },
            CROSSHAIR_STROKE)) {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    if (!m_hover.m_readout_text.empty()) {
        constexpr double CARD_WIDTH = 148.0;
        constexpr double CARD_HEIGHT = 24.0;
        const double CARD_X =
            std::min(m_hover.m_cursor_pos.m_x_coord + 10.0, PLOT_RECT.Right() - CARD_WIDTH);
        const double CARD_Y =
            std::max(m_hover.m_cursor_pos.m_y_coord - CARD_HEIGHT - 8.0, PLOT_RECT.m_top);

        const render::FillStyle CARD_FILL{
            .m_color = ctx.m_theme.m_tooltip_bg_color,
            .m_mode = render::FillMode::SOLID,
        };
        if (!frame.PushRect(
                geometry::RectBounds{
                    .m_left = CARD_X,
                    .m_top = CARD_Y,
                    .m_width = CARD_WIDTH,
                    .m_height = CARD_HEIGHT,
                },
                CARD_FILL,
                ctx.m_theme.m_tooltip_border_stroke) ||
            !frame.PushText(
                geometry::ScreenPoint{
                    .m_x_coord = CARD_X + 8.0,
                    .m_y_coord = CARD_Y + (CARD_HEIGHT * 0.5),
                },
                m_hover.m_readout_text,
                ctx.m_theme.m_legend_font_pt,
                ctx.m_theme.m_legend_text_color,
                render::TextAlign::LEFT,
                render::TextBaseline::MIDDLE)) {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }
    return {};
}

}  // namespace chartplus::kernel
