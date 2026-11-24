// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/projection_3d.hpp
// Purpose:     Unified 2D and isometric/oblique 3D extrusion geometry helpers
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/theme.hpp"
#include "chartplus/render/draw_commands.hpp"

#include <array>
#include <cstdint>

namespace chartplus::kernel {

/// @brief Dimensional rendering mode supported across all Chartplus chart kernels.
enum class RenderDimension : std::uint8_t {
    DIM_2D = 0,  ///< Crisp flat 2D vector projection.
    DIM_3D = 1,  ///< Shaded isometric/oblique 3D extrusion with depth faces.
};

/// @brief Parameters governing 3D oblique extrusion depth and lighting contrast.
struct Extrusion3DConfig {
    RenderDimension m_dimension{
        RenderDimension::DIM_2D,
    };
    double m_depth_pixels{
        20.0,
    };
    double m_angle_deg{
        32.0,
    };
    double m_top_light_factor{
        1.18,
    };
    double m_side_shade_factor{
        0.72,
    };
};

/// @brief Screen-space vertices for a shaded 3D rectangular prism (columns, bars, candles).
struct Prism3DFaces {
    geometry::RectBounds m_front_rect{};
    std::array<geometry::ScreenPoint, 4> m_top_quad{};
    std::array<geometry::ScreenPoint, 4> m_right_quad{};
    render::ColorRgba m_front_color{};
    render::ColorRgba m_top_color{};
    render::ColorRgba m_right_color{};
};

/// @brief Screen-space vertices for an extruded 3D ribbon segment (lines, areas).
struct Ribbon3DQuad {
    std::array<geometry::ScreenPoint, 4> m_quad{};
    render::ColorRgba m_surface_color{};
};

/// @brief Projects 2D screen coordinates into shaded 3D extruded faces.
class Projection3D {
public:
    explicit Projection3D(Extrusion3DConfig config = Extrusion3DConfig{}) noexcept;

    [[nodiscard]] constexpr bool Is3D() const noexcept {
        return m_config.m_dimension == RenderDimension::DIM_3D;
    }

    [[nodiscard]] constexpr const Extrusion3DConfig &Config() const noexcept { return m_config; }

    /// @brief Shifts a 2D screen point along the 3D depth axis by z_depth pixels.
    [[nodiscard]] geometry::ScreenPoint ProjectPoint(const geometry::ScreenPoint &base_point,
                                                     double z_depth) const noexcept;

    /// @brief Returns total horizontal (+X) and vertical (-Y) pixel shift for full depth.
    [[nodiscard]] geometry::ScreenPoint TotalDepthShift() const noexcept;

    /// @brief Computes shaded front, top, and right faces for an extruded 3D box.
    [[nodiscard]] Prism3DFaces BuildPrismFaces(const geometry::RectBounds &front_rect,
                                               double z_start,
                                               double z_depth,
                                               render::ColorRgba base_color) const noexcept;

    /// @brief Computes a shaded 4-vertex ribbon quad connecting two 2D segment endpoints.
    [[nodiscard]] Ribbon3DQuad BuildRibbonQuad(const geometry::ScreenPoint &start_point,
                                               const geometry::ScreenPoint &end_point,
                                               double z_start,
                                               double z_depth,
                                               render::ColorRgba base_color) const noexcept;

private:
    Extrusion3DConfig m_config{};
    double m_cos_angle{
        1.0,
    };
    double m_sin_angle{
        0.0,
    };
};

}  // namespace chartplus::kernel
