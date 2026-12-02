// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ffi/cp_render.cpp
// Purpose:     C ABI wrappers for FrameList and zero-copy draw command inspection
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ffi/cp_render.h"

#include "ffi/ffi_bridge.hpp"

#include "chartplus/geometry/viewport.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <type_traits>
#include <variant>

static_assert(sizeof(CpScreenPoint) == sizeof(chartplus::geometry::ScreenPoint),
              "CpScreenPoint and ScreenPoint must share identical byte size.");
static_assert(alignof(CpScreenPoint) == alignof(chartplus::geometry::ScreenPoint),
              "CpScreenPoint and ScreenPoint must share identical alignment.");
static_assert(offsetof(CpScreenPoint, m_x_coord) ==
                      offsetof(chartplus::geometry::ScreenPoint, m_x_coord) &&
                  offsetof(CpScreenPoint, m_y_coord) ==
                      offsetof(chartplus::geometry::ScreenPoint, m_y_coord),
              "CpScreenPoint and ScreenPoint field offsets must match.");
static_assert(
    std::is_standard_layout_v<chartplus::geometry::ScreenPoint> &&
        std::is_trivially_copyable_v<chartplus::geometry::ScreenPoint>,
    "ScreenPoint must be standard-layout and trivially copyable for zero-copy arena export.");

namespace {

constexpr const char *NULL_FRAME_LIST_MSG = "FrameList handle must not be null.";
constexpr const char *NULL_OUT_MSG = "Output pointer must not be null.";

[[nodiscard]] CpScreenSegment to_c_segment(
    const chartplus::geometry::ScreenSegment &segment) noexcept {
    return CpScreenSegment{
        .m_start = chartplus::ffi_internal::to_c_point(segment.m_start),
        .m_end = chartplus::ffi_internal::to_c_point(segment.m_end),
    };
}

[[nodiscard]] CpLineDashStyle to_c_dash(chartplus::render::LineDashStyle dash) noexcept {
    switch (dash) {
        case chartplus::render::LineDashStyle::SOLID:
            return CP_DASH_SOLID;
        case chartplus::render::LineDashStyle::DASHED:
            return CP_DASH_DASHED;
        case chartplus::render::LineDashStyle::DOTTED:
            return CP_DASH_DOTTED;
    }
    return CP_DASH_SOLID;
}

[[nodiscard]] CpFillMode to_c_fill_mode(chartplus::render::FillMode mode) noexcept {
    switch (mode) {
        case chartplus::render::FillMode::NONE:
            return CP_FILL_NONE;
        case chartplus::render::FillMode::SOLID:
            return CP_FILL_SOLID;
    }
    return CP_FILL_NONE;
}

[[nodiscard]] CpTextAlign to_c_text_align(chartplus::render::TextAlign align) noexcept {
    switch (align) {
        case chartplus::render::TextAlign::LEFT:
            return CP_TEXT_ALIGN_LEFT;
        case chartplus::render::TextAlign::CENTER:
            return CP_TEXT_ALIGN_CENTER;
        case chartplus::render::TextAlign::RIGHT:
            return CP_TEXT_ALIGN_RIGHT;
    }
    return CP_TEXT_ALIGN_LEFT;
}

[[nodiscard]] CpTextBaseline to_c_text_baseline(chartplus::render::TextBaseline baseline) noexcept {
    switch (baseline) {
        case chartplus::render::TextBaseline::TOP:
            return CP_TEXT_BASELINE_TOP;
        case chartplus::render::TextBaseline::MIDDLE:
            return CP_TEXT_BASELINE_MIDDLE;
        case chartplus::render::TextBaseline::BOTTOM:
            return CP_TEXT_BASELINE_BOTTOM;
    }
    return CP_TEXT_BASELINE_MIDDLE;
}

[[nodiscard]] CpStrokeStyle to_c_stroke(const chartplus::render::StrokeStyle &stroke) noexcept {
    return CpStrokeStyle{
        .m_color = chartplus::ffi_internal::to_c_color(stroke.m_color),
        .m_width = stroke.m_width,
        .m_dash = to_c_dash(stroke.m_dash),
    };
}

[[nodiscard]] CpFillStyle to_c_fill(const chartplus::render::FillStyle &fill) noexcept {
    return CpFillStyle{
        .m_color = chartplus::ffi_internal::to_c_color(fill.m_color),
        .m_mode = to_c_fill_mode(fill.m_mode),
    };
}

/// @brief Translates a C++ std::variant DrawCommand into a C ABI tagged union CpDrawCommand.
struct CommandToCVisitor {
    [[nodiscard]] CpDrawCommand operator()(const chartplus::render::ClearCmd &cmd) const noexcept {
        CpDrawCommand out{};
        out.m_type = CP_CMD_CLEAR;
        out.m_payload.m_clear = CpClearCmd{
            .m_color = chartplus::ffi_internal::to_c_color(cmd.m_color),
        };
        return out;
    }

