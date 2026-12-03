// /////////////////////////////////////////////////////////////////////////////
// Name:        src/export/pdf_exporter.cpp
// Purpose:     PDF 1.7 vector writer, ExtGState alpha, and CIDFontType2 Unicode
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/export/pdf_exporter.hpp"

#include "chartplus/render/i_renderer.hpp"
#include "chartplus/utilities/deflate.hpp"
#include "chartplus/utilities/ttf_subset.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <map>
#include <numbers>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace chartplus::exporter {

namespace {

inline constexpr double TWO_PI = 2.0 * std::numbers::pi;
inline constexpr double HALF_PI = 0.5 * std::numbers::pi;
inline constexpr double MM_TO_PT = 72.0 / 25.4;
inline constexpr double PT_TO_PX_AT_96 = 96.0 / 72.0;

void append_num(std::string &dest, double value, std::uint8_t precision) {
    const double CLEAN = (std::abs(value) < 1e-9) ? 0.0 : value;
    std::array<char, 48U> buf{};
    const auto RES =
        std::to_chars(buf.data(), &buf.back(), CLEAN, std::chars_format::fixed, precision);
    if (RES.ec != std::errc{}) {
        dest.push_back('0');
        return;
    }
    std::string_view view(buf.data(), static_cast<std::size_t>(RES.ptr - buf.data()));
    if (precision > 0U && view.contains('.')) {
        while (!view.empty() && view.back() == '0') {
            view.remove_suffix(1U);
        }
        if (!view.empty() && view.back() == '.') {
            view.remove_suffix(1U);
        }
    }
    if (view == "-0") {
        dest.push_back('0');
    } else {
        dest.append(view);
    }
}

void append_pdf_literal_string(std::string &dest, std::string_view utf8_text) {
    dest.push_back('(');
    std::vector<char32_t> codepoints{};
    utilities::decode_utf8_codepoints(utf8_text, codepoints);
    for (const char32_t CODEPOINT : codepoints) {
        auto byte_val = static_cast<std::uint8_t>('?');
        if ((CODEPOINT >= 0x20U && CODEPOINT <= 0x7EU) ||
            (CODEPOINT >= 0xA0U && CODEPOINT <= 0xFFU)) {
            byte_val = static_cast<std::uint8_t>(CODEPOINT);
        } else if (CODEPOINT == 0x20ACU) {
            byte_val = 0x80U;  // WinAnsi Euro
        } else if (CODEPOINT == 0x2013U) {
            byte_val = 0x96U;  // En dash
        } else if (CODEPOINT == 0x2014U) {
            byte_val = 0x97U;  // Em dash
        } else if (CODEPOINT == 0x2212U) {
            byte_val = static_cast<std::uint8_t>('-');
        }

        if (byte_val == '(' || byte_val == ')' || byte_val == '\\') {
            dest.push_back('\\');
            dest.push_back(static_cast<char>(byte_val));
        } else if (byte_val >= 0x20U && byte_val <= 0x7EU) {
            dest.push_back(static_cast<char>(byte_val));
        } else {
            dest.append(std::format("\\{:03o}", static_cast<unsigned>(byte_val)));
        }
    }
    dest.push_back(')');
}

struct PageLayout {
    double m_page_w_pt{
        595.28,
    };
    double m_page_h_pt{
        841.89,
    };
    double m_scale{
        0.75,
    };
    double m_tx{
        0.0,
    };
    double m_ty{
        0.0,
    };
};

[[nodiscard]] auto resolve_page_layout(const geometry::Viewport &viewport,
                                       const ExportOptions &options)
    -> std::expected<PageLayout, ExportError> {
    if (viewport.TotalWidth() <= 0.0 || viewport.TotalHeight() <= 0.0) [[unlikely]] {
        return std::unexpected(ExportError::INVALID_VIEWPORT);
    }
    if (!std::isfinite(options.m_dpi) || options.m_dpi <= 1.0 || options.m_dpi > 2400.0)
        [[unlikely]] {
        return std::unexpected(ExportError::INVALID_OPTIONS);
    }

    const double VP_W = viewport.TotalWidth();
    const double VP_H = viewport.TotalHeight();
    const double PX_TO_PT = 72.0 / options.m_dpi;

    if (options.m_pdf_page_size == PdfPageSize::VIEWPORT) {
        const double PAGE_W = VP_W * PX_TO_PT;
        const double PAGE_H = VP_H * PX_TO_PT;
        return PageLayout{
            .m_page_w_pt = PAGE_W,
            .m_page_h_pt = PAGE_H,
            .m_scale = PX_TO_PT,
            .m_tx = 0.0,
            .m_ty = PAGE_H,
        };
    }

    double base_w_mm = 210.0;
    double base_h_mm = 297.0;
    if (options.m_pdf_page_size == PdfPageSize::LETTER) {
        base_w_mm = 215.9;
        base_h_mm = 279.4;
    } else if (options.m_pdf_page_size == PdfPageSize::CUSTOM_MM) {
        if (!std::isfinite(options.m_pdf_custom_width_mm) ||
            !std::isfinite(options.m_pdf_custom_height_mm) ||
            options.m_pdf_custom_width_mm < 10.0 || options.m_pdf_custom_height_mm < 10.0)
            [[unlikely]] {
            return std::unexpected(ExportError::INVALID_OPTIONS);
        }
        base_w_mm = options.m_pdf_custom_width_mm;
        base_h_mm = options.m_pdf_custom_height_mm;
    }

    const double SHORT_MM = std::min(base_w_mm, base_h_mm);
    const double LONG_MM = std::max(base_w_mm, base_h_mm);
    bool use_landscape = false;
    if (options.m_pdf_orientation == PdfOrientation::LANDSCAPE) {
        use_landscape = true;
    } else if (options.m_pdf_orientation == PdfOrientation::AUTO) {
        use_landscape = (VP_W > VP_H);
    }

    const double PAGE_W = (use_landscape ? LONG_MM : SHORT_MM) * MM_TO_PT;
    const double PAGE_H = (use_landscape ? SHORT_MM : LONG_MM) * MM_TO_PT;
    const double MARGIN_PT = std::isfinite(options.m_pdf_margin_mm)
                                 ? std::max(0.0, options.m_pdf_margin_mm * MM_TO_PT)
                                 : 0.0;
    const double AVAIL_W = PAGE_W - (2.0 * MARGIN_PT);
    const double AVAIL_H = PAGE_H - (2.0 * MARGIN_PT);
    if (AVAIL_W <= 1.0 || AVAIL_H <= 1.0) [[unlikely]] {
        return std::unexpected(ExportError::INVALID_OPTIONS);
    }

    const double SCALE = std::min(AVAIL_W / VP_W, AVAIL_H / VP_H);
    const double TRANS_X = MARGIN_PT + (0.5 * (AVAIL_W - (VP_W * SCALE)));
    const double TRANS_Y = PAGE_H - (MARGIN_PT + (0.5 * (AVAIL_H - (VP_H * SCALE))));
    return PageLayout{
        .m_page_w_pt = PAGE_W,
        .m_page_h_pt = PAGE_H,
        .m_scale = SCALE,
        .m_tx = TRANS_X,
        .m_ty = TRANS_Y,
    };
}

void append_cubic_arc(std::string &stream,
                      double ctr_x,
                      double ctr_y,
                      double radius,
                      double start_ang,
                      double sweep_ang,
                      bool emit_moveto,
                      std::uint8_t prec) {
    const double CLAMPED = std::clamp(sweep_ang, -TWO_PI, TWO_PI);
    const auto SEG_COUNT =
        std::max<std::size_t>(1U, static_cast<std::size_t>(std::ceil(std::abs(CLAMPED) / HALF_PI)));
    const double DTHETA = CLAMPED / static_cast<double>(SEG_COUNT);
    const double HANDLE = (4.0 / 3.0) * std::tan(0.25 * DTHETA) * radius;

    double ang0 = start_ang;
    double pt0_x = ctr_x + (radius * std::cos(ang0));
    double pt0_y = ctr_y + (radius * std::sin(ang0));
    if (emit_moveto) {
        append_num(stream, pt0_x, prec);
        stream.push_back(' ');
        append_num(stream, pt0_y, prec);
        stream.append(" m\n");
    }

    for (std::size_t seg = 0U; seg < SEG_COUNT; ++seg) {
        const double ANG1 = ang0 + DTHETA;
        const double PT3_X = ctr_x + (radius * std::cos(ANG1));
        const double PT3_Y = ctr_y + (radius * std::sin(ANG1));
        const double PT1_X = pt0_x - (HANDLE * std::sin(ang0));
        const double PT1_Y = pt0_y + (HANDLE * std::cos(ang0));
        const double PT2_X = PT3_X + (HANDLE * std::sin(ANG1));
        const double PT2_Y = PT3_Y - (HANDLE * std::cos(ANG1));
        append_num(stream, PT1_X, prec);
        stream.push_back(' ');
        append_num(stream, PT1_Y, prec);
        stream.push_back(' ');
        append_num(stream, PT2_X, prec);
        stream.push_back(' ');
        append_num(stream, PT2_Y, prec);
        stream.push_back(' ');
        append_num(stream, PT3_X, prec);
        stream.push_back(' ');
        append_num(stream, PT3_Y, prec);
        stream.append(" c\n");
        ang0 = ANG1;
        pt0_x = PT3_X;
        pt0_y = PT3_Y;
    }
}

struct AlphaKey {
    std::uint8_t m_fill_alpha{
        255U,
    };
    std::uint8_t m_stroke_alpha{
        255U,
    };

