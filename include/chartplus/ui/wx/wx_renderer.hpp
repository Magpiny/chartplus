// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ui/wx/wx_renderer.hpp
// Purpose:     wxGraphicsContext implementation of the IRenderer adapter interface
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-24
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

/// @file wx_renderer.hpp
/// @ingroup ui_wx
/// @brief Platform-native `wxGraphicsContext` adapter implementing `chartplus::render::IRenderer`.

#include "chartplus/geometry/viewport.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/i_renderer.hpp"

#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>

class wxGraphicsContext;

namespace chartplus::ui::wx {

/// @brief Runtime compositor/rasterizer selection policy for wxChartPlus.
enum class RenderBackend : std::uint8_t {
    AUTO = 0,            ///< Probes GPU compositor availability, falling back to CPU raster.
    HARDWARE_ACCEL = 1,  ///< Prefers native GPU/hardware surface path (Direct2D/CoreGraphics/GL).
    CPU_SOFTWARE = 2,    ///< Forces deterministic CPU backing bitmap (wxMemoryDC).
};

/// @brief Frame caching and redraw scheduling policy for WxChartCtrl.
enum class UiRenderMode : std::uint8_t {
    AUTO = 0,      ///< Uses RETAINED for static/low-rate charts and IMMEDIATE for >= 30 Hz streams.
    RETAINED = 1,  ///< Caches rendered chart layer in an off-screen wxBitmap for instant repaints.
    IMMEDIATE = 2,  ///< Replays FrameList directly onto the active paint surface every frame.
};

/// @brief Vector antialiasing quality preset for WxRenderer.
enum class AntialiasQuality : std::uint8_t {
    HIGH_QUALITY = 0,  ///< Smooth sub-pixel antialiasing for publication and desktop display.
    FAST_DRAFT = 1,    ///< Minimal antialiasing for ultra-high-frequency telemetry bursts.
};

/// @brief Translates headless FrameList draw commands into wxGraphicsContext calls.
///
/// Non-owning adapter: callers bind an active wxGraphicsContext* via AttachContext()
/// (or ScopedWxContext) before calling FrameList::ReplayTo(*this), and detach it
/// before the wxGraphicsContext goes out of scope.
class WxRenderer final : public render::IRenderer {
public:
    WxRenderer() = default;
    ~WxRenderer() override = default;

    WxRenderer(const WxRenderer &) = delete;
    WxRenderer &operator=(const WxRenderer &) = delete;
    WxRenderer(WxRenderer &&) = delete;
    WxRenderer &operator=(WxRenderer &&) = delete;

    /// @brief Binds an active wxGraphicsContext to receive subsequent draw calls.
    void AttachContext(wxGraphicsContext *context) noexcept;

    /// @brief Unbinds the current wxGraphicsContext pointer.
    void DetachContext() noexcept;

    /// @brief Sets an additional pixel scale multiplier (1.0 for logical DIP windows).
    void SetDpiScale(double dpi_scale) noexcept;

    /// @brief Configures vector antialiasing and interpolation quality.
    void SetAntialiasQuality(AntialiasQuality quality) noexcept;

    /// @brief Sets the font family name used for axis labels, titles, and legends.
    void SetFontFaceName(std::string font_face_name);

    /// @brief Returns the configured font face name (empty = platform UI default).
    [[nodiscard]] std::string_view GetFontFaceName() const noexcept { return m_font_face_name; }

    [[nodiscard]] double GetDpiScale() const noexcept { return m_dpi_scale; }
    [[nodiscard]] AntialiasQuality GetAntialiasQuality() const noexcept {
        return m_antialias_quality;
    }

    [[nodiscard]] auto BeginFrame(const geometry::Viewport &viewport)
        -> std::expected<void, render::RenderError> override;

    [[nodiscard]] auto EndFrame() -> std::expected<void, render::RenderError> override;

    void Clear(const render::ClearCmd &cmd) override;
    void SetClip(const render::SetClipCmd &cmd) override;
    void ResetClip() override;
    void DrawLine(const render::DrawLineCmd &cmd) override;
    void DrawRect(const render::DrawRectCmd &cmd) override;
    void DrawCircle(const render::DrawCircleCmd &cmd) override;
    void DrawPolyline(std::span<const geometry::ScreenPoint> points,
                      const render::StrokeStyle &stroke) override;
    void DrawPolygon(std::span<const geometry::ScreenPoint> points,
                     const render::FillStyle &fill,
                     const render::StrokeStyle &stroke) override;
    void DrawArcSector(const render::DrawArcSectorCmd &cmd) override;
    void DrawText(const render::DrawTextCmd &cmd, std::string_view label) override;

private:
    void ResetStateCache() noexcept;
    void ApplyStroke(const render::StrokeStyle &stroke);
    void ApplyFill(const render::FillStyle &fill);
    void ApplyFont(double font_size_pt, render::ColorRgba color);

    wxGraphicsContext *m_context{
        nullptr,
    };
    geometry::Viewport m_viewport{
        geometry::Viewport::Create(800.0, 600.0).value(),
    };
    double m_dpi_scale{
        1.0,
    };
    AntialiasQuality m_antialias_quality{
        AntialiasQuality::HIGH_QUALITY,
    };
    std::string m_font_face_name;
    bool m_is_frame_active{
        false,
    };

    // Per-frame graphics state cache to avoid redundant CreatePen/CreateBrush/CreateFont calls
    bool m_has_cached_stroke{false};
    bool m_has_cached_fill{false};
    bool m_has_cached_font{false};
    render::StrokeStyle m_cached_stroke{};
    render::FillStyle m_cached_fill{};
    double m_cached_font_pt{0.0};
    render::ColorRgba m_cached_font_color{};
};

/// @brief RAII guard that attaches a wxGraphicsContext to WxRenderer and detaches on exit.
class ScopedWxContext {
public:
    ScopedWxContext(WxRenderer &renderer, wxGraphicsContext *context) noexcept
        : m_renderer(renderer) {
        m_renderer.AttachContext(context);
    }

    ~ScopedWxContext() noexcept { m_renderer.DetachContext(); }

    ScopedWxContext(const ScopedWxContext &) = delete;
    ScopedWxContext &operator=(const ScopedWxContext &) = delete;
    ScopedWxContext(ScopedWxContext &&) = delete;
    ScopedWxContext &operator=(ScopedWxContext &&) = delete;

private:
    WxRenderer &m_renderer;
};

}  // namespace chartplus::ui::wx
