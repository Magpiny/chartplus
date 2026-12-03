// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/export/png_exporter.hpp
// Purpose:     Analytic AA software rasterizer, PNG export & unified file API
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/export/export_types.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/render/frame_list.hpp"
#include "chartplus/render/i_renderer.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <map>
#include <span>
#include <string_view>
#include <vector>

namespace chartplus::exporter {

/// @brief Headless analytic anti-aliased RGBA8 software rasterizer implementing IRenderer.
///
/// Features:
/// - HiDPI scaling (`m_scale`), clip-rect enforcement, transparent background support
/// - Analytic SDF anti-aliasing for lines, dashed strokes, circles, and pie/doughnut arcs
/// - 8x vertical + analytic horizontal non-zero scanline AA for polygons & TrueType glyphs
/// - Gamma-correct sRGB<->linear Porter-Duff SRC_OVER alpha blending
/// - Bounded per-frame glyph alpha cache for fast repeated axis/tick label blitting
class RasterRenderer final : public render::IRenderer {
public:
    explicit RasterRenderer(ExportOptions options = {});
    ~RasterRenderer() override = default;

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

    [[nodiscard]] std::uint32_t PixelWidth() const noexcept { return m_width; }
    [[nodiscard]] std::uint32_t PixelHeight() const noexcept { return m_height; }
    [[nodiscard]] std::span<const std::uint8_t> Pixels() const noexcept {
        return std::span<const std::uint8_t>{m_pixels};
    }
    [[nodiscard]] auto LastExportError() const noexcept -> ExportError { return m_export_error; }
    [[nodiscard]] bool HasExportError() const noexcept { return m_has_export_error; }

private:
    struct PixelClip {
        int m_min_x{0};
        int m_min_y{0};
        int m_max_x{0};
        int m_max_y{0};
    };

    struct GlyphCacheKey {
        std::uint16_t m_gid{0U};
        std::uint16_t m_size_tenths{0U};

        auto operator<=>(const GlyphCacheKey &) const = default;
    };

    struct CachedGlyphMask {
        int m_origin_x{0};
        int m_origin_y{0};
        int m_width{0};
        int m_height{0};
        std::vector<std::uint8_t> m_alpha{};
    };

    struct EdgeSegment {
        double m_x0{0.0};
        double m_y0{0.0};
        double m_x1{0.0};
        double m_y1{0.0};
        int m_dir{1};
    };

    void BlendPixel(int px_x, int px_y, render::ColorRgba color, double coverage) noexcept;
    void BlitGlyphMask(const CachedGlyphMask &mask,
                       int base_x,
                       int base_y,
                       render::ColorRgba color) noexcept;
    void DrawAaSegment(double start_x,
                       double start_y,
                       double end_x,
                       double end_y,
                       const render::StrokeStyle &stroke) noexcept;
    void DrawDashedSegment(double start_x,
                           double start_y,
                           double end_x,
                           double end_y,
                           const render::StrokeStyle &stroke,
                           double &dash_phase) noexcept;
    void RasterizeEdges(std::span<const EdgeSegment> edges, render::ColorRgba color);
    void DrawTextWithTtf(const render::DrawTextCmd &cmd, std::string_view label);
    void DrawTextWithFallback(const render::DrawTextCmd &cmd, std::string_view label);
    [[nodiscard]] auto GetOrRasterizeGlyph(std::uint16_t gid, double font_px)
        -> const CachedGlyphMask *;

    ExportOptions m_options;
    std::uint32_t m_width{0U};
    std::uint32_t m_height{0U};
    double m_scale{1.0};
    PixelClip m_clip{};
    std::vector<std::uint8_t> m_pixels{};
    std::vector<float> m_row_coverage{};
    std::map<GlyphCacheKey, CachedGlyphMask> m_glyph_cache{};
    std::size_t m_glyph_cache_bytes{0U};
    bool m_active{false};
    bool m_has_export_error{false};
    ExportError m_export_error{ExportError::RENDER_FAILURE};
};

/// @brief Rasterizes a compiled FrameList and encodes it into a PNG byte buffer.
[[nodiscard]] auto ExportToPng(const render::FrameList &frame, const ExportOptions &options = {})
    -> std::expected<std::vector<std::uint8_t>, ExportError>;

/// @brief Exports a FrameList in any supported format directly into a streaming IExportSink.
[[nodiscard]] auto ExportToStream(const render::FrameList &frame,
                                  ExportFormat format,
                                  IExportSink &sink,
                                  const ExportOptions &options = {})
    -> std::expected<void, ExportError>;

/// @brief Exports a FrameList in SVG, PDF, or PNG format to a filesystem path.
[[nodiscard]] auto ExportToFile(const render::FrameList &frame,
                                std::string_view file_path,
                                ExportFormat format,
                                const ExportOptions &options = {})
    -> std::expected<void, ExportError>;

/// @brief Builds and exports a live ChartBase with optional temporary print-theme override.
///
/// When `options.m_theme_override` is set, the chart's original theme is guaranteed to be
/// restored before returning.
[[nodiscard]] auto ExportChart(kernel::ChartBase &chart,
                               const geometry::Viewport &viewport,
                               ExportFormat format,
                               const ExportOptions &options = {})
    -> std::expected<std::vector<std::uint8_t>, ExportError>;

}  // namespace chartplus::exporter