    auto operator<=>(const AlphaKey &) const = default;
};

class PdfPageRenderer final : public render::IRenderer {
public:
    PdfPageRenderer(const ExportOptions &options,
                    PageLayout layout,
                    const utilities::TtfSubsetResult *subset)
        : m_options(options),
          m_layout(layout),
          m_subset(subset),
          m_prec(std::min<std::uint8_t>(options.m_float_precision, 6U)) {}

    [[nodiscard]] auto BeginFrame(const geometry::Viewport &viewport)
        -> std::expected<void, render::RenderError> override {
        if (viewport.TotalWidth() <= 0.0 || viewport.TotalHeight() <= 0.0) [[unlikely]] {
            return std::unexpected(render::RenderError::INVALID_VIEWPORT);
        }
        m_vp_width = viewport.TotalWidth();
        m_vp_height = viewport.TotalHeight();
        m_stream.clear();
        m_stream.reserve(16384U);
        m_alpha_states.clear();
        m_clip_active = false;

        // Global viewport-to-page transform (Y-down screen pixels -> Y-up PDF points)
        m_stream.append("q\n");
        append_num(m_stream, m_layout.m_scale, 5U);
        m_stream.append(" 0 0 ");
        append_num(m_stream, -m_layout.m_scale, 5U);
        m_stream.push_back(' ');
        append_num(m_stream, m_layout.m_tx, m_prec);
        m_stream.push_back(' ');
        append_num(m_stream, m_layout.m_ty, m_prec);
        m_stream.append(" cm\n1 J 1 j\n");
        return {};
    }

    [[nodiscard]] auto EndFrame() -> std::expected<void, render::RenderError> override {
        if (m_clip_active) {
            m_stream.append("Q\n");
            m_clip_active = false;
        }
        m_stream.append("Q\n");
        return {};
    }

