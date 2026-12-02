// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/cylinder_3d_detail.hpp
// Purpose:     Smooth Lambertian/specular 3D vertical cylinder emitter helper
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/kernel/projection_3d.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <numbers>
#include <span>

namespace chartplus::kernel::detail {

/// @brief Emits a smoothly shaded vertical 3D cylinder (curved barrel + elliptical top cap).
/// @details Subdivides the front cylindrical surface into 12 seam-free shaded quads with
///          Lambertian + specular lighting and caps the top with a 20-vertex lit ellipse.
///          Zero heap allocations (stack-only vertex arrays).
[[nodiscard]] inline auto emit_smooth_vertical_cylinder_3d(double center_x,
                                                           double top_y,
                                                           double bottom_y,
                                                           double radius_x,
                                                           double z_mid,
                                                           const Projection3D &projection,
                                                           render::ColorRgba base_color,
                                                           bool hollow_glass,
                                                           render::FrameList &frame)
    -> std::expected<void, ChartError> {
    constexpr std::size_t BARREL_STRIPS = 12U;
    constexpr std::size_t CAP_VERTICES = 20U;
    constexpr double TWO_PI = 2.0 * std::numbers::pi;
    constexpr double LIGHT_ANGLE = 0.34 * std::numbers::pi;

    const double SAFE_RX = std::max(1.5, radius_x);
    const double SAFE_RY = std::clamp(SAFE_RX * 0.36, 1.4, 9.0);
    const double BODY_HEIGHT = std::max(2.0, bottom_y - top_y);

    const geometry::ScreenPoint TOP_CENTER = projection.ProjectPoint(
        geometry::ScreenPoint{
            .m_x_coord = center_x,
            .m_y_coord = top_y,
        },
        z_mid);
    const geometry::ScreenPoint BOT_CENTER{
        .m_x_coord = TOP_CENTER.m_x_coord,
        .m_y_coord = TOP_CENTER.m_y_coord + BODY_HEIGHT,
    };

    const double LIGHT_NX = -std::cos(LIGHT_ANGLE);
    const double LIGHT_NY = std::sin(LIGHT_ANGLE);
    const double HALF_X = LIGHT_NX;
    const double HALF_Y = LIGHT_NY + 1.0;
    const double HALF_LEN = std::hypot(HALF_X, HALF_Y);
    const double NORM_HALF_X = HALF_X / HALF_LEN;
    const double NORM_HALF_Y = HALF_Y / HALF_LEN;

    const std::uint8_t BARREL_ALPHA = hollow_glass ? 78U : base_color.m_alpha;
    const render::StrokeStyle SEAM_FREE_STROKE{
        .m_color = render::ColorRgba::TRANSPARENT,
        .m_width = 0.0,
        .m_dash = render::LineDashStyle::SOLID,
    };

    const double THETA_STEP = std::numbers::pi / static_cast<double>(BARREL_STRIPS);
    for (std::size_t strip_idx = 0U; strip_idx < BARREL_STRIPS; ++strip_idx) {
        const double THETA_0 = static_cast<double>(strip_idx) * THETA_STEP;
        const double THETA_1 = THETA_0 + THETA_STEP;
        const double THETA_MID = 0.5 * (THETA_0 + THETA_1);

        const double NORM_X = -std::cos(THETA_MID);
        const double NORM_Y = std::sin(THETA_MID);
        const double DIFFUSE = std::max(0.0, (NORM_X * LIGHT_NX) + (NORM_Y * LIGHT_NY));
        const double SPEC_DOT = std::max(0.0, (NORM_X * NORM_HALF_X) + (NORM_Y * NORM_HALF_Y));
        const double SPECULAR = std::pow(SPEC_DOT, 12.0);
        const double SHADE_FACTOR = 0.58 + (0.56 * DIFFUSE) + (0.28 * SPECULAR);

        const render::ColorRgba LIT_RGB = ChartTheme::AdjustBrightness(base_color, SHADE_FACTOR);
        const render::FillStyle STRIP_FILL{
            .m_color = render::ColorRgba::Rgba(
                LIT_RGB.m_red, LIT_RGB.m_green, LIT_RGB.m_blue, BARREL_ALPHA),
            .m_mode = render::FillMode::SOLID,
        };

        const double OFF_X0 = -SAFE_RX * std::cos(THETA_0);
        const double OFF_Y0 = SAFE_RY * std::sin(THETA_0);
        const double OFF_X1 = -SAFE_RX * std::cos(THETA_1);
        const double OFF_Y1 = SAFE_RY * std::sin(THETA_1);

        const std::array<geometry::ScreenPoint, 4U> STRIP_QUAD{
            geometry::ScreenPoint{
                .m_x_coord = TOP_CENTER.m_x_coord + OFF_X0,
                .m_y_coord = TOP_CENTER.m_y_coord + OFF_Y0,
            },
            geometry::ScreenPoint{
                .m_x_coord = TOP_CENTER.m_x_coord + OFF_X1,
                .m_y_coord = TOP_CENTER.m_y_coord + OFF_Y1,
            },
            geometry::ScreenPoint{
                .m_x_coord = BOT_CENTER.m_x_coord + OFF_X1,
                .m_y_coord = BOT_CENTER.m_y_coord + OFF_Y1,
            },
            geometry::ScreenPoint{
                .m_x_coord = BOT_CENTER.m_x_coord + OFF_X0,
                .m_y_coord = BOT_CENTER.m_y_coord + OFF_Y0,
            },
        };
        if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{STRIP_QUAD},
                               STRIP_FILL,
                               SEAM_FREE_STROKE)) [[unlikely]] {
            return std::unexpected(ChartError::RENDER_FAILURE);
        }
    }

    // Crisp subtle vertical silhouette edges for definition on both dark and light themes
    const render::StrokeStyle SILHOUETTE_STROKE{
        .m_color = ChartTheme::AdjustBrightness(base_color, hollow_glass ? 1.15 : 0.62),
        .m_width = hollow_glass ? 1.1 : 0.7,
        .m_dash = render::LineDashStyle::SOLID,
    };
    const geometry::ScreenSegment LEFT_EDGE{
        .m_start =
            geometry::ScreenPoint{
                .m_x_coord = TOP_CENTER.m_x_coord - SAFE_RX,
                .m_y_coord = TOP_CENTER.m_y_coord,
            },
        .m_end =
            geometry::ScreenPoint{
                .m_x_coord = BOT_CENTER.m_x_coord - SAFE_RX,
                .m_y_coord = BOT_CENTER.m_y_coord,
            },
    };
    const geometry::ScreenSegment RIGHT_EDGE{
        .m_start =
            geometry::ScreenPoint{
                .m_x_coord = TOP_CENTER.m_x_coord + SAFE_RX,
                .m_y_coord = TOP_CENTER.m_y_coord,
            },
        .m_end =
            geometry::ScreenPoint{
                .m_x_coord = BOT_CENTER.m_x_coord + SAFE_RX,
                .m_y_coord = BOT_CENTER.m_y_coord,
            },
    };
    if (!frame.PushLine(LEFT_EDGE, SILHOUETTE_STROKE) ||
        !frame.PushLine(RIGHT_EDGE, SILHOUETTE_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    // Elliptical top cap
    std::array<geometry::ScreenPoint, CAP_VERTICES> cap_ring{};
    for (std::size_t vtx_idx = 0U; vtx_idx < CAP_VERTICES; ++vtx_idx) {
        const double ANG =
            (static_cast<double>(vtx_idx) / static_cast<double>(CAP_VERTICES)) * TWO_PI;
        cap_ring.at(vtx_idx) = geometry::ScreenPoint{
            .m_x_coord = TOP_CENTER.m_x_coord + (SAFE_RX * std::cos(ANG)),
            .m_y_coord = TOP_CENTER.m_y_coord + (SAFE_RY * std::sin(ANG)),
        };
    }

    const render::ColorRgba TOP_CAP_RGB =
        ChartTheme::AdjustBrightness(base_color, projection.Config().m_top_light_factor);
    const render::FillStyle TOP_CAP_FILL{
        .m_color = render::ColorRgba::Rgba(
            TOP_CAP_RGB.m_red, TOP_CAP_RGB.m_green, TOP_CAP_RGB.m_blue, BARREL_ALPHA),
        .m_mode = render::FillMode::SOLID,
    };
    const render::StrokeStyle TOP_CAP_STROKE{
        .m_color = ChartTheme::AdjustBrightness(base_color, 1.32),
        .m_width = 0.85,
        .m_dash = render::LineDashStyle::SOLID,
    };
    if (!frame.PushPolygon(std::span<const geometry::ScreenPoint>{cap_ring},
                           TOP_CAP_FILL,
                           TOP_CAP_STROKE)) [[unlikely]] {
        return std::unexpected(ChartError::RENDER_FAILURE);
    }

    return {};
}

}  // namespace chartplus::kernel::detail
