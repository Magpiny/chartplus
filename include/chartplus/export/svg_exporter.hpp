// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/export/svg_exporter.hpp
// Purpose:     Zero-dep vector SVG 1.1/2.0 renderer and exporter
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/export/export_types.hpp"
#include "chartplus/render/frame_list.hpp"
#include "chartplus/render/i_renderer.hpp"

#include <cstddef>
#include <expected>
#include <span>
#include <string>
#include <string_view>

namespace chartplus::exporter {

/// @brief Headless render::IRenderer backend emitting hardened, compact SVG markup.
class SvgRenderer final : public render::IRenderer {
public:
    explicit SvgRenderer(ExportOptions options = {});
    ~SvgRenderer() override = default;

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

    /// @brief Returns the finalized SVG document string after EndFrame().
    [[nodiscard]] auto TakeSvg() -> std::expected<std::string, ExportError>;

private:
    void AppendNumber(std::string &dest, double val) const;
    void AppendStrokeAttrs(std::string &dest, const render::StrokeStyle &stroke) const;
    static void AppendFillAttrs(std::string &dest, const render::FillStyle &fill);
    void DrawTextAsPaths(const render::DrawTextCmd &cmd, std::string_view label);
    void CheckBudget() noexcept;

    ExportOptions m_options;
    double m_vp_width{0.0};
    double m_vp_height{0.0};
    std::string m_defs{};
    std::string m_body{};
    std::string m_final_svg{};
    std::vector<char32_t> m_used_codepoints{};
    std::size_t m_clip_counter{0U};
    bool m_clip_open{false};
    bool m_active{false};
    bool m_finalized{false};
    bool m_budget_exceeded{false};
    ExportError m_export_error{ExportError::RENDER_FAILURE};
    bool m_has_export_error{false};
};

/// @brief Exports a compiled FrameList directly to a UTF-8 SVG document string.
[[nodiscard]] auto ExportToSvg(const render::FrameList &frame, const ExportOptions &options = {})
    -> std::expected<std::string, ExportError>;

}  // namespace chartplus::exporter