    void Clear(const render::ClearCmd &cmd) override {
        if (m_options.m_transparent_background || cmd.m_color.IsTransparent()) {
            return;
        }
        SetAlpha(cmd.m_color.m_alpha, 255U);
        SetFillColor(cmd.m_color);
        m_stream.append("0 0 ");
        append_num(m_stream, m_vp_width, m_prec);
        m_stream.push_back(' ');
        append_num(m_stream, m_vp_height, m_prec);
        m_stream.append(" re f\n");
    }

    void SetClip(const render::SetClipCmd &cmd) override {
        if (m_clip_active) {
            m_stream.append("Q\n");
        }
        m_stream.append("q\n");
        append_num(m_stream, cmd.m_clip_rect.m_left, m_prec);
        m_stream.push_back(' ');
        append_num(m_stream, cmd.m_clip_rect.m_top, m_prec);
        m_stream.push_back(' ');
        append_num(m_stream, cmd.m_clip_rect.m_width, m_prec);
        m_stream.push_back(' ');
        append_num(m_stream, cmd.m_clip_rect.m_height, m_prec);
        m_stream.append(" re W n\n");
        m_clip_active = true;
    }

    void ResetClip() override {
        if (m_clip_active) {
            m_stream.append("Q\n");
            m_clip_active = false;
        }
    }

    void DrawLine(const render::DrawLineCmd &cmd) override {
        if (!cmd.m_stroke.IsVisible()) {
            return;
        }
        ApplyStroke(cmd.m_stroke);
        SetAlpha(255U, cmd.m_stroke.m_color.m_alpha);
        append_num(m_stream, cmd.m_segment.m_start.m_x_coord, m_prec);
        m_stream.push_back(' ');
        append_num(m_stream, cmd.m_segment.m_start.m_y_coord, m_prec);
        m_stream.append(" m ");
        append_num(m_stream, cmd.m_segment.m_end.m_x_coord, m_prec);
        m_stream.push_back(' ');
        append_num(m_stream, cmd.m_segment.m_end.m_y_coord, m_prec);
        m_stream.append(" l S\n");
    }

    void DrawRect(const render::DrawRectCmd &cmd) override {
        const bool DO_FILL = cmd.m_fill.IsVisible();
        const bool DO_STROKE = cmd.m_stroke.IsVisible();
        if (!DO_FILL && !DO_STROKE) {
            return;
        }
        SetAlpha(DO_FILL ? cmd.m_fill.m_color.m_alpha : 255U,
                 DO_STROKE ? cmd.m_stroke.m_color.m_alpha : 255U);
        if (DO_FILL) {
            SetFillColor(cmd.m_fill.m_color);
        }
        if (DO_STROKE) {
            ApplyStroke(cmd.m_stroke);
        }
        append_num(m_stream, cmd.m_rect.m_left, m_prec);
        m_stream.push_back(' ');
        append_num(m_stream, cmd.m_rect.m_top, m_prec);
        m_stream.push_back(' ');
        append_num(m_stream, cmd.m_rect.m_width, m_prec);
        m_stream.push_back(' ');
        append_num(m_stream, cmd.m_rect.m_height, m_prec);
        m_stream.append(" re ");
        EmitPaintOp(DO_FILL, DO_STROKE, false);
    }

    void DrawCircle(const render::DrawCircleCmd &cmd) override {
        const bool DO_FILL = cmd.m_fill.IsVisible();
        const bool DO_STROKE = cmd.m_stroke.IsVisible();
        if (!DO_FILL && !DO_STROKE) {
            return;
        }
        SetAlpha(DO_FILL ? cmd.m_fill.m_color.m_alpha : 255U,
                 DO_STROKE ? cmd.m_stroke.m_color.m_alpha : 255U);
        if (DO_FILL) {
            SetFillColor(cmd.m_fill.m_color);
        }
        if (DO_STROKE) {
            ApplyStroke(cmd.m_stroke);
        }
        append_cubic_arc(m_stream,
                         cmd.m_center.m_x_coord,
                         cmd.m_center.m_y_coord,
                         cmd.m_radius,
                         0.0,
                         TWO_PI,
                         true,
                         m_prec);
        m_stream.append("h ");
        EmitPaintOp(DO_FILL, DO_STROKE, false);
    }

    void DrawPolyline(std::span<const geometry::ScreenPoint> points,
                      const render::StrokeStyle &stroke) override {
        if (points.size() < 2U || !stroke.IsVisible()) {
            return;
        }
        ApplyStroke(stroke);
        SetAlpha(255U, stroke.m_color.m_alpha);
        bool first = true;
        for (const geometry::ScreenPoint &point : points) {
            append_num(m_stream, point.m_x_coord, m_prec);
            m_stream.push_back(' ');
            append_num(m_stream, point.m_y_coord, m_prec);
            m_stream.append(first ? " m\n" : " l\n");
            first = false;
        }
        m_stream.append("S\n");
    }

    void DrawPolygon(std::span<const geometry::ScreenPoint> points,
                     const render::FillStyle &fill,
                     const render::StrokeStyle &stroke) override {
        const bool DO_FILL = fill.IsVisible();
        const bool DO_STROKE = stroke.IsVisible();
        if (points.size() < 3U || (!DO_FILL && !DO_STROKE)) {
            return;
        }
        SetAlpha(DO_FILL ? fill.m_color.m_alpha : 255U, DO_STROKE ? stroke.m_color.m_alpha : 255U);
        if (DO_FILL) {
            SetFillColor(fill.m_color);
        }
        if (DO_STROKE) {
            ApplyStroke(stroke);
        }
        bool first = true;
        for (const geometry::ScreenPoint &point : points) {
            append_num(m_stream, point.m_x_coord, m_prec);
            m_stream.push_back(' ');
            append_num(m_stream, point.m_y_coord, m_prec);
            m_stream.append(first ? " m\n" : " l\n");
            first = false;
        }
        m_stream.append("h ");
        EmitPaintOp(DO_FILL, DO_STROKE, false);
    }

