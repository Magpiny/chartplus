// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ffi/cp_config.cpp
// Purpose:     C ABI chart configuration defaults and validated POD converters
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "ffi/ffi_bridge.hpp"

#include <cmath>
#include <string>

namespace chartplus::ffi_internal {

namespace {

[[nodiscard]] auto parse_theme_preset(CpThemePreset preset) noexcept
    -> std::expected<kernel::ThemePreset, CpStatus> {
    switch (preset) {
        case CP_THEME_MIDNIGHT_PRO:
            return kernel::ThemePreset::MIDNIGHT_PRO;
        case CP_THEME_CLINICAL_LIGHT:
            return kernel::ThemePreset::CLINICAL_LIGHT;
        case CP_THEME_NORDIC_SLATE:
            return kernel::ThemePreset::NORDIC_SLATE;
        case CP_THEME_TERMINAL_AMBER:
            return kernel::ThemePreset::TERMINAL_AMBER;
        case CP_THEME_MAX_ENUM:
            break;
    }
    return std::unexpected(
        record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpThemePreset enumerator."));
}

[[nodiscard]] auto parse_render_dimension(CpRenderDimension dimension) noexcept
    -> std::expected<kernel::RenderDimension, CpStatus> {
    switch (dimension) {
        case CP_DIM_2D:
            return kernel::RenderDimension::DIM_2D;
        case CP_DIM_3D:
            return kernel::RenderDimension::DIM_3D;
        case CP_DIM_MAX_ENUM:
            break;
    }
    return std::unexpected(
        record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpRenderDimension enumerator."));
}

[[nodiscard]] auto parse_scale_type(CpScaleType scale_type) noexcept
    -> std::expected<geometry::ScaleType, CpStatus> {
    switch (scale_type) {
        case CP_SCALE_LINEAR:
            return geometry::ScaleType::LINEAR;
        case CP_SCALE_LOGARITHMIC:
            return geometry::ScaleType::LOGARITHMIC;
        case CP_SCALE_MAX_ENUM:
            break;
    }
    return std::unexpected(
        record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpScaleType enumerator."));
}

[[nodiscard]] auto parse_chart_scale_mode(CpChartScaleMode scale_mode) noexcept
    -> std::expected<kernel::ChartScaleMode, CpStatus> {
    switch (scale_mode) {
        case CP_SCALE_MODE_STATIC_FIT:
            return kernel::ChartScaleMode::STATIC_FIT;
        case CP_SCALE_MODE_LIVE_SLIDING:
            return kernel::ChartScaleMode::LIVE_SLIDING;
        case CP_SCALE_MODE_MAX_ENUM:
            break;
    }
    return std::unexpected(
        record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpChartScaleMode enumerator."));
}

[[nodiscard]] auto parse_live_window_mode(CpLiveWindowMode window_mode) noexcept
    -> std::expected<kernel::LiveWindowMode, CpStatus> {
    switch (window_mode) {
        case CP_LIVE_WINDOW_SLIDING_DURATION:
            return kernel::LiveWindowMode::SLIDING_DURATION;
        case CP_LIVE_WINDOW_SLIDING_SAMPLE_COUNT:
            return kernel::LiveWindowMode::SLIDING_SAMPLE_COUNT;
        case CP_LIVE_WINDOW_PAGED_SWEEP:
            return kernel::LiveWindowMode::PAGED_SWEEP;
        case CP_LIVE_WINDOW_MAX_ENUM:
            break;
    }
    return std::unexpected(
        record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpLiveWindowMode enumerator."));
}

[[nodiscard]] auto to_cpp_extrusion_config(const CpExtrusion3DConfig &cfg) noexcept
    -> std::expected<kernel::Extrusion3DConfig, CpStatus> {
    const auto DIM_RES = parse_render_dimension(cfg.m_dimension);
    if (!DIM_RES.has_value()) {
        return std::unexpected(DIM_RES.error());
    }
    if (!std::isfinite(cfg.m_depth_pixels) || !std::isfinite(cfg.m_angle_deg) ||
        !std::isfinite(cfg.m_top_light_factor) || !std::isfinite(cfg.m_side_shade_factor)) {
        return std::unexpected(record_error(CP_STATUS_NON_FINITE_DATA,
                                            "CpExtrusion3DConfig contains non-finite value."));
    }
    return kernel::Extrusion3DConfig{
        .m_dimension = DIM_RES.value(),
        .m_depth_pixels = cfg.m_depth_pixels,
        .m_angle_deg = cfg.m_angle_deg,
        .m_top_light_factor = cfg.m_top_light_factor,
        .m_side_shade_factor = cfg.m_side_shade_factor,
    };
}

[[nodiscard]] auto to_cpp_axis_config(const CpAxisScaleConfig &cfg) noexcept
    -> std::expected<kernel::AxisScaleConfig, CpStatus> {
    const auto SCALE_RES = parse_scale_type(cfg.m_scale_type);
    if (!SCALE_RES.has_value()) {
        return std::unexpected(SCALE_RES.error());
    }
    return kernel::AxisScaleConfig{
        .m_scale_type = SCALE_RES.value(),
        .m_target_tick_count = cfg.m_target_tick_count,
        .m_snap_bounds_to_ticks = cfg.m_snap_bounds_to_ticks,
        .m_anchor_zero = cfg.m_anchor_zero,
    };
}

[[nodiscard]] auto to_cpp_live_stream_config(const CpLiveStreamConfig &cfg) noexcept
    -> std::expected<kernel::LiveStreamConfig, CpStatus> {
    const auto MODE_RES = parse_live_window_mode(cfg.m_window_mode);
    if (!MODE_RES.has_value()) {
        return std::unexpected(MODE_RES.error());
    }
    const double ADVANCE_RATIO = (cfg.m_page_advance_ratio > 0.0) ? cfg.m_page_advance_ratio : 0.5;
    if (!std::isfinite(cfg.m_window_duration) || !std::isfinite(cfg.m_y_headroom_ratio) ||
        !std::isfinite(cfg.m_min_label_font_pt) || !std::isfinite(ADVANCE_RATIO)) {
        return std::unexpected(record_error(CP_STATUS_NON_FINITE_DATA,
                                            "CpLiveStreamConfig contains non-finite value."));
    }
    return kernel::LiveStreamConfig{
        .m_window_mode = MODE_RES.value(),
        .m_window_duration = cfg.m_window_duration,
        .m_page_advance_ratio = ADVANCE_RATIO,
        .m_window_sample_count = cfg.m_window_sample_count,
        .m_y_headroom_ratio = cfg.m_y_headroom_ratio,
        .m_include_zero_origin = cfg.m_include_zero_origin,
        .m_adaptive_grid_density = cfg.m_adaptive_grid_density,
        .m_min_label_font_pt = cfg.m_min_label_font_pt,
    };
}

}  // namespace

auto to_cpp_chart_config(const CpChartConfig &config)
    -> std::expected<kernel::ChartConfig, CpStatus> {
    const auto SCALE_MODE_RES = parse_chart_scale_mode(config.m_scale_mode);
    if (!SCALE_MODE_RES.has_value()) {
        return std::unexpected(SCALE_MODE_RES.error());
    }
    const auto LIVE_CFG_RES = to_cpp_live_stream_config(config.m_live_stream_config);
    if (!LIVE_CFG_RES.has_value()) {
        return std::unexpected(LIVE_CFG_RES.error());
    }
    const auto THEME_RES = parse_theme_preset(config.m_theme_preset);
    if (!THEME_RES.has_value()) {
        return std::unexpected(THEME_RES.error());
    }
    const auto PROJ_RES = to_cpp_extrusion_config(config.m_projection_3d);
    if (!PROJ_RES.has_value()) {
        return std::unexpected(PROJ_RES.error());
    }
    const auto X_AXIS_RES = to_cpp_axis_config(config.m_x_axis_config);
    if (!X_AXIS_RES.has_value()) {
        return std::unexpected(X_AXIS_RES.error());
    }
    const auto Y_AXIS_RES = to_cpp_axis_config(config.m_y_axis_config);
    if (!Y_AXIS_RES.has_value()) {
        return std::unexpected(Y_AXIS_RES.error());
    }
    const auto SEC_Y_AXIS_RES = to_cpp_axis_config(config.m_secondary_y_axis_config);
    if (!SEC_Y_AXIS_RES.has_value()) {
        return std::unexpected(SEC_Y_AXIS_RES.error());
    }

    auto title_res = copy_bounded_c_string(config.m_title);
    if (!title_res.has_value()) {
        return std::unexpected(title_res.error());
    }
    auto subtitle_res = copy_bounded_c_string(config.m_subtitle);
    if (!subtitle_res.has_value()) {
        return std::unexpected(subtitle_res.error());
    }
    auto x_title_res = copy_bounded_c_string(config.m_x_axis_title);
    if (!x_title_res.has_value()) {
        return std::unexpected(x_title_res.error());
    }
    auto y_title_res = copy_bounded_c_string(config.m_y_axis_title);
    if (!y_title_res.has_value()) {
        return std::unexpected(y_title_res.error());
    }
    auto sec_y_title_res = copy_bounded_c_string(config.m_secondary_y_axis_title);
    if (!sec_y_title_res.has_value()) {
        return std::unexpected(sec_y_title_res.error());
    }

    return kernel::ChartConfig{
        .m_title = std::move(title_res.value()),
        .m_subtitle = std::move(subtitle_res.value()),
        .m_x_axis_title = std::move(x_title_res.value()),
        .m_y_axis_title = std::move(y_title_res.value()),
        .m_secondary_y_axis_title = std::move(sec_y_title_res.value()),
        .m_has_secondary_y_axis = config.m_has_secondary_y_axis,
        .m_show_grid = config.m_show_grid,
        .m_show_legend = config.m_show_legend,
        .m_highlight_zero_origin = config.m_highlight_zero_origin,
        .m_scale_mode = SCALE_MODE_RES.value(),
        .m_live_stream_config = LIVE_CFG_RES.value(),
        .m_theme_preset = THEME_RES.value(),
        .m_projection_3d = PROJ_RES.value(),
        .m_x_axis_config = X_AXIS_RES.value(),
        .m_y_axis_config = Y_AXIS_RES.value(),
        .m_secondary_y_axis_config = SEC_Y_AXIS_RES.value(),
    };
}

auto to_cpp_hover_overlay(const CpHoverOverlay &overlay)
    -> std::expected<kernel::HoverOverlay, CpStatus> {
    const geometry::ScreenPoint CURSOR = to_cpp_point(overlay.m_cursor_pos);
    if (overlay.m_active && !CURSOR.IsFinite()) {
        return std::unexpected(record_error(CP_STATUS_NON_FINITE_DATA,
                                            "CpHoverOverlay cursor position is non-finite."));
    }
    auto readout_res = copy_bounded_c_string(overlay.m_readout_text);
    if (!readout_res.has_value()) {
        return std::unexpected(readout_res.error());
    }
    return kernel::HoverOverlay{
        .m_active = overlay.m_active,
        .m_cursor_pos = CURSOR,
        .m_readout_text = std::move(readout_res.value()),
    };
}

}  // namespace chartplus::ffi_internal

extern "C" {

CpChartConfig CpDefaultChartConfig(void) {
    const chartplus::kernel::ChartConfig DEFAULT_CFG{};
    return CpChartConfig{
        .m_title = nullptr,
        .m_subtitle = nullptr,
        .m_x_axis_title = nullptr,
        .m_y_axis_title = nullptr,
        .m_secondary_y_axis_title = nullptr,
        .m_has_secondary_y_axis = DEFAULT_CFG.m_has_secondary_y_axis,
        .m_show_grid = DEFAULT_CFG.m_show_grid,
        .m_show_legend = DEFAULT_CFG.m_show_legend,
        .m_highlight_zero_origin = DEFAULT_CFG.m_highlight_zero_origin,
        .m_scale_mode = CP_SCALE_MODE_STATIC_FIT,
        .m_live_stream_config =
            CpLiveStreamConfig{
                .m_window_mode = CP_LIVE_WINDOW_SLIDING_DURATION,
                .m_window_duration = DEFAULT_CFG.m_live_stream_config.m_window_duration,
                .m_window_sample_count = DEFAULT_CFG.m_live_stream_config.m_window_sample_count,
                .m_y_headroom_ratio = DEFAULT_CFG.m_live_stream_config.m_y_headroom_ratio,
                .m_include_zero_origin = DEFAULT_CFG.m_live_stream_config.m_include_zero_origin,
                .m_adaptive_grid_density = DEFAULT_CFG.m_live_stream_config.m_adaptive_grid_density,
                .m_min_label_font_pt = DEFAULT_CFG.m_live_stream_config.m_min_label_font_pt,
                .m_page_advance_ratio = DEFAULT_CFG.m_live_stream_config.m_page_advance_ratio,
            },
        .m_theme_preset = CP_THEME_MIDNIGHT_PRO,
        .m_projection_3d =
            CpExtrusion3DConfig{
                .m_dimension = CP_DIM_2D,
                .m_depth_pixels = DEFAULT_CFG.m_projection_3d.m_depth_pixels,
                .m_angle_deg = DEFAULT_CFG.m_projection_3d.m_angle_deg,
                .m_top_light_factor = DEFAULT_CFG.m_projection_3d.m_top_light_factor,
                .m_side_shade_factor = DEFAULT_CFG.m_projection_3d.m_side_shade_factor,
            },
        .m_x_axis_config =
            CpAxisScaleConfig{
                .m_scale_type = CP_SCALE_LINEAR,
                .m_target_tick_count = DEFAULT_CFG.m_x_axis_config.m_target_tick_count,
                .m_snap_bounds_to_ticks = DEFAULT_CFG.m_x_axis_config.m_snap_bounds_to_ticks,
                .m_anchor_zero = DEFAULT_CFG.m_x_axis_config.m_anchor_zero,
            },
        .m_y_axis_config =
            CpAxisScaleConfig{
                .m_scale_type = CP_SCALE_LINEAR,
                .m_target_tick_count = DEFAULT_CFG.m_y_axis_config.m_target_tick_count,
                .m_snap_bounds_to_ticks = DEFAULT_CFG.m_y_axis_config.m_snap_bounds_to_ticks,
                .m_anchor_zero = DEFAULT_CFG.m_y_axis_config.m_anchor_zero,
            },
        .m_secondary_y_axis_config =
            CpAxisScaleConfig{
                .m_scale_type = CP_SCALE_LINEAR,
                .m_target_tick_count = DEFAULT_CFG.m_secondary_y_axis_config.m_target_tick_count,
                .m_snap_bounds_to_ticks =
                    DEFAULT_CFG.m_secondary_y_axis_config.m_snap_bounds_to_ticks,
                .m_anchor_zero = DEFAULT_CFG.m_secondary_y_axis_config.m_anchor_zero,
            },
    };
}

}  // extern "C"
