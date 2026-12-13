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

#include <algorithm>
#include <array>
#include <cstring>
#include <string>
#include <type_traits>

namespace chartplus::ffi_internal {

namespace {

constexpr std::uint32_t STRUCT_ABI_REVISION = 1U;
constexpr std::size_t TLS_ERROR_BUFFER_CAP = 512U;

thread_local std::array<char, TLS_ERROR_BUFFER_CAP>
    tls_last_error{};  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

}  // namespace

void set_last_error(std::string_view message) noexcept {
    const std::size_t COPY_LEN = std::min(message.size(), TLS_ERROR_BUFFER_CAP - 1U);
    std::copy_n(message.begin(), COPY_LEN, tls_last_error.begin());
    tls_last_error.at(COPY_LEN) = '\0';
}

CpStatus record_error(CpStatus status, std::string_view message) noexcept {
    set_last_error(message);
    return status;
}

auto copy_bounded_c_string(const char *raw_str) -> std::expected<std::string, CpStatus> {
    if (raw_str == nullptr) {
        return std::string{};
    }
    if (std::memchr(raw_str, '\0', MAX_FFI_STRING_BYTES + 1U) == nullptr) [[unlikely]] {
        return std::unexpected(record_error(CP_STATUS_INVALID_ARGUMENT,
                                            "Input C string exceeds maximum allowed byte length."));
    }
    return std::string{raw_str};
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

static_assert(std::is_standard_layout_v<CpAbiVersion> && std::is_trivially_copyable_v<CpAbiVersion>,
              "CpAbiVersion must remain a standard-layout trivially-copyable C ABI struct");
static_assert(sizeof(CpAbiVersion) == 16U, "CpAbiVersion binary size must remain 16 bytes");
static_assert(std::is_standard_layout_v<CpAbiCapabilities> &&
                  std::is_trivially_copyable_v<CpAbiCapabilities>,
              "CpAbiCapabilities must remain a standard-layout trivially-copyable C ABI struct");
static_assert(sizeof(CpAbiCapabilities) == 48U,
              "CpAbiCapabilities binary size must remain 48 bytes");

CpAbiVersion CpGetAbiVersion(void) {
    return CpAbiVersion{
        .m_major = static_cast<std::uint32_t>(CP_ABI_VERSION_MAJOR),
        .m_minor = static_cast<std::uint32_t>(CP_ABI_VERSION_MINOR),
        .m_patch = static_cast<std::uint32_t>(CP_ABI_VERSION_PATCH),
        .m_struct_abi = chartplus::ffi_internal::STRUCT_ABI_REVISION,
    };
}

CpStatus CpCheckAbiCompatibility(uint32_t expected_major,
                                 uint32_t expected_minor,
                                 uint32_t expected_struct_abi) {
    const CpAbiVersion RUNTIME = CpGetAbiVersion();
    if ((RUNTIME.m_major != expected_major) || (RUNTIME.m_minor < expected_minor) ||
        (RUNTIME.m_struct_abi != expected_struct_abi)) {
        return chartplus::ffi_internal::record_error(
            CP_STATUS_UNSUPPORTED_OPERATION,
            "ChartPlus runtime ABI is incompatible with caller header version.");
    }
    return CP_STATUS_OK;
}

CpStatus CpGetAbiCapabilities(CpAbiCapabilities *out_caps) {
    if (out_caps == nullptr) {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER,
                                                     "out_caps must not be NULL.");
    }
    if ((out_caps->m_struct_size != 0U) &&
        (out_caps->m_struct_size != static_cast<std::uint32_t>(sizeof(CpAbiCapabilities)))) {
        return chartplus::ffi_internal::record_error(
            CP_STATUS_INVALID_ARGUMENT,
            "CpAbiCapabilities::m_struct_size does not match runtime struct size.");
    }
    *out_caps = CpAbiCapabilities{
        .m_struct_size = static_cast<std::uint32_t>(sizeof(CpAbiCapabilities)),
        .m_chart_type_count = 31U,
        .m_pointer_width_bytes = static_cast<std::uint32_t>(sizeof(void *)),
        .m_feature_flags = static_cast<std::uint32_t>(
            CP_FEATURE_SVG_EXPORT | CP_FEATURE_PDF_EXPORT | CP_FEATURE_PNG_EXPORT |
            CP_FEATURE_TELEMETRY_SPSC | CP_FEATURE_LEGEND_TOGGLE),
        .m_max_string_bytes =
            static_cast<std::uint64_t>(chartplus::ffi_internal::MAX_FFI_STRING_BYTES),
        .m_max_element_count =
            static_cast<std::uint64_t>(chartplus::ffi_internal::MAX_FFI_ELEMENT_CAPACITY),
        .m_reserved = {0U, 0U, 0U, 0U},
    };
    return CP_STATUS_OK;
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
    return chartplus::ffi_internal::tls_last_error.data();
}

void CpClearLastError(void) {
    chartplus::ffi_internal::tls_last_error.at(0U) = '\0';
}

}  // extern "C"