    void DrawArcSector(const render::DrawArcSectorCmd &cmd) override {
        const bool DO_FILL = cmd.m_fill.IsVisible();
        const bool DO_STROKE = cmd.m_stroke.IsVisible();
        if (!DO_FILL && !DO_STROKE) {
            return;
        }
        SetAlpha(DO_FILL ? cmd.m_fill.m_color.m_alpha : 255U,
                 DO_STROKE ? cmd.m_stroke.m_color.m_alpha : 255U);
        if (DO_FILL) {
            SetFillColor(cmd.m_fill.m_color);
        }
        if (DO_STROKE) {
            ApplyStroke(cmd.m_stroke);
        }

        const double CTR_X = cmd.m_center.m_x_coord;
        const double CTR_Y = cmd.m_center.m_y_coord;
        const double SWEEP = std::clamp(cmd.m_sweep_angle_rad, -TWO_PI, TWO_PI);
        const bool IS_FULL = std::abs(SWEEP) >= (TWO_PI - 1e-4);

        if (IS_FULL) {
            append_cubic_arc(m_stream, CTR_X, CTR_Y, cmd.m_outer_radius, 0.0, TWO_PI, true, m_prec);
            m_stream.append("h\n");
            if (cmd.m_inner_radius > 0.0) {
                append_cubic_arc(
                    m_stream, CTR_X, CTR_Y, cmd.m_inner_radius, 0.0, -TWO_PI, true, m_prec);
                m_stream.append("h\n");
            }
            EmitPaintOp(DO_FILL, DO_STROKE, true);
            return;
        }

        append_cubic_arc(
            m_stream, CTR_X, CTR_Y, cmd.m_outer_radius, cmd.m_start_angle_rad, SWEEP, true, m_prec);
        if (cmd.m_inner_radius > 0.0) {
            const double END_ANG = cmd.m_start_angle_rad + SWEEP;
            append_num(m_stream, CTR_X + (cmd.m_inner_radius * std::cos(END_ANG)), m_prec);
            m_stream.push_back(' ');
            append_num(m_stream, CTR_Y + (cmd.m_inner_radius * std::sin(END_ANG)), m_prec);
            m_stream.append(" l\n");
            append_cubic_arc(
                m_stream, CTR_X, CTR_Y, cmd.m_inner_radius, END_ANG, -SWEEP, false, m_prec);
        } else {
            append_num(m_stream, CTR_X, m_prec);
            m_stream.push_back(' ');
            append_num(m_stream, CTR_Y, m_prec);
            m_stream.append(" l\n");
        }
        m_stream.append("h ");
        EmitPaintOp(DO_FILL, DO_STROKE, true);
    }

    void DrawText(const render::DrawTextCmd &cmd, std::string_view label) override {
        if (label.empty() || cmd.m_color.IsTransparent()) {
            return;
        }
        const double FONT_PX = cmd.m_font_size_pt * PT_TO_PX_AT_96;
        double text_w = static_cast<double>(label.size()) * FONT_PX * 0.54;
        double asc_px = FONT_PX * 0.78;
        double desc_px = -FONT_PX * 0.22;

        if (m_options.m_font != nullptr && m_subset != nullptr) {
            const utilities::TtfFontMetrics &met = m_options.m_font->Metrics();
            const double SCALE = FONT_PX / static_cast<double>(met.m_units_per_em);
            text_w = m_options.m_font->MeasureTextWidthPx(label, FONT_PX);
            asc_px = static_cast<double>(met.m_ascender) * SCALE;
            desc_px = static_cast<double>(met.m_descender) * SCALE;
        }

        double off_x = 0.0;
        if (cmd.m_align == render::TextAlign::CENTER) {
            off_x = -0.5 * text_w;
        } else if (cmd.m_align == render::TextAlign::RIGHT) {
            off_x = -text_w;
        }

        double off_y = 0.0;
        if (cmd.m_baseline == render::TextBaseline::TOP) {
            off_y = asc_px;
        } else if (cmd.m_baseline == render::TextBaseline::MIDDLE) {
            off_y = 0.5 * (asc_px + desc_px);
        } else {
            off_y = desc_px;
        }

        m_stream.append("q\n");
        SetAlpha(cmd.m_color.m_alpha, 255U);
        SetFillColor(cmd.m_color);

        // Translate to anchor and apply optional clockwise rotation in screen coords
        m_stream.append("1 0 0 1 ");
        append_num(m_stream, cmd.m_anchor.m_x_coord, m_prec);
        m_stream.push_back(' ');
        append_num(m_stream, cmd.m_anchor.m_y_coord, m_prec);
        m_stream.append(" cm\n");
        if (std::abs(cmd.m_rotation_deg) > 1e-4) {
            const double RAD = cmd.m_rotation_deg * (std::numbers::pi / 180.0);
            const double COS_A = std::cos(RAD);
            const double SIN_A = std::sin(RAD);
            append_num(m_stream, COS_A, 5U);
            m_stream.push_back(' ');
            append_num(m_stream, SIN_A, 5U);
            m_stream.push_back(' ');
            append_num(m_stream, -SIN_A, 5U);
            m_stream.push_back(' ');
            append_num(m_stream, COS_A, 5U);
            m_stream.append(" 0 0 cm\n");
        }

        m_stream.append("BT /F1 ");
        append_num(m_stream, FONT_PX, m_prec);
        m_stream.append(" Tf 1 0 0 -1 ");
        append_num(m_stream, off_x, m_prec);
        m_stream.push_back(' ');
        append_num(m_stream, off_y, m_prec);
        m_stream.append(" Tm ");

        if (m_options.m_font != nullptr && m_subset != nullptr) {
            std::vector<char32_t> codepoints{};
            utilities::decode_utf8_codepoints(label, codepoints);
            m_stream.push_back('<');
            for (const char32_t CODEPOINT : codepoints) {
                const std::uint16_t OLD_GID = m_options.m_font->LookupGlyphId(CODEPOINT);
                const std::uint16_t NEW_GID = m_subset->MapOldToNew(OLD_GID);
                m_stream.append(std::format("{:04X}", static_cast<unsigned>(NEW_GID)));
            }
            m_stream.append("> Tj ET\nQ\n");
        } else {
            append_pdf_literal_string(m_stream, label);
            m_stream.append(" Tj ET\nQ\n");
        }
    }