    [[nodiscard]] CpDrawCommand operator()(
        const chartplus::render::SetClipCmd &cmd) const noexcept {
        CpDrawCommand out{};
        out.m_type = CP_CMD_SET_CLIP;
        out.m_payload.m_set_clip = CpSetClipCmd{
            .m_clip_rect = chartplus::ffi_internal::to_c_rect(cmd.m_clip_rect),
        };
        return out;
    }

    [[nodiscard]] CpDrawCommand operator()(
        const chartplus::render::ResetClipCmd &cmd) const noexcept {
        static_cast<void>(cmd);
        CpDrawCommand out{};
        out.m_type = CP_CMD_RESET_CLIP;
        return out;
    }

    [[nodiscard]] CpDrawCommand operator()(
        const chartplus::render::DrawLineCmd &cmd) const noexcept {
        CpDrawCommand out{};
        out.m_type = CP_CMD_DRAW_LINE;
        out.m_payload.m_line = CpDrawLineCmd{
            .m_segment = to_c_segment(cmd.m_segment),
            .m_stroke = to_c_stroke(cmd.m_stroke),
        };
        return out;
    }

    [[nodiscard]] CpDrawCommand operator()(
        const chartplus::render::DrawRectCmd &cmd) const noexcept {
        CpDrawCommand out{};
        out.m_type = CP_CMD_DRAW_RECT;
        out.m_payload.m_rect = CpDrawRectCmd{
            .m_rect = chartplus::ffi_internal::to_c_rect(cmd.m_rect),
            .m_fill = to_c_fill(cmd.m_fill),
            .m_stroke = to_c_stroke(cmd.m_stroke),
        };
        return out;
    }

    [[nodiscard]] CpDrawCommand operator()(
        const chartplus::render::DrawCircleCmd &cmd) const noexcept {
        CpDrawCommand out{};
        out.m_type = CP_CMD_DRAW_CIRCLE;
        out.m_payload.m_circle = CpDrawCircleCmd{
            .m_center = chartplus::ffi_internal::to_c_point(cmd.m_center),
            .m_radius = cmd.m_radius,
            .m_fill = to_c_fill(cmd.m_fill),
            .m_stroke = to_c_stroke(cmd.m_stroke),
        };
        return out;
    }

    [[nodiscard]] CpDrawCommand operator()(
        const chartplus::render::DrawPolylineCmd &cmd) const noexcept {
        CpDrawCommand out{};
        out.m_type = CP_CMD_DRAW_POLYLINE;
        out.m_payload.m_polyline = CpDrawPolylineCmd{
            .m_point_offset = cmd.m_point_offset,
            .m_point_count = cmd.m_point_count,
            .m_stroke = to_c_stroke(cmd.m_stroke),
        };
        return out;
    }

    [[nodiscard]] CpDrawCommand operator()(
        const chartplus::render::DrawPolygonCmd &cmd) const noexcept {
        CpDrawCommand out{};
        out.m_type = CP_CMD_DRAW_POLYGON;
        out.m_payload.m_polygon = CpDrawPolygonCmd{
            .m_point_offset = cmd.m_point_offset,
            .m_point_count = cmd.m_point_count,
            .m_fill = to_c_fill(cmd.m_fill),
            .m_stroke = to_c_stroke(cmd.m_stroke),
        };
        return out;
    }

    [[nodiscard]] CpDrawCommand operator()(
        const chartplus::render::DrawArcSectorCmd &cmd) const noexcept {
        CpDrawCommand out{};
        out.m_type = CP_CMD_DRAW_ARC_SECTOR;
        out.m_payload.m_arc_sector = CpDrawArcSectorCmd{
            .m_center = chartplus::ffi_internal::to_c_point(cmd.m_center),
            .m_inner_radius = cmd.m_inner_radius,
            .m_outer_radius = cmd.m_outer_radius,
            .m_start_angle_rad = cmd.m_start_angle_rad,
            .m_sweep_angle_rad = cmd.m_sweep_angle_rad,
            .m_fill = to_c_fill(cmd.m_fill),
            .m_stroke = to_c_stroke(cmd.m_stroke),
        };
        return out;
    }

    [[nodiscard]] CpDrawCommand operator()(
        const chartplus::render::DrawTextCmd &cmd) const noexcept {
        CpDrawCommand out{};
        out.m_type = CP_CMD_DRAW_TEXT;
        out.m_payload.m_text = CpDrawTextCmd{
            .m_anchor = chartplus::ffi_internal::to_c_point(cmd.m_anchor),
            .m_text_offset = cmd.m_text_offset,
            .m_text_length = cmd.m_text_length,
            .m_font_size_pt = cmd.m_font_size_pt,
            .m_color = chartplus::ffi_internal::to_c_color(cmd.m_color),
            .m_align = to_c_text_align(cmd.m_align),
            .m_baseline = to_c_text_baseline(cmd.m_baseline),
            .m_rotation_deg = cmd.m_rotation_deg,
        };
        return out;
    }
};

}  // namespace

