// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ffi/cp_types.cpp
// Purpose:     C ABI POD geometry constructors and C++23 primitive converters
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "ffi/ffi_bridge.hpp"

namespace chartplus::ffi_internal {

render::ColorRgba to_cpp_color(const CpColorRgba &color) noexcept {
    return render::ColorRgba::Rgba(color.m_red, color.m_green, color.m_blue, color.m_alpha);
}

CpColorRgba to_c_color(const render::ColorRgba &color) noexcept {
    return CpColorRgba{
        .m_red = color.m_red,
        .m_green = color.m_green,
        .m_blue = color.m_blue,
        .m_alpha = color.m_alpha,
    };
}

geometry::ScreenPoint to_cpp_point(const CpScreenPoint &point) noexcept {
    return geometry::ScreenPoint{
        .m_x_coord = point.m_x_coord,
        .m_y_coord = point.m_y_coord,
    };
}

CpScreenPoint to_c_point(const geometry::ScreenPoint &point) noexcept {
    return CpScreenPoint{
        .m_x_coord = point.m_x_coord,
        .m_y_coord = point.m_y_coord,
    };
}

geometry::RectBounds to_cpp_rect(const CpRectBounds &rect) noexcept {
    return geometry::RectBounds{
        .m_left = rect.m_left,
        .m_top = rect.m_top,
        .m_width = rect.m_width,
        .m_height = rect.m_height,
    };
}

CpRectBounds to_c_rect(const geometry::RectBounds &rect) noexcept {
    return CpRectBounds{
        .m_left = rect.m_left,
        .m_top = rect.m_top,
        .m_width = rect.m_width,
        .m_height = rect.m_height,
    };
}

geometry::Margins to_cpp_margins(const CpMargins &margins) noexcept {
    return geometry::Margins{
        .m_left = margins.m_left,
        .m_right = margins.m_right,
        .m_top = margins.m_top,
        .m_bottom = margins.m_bottom,
    };
}

CpMargins to_c_margins(const geometry::Margins &margins) noexcept {
    return CpMargins{
        .m_left = margins.m_left,
        .m_right = margins.m_right,
        .m_top = margins.m_top,
        .m_bottom = margins.m_bottom,
    };
}

auto to_cpp_viewport(const CpViewport &viewport) noexcept
    -> std::expected<geometry::Viewport, CpStatus> {
    const geometry::Margins MARGINS = to_cpp_margins(viewport.m_margins);
    const auto VIEWPORT_RES =
        geometry::Viewport::Create(viewport.m_total_width, viewport.m_total_height, MARGINS);
    if (!VIEWPORT_RES.has_value()) {
        return std::unexpected(record_error(map_geometry_error(VIEWPORT_RES.error()),
                                            "Invalid CpViewport dimensions."));
    }
    return VIEWPORT_RES.value();
}

CpViewport to_c_viewport(const geometry::Viewport &viewport) noexcept {
    return CpViewport{
        .m_total_width = viewport.TotalWidth(),
        .m_total_height = viewport.TotalHeight(),
        .m_margins = to_c_margins(viewport.GetMargins()),
    };
}

auto to_cpp_data_bounds(const CpDataBounds &bounds) noexcept
    -> std::expected<geometry::DataBounds, CpStatus> {
    const auto BOUNDS_RES = geometry::DataBounds::Create(bounds.m_min_x,
                                                         bounds.m_max_x,
                                                         bounds.m_min_y,
                                                         bounds.m_max_y);
    if (!BOUNDS_RES.has_value()) {
        return std::unexpected(
            record_error(map_geometry_error(BOUNDS_RES.error()), "Invalid CpDataBounds domain."));
    }
    return BOUNDS_RES.value();
}

CpDataBounds to_c_data_bounds(const geometry::DataBounds &bounds) noexcept {
    return CpDataBounds{
        .m_min_x = bounds.MinX(),
        .m_max_x = bounds.MaxX(),
        .m_min_y = bounds.MinY(),
        .m_max_y = bounds.MaxY(),
    };
}

}  // namespace chartplus::ffi_internal

extern "C" {

CpMargins CpDefaultMargins(void) {
    const chartplus::geometry::Margins DEFAULT_MARGINS{};
    return chartplus::ffi_internal::to_c_margins(DEFAULT_MARGINS);
}

CpViewport CpMakeViewport(double total_width, double total_height) {
    return CpViewport{
        .m_total_width = total_width,
        .m_total_height = total_height,
        .m_margins = CpDefaultMargins(),
    };
}

}  // extern "C"