    [[nodiscard]] const std::string &Stream() const noexcept { return m_stream; }
    [[nodiscard]] const std::map<AlphaKey, std::size_t> &AlphaStates() const noexcept {
        return m_alpha_states;
    }

private:
    void SetFillColor(render::ColorRgba color) {
        append_num(m_stream, static_cast<double>(color.m_red) / 255.0, 4U);
        m_stream.push_back(' ');
        append_num(m_stream, static_cast<double>(color.m_green) / 255.0, 4U);
        m_stream.push_back(' ');
        append_num(m_stream, static_cast<double>(color.m_blue) / 255.0, 4U);
        m_stream.append(" rg\n");
    }

    void ApplyStroke(const render::StrokeStyle &stroke) {
        append_num(m_stream, static_cast<double>(stroke.m_color.m_red) / 255.0, 4U);
        m_stream.push_back(' ');
        append_num(m_stream, static_cast<double>(stroke.m_color.m_green) / 255.0, 4U);
        m_stream.push_back(' ');
        append_num(m_stream, static_cast<double>(stroke.m_color.m_blue) / 255.0, 4U);
        m_stream.append(" RG\n");
        append_num(m_stream, stroke.m_width, m_prec);
        m_stream.append(" w\n");
        if (stroke.m_dash == render::LineDashStyle::DASHED) {
            m_stream.append("[6 4] 0 d\n");
        } else if (stroke.m_dash == render::LineDashStyle::DOTTED) {
            m_stream.append("[2 3] 0 d\n");
        } else {
            m_stream.append("[] 0 d\n");
        }
    }

    void SetAlpha(std::uint8_t fill_alpha, std::uint8_t stroke_alpha) {
        const AlphaKey KEY{
            .m_fill_alpha = fill_alpha,
            .m_stroke_alpha = stroke_alpha,
        };
        auto [iter, inserted] = m_alpha_states.emplace(KEY, m_alpha_states.size());
        m_stream.append(std::format("/GS{} gs\n", iter->second));
    }

    void EmitPaintOp(bool do_fill, bool do_stroke, bool even_odd) {
        if (do_fill && do_stroke) {
            m_stream.append(even_odd ? "B*\n" : "B\n");
        } else if (do_fill) {
            m_stream.append(even_odd ? "f*\n" : "f\n");
        } else {
            m_stream.append("S\n");
        }
    }

    const ExportOptions &m_options;
    PageLayout m_layout;
    const utilities::TtfSubsetResult *m_subset{
        nullptr,
    };
    std::uint8_t m_prec{
        2U,
    };
    double m_vp_width{
        0.0,
    };
    double m_vp_height{
        0.0,
    };
    std::string m_stream;
    std::map<AlphaKey, std::size_t> m_alpha_states;
    bool m_clip_active{
        false,
    };
};

class PdfObjectWriter {
public:
    explicit PdfObjectWriter(std::size_t max_bytes) : m_max_bytes(max_bytes) {
        // Binary header (%PDF-1.7 + high-bit binary comment)
        const std::array<std::uint8_t, 15U> HDR{
            '%',
            'P',
            'D',
            'F',
            '-',
            '1',
            '.',
            '7',
            '\n',
            '%',
            0xE2U,
            0xE3U,
            0xCFU,
            0xD3U,
            '\n',
        };
        m_bytes.insert(m_bytes.end(), HDR.begin(), HDR.end());
    }

    [[nodiscard]] auto ReserveObjectId() -> std::size_t {
        m_offsets.push_back(0U);
        return m_offsets.size();
    }

    [[nodiscard]] bool WriteObject(std::size_t obj_id, std::string_view body) {
        if (obj_id == 0U || obj_id > m_offsets.size()) {
            return false;
        }
        m_offsets.at(obj_id - 1U) = m_bytes.size();
        const std::string PREFIX = std::format("{} 0 obj\n", obj_id);
        constexpr std::string_view SUFFIX = "\nendobj\n";
        return AppendStr(PREFIX) && AppendStr(body) && AppendStr(SUFFIX);
    }

    [[nodiscard]] bool WriteStreamObject(std::size_t obj_id,
                                         std::string_view extra_dict,
                                         std::span<const std::uint8_t> raw_payload,
                                         bool compress,
                                         utilities::DeflateLevel level) {
        std::vector<std::uint8_t> compressed{};
        std::span<const std::uint8_t> payload = raw_payload;
        std::string filter_entry{};
        if (compress) {
            auto zres = utilities::compress_zlib(raw_payload, level, m_max_bytes);
            if (!zres) {
                return false;
            }
            compressed = std::move(*zres);
            payload = compressed;
            filter_entry = " /Filter /FlateDecode";
        }

        m_offsets.at(obj_id - 1U) = m_bytes.size();
        const std::string HDR = std::format("{} 0 obj\n<< /Length {}{}{} >>\nstream\n",
                                            obj_id,
                                            payload.size(),
                                            filter_entry,
                                            extra_dict);
        return AppendStr(HDR) && AppendBytes(payload) && AppendStr("\nendstream\nendobj\n");
    }

