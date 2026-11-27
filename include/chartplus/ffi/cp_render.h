// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ffi/cp_render.h
// Purpose:     Backend-agnostic FrameList & zero-copy draw command inspection
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-27
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#ifndef CHARTPLUS_FFI_CP_RENDER_H
#define CHARTPLUS_FFI_CP_RENDER_H

// SPDX-License-Identifier: Apache-2.0

/**
 * @file cp_render.h
 * @brief Renderer-agnostic 2D drawing commands, stroke/fill styles, and
 *        zero-copy `FrameList` arena inspection for host UI backends.
 *
 * @details
 * Chartplus decouples chart geometry computation from pixel rasterization.
 * Calling @ref CpChartBuildFrame populates a @ref CpFrameListHandle with a
 * flat, contiguous sequence of @ref CpDrawCommand records alongside contiguous
 * screen-vertex and UTF-8 string arenas.
 *
 * Host bindings (Rust `wgpu`/Skia, Kotlin Android `Canvas`/Compose, WebAssembly
 * HTML5 `<canvas>`/WebGL, Go, or Python) inspect the command buffer directly
 * via @ref CpFrameListGetCommands without copying vertices or allocating strings.
 */

#include "chartplus/ffi/cp_export.h"
#include "chartplus/ffi/cp_status.h"
#include "chartplus/ffi/cp_types.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

CP_EXTERN_C_BEGIN

/**
 * @brief Opaque handle to a reusable, zero-allocation draw command buffer
 *        (`chartplus::render::FrameList`).
 */
CP_DEFINE_HANDLE(CpFrameListHandle);

/**
 * @brief Stroke dash pattern for lines, grid rules, and shape outlines.
 */
typedef enum CpLineDashStyle {
    CP_DASH_SOLID = 0,  /**< Continuous unbroken stroke. */
    CP_DASH_DASHED = 1, /**< Regular dashed segments. */
    CP_DASH_DOTTED = 2, /**< Fine dotted pattern. */
    CP_DASH_MAX_ENUM = 0x7FFFFFFF
} CpLineDashStyle;

/**
 * @brief Interior fill behavior for closed geometric shapes.
 */
typedef enum CpFillMode {
    CP_FILL_NONE = 0,  /**< Unfilled outline only. */
    CP_FILL_SOLID = 1, /**< Solid RGBA interior fill. */
    CP_FILL_MAX_ENUM = 0x7FFFFFFF
} CpFillMode;

/**
 * @brief Horizontal text alignment relative to the draw anchor point.
 */
typedef enum CpTextAlign {
    CP_TEXT_ALIGN_LEFT = 0,   /**< Anchor lies at the left edge of the text run. */
    CP_TEXT_ALIGN_CENTER = 1, /**< Anchor lies at the horizontal center of the text run. */
    CP_TEXT_ALIGN_RIGHT = 2,  /**< Anchor lies at the right edge of the text run. */
    CP_TEXT_ALIGN_MAX_ENUM = 0x7FFFFFFF
} CpTextAlign;

/**
 * @brief Vertical text baseline alignment relative to the draw anchor point.
 */
typedef enum CpTextBaseline {
    CP_TEXT_BASELINE_TOP = 0,    /**< Anchor aligns with the top ascender edge. */
    CP_TEXT_BASELINE_MIDDLE = 1, /**< Anchor aligns with the vertical midline. */
    CP_TEXT_BASELINE_BOTTOM = 2, /**< Anchor aligns with the bottom descender edge. */
    CP_TEXT_BASELINE_MAX_ENUM = 0x7FFFFFFF
} CpTextBaseline;

/**
 * @brief Discriminator tag identifying the active payload inside @ref CpDrawCommand.
 */
