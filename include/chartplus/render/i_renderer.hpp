// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/render/i_renderer.hpp
// Purpose:     Pure abstract platform graphics adapter interface (IRenderer)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/viewport.hpp"
#include "chartplus/render/draw_commands.hpp"

#include <expected>
#include <span>
#include <string_view>

namespace chartplus::render {

/// @brief Pure abstract backend interface for executing 2D chart draw commands.
///
/// Concrete adapters (e.g., WxRenderer, SoftwareRenderer, WasmRenderer) implement
/// this contract to translate headless FrameList commands into platform pixels
/// without coupling chart kernels to any windowing toolkit.
class IRenderer {
public:
    IRenderer() = default;
    virtual ~IRenderer() = default;

    IRenderer(const IRenderer &) = delete;
    IRenderer &operator=(const IRenderer &) = delete;
    IRenderer(IRenderer &&) = delete;
    IRenderer &operator=(IRenderer &&) = delete;

    /// @brief Prepares the graphics surface for a new frame pass.
    /// @param viewport Target surface dimensions and plot bounds.
    /// @return void on success, or RenderError on backend initialization failure.
    [[nodiscard]] virtual auto BeginFrame(const geometry::Viewport &viewport)
        -> std::expected<void, RenderError> = 0;

    /// @brief Flushes and finalizes the active frame pass.
    /// @return void on success, or RenderError on backend flush failure.
    [[nodiscard]] virtual auto EndFrame() -> std::expected<void, RenderError> = 0;

    /// @brief Clears the entire target surface with the specified RGBA color.
    virtual void Clear(const ClearCmd &cmd) = 0;

    /// @brief Applies an axis-aligned clipping rectangle to subsequent draw calls.
    virtual void SetClip(const SetClipCmd &cmd) = 0;

    /// @brief Resets clipping to the full viewport surface.
    virtual void ResetClip() = 0;

    /// @brief Renders a single line segment.
    virtual void DrawLine(const DrawLineCmd &cmd) = 0;

    /// @brief Renders an axis-aligned rectangle.
    virtual void DrawRect(const DrawRectCmd &cmd) = 0;

    /// @brief Renders a circle primitive.
    virtual void DrawCircle(const DrawCircleCmd &cmd) = 0;

    /// @brief Renders a multi-vertex polyline from resolved screen coordinates.
    virtual void DrawPolyline(std::span<const geometry::ScreenPoint> points,
                              const StrokeStyle &stroke) = 0;

    /// @brief Renders a closed polygon from resolved screen coordinates.
    virtual void DrawPolygon(std::span<const geometry::ScreenPoint> points,
                             const FillStyle &fill,
                             const StrokeStyle &stroke) = 0;

    /// @brief Renders a pie wedge or doughnut ring sector.
    virtual void DrawArcSector(const DrawArcSectorCmd &cmd) = 0;

    /// @brief Renders a resolved UTF-8 text label at the specified anchor.
    virtual void DrawText(const DrawTextCmd &cmd, std::string_view label) = 0;
};

}  // namespace chartplus::render