    [[nodiscard]] auto Finish(std::size_t catalog_id, std::size_t info_id)
        -> std::expected<std::vector<std::uint8_t>, ExportError> {
        const std::size_t XREF_OFFSET = m_bytes.size();
        if (!AppendStr(std::format("xref\n0 {}\n0000000000 65535 f \n", m_offsets.size() + 1U))) {
            return std::unexpected(ExportError::OUTPUT_LIMIT_EXCEEDED);
        }
        for (const std::size_t OFF : m_offsets) {
            if (!AppendStr(std::format("{:010} 00000 n \n", OFF))) {
                return std::unexpected(ExportError::OUTPUT_LIMIT_EXCEEDED);
            }
        }
        const std::string TRAILER =
            std::format("trailer\n<< /Size {} /Root {} 0 R /Info {} 0 R >>\nstartxref\n{}\n%%EOF\n",
                        m_offsets.size() + 1U,
                        catalog_id,
                        info_id,
                        XREF_OFFSET);
        if (!AppendStr(TRAILER)) {
            return std::unexpected(ExportError::OUTPUT_LIMIT_EXCEEDED);
        }
        return std::move(m_bytes);
    }

private:
    [[nodiscard]] bool AppendStr(std::string_view text) {
        if (text.size() > (m_max_bytes - m_bytes.size())) [[unlikely]] {
            return false;
        }
        for (const char CHR : text) {
            m_bytes.push_back(static_cast<std::uint8_t>(CHR));
        }
        return true;
    }

    [[nodiscard]] bool AppendBytes(std::span<const std::uint8_t> data) {
        if (data.size() > (m_max_bytes - m_bytes.size())) [[unlikely]] {
            return false;
        }
        m_bytes.insert(m_bytes.end(), data.begin(), data.end());
        return true;
    }