typedef enum CpDrawCommandType {
    CP_CMD_CLEAR = 0,           /**< Uses `m_payload.m_clear`. */
    CP_CMD_SET_CLIP = 1,        /**< Uses `m_payload.m_set_clip`. */
    CP_CMD_RESET_CLIP = 2,      /**< No payload fields. */
    CP_CMD_DRAW_LINE = 3,       /**< Uses `m_payload.m_line`. */
    CP_CMD_DRAW_RECT = 4,       /**< Uses `m_payload.m_rect`. */
    CP_CMD_DRAW_CIRCLE = 5,     /**< Uses `m_payload.m_circle`. */
    CP_CMD_DRAW_POLYLINE = 6,   /**< Uses `m_payload.m_polyline` + vertex arena slice. */
    CP_CMD_DRAW_POLYGON = 7,    /**< Uses `m_payload.m_polygon` + vertex arena slice. */
    CP_CMD_DRAW_ARC_SECTOR = 8, /**< Uses `m_payload.m_arc_sector`. */
    CP_CMD_DRAW_TEXT = 9,       /**< Uses `m_payload.m_text` + UTF-8 text arena slice. */
    CP_CMD_MAX_ENUM = 0x7FFFFFFF
} CpDrawCommandType;

/**
 * @brief Line stroke appearance parameters.
 */
typedef struct CpStrokeStyle {
    CpColorRgba m_color;    /**< Stroke RGBA color. */
    double m_width;         /**< Stroke width in logical pixels (`<= 0.0` suppresses stroke). */
    CpLineDashStyle m_dash; /**< Dash pattern style. */
} CpStrokeStyle;

/**
 * @brief Closed-shape interior fill parameters.
 */
typedef struct CpFillStyle {
    CpColorRgba m_color; /**< Fill RGBA color. */
    CpFillMode m_mode;   /**< Fill mode (`CP_FILL_NONE` or `CP_FILL_SOLID`). */
} CpFillStyle;

/** @brief Payload for @ref CP_CMD_CLEAR. */
typedef struct CpClearCmd {
    CpColorRgba m_color; /**< Background clear color. */
} CpClearCmd;

/** @brief Payload for @ref CP_CMD_SET_CLIP. */
typedef struct CpSetClipCmd {
    CpRectBounds m_clip_rect; /**< Axis-aligned clip rectangle in screen pixels. */
} CpSetClipCmd;

/** @brief Payload for @ref CP_CMD_DRAW_LINE. */
typedef struct CpDrawLineCmd {
    CpScreenSegment m_segment; /**< Line endpoints in screen coordinates. */
    CpStrokeStyle m_stroke;    /**< Stroke style. */
} CpDrawLineCmd;

/** @brief Payload for @ref CP_CMD_DRAW_RECT. */
typedef struct CpDrawRectCmd {
    CpRectBounds m_rect;    /**< Rectangle screen bounds. */
    CpFillStyle m_fill;     /**< Interior fill style. */
    CpStrokeStyle m_stroke; /**< Border stroke style. */
} CpDrawRectCmd;

/** @brief Payload for @ref CP_CMD_DRAW_CIRCLE. */
typedef struct CpDrawCircleCmd {
    CpScreenPoint m_center; /**< Circle center in screen pixels. */
    double m_radius;        /**< Circle radius in logical pixels. */
    CpFillStyle m_fill;     /**< Interior fill style. */
    CpStrokeStyle m_stroke; /**< Border stroke style. */
} CpDrawCircleCmd;

/**
 * @brief Payload for @ref CP_CMD_DRAW_POLYLINE.
 * @details Vertices reside at `&point_arena[m_point_offset]` for `m_point_count` elements.
 */
typedef struct CpDrawPolylineCmd {
    size_t m_point_offset;  /**< Starting element index in @ref CpFrameListGetPointArena. */
    size_t m_point_count;   /**< Number of consecutive @ref CpScreenPoint vertices. */
    CpStrokeStyle m_stroke; /**< Polyline stroke style. */
} CpDrawPolylineCmd;

/**
 * @brief Payload for @ref CP_CMD_DRAW_POLYGON.
 * @details Vertices reside at `&point_arena[m_point_offset]` for `m_point_count` elements.
 */
