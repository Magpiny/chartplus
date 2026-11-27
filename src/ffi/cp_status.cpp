// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ffi/cp_status.cpp
// Purpose:     C ABI version queries, status formatting, and thread-local errors
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "ffi/ffi_bridge.hpp"

#include <string>

namespace chartplus::ffi_internal {

namespace {

constexpr std::uint32_t STRUCT_ABI_REVISION = 1U;
constexpr const char *FALLBACK_OOM_MESSAGE = "Out of memory while recording diagnostic error.";

thread_local std::string
    tls_last_error{};  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)
thread_local bool tls_has_oom_fallback{
    false,
};  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

}  // namespace

void set_last_error(std::string_view message) noexcept {
    try {
        tls_last_error.assign(message.data(), message.size());
        tls_has_oom_fallback = false;
    } catch (...) {
        tls_last_error.clear();
        tls_has_oom_fallback = true;
    }
}

CpStatus record_error(CpStatus status, std::string_view message) noexcept {
    set_last_error(message);
    return status;
}

CpStatus map_sanitize_error(utilities::SanitizeError err) noexcept {
    switch (err) {
        case utilities::SanitizeError::NON_FINITE_VALUE:
            return CP_STATUS_NON_FINITE_DATA;
        case utilities::SanitizeError::NEGATIVE_VALUE:
        case utilities::SanitizeError::INTEGER_OVERFLOW:
        case utilities::SanitizeError::NARROWING_OUT_OF_RANGE:
            return CP_STATUS_INVALID_ARGUMENT;
    }
    return CP_STATUS_INVALID_ARGUMENT;
}

CpStatus map_geometry_error(geometry::GeometryError err) noexcept {
    switch (err) {
        case geometry::GeometryError::NON_FINITE_COORDINATE:
            return CP_STATUS_NON_FINITE_DATA;
        case geometry::GeometryError::INVALID_DIMENSIONS:
        case geometry::GeometryError::INVALID_DATA_BOUNDS:
        case geometry::GeometryError::INVALID_LOG_DOMAIN:
            return CP_STATUS_GEOMETRY_ERROR;
        case geometry::GeometryError::EMPTY_DATA_RANGE:
            return CP_STATUS_EMPTY_DATA;
        case geometry::GeometryError::BUFFER_TOO_SMALL:
            return CP_STATUS_BUFFER_TOO_SMALL;
    }
    return CP_STATUS_GEOMETRY_ERROR;
}

CpStatus map_render_error(render::RenderError err) noexcept {
    switch (err) {
        case render::RenderError::INVALID_VIEWPORT:
            return CP_STATUS_GEOMETRY_ERROR;
        case render::RenderError::EMPTY_GEOMETRY:
            return CP_STATUS_EMPTY_DATA;
        case render::RenderError::NON_FINITE_GEOMETRY:
            return CP_STATUS_NON_FINITE_DATA;
        case render::RenderError::INVALID_ARENA_SLICE:
        case render::RenderError::RENDERER_NOT_READY:
        case render::RenderError::BACKEND_DRAW_FAILURE:
            return CP_STATUS_RENDER_ERROR;
    }
    return CP_STATUS_RENDER_ERROR;
}

CpStatus map_chart_error(kernel::ChartError err) noexcept {
    switch (err) {
        case kernel::ChartError::EMPTY_SERIES:
            return CP_STATUS_EMPTY_DATA;
        case kernel::ChartError::GEOMETRY_FAILURE:
            return CP_STATUS_GEOMETRY_ERROR;
        case kernel::ChartError::RENDER_FAILURE:
            return CP_STATUS_RENDER_ERROR;
        case kernel::ChartError::INVALID_CONFIG:
            return CP_STATUS_INVALID_ARGUMENT;
    }
    return CP_STATUS_INTERNAL_ERROR;
}

}  // namespace chartplus::ffi_internal

extern "C" {

CpAbiVersion CpGetAbiVersion(void) {
    return CpAbiVersion{
        .m_major = static_cast<std::uint32_t>(CP_ABI_VERSION_MAJOR),
        .m_minor = static_cast<std::uint32_t>(CP_ABI_VERSION_MINOR),
        .m_patch = static_cast<std::uint32_t>(CP_ABI_VERSION_PATCH),
        .m_struct_abi = chartplus::ffi_internal::STRUCT_ABI_REVISION,
    };
}

const char *CpStatusToString(CpStatus status) {
    switch (status) {
        case CP_STATUS_OK:
            return "CP_STATUS_OK";
        case CP_STATUS_NULL_POINTER:
            return "CP_STATUS_NULL_POINTER";
        case CP_STATUS_INVALID_ARGUMENT:
            return "CP_STATUS_INVALID_ARGUMENT";
        case CP_STATUS_OUT_OF_RANGE:
            return "CP_STATUS_OUT_OF_RANGE";
        case CP_STATUS_NON_FINITE_DATA:
            return "CP_STATUS_NON_FINITE_DATA";
        case CP_STATUS_EMPTY_DATA:
            return "CP_STATUS_EMPTY_DATA";
        case CP_STATUS_GEOMETRY_ERROR:
            return "CP_STATUS_GEOMETRY_ERROR";
        case CP_STATUS_RENDER_ERROR:
            return "CP_STATUS_RENDER_ERROR";
        case CP_STATUS_BUFFER_FULL:
            return "CP_STATUS_BUFFER_FULL";
        case CP_STATUS_BUFFER_EMPTY:
            return "CP_STATUS_BUFFER_EMPTY";
        case CP_STATUS_BUFFER_TOO_SMALL:
            return "CP_STATUS_BUFFER_TOO_SMALL";
        case CP_STATUS_UNSUPPORTED_OPERATION:
            return "CP_STATUS_UNSUPPORTED_OPERATION";
        case CP_STATUS_OUT_OF_MEMORY:
            return "CP_STATUS_OUT_OF_MEMORY";
        case CP_STATUS_INTERNAL_ERROR:
            return "CP_STATUS_INTERNAL_ERROR";
        case CP_STATUS_MAX_ENUM:
            return "CP_STATUS_MAX_ENUM";
    }
    return "CP_STATUS_UNKNOWN";
}

const char *CpGetLastErrorMessage(void) {
    if (chartplus::ffi_internal::tls_has_oom_fallback) {
        return chartplus::ffi_internal::FALLBACK_OOM_MESSAGE;
    }
    return chartplus::ffi_internal::tls_last_error.c_str();
}

void CpClearLastError(void) {
    chartplus::ffi_internal::tls_last_error.clear();
    chartplus::ffi_internal::tls_has_oom_fallback = false;
}

}  // extern "C"