    std::size_t m_max_bytes{
        std::size_t{
            64U,
        } * 1024U *
            1024U,
    };
    std::vector<std::uint8_t> m_bytes;
    std::vector<std::size_t> m_offsets;
};

void append_utf16be_hex(std::string &dest, char32_t codepoint) {
    if (codepoint <= 0xFFFFU) {
        dest.append(std::format("{:04X}", static_cast<unsigned>(codepoint)));
        return;
    }
    const std::uint32_t ADJ = static_cast<std::uint32_t>(codepoint) - 0x10000U;
    const auto HIGH = static_cast<std::uint16_t>(0xD800U + (ADJ >> 10U));
    const auto LOW = static_cast<std::uint16_t>(0xDC00U + (ADJ & 0x3FFU));
    dest.append(
        std::format("{:04X}{:04X}", static_cast<unsigned>(HIGH), static_cast<unsigned>(LOW)));
}

[[nodiscard]] auto string_to_bytes(std::string_view text) -> std::vector<std::uint8_t> {
    std::vector<std::uint8_t> out(text.size());
    for (std::size_t idx = 0U; idx < text.size(); ++idx) {
        out.at(idx) = static_cast<std::uint8_t>(text.at(idx));
    }
    return out;
}

void append_pdf_metadata_string(std::string &dest, std::string_view utf8_text) {
    const bool IS_ASCII = std::ranges::all_of(utf8_text, [](char chr) noexcept {
        const auto VAL = static_cast<std::uint8_t>(chr);
        return VAL >= 0x20U && VAL <= 0x7EU;
    });
    if (IS_ASCII) {
        append_pdf_literal_string(dest, utf8_text);
        return;
    }
    std::vector<char32_t> codepoints{};
    utilities::decode_utf8_codepoints(utf8_text, codepoints);
    dest.append("<FEFF");
    for (const char32_t CODEPOINT : codepoints) {
        append_utf16be_hex(dest, CODEPOINT);
    }
    dest.push_back('>');
}

[[nodiscard]] auto build_tounicode_cmap(const utilities::TtfSubsetResult &subset) -> std::string {
    std::map<std::uint16_t, char32_t> gid_to_cp{};
    for (const auto &[CODEPOINT, NEW_GID] : subset.m_unicode_to_new_gid) {
        gid_to_cp.emplace(NEW_GID, CODEPOINT);
    }

    std::string cmap{};
    cmap.append(
        "/CIDInit /ProcSet findresource begin\n"
        "12 dict begin\n"
        "begincmap\n"
        "/CIDSystemInfo << /Registry (Adobe) /Ordering (UCS) /Supplement 0 >> def\n"
        "/CMapName /Adobe-Identity-UCS def\n"
        "/CMapType 2 def\n"
        "1 begincodespacerange\n<0000> <FFFF>\nendcodespacerange\n");

    std::vector<std::pair<std::uint16_t, char32_t>> entries(gid_to_cp.begin(), gid_to_cp.end());
    for (std::size_t base = 0U; base < entries.size(); base += 100U) {
        const std::size_t CHUNK = std::min<std::size_t>(100U, entries.size() - base);
        cmap.append(std::format("{} beginbfchar\n", CHUNK));
        for (std::size_t idx = 0U; idx < CHUNK; ++idx) {
            const auto &[GID, CODEPOINT] = entries.at(base + idx);
            cmap.append(std::format("<{:04X}> <", static_cast<unsigned>(GID)));
            append_utf16be_hex(cmap, CODEPOINT);
            cmap.append(">\n");
        }
        cmap.append("endbfchar\n");
    }

    cmap.append("endcmap\nCMapName currentdict /CMap defineresource pop\nend\nend\n");
    return cmap;
}

[[nodiscard]] auto emit_embedded_ttf_font_objects(PdfObjectWriter &writer,
                                                  const utilities::TtfFont &font,
                                                  const utilities::TtfSubsetResult &subset,
                                                  const ExportOptions &options)
    -> std::expected<std::size_t, ExportError> {
    const std::size_t FONT_FILE_ID = writer.ReserveObjectId();
    const std::size_t DESC_ID = writer.ReserveObjectId();
    const std::size_t CID_ID = writer.ReserveObjectId();
    const std::size_t CMAP_ID = writer.ReserveObjectId();
    const std::size_t TYPE0_ID = writer.ReserveObjectId();

    const std::string EXTRA_L1 = std::format(" /Length1 {}", subset.m_ttf_bytes.size());
    if (!writer.WriteStreamObject(FONT_FILE_ID,
                                  EXTRA_L1,
                                  subset.m_ttf_bytes,
                                  options.m_compress_pdf,
                                  options.m_compression)) [[unlikely]] {
        return std::unexpected(ExportError::COMPRESSION_FAILED);
    }

    const utilities::TtfFontMetrics &met = font.Metrics();
    const double SCALE_1000 = 1000.0 / static_cast<double>(met.m_units_per_em);
    const auto TO_1000 = [SCALE_1000](double val) noexcept {
        return static_cast<int>(std::llround(val * SCALE_1000));
    };

    const std::string SUBSET_NAME = std::format("CHRTPL+{}", font.PostScriptName());
    const std::string DESC_DICT = std::format(
        "<< /Type /FontDescriptor /FontName /{} /Flags 32 "
        "/FontBBox [{} {} {} {}] /ItalicAngle {:.2f} "
        "/Ascent {} /Descent {} /CapHeight {} /StemV 80 /FontFile2 {} 0 R >>",
        SUBSET_NAME,
        TO_1000(met.m_bbox_xmin),
        TO_1000(met.m_bbox_ymin),
        TO_1000(met.m_bbox_xmax),
        TO_1000(met.m_bbox_ymax),
        met.m_italic_angle,
        TO_1000(met.m_ascender),
        TO_1000(met.m_descender),
        TO_1000(met.m_cap_height),
        FONT_FILE_ID);
    if (!writer.WriteObject(DESC_ID, DESC_DICT)) [[unlikely]] {
        return std::unexpected(ExportError::OUTPUT_LIMIT_EXCEEDED);
    }

    std::string widths = "[0 [";
    for (const std::uint16_t OLD_GID : subset.m_new_to_old_gid) {
        const int ADV_1000 = TO_1000(font.GetHorizontalMetric(OLD_GID).m_advance_width);
        widths.append(std::format("{} ", ADV_1000));
    }
    widths.append("]]");

    const std::string CID_DICT = std::format(
        "<< /Type /Font /Subtype /CIDFontType2 /BaseFont /{} "
        "/CIDSystemInfo << /Registry (Adobe) /Ordering (Identity) /Supplement 0 >> "
        "/FontDescriptor {} 0 R /DW 1000 /W {} /CIDToGIDMap /Identity >>",
        SUBSET_NAME,
        DESC_ID,
        widths);
    if (!writer.WriteObject(CID_ID, CID_DICT)) [[unlikely]] {
        return std::unexpected(ExportError::OUTPUT_LIMIT_EXCEEDED);
    }

    const std::string CMAP_STR = build_tounicode_cmap(subset);
    const std::vector<std::uint8_t> CMAP_BYTES = string_to_bytes(CMAP_STR);
    if (!writer.WriteStreamObject(
            CMAP_ID, "", CMAP_BYTES, options.m_compress_pdf, options.m_compression)) [[unlikely]] {
        return std::unexpected(ExportError::COMPRESSION_FAILED);
    }

    const std::string TYPE0_DICT = std::format(
        "<< /Type /Font /Subtype /Type0 /BaseFont /{} /Encoding /Identity-H "
        "/DescendantFonts [{} 0 R] /ToUnicode {} 0 R >>",
        SUBSET_NAME,
        CID_ID,
        CMAP_ID);
    if (!writer.WriteObject(TYPE0_ID, TYPE0_DICT)) [[unlikely]] {
        return std::unexpected(ExportError::OUTPUT_LIMIT_EXCEEDED);
    }
    return TYPE0_ID;
}

void collect_frame_codepoints(const render::FrameList &frame,
                              std::vector<char32_t> &used_codepoints) {
    std::vector<char32_t> scratch{};
    for (const render::DrawCommand &cmd : frame.Commands()) {
        if (const auto *text_cmd = std::get_if<render::DrawTextCmd>(&cmd)) {
            if (const auto TXT =
                    frame.ResolveText(text_cmd->m_text_offset, text_cmd->m_text_length);
                TXT) {
                utilities::decode_utf8_codepoints(*TXT, scratch);
                used_codepoints.insert(used_codepoints.end(), scratch.begin(), scratch.end());
            }
        }
    }
}

[[nodiscard]] auto build_extgstate_dict(const std::map<AlphaKey, std::size_t> &alpha_states)
    -> std::string {
    std::string dict = "<< ";
    for (const auto &[KEY, IDX] : alpha_states) {
        dict.append(std::format("/GS{} << /Type /ExtGState /ca {:.4f} /CA {:.4f} >> ",
                                IDX,
                                static_cast<double>(KEY.m_fill_alpha) / 255.0,
                                static_cast<double>(KEY.m_stroke_alpha) / 255.0));
    }
    dict.append(">>");
    return dict;
}

[[nodiscard]] auto build_info_dict(const ExportOptions &options) -> std::string {
    std::string info = "<< /Producer (ChartPlus) /Creator (ChartPlus)";
    if (!options.m_title.empty()) {
        info.append(" /Title ");
        append_pdf_metadata_string(info, options.m_title);
    }
    if (!options.m_author.empty()) {
        info.append(" /Author ");
        append_pdf_metadata_string(info, options.m_author);
    }
    if (!options.m_description.empty()) {
        info.append(" /Subject ");
        append_pdf_metadata_string(info, options.m_description);
    }
    if (options.m_deterministic) {
        info.append(" /CreationDate (D:20260101000000Z)");
    }
    info.append(" >>");
    return info;
}

[[nodiscard]] auto emit_pdf_page_object(PdfObjectWriter &writer,
                                        const render::FrameList &frame,
                                        const ExportOptions &options,
                                        const utilities::TtfSubsetResult *subset_ptr,
                                        std::size_t pages_id,
                                        std::size_t font_obj_id)
    -> std::expected<std::size_t, ExportError> {
    const auto LAYOUT = resolve_page_layout(frame.GetViewport(), options);
    if (!LAYOUT) [[unlikely]] {
        return std::unexpected(LAYOUT.error());
    }

    PdfPageRenderer page_renderer(options, *LAYOUT, subset_ptr);
    if (const auto REP = frame.ReplayTo(page_renderer); !REP) [[unlikely]] {
        return std::unexpected(ExportError::RENDER_FAILURE);
    }

    const std::size_t CONTENT_ID = writer.ReserveObjectId();
    const std::size_t PAGE_ID = writer.ReserveObjectId();
    const std::vector<std::uint8_t> STREAM_BYTES = string_to_bytes(page_renderer.Stream());
    if (!writer.WriteStreamObject(
            CONTENT_ID, "", STREAM_BYTES, options.m_compress_pdf, options.m_compression))
        [[unlikely]] {
        return std::unexpected(ExportError::COMPRESSION_FAILED);
    }

    const std::string EXT_GS = build_extgstate_dict(page_renderer.AlphaStates());
    const std::string PAGE_DICT = std::format(
        "<< /Type /Page /Parent {} 0 R /MediaBox [0 0 {:.2f} {:.2f}] "
        "/Resources << /Font << /F1 {} 0 R >> /ExtGState {} >> /Contents {} 0 R >>",
        pages_id,
        LAYOUT->m_page_w_pt,
        LAYOUT->m_page_h_pt,
        font_obj_id,
        EXT_GS,
        CONTENT_ID);
    if (!writer.WriteObject(PAGE_ID, PAGE_DICT)) [[unlikely]] {
        return std::unexpected(ExportError::OUTPUT_LIMIT_EXCEEDED);
    }
    return PAGE_ID;
}

}  // namespace

