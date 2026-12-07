// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ffi/ffi_bridge.hpp
// Purpose:     Internal C++23 exception firewall and POD conversion helpers
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ffi/cp_charts.h"
#include "chartplus/ffi/cp_config.h"
#include "chartplus/ffi/cp_render.h"
#include "chartplus/ffi/cp_status.h"
#include "chartplus/ffi/cp_types.h"
#include "chartplus/geometry/transform.hpp"
#include "chartplus/geometry/viewport.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"
#include "chartplus/utilities/sanitize.hpp"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <expected>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

/// @brief Concrete backing storage for opaque @ref CpFrameListHandle instances.
struct CpFrameListHandle_T {
    explicit CpFrameListHandle_T(chartplus::geometry::Viewport viewport) noexcept
        : m_frame(viewport) {}

    void InvalidateCommandCache() noexcept {
        m_c_commands.clear();
        m_synced_frame_index.reset();
    }

    chartplus::render::FrameList m_frame;
    std::vector<CpDrawCommand> m_c_commands;
    std::optional<std::uint64_t> m_synced_frame_index = std::nullopt;
};

/// @brief Concrete backing storage for opaque @ref CpChartHandle instances.
struct CpChartHandle_T {
    CpChartType m_type = CP_CHART_LINE;
    std::shared_ptr<chartplus::kernel::IChartBase> m_chart;
    CpHistogramNormalization m_histogram_norm = CP_HIST_NORM_COUNT;
};

namespace chartplus::ffi_internal {

/// @brief Clears data on extended chart handles (CP_CHART_HEIKIN_ASHI..CP_CHART_COMPOSITE).
[[nodiscard]] CpStatus clear_extended_chart(CpChartHandle chart);

/// @brief Maximum UTF-8 byte length accepted for a single C ABI string parameter.
inline constexpr std::size_t MAX_FFI_STRING_BYTES = 16384U;

/// @brief Upper element count cap (~64M items) preventing untrusted single-call OOM spikes.
inline constexpr std::size_t MAX_FFI_ELEMENT_CAPACITY = 67'108'864U;

/// @brief Copies a nullable NUL-terminated C string with strict upper-bound validation.
[[nodiscard]] auto copy_bounded_c_string(const char *raw_str)
    -> std::expected<std::string, CpStatus>;

/// @brief Stores a diagnostic message in the calling thread's error buffer.
void set_last_error(std::string_view message) noexcept;

/// @brief Records a diagnostic message and returns the corresponding CpStatus code.
[[nodiscard]] CpStatus record_error(CpStatus status, std::string_view message) noexcept;

/// @brief Maps internal SanitizeError codes to public CpStatus values.
[[nodiscard]] CpStatus map_sanitize_error(utilities::SanitizeError err) noexcept;

/// @brief Maps internal GeometryError codes to public CpStatus values.
[[nodiscard]] CpStatus map_geometry_error(geometry::GeometryError err) noexcept;

/// @brief Maps internal RenderError codes to public CpStatus values.
[[nodiscard]] CpStatus map_render_error(render::RenderError err) noexcept;

/// @brief Maps internal ChartError codes to public CpStatus values.
[[nodiscard]] CpStatus map_chart_error(kernel::ChartError err) noexcept;

/// @brief Wraps an FFI implementation body in a strict C++ exception firewall.
template<typename Func>
[[nodiscard]] CpStatus guard_ffi_call(Func &&func) noexcept {
    try {
        return std::forward<Func>(func)();
    } catch (const std::bad_alloc &) {
        return record_error(CP_STATUS_OUT_OF_MEMORY, "Host memory allocation failed.");
    } catch (const std::exception &err) {
        return record_error(CP_STATUS_INTERNAL_ERROR, err.what());
    } catch (...) {
        return record_error(CP_STATUS_INTERNAL_ERROR,
                            "Unexpected non-standard C++ exception caught at ABI boundary.");
    }
}

// -----------------------------------------------------------------------------
// POD <-> C++23 Primitive & Configuration Converters
// -----------------------------------------------------------------------------

[[nodiscard]] render::ColorRgba to_cpp_color(const CpColorRgba &color) noexcept;
[[nodiscard]] CpColorRgba to_c_color(const render::ColorRgba &color) noexcept;

[[nodiscard]] geometry::ScreenPoint to_cpp_point(const CpScreenPoint &point) noexcept;
[[nodiscard]] CpScreenPoint to_c_point(const geometry::ScreenPoint &point) noexcept;

[[nodiscard]] geometry::RectBounds to_cpp_rect(const CpRectBounds &rect) noexcept;
[[nodiscard]] CpRectBounds to_c_rect(const geometry::RectBounds &rect) noexcept;

[[nodiscard]] geometry::Margins to_cpp_margins(const CpMargins &margins) noexcept;
[[nodiscard]] CpMargins to_c_margins(const geometry::Margins &margins) noexcept;

[[nodiscard]] auto to_cpp_viewport(const CpViewport &viewport) noexcept
    -> std::expected<geometry::Viewport, CpStatus>;
[[nodiscard]] CpViewport to_c_viewport(const geometry::Viewport &viewport) noexcept;

[[nodiscard]] auto to_cpp_data_bounds(const CpDataBounds &bounds) noexcept
    -> std::expected<geometry::DataBounds, CpStatus>;
[[nodiscard]] CpDataBounds to_c_data_bounds(const geometry::DataBounds &bounds) noexcept;

[[nodiscard]] auto to_cpp_chart_config(const CpChartConfig &config)
    -> std::expected<kernel::ChartConfig, CpStatus>;

[[nodiscard]] auto to_cpp_hover_overlay(const CpHoverOverlay &overlay)
    -> std::expected<kernel::HoverOverlay, CpStatus>;

}  // namespace chartplus::ffi_internal