typedef struct CpDrawPolygonCmd {
    size_t m_point_offset;  /**< Starting element index in @ref CpFrameListGetPointArena. */
    size_t m_point_count;   /**< Number of consecutive @ref CpScreenPoint vertices. */
    CpFillStyle m_fill;     /**< Interior fill style. */
    CpStrokeStyle m_stroke; /**< Border stroke style. */
} CpDrawPolygonCmd;

/**
 * @brief Payload for @ref CP_CMD_DRAW_ARC_SECTOR (pie wedge or annular doughnut slice).
 */
typedef struct CpDrawArcSectorCmd {
    CpScreenPoint m_center;   /**< Center of the radial chart in screen pixels. */
    double m_inner_radius;    /**< Inner radius (`0.0` for solid pie; `> 0.0` for doughnut). */
    double m_outer_radius;    /**< Outer radius in logical pixels. */
    double m_start_angle_rad; /**< Starting angle in radians (`0` = +X right, clockwise). */
    double m_sweep_angle_rad; /**< Angular sweep in radians. */
    CpFillStyle m_fill;       /**< Sector fill style. */
    CpStrokeStyle m_stroke;   /**< Sector border stroke style. */
} CpDrawArcSectorCmd;

/**
 * @brief Payload for @ref CP_CMD_DRAW_TEXT.
 * @details UTF-8 bytes reside at `&text_arena[m_text_offset]` for `m_text_length` bytes
 *          (note: slices inside the contiguous text arena are NOT individually null-terminated).
 */
typedef struct CpDrawTextCmd {
    CpScreenPoint m_anchor;    /**< Text anchor point in screen pixels. */
    size_t m_text_offset;      /**< Starting byte offset in @ref CpFrameListGetTextArena. */
    size_t m_text_length;      /**< Byte length of UTF-8 text slice. */
    double m_font_size_pt;     /**< Font point size. */
    CpColorRgba m_color;       /**< Text RGBA color. */
    CpTextAlign m_align;       /**< Horizontal anchor alignment. */
    CpTextBaseline m_baseline; /**< Vertical baseline alignment. */
    double m_rotation_deg;     /**< Clockwise rotation angle in degrees. */
} CpDrawTextCmd;

/**
 * @brief Tagged union representing a single renderer-agnostic 2D draw command.
 */
typedef struct CpDrawCommand {
    CpDrawCommandType m_type; /**< Discriminator selecting the active union member. */
    union {
        CpClearCmd m_clear;
        CpSetClipCmd m_set_clip;
        CpDrawLineCmd m_line;
        CpDrawRectCmd m_rect;
        CpDrawCircleCmd m_circle;
        CpDrawPolylineCmd m_polyline;
        CpDrawPolygonCmd m_polygon;
        CpDrawArcSectorCmd m_arc_sector;
        CpDrawTextCmd m_text;
    } m_payload;
} CpDrawCommand;

/* ========================================================================= */
/* FrameList Lifecycle & Zero-Copy Buffer Inspection                         */
/* ========================================================================= */

/**
 * @brief Creates a reusable draw command buffer bound to an initial viewport.
 *
 * @param[in]  viewport       Initial validated viewport dimensions.
 * @param[out] out_frame_list Receives the newly created handle on success.
 * @return @ref CP_STATUS_OK on success, or @ref CP_STATUS_GEOMETRY_ERROR if
 *         @p viewport has non-positive plot dimensions.
 *
 * @par Ownership & Lifetime
 * Caller owns `*out_frame_list` and must release it with @ref CpFrameListDestroy.
 * Reuse a single `FrameList` across animation frames to achieve zero runtime
 * heap allocations.
 */
CP_API CpStatus CP_CALL CpFrameListCreate(CpViewport viewport, CpFrameListHandle *out_frame_list);

/**
 * @brief Destroys a `FrameList` handle and releases its command and arena storage.
 *
 * @param[in] frame_list Handle to destroy (no-op if `NULL`).
 */
CP_API void CP_CALL CpFrameListDestroy(CpFrameListHandle frame_list);