PdfDocumentBuilder::PdfDocumentBuilder(ExportOptions options) : m_options(std::move(options)) {}

auto PdfDocumentBuilder::AddFrame(const render::FrameList &frame)
    -> std::expected<void, ExportError> {
    if (frame.GetViewport().TotalWidth() <= 0.0 || frame.GetViewport().TotalHeight() <= 0.0)
        [[unlikely]] {
        return std::unexpected(ExportError::INVALID_VIEWPORT);
    }
    m_frames.push_back(frame);
    return {};
}

auto PdfDocumentBuilder::Finalize() const -> std::expected<std::vector<std::uint8_t>, ExportError> {
    if (m_frames.empty()) [[unlikely]] {
        return std::unexpected(ExportError::EMPTY_DOCUMENT);
    }

    std::optional<utilities::TtfSubsetResult> font_subset{};
    if (m_options.m_font != nullptr) {
        std::vector<char32_t> all_cps{};
        for (const render::FrameList &frame : m_frames) {
            collect_frame_codepoints(frame, all_cps);
        }
        auto sub_res = utilities::subset_ttf_font(*m_options.m_font, all_cps);
        if (!sub_res) [[unlikely]] {
            return std::unexpected(ExportError::FONT_ERROR);
        }
        font_subset = std::move(*sub_res);
    }

    PdfObjectWriter writer(m_options.m_max_output_bytes);
    const std::size_t CATALOG_ID = writer.ReserveObjectId();
    const std::size_t PAGES_ID = writer.ReserveObjectId();
    const std::size_t INFO_ID = writer.ReserveObjectId();

    std::size_t font_obj_id = 0U;
    if (m_options.m_font != nullptr && font_subset.has_value()) {
        auto font_res =
            emit_embedded_ttf_font_objects(writer, *m_options.m_font, *font_subset, m_options);
        if (!font_res) [[unlikely]] {
            return std::unexpected(font_res.error());
        }
        font_obj_id = *font_res;
    } else {
        font_obj_id = writer.ReserveObjectId();
        if (!writer.WriteObject(font_obj_id,
                                "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding "
                                "/WinAnsiEncoding >>")) [[unlikely]] {
            return std::unexpected(ExportError::OUTPUT_LIMIT_EXCEEDED);
        }
    }

    std::vector<std::size_t> page_ids{};
    page_ids.reserve(m_frames.size());
    const utilities::TtfSubsetResult *subset_ptr = font_subset ? &(*font_subset) : nullptr;
    for (const render::FrameList &frame : m_frames) {
        const auto PAGE_RES =
            emit_pdf_page_object(writer, frame, m_options, subset_ptr, PAGES_ID, font_obj_id);
        if (!PAGE_RES) [[unlikely]] {
            return std::unexpected(PAGE_RES.error());
        }
        page_ids.push_back(*PAGE_RES);
    }

    std::string kids = "[";
    for (const std::size_t PID : page_ids) {
        kids.append(std::format("{} 0 R ", PID));
    }
    kids.push_back(']');

    if (!writer.WriteObject(
            PAGES_ID,
            std::format("<< /Type /Pages /Kids {} /Count {} >>", kids, page_ids.size())) ||
        !writer.WriteObject(CATALOG_ID,
                            std::format("<< /Type /Catalog /Pages {} 0 R >>", PAGES_ID)) ||
        !writer.WriteObject(INFO_ID, build_info_dict(m_options))) [[unlikely]] {
        return std::unexpected(ExportError::OUTPUT_LIMIT_EXCEEDED);
    }

    return writer.Finish(CATALOG_ID, INFO_ID);
}

auto ExportToPdf(const render::FrameList &frame, const ExportOptions &options)
    -> std::expected<std::vector<std::uint8_t>, ExportError> {
    PdfDocumentBuilder doc(options);
    if (const auto ADD_RES = doc.AddFrame(frame); !ADD_RES) [[unlikely]] {
        return std::unexpected(ADD_RES.error());
    }
    return doc.Finalize();
}

}  // namespace chartplus::exporter
