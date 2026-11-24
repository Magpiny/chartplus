// /////////////////////////////////////////////////////////////////////////////
// Name:        src/kernel/projection_3d.cpp
// Purpose:     Implementation of 2D/3D oblique projection and prism shading
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/projection_3d.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace chartplus::kernel {

namespace {

constexpr double DEGREES_TO_RADIANS = std::numbers::pi / 180.0;

}  // namespace

Projection3D::Projection3D(Extrusion3DConfig config) noexcept : m_config(config) {
    const double CLAMPED_ANGLE = std::clamp(m_config.m_angle_deg, 5.0, 80.0);
    const double ANGLE_RAD = CLAMPED_ANGLE * DEGREES_TO_RADIANS;
    m_cos_angle = std::cos(ANGLE_RAD);
    m_sin_angle = std::sin(ANGLE_RAD);
}

geometry::ScreenPoint Projection3D::ProjectPoint(const geometry::ScreenPoint &base_point,
                                                 double z_depth) const noexcept {
    if (!Is3D() || z_depth <= 0.0) {
        return base_point;
    }
    return geometry::ScreenPoint{
        .m_x_coord = base_point.m_x_coord + (z_depth * m_cos_angle),
        .m_y_coord = base_point.m_y_coord - (z_depth * m_sin_angle),
    };
}

geometry::ScreenPoint Projection3D::TotalDepthShift() const noexcept {
    if (!Is3D() || m_config.m_depth_pixels <= 0.0) {
        return geometry::ScreenPoint{
            .m_x_coord = 0.0,
            .m_y_coord = 0.0,
        };
    }
    return geometry::ScreenPoint{
        .m_x_coord = m_config.m_depth_pixels * m_cos_angle,
        .m_y_coord = m_config.m_depth_pixels * m_sin_angle,
    };
}

Prism3DFaces Projection3D::BuildPrismFaces(const geometry::RectBounds &front_rect,
                                           double z_start,
                                           double z_depth,
                                           render::ColorRgba base_color) const noexcept {
    const geometry::ScreenPoint FRONT_TOP_LEFT_BASE{
        .m_x_coord = front_rect.m_left,
        .m_y_coord = front_rect.m_top,
    };
    const geometry::ScreenPoint FRONT_TOP_RIGHT_BASE{
        .m_x_coord = front_rect.Right(),
        .m_y_coord = front_rect.m_top,
    };
    const geometry::ScreenPoint FRONT_BOT_RIGHT_BASE{
        .m_x_coord = front_rect.Right(),
        .m_y_coord = front_rect.Bottom(),
    };

    const geometry::ScreenPoint FTL = ProjectPoint(FRONT_TOP_LEFT_BASE, z_start);
    const geometry::ScreenPoint FTR = ProjectPoint(FRONT_TOP_RIGHT_BASE, z_start);
    const geometry::ScreenPoint FBR = ProjectPoint(FRONT_BOT_RIGHT_BASE, z_start);

    const double Z_END = z_start + z_depth;
    const geometry::ScreenPoint BTL = ProjectPoint(FRONT_TOP_LEFT_BASE, Z_END);
    const geometry::ScreenPoint BTR = ProjectPoint(FRONT_TOP_RIGHT_BASE, Z_END);
    const geometry::ScreenPoint BBR = ProjectPoint(FRONT_BOT_RIGHT_BASE, Z_END);

    const geometry::RectBounds SHIFTED_FRONT{
        .m_left = FTL.m_x_coord,
        .m_top = FTL.m_y_coord,
        .m_width = front_rect.m_width,
        .m_height = front_rect.m_height,
    };

    return Prism3DFaces{
        .m_front_rect = SHIFTED_FRONT,
        .m_top_quad =
            {
                FTL,
                BTL,
                BTR,
                FTR,
            },
        .m_right_quad =
            {
                FTR,
                BTR,
                BBR,
                FBR,
            },
        .m_front_color = base_color,
        .m_top_color = ChartTheme::AdjustBrightness(base_color, m_config.m_top_light_factor),
        .m_right_color = ChartTheme::AdjustBrightness(base_color, m_config.m_side_shade_factor),
    };
}

Ribbon3DQuad Projection3D::BuildRibbonQuad(const geometry::ScreenPoint &start_point,
                                           const geometry::ScreenPoint &end_point,
                                           double z_start,
                                           double z_depth,
                                           render::ColorRgba base_color) const noexcept {
    const geometry::ScreenPoint P_0 = ProjectPoint(start_point, z_start);
    const geometry::ScreenPoint P_1 = ProjectPoint(end_point, z_start);
    const geometry::ScreenPoint P_2 = ProjectPoint(end_point, z_start + z_depth);
    const geometry::ScreenPoint P_3 = ProjectPoint(start_point, z_start + z_depth);

    const double DELTA_X = end_point.m_x_coord - start_point.m_x_coord;
    const double DELTA_Y = end_point.m_y_coord - start_point.m_y_coord;
    const double SLOPE_SIGN = (DELTA_X >= 0.0 && DELTA_Y <= 0.0) ? 1.0 : -1.0;
    const double SHADE_FACTOR = (SLOPE_SIGN > 0.0) ? m_config.m_top_light_factor : 0.90;

    return Ribbon3DQuad{
        .m_quad =
            {
                P_0,
                P_1,
                P_2,
                P_3,
            },
        .m_surface_color = ChartTheme::AdjustBrightness(base_color, SHADE_FACTOR),
    };
}

}  // namespace chartplus::kernel