/**
 * @brief Pre-allocates internal command, vertex, and text arena capacities so
 *        subsequent @ref CpChartBuildFrame calls perform zero heap allocations.
 *
 * @param[in] frame_list       Target frame list handle.
 * @param[in] command_capacity Number of @ref CpDrawCommand slots to reserve.
 * @param[in] point_capacity   Number of @ref CpScreenPoint vertices to reserve.
 * @param[in] text_capacity    Number of UTF-8 text bytes to reserve.
 * @return @ref CP_STATUS_OK on success, or @ref CP_STATUS_NULL_POINTER / OOM.
 */
CP_API CpStatus CP_CALL CpFrameListReserve(CpFrameListHandle frame_list,
                                           size_t command_capacity,
                                           size_t point_capacity,
                                           size_t text_capacity);

/**
 * @brief Clears recorded commands and arena offsets while retaining allocated
 *        heap capacity for the next frame.
 *
 * @param[in] frame_list Target frame list handle.
 * @param[in] viewport   Viewport dimensions for the upcoming frame.
 * @return @ref CP_STATUS_OK on success, or @ref CP_STATUS_GEOMETRY_ERROR.
 */
CP_API CpStatus CP_CALL CpFrameListReset(CpFrameListHandle frame_list, CpViewport viewport);

/**
 * @brief Returns a zero-copy read-only pointer to the contiguous array of
 *        recorded @ref CpDrawCommand items for the current frame.
 *
 * @param[in]  frame_list   Target frame list handle.
 * @param[out] out_commands Receives pointer to command array (may be `NULL` if empty).
 * @param[out] out_count    Receives number of commands in `*out_commands`.
 * @return @ref CP_STATUS_OK on success, or @ref CP_STATUS_NULL_POINTER.
 *
 * @par Ownership & Lifetime
 * The returned pointer borrows internal memory owned by @p frame_list and
 * remains valid until the next @ref CpFrameListReset, @ref CpChartBuildFrame,
 * or @ref CpFrameListDestroy call on that handle. Do NOT free `*out_commands`.
 * @par Complexity
 * O(1), zero copies, zero allocations.
 */
CP_API CpStatus CP_CALL CpFrameListGetCommands(CpFrameListHandle frame_list,
                                               const CpDrawCommand **out_commands,
                                               size_t *out_count);

/**
 * @brief Returns a zero-copy read-only pointer to the contiguous screen-space
 *        vertex arena referenced by @ref CpDrawPolylineCmd and @ref CpDrawPolygonCmd.
 *
 * @param[in]  frame_list Target frame list handle.
 * @param[out] out_points Receives pointer to @ref CpScreenPoint vertex array.
 * @param[out] out_count  Receives total vertex count in the arena.
 * @return @ref CP_STATUS_OK on success, or @ref CP_STATUS_NULL_POINTER.
 *
 * @par Ownership & Lifetime
 * Borrowed view valid until the next frame reset/build or destroy on @p frame_list.
 */
CP_API CpStatus CP_CALL CpFrameListGetPointArena(CpFrameListHandle frame_list,
                                                 const CpScreenPoint **out_points,
                                                 size_t *out_count);

/**
 * @brief Returns a zero-copy read-only pointer to the contiguous UTF-8 character
 *        arena referenced by @ref CpDrawTextCmd.
 *
 * @param[in]  frame_list      Target frame list handle.
 * @param[out] out_text_bytes  Receives pointer to UTF-8 byte buffer.
 * @param[out] out_byte_length Receives total byte length of the text arena.
 * @return @ref CP_STATUS_OK on success, or @ref CP_STATUS_NULL_POINTER.
 *
 * @par Ownership & Lifetime
 * Borrowed view valid until the next frame reset/build or destroy on @p frame_list.
 */
CP_API CpStatus CP_CALL CpFrameListGetTextArena(CpFrameListHandle frame_list,
                                                const char **out_text_bytes,
                                                size_t *out_byte_length);

/**
 * @brief Returns the monotonic frame counter incremented on each reset/build.
 */
CP_API uint64_t CP_CALL CpFrameListGetFrameIndex(CpFrameListHandle frame_list);

CP_EXTERN_C_END

#endif /* CHARTPLUS_FFI_CP_RENDER_H */