extern "C" {

CpStatus CpFrameListCreate(CpViewport viewport, CpFrameListHandle *out_frame_list) {
    if (out_frame_list == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_OUT_MSG);
    }
    *out_frame_list = nullptr;

    const auto VIEWPORT_RES = chartplus::ffi_internal::to_cpp_viewport(viewport);
    if (!VIEWPORT_RES) [[unlikely]] {
        return VIEWPORT_RES.error();
    }

    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        auto frame_ptr = std::make_unique<CpFrameListHandle_T>(*VIEWPORT_RES);
        *out_frame_list = frame_ptr.release();
        return CP_STATUS_OK;
    });
}

void CpFrameListDestroy(CpFrameListHandle frame_list) {
    delete frame_list;
}

CpStatus CpFrameListReserve(CpFrameListHandle frame_list,
                            size_t command_capacity,
                            size_t point_capacity,
                            size_t text_capacity) {
    if (frame_list == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_FRAME_LIST_MSG);
    }
    constexpr std::size_t MAX_CAP = chartplus::ffi_internal::MAX_FFI_ELEMENT_CAPACITY;
    if (command_capacity > MAX_CAP || point_capacity > MAX_CAP || text_capacity > MAX_CAP)
        [[unlikely]] {
        return chartplus::ffi_internal::record_error(
            CP_STATUS_INVALID_ARGUMENT, "Requested FrameList arena capacity exceeds safety limit.");
    }

    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        frame_list->m_frame.Reserve(command_capacity, point_capacity, text_capacity);
        frame_list->m_c_commands.reserve(command_capacity);
        return CP_STATUS_OK;
    });
}

CpStatus CpFrameListReset(CpFrameListHandle frame_list, CpViewport viewport) {
    if (frame_list == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_FRAME_LIST_MSG);
    }

    const auto VIEWPORT_RES = chartplus::ffi_internal::to_cpp_viewport(viewport);
    if (!VIEWPORT_RES) [[unlikely]] {
        return VIEWPORT_RES.error();
    }

    frame_list->m_frame.Reset(*VIEWPORT_RES);
    frame_list->InvalidateCommandCache();
    return CP_STATUS_OK;
}

CpStatus CpFrameListGetCommands(CpFrameListHandle frame_list,
                                const CpDrawCommand **out_commands,
                                size_t *out_count) {
    if (frame_list == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_FRAME_LIST_MSG);
    }
    if (out_commands == nullptr || out_count == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_OUT_MSG);
    }

    return chartplus::ffi_internal::guard_ffi_call([&]() -> CpStatus {
        const std::uint64_t CURRENT_INDEX = frame_list->m_frame.FrameIndex();
        if (frame_list->m_synced_frame_index != CURRENT_INDEX) {
            const std::span<const chartplus::render::DrawCommand> COMMAND_SPAN =
                frame_list->m_frame.Commands();

            frame_list->m_c_commands.clear();
            frame_list->m_c_commands.reserve(COMMAND_SPAN.size());

            constexpr CommandToCVisitor VISITOR{};
            for (const chartplus::render::DrawCommand &command : COMMAND_SPAN) {
                frame_list->m_c_commands.emplace_back(std::visit(VISITOR, command));
            }
            frame_list->m_synced_frame_index = CURRENT_INDEX;
        }

        *out_count = frame_list->m_c_commands.size();
        *out_commands =
            frame_list->m_c_commands.empty() ? nullptr : frame_list->m_c_commands.data();
        return CP_STATUS_OK;
    });
}

CpStatus CpFrameListGetPointArena(CpFrameListHandle frame_list,
                                  const CpScreenPoint **out_points,
                                  size_t *out_count) {
    if (frame_list == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_FRAME_LIST_MSG);
    }
    if (out_points == nullptr || out_count == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_OUT_MSG);
    }

    const std::span<const chartplus::geometry::ScreenPoint> POINT_SPAN =
        frame_list->m_frame.Points();
    *out_count = POINT_SPAN.size();
    *out_points =
        POINT_SPAN.empty() ? nullptr : reinterpret_cast<const CpScreenPoint *>(POINT_SPAN.data());
    return CP_STATUS_OK;
}

CpStatus CpFrameListGetTextArena(CpFrameListHandle frame_list,
                                 const char **out_text_bytes,
                                 size_t *out_byte_length) {
    if (frame_list == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_FRAME_LIST_MSG);
    }
    if (out_text_bytes == nullptr || out_byte_length == nullptr) [[unlikely]] {
        return chartplus::ffi_internal::record_error(CP_STATUS_NULL_POINTER, NULL_OUT_MSG);
    }

    const std::string_view TEXT_VIEW = frame_list->m_frame.TextArena();
    *out_byte_length = TEXT_VIEW.size();
    *out_text_bytes = TEXT_VIEW.empty() ? nullptr : TEXT_VIEW.data();
    return CP_STATUS_OK;
}

uint64_t CpFrameListGetFrameIndex(CpFrameListHandle frame_list) {
    if (frame_list == nullptr) [[unlikely]] {
        return 0ULL;
    }
    return frame_list->m_frame.FrameIndex();
}

}  // extern "C"
