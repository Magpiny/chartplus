// /////////////////////////////////////////////////////////////////////////////
// Name:        src/export/svg_exporter.cpp
// Purpose:     Hardened SVG 1.1/2.0 renderer with native/embedded/outlined text
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/export/svg_exporter.hpp"

#include "chartplus/utilities/ttf_subset.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <numbers>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace chartplus::exporter {

namespace {

inline constexpr double TWO_PI = 2.0 * std::numbers::pi;
inline constexpr double FULL_CIRCLE_EPS = 1e-4;
inline constexpr double PT_TO_PX_AT_96 = 96.0 / 72.0;

void append_xml_escaped(std::string &dest, std::string_view text) {
    for (const char CHR : text) {
        const auto BYTE_VAL = static_cast<std::uint8_t>(CHR);
        if (BYTE_VAL < 0x20U && CHR != '\t' && CHR != '\n' && CHR != '\r') {
            continue;
        }
        switch (CHR) {
            case '&':
                dest.append("&amp;");
                break;
            case '<':
                dest.append("&lt;");
                break;
            case '>':
                dest.append("&gt;");
                break;
            case '"':
                dest.append("&quot;");
                break;
            case '\'':
                dest.append("&#39;");
                break;
            default:
                dest.push_back(CHR);
                break;
        }
    }
}

void append_hex_color(std::string &dest, render::ColorRgba color) {
    std::array<char, 8U> buf{};
    const auto RES = std::format_to_n(
        buf.data(), buf.size(), "#{:02x}{:02x}{:02x}", color.m_red, color.m_green, color.m_blue);
    dest.append(buf.data(), static_cast<std::size_t>(std::distance(buf.data(), RES.out)));
}

void append_fixed(std::string &dest, double value, std::uint8_t precision) {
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

void append_base64(std::string &dest, std::span<const std::uint8_t> bytes) {
    static constexpr std::string_view ALPHABET =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    dest.reserve(dest.size() + (((bytes.size() + 2U) / 3U) * 4U));
    std::size_t idx = 0U;
    while (idx + 2U < bytes.size()) {
        const std::uint32_t TRIPLE =
            (static_cast<std::uint32_t>(bytes.subspan(idx, 1U).front()) << 16U) |
            (static_cast<std::uint32_t>(bytes.subspan(idx + 1U, 1U).front()) << 8U) |
            static_cast<std::uint32_t>(bytes.subspan(idx + 2U, 1U).front());
        dest.push_back(ALPHABET.at((TRIPLE >> 18U) & 0x3FU));
        dest.push_back(ALPHABET.at((TRIPLE >> 12U) & 0x3FU));
        dest.push_back(ALPHABET.at((TRIPLE >> 6U) & 0x3FU));
        dest.push_back(ALPHABET.at(TRIPLE & 0x3FU));
        idx += 3U;
    }
    const std::size_t REM = bytes.size() - idx;
    if (REM == 1U) {
        const std::uint32_t VAL = static_cast<std::uint32_t>(bytes.subspan(idx, 1U).front()) << 16U;
        dest.push_back(ALPHABET.at((VAL >> 18U) & 0x3FU));
        dest.push_back(ALPHABET.at((VAL >> 12U) & 0x3FU));
        dest.append("==");
    } else if (REM == 2U) {
        const std::uint32_t VAL =
            (static_cast<std::uint32_t>(bytes.subspan(idx, 1U).front()) << 16U) |
            (static_cast<std::uint32_t>(bytes.subspan(idx + 1U, 1U).front()) << 8U);
        dest.push_back(ALPHABET.at((VAL >> 18U) & 0x3FU));
        dest.push_back(ALPHABET.at((VAL >> 12U) & 0x3FU));
        dest.push_back(ALPHABET.at((VAL >> 6U) & 0x3FU));
        dest.push_back('=');
    }
}

void append_contour_svg_path(std::string &dest,
                             const utilities::TtfContour &contour,
                             double origin_x,
                             double baseline_y,
                             double scale,
                             std::uint8_t precision) {
    const std::vector<utilities::TtfOutlinePoint> &pts = contour.m_points;
    if (pts.size() < 2U) {
        return;
    }

    auto map_x = [origin_x, scale](double f_x) noexcept { return origin_x + (f_x * scale); };
    auto map_y = [baseline_y, scale](double f_y) noexcept { return baseline_y - (f_y * scale); };

    const utilities::TtfOutlinePoint &first = pts.front();
    const utilities::TtfOutlinePoint &last = pts.back();

    double start_x = 0.0;
    double start_y = 0.0;
    std::size_t start_idx = 0U;
    if (first.m_on_curve) {
        start_x = first.m_x;
        start_y = first.m_y;
        start_idx = 1U;
    } else if (last.m_on_curve) {
        start_x = last.m_x;
        start_y = last.m_y;
        start_idx = 0U;
    } else {
        start_x = 0.5 * (first.m_x + last.m_x);
        start_y = 0.5 * (first.m_y + last.m_y);
        start_idx = 0U;
    }

    dest.push_back('M');
    append_fixed(dest, map_x(start_x), precision);
    dest.push_back(' ');
    append_fixed(dest, map_y(start_y), precision);

    const std::size_t COUNT = pts.size();
    std::size_t step = 0U;
    while (step < COUNT) {
        const utilities::TtfOutlinePoint &cur = pts.at((start_idx + step) % COUNT);
        if (cur.m_on_curve) {
            dest.append(" L");
            append_fixed(dest, map_x(cur.m_x), precision);
            dest.push_back(' ');
            append_fixed(dest, map_y(cur.m_y), precision);
            ++step;
        } else {
            const utilities::TtfOutlinePoint &nxt = pts.at((start_idx + step + 1U) % COUNT);
            double end_x = nxt.m_x;
            double end_y = nxt.m_y;
            if (!nxt.m_on_curve) {
                end_x = 0.5 * (cur.m_x + nxt.m_x);
                end_y = 0.5 * (cur.m_y + nxt.m_y);
                ++step;
            } else {
                step += 2U;
            }
            dest.append(" Q");
            append_fixed(dest, map_x(cur.m_x), precision);
            dest.push_back(' ');
            append_fixed(dest, map_y(cur.m_y), precision);
            dest.push_back(' ');
            append_fixed(dest, map_x(end_x), precision);
            dest.push_back(' ');
            append_fixed(dest, map_y(end_y), precision);
        }
    }
    dest.append(" Z ");
}

[[nodiscard]] auto compute_svg_arc_path(const render::DrawArcSectorCmd &cmd, std::uint8_t precision)
    -> std::string {
    std::string path{};
    path.reserve(160U);
    const double CTR_X = cmd.m_center.m_x_coord;
    const double CTR_Y = cmd.m_center.m_y_coord;
    const double R_OUT = cmd.m_outer_radius;
    const double R_IN = cmd.m_inner_radius;
    const double START = cmd.m_start_angle_rad;
    const double SWEEP = std::clamp(cmd.m_sweep_angle_rad, -TWO_PI, TWO_PI);
    const bool IS_FULL = std::abs(SWEEP) >= (TWO_PI - FULL_CIRCLE_EPS);
    const int SWEEP_FLAG = (SWEEP >= 0.0) ? 1 : 0;

    auto append_arc = [&](double radius, double end_x, double end_y, int large_arc, int sflag) {
        path.append(" A");
        append_fixed(path, radius, precision);
        path.push_back(' ');
        append_fixed(path, radius, precision);
        path.append(" 0 ");
        path.push_back(large_arc != 0 ? '1' : '0');
        path.push_back(' ');
        path.push_back(sflag != 0 ? '1' : '0');
        path.push_back(' ');
        append_fixed(path, end_x, precision);
        path.push_back(' ');
        append_fixed(path, end_y, precision);
    };

    if (IS_FULL) {
        const double OX0 = CTR_X + R_OUT;
        const double OX1 = CTR_X - R_OUT;
        path.push_back('M');
        append_fixed(path, OX0, precision);
        path.push_back(' ');
        append_fixed(path, CTR_Y, precision);
        append_arc(R_OUT, OX1, CTR_Y, 1, 1);
        append_arc(R_OUT, OX0, CTR_Y, 1, 1);
        path.append(" Z");
        if (R_IN > 0.0) {
            const double IX0 = CTR_X + R_IN;
            const double IX1 = CTR_X - R_IN;
            path.append(" M");
            append_fixed(path, IX0, precision);
            path.push_back(' ');
            append_fixed(path, CTR_Y, precision);
            append_arc(R_IN, IX1, CTR_Y, 1, 0);
            append_arc(R_IN, IX0, CTR_Y, 1, 0);
            path.append(" Z");
        }
        return path;
    }

    const double END_ANG = START + SWEEP;
    const int LARGE_ARC = (std::abs(SWEEP) > std::numbers::pi) ? 1 : 0;
    const double OX0 = CTR_X + (R_OUT * std::cos(START));
    const double OY0 = CTR_Y + (R_OUT * std::sin(START));
    const double OX1 = CTR_X + (R_OUT * std::cos(END_ANG));
    const double OY1 = CTR_Y + (R_OUT * std::sin(END_ANG));

    path.push_back('M');
    append_fixed(path, OX0, precision);
    path.push_back(' ');
    append_fixed(path, OY0, precision);
    append_arc(R_OUT, OX1, OY1, LARGE_ARC, SWEEP_FLAG);

    if (R_IN > 0.0) {
        const double IX1 = CTR_X + (R_IN * std::cos(END_ANG));
        const double IY1 = CTR_Y + (R_IN * std::sin(END_ANG));
        const double IX0 = CTR_X + (R_IN * std::cos(START));
        const double IY0 = CTR_Y + (R_IN * std::sin(START));
        path.append(" L");
        append_fixed(path, IX1, precision);
        path.push_back(' ');
        append_fixed(path, IY1, precision);
        append_arc(R_IN, IX0, IY0, LARGE_ARC, 1 - SWEEP_FLAG);
    } else {
        path.append(" L");
        append_fixed(path, CTR_X, precision);
        path.push_back(' ');
        append_fixed(path, CTR_Y, precision);
    }
    path.append(" Z");
    return path;
}

}  // namespace

SvgRenderer::SvgRenderer(ExportOptions options) : m_options(std::move(options)) {
    m_options.m_float_precision = std::min<std::uint8_t>(m_options.m_float_precision, 6U);
}

void SvgRenderer::CheckBudget() noexcept {
    if ((m_defs.size() + m_body.size()) > m_options.m_max_output_bytes) {
        m_budget_exceeded = true;
    }
}

void SvgRenderer::AppendNumber(std::string &dest, double val) const {
    append_fixed(dest, val, m_options.m_float_precision);
}

void SvgRenderer::AppendFillAttrs(std::string &dest, const render::FillStyle &fill) {
    if (!fill.IsVisible()) {
        dest.append(" fill=\"none\"");
        return;
    }
    dest.append(" fill=\"");
    append_hex_color(dest, fill.m_color);
    dest.push_back('"');
    if (fill.m_color.m_alpha < 255U) {
        dest.append(" fill-opacity=\"");
        append_fixed(dest, static_cast<double>(fill.m_color.m_alpha) / 255.0, 3U);
        dest.push_back('"');
    }
}

void SvgRenderer::AppendStrokeAttrs(std::string &dest, const render::StrokeStyle &stroke) const {
    if (!stroke.IsVisible()) {
        dest.append(" stroke=\"none\"");
        return;
    }
    dest.append(" stroke=\"");
    append_hex_color(dest, stroke.m_color);
    dest.append("\" stroke-width=\"");
    AppendNumber(dest, stroke.m_width);
    dest.append(R"(" stroke-linecap="round" stroke-linejoin="round")");
    if (stroke.m_color.m_alpha < 255U) {
        dest.append(" stroke-opacity=\"");
        append_fixed(dest, static_cast<double>(stroke.m_color.m_alpha) / 255.0, 3U);
        dest.push_back('"');
    }
    if (stroke.m_dash == render::LineDashStyle::DASHED) {
        dest.append(" stroke-dasharray=\"6,4\"");
    } else if (stroke.m_dash == render::LineDashStyle::DOTTED) {
        dest.append(" stroke-dasharray=\"2,3\"");
    }
}

auto SvgRenderer::BeginFrame(const geometry::Viewport &viewport)
    -> std::expected<void, render::RenderError> {
    if (viewport.TotalWidth() <= 0.0 || viewport.TotalHeight() <= 0.0) [[unlikely]] {
        return std::unexpected(render::RenderError::INVALID_VIEWPORT);
    }
    m_vp_width = viewport.TotalWidth();
    m_vp_height = viewport.TotalHeight();
    m_defs.clear();
    m_body.clear();
    m_final_svg.clear();
    m_used_codepoints.clear();
    m_body.reserve(16384U);
    m_clip_counter = 0U;
    m_clip_open = false;
    m_active = true;
    m_finalized = false;
    m_budget_exceeded = false;
    m_has_export_error = false;
    return {};
}

auto SvgRenderer::EndFrame() -> std::expected<void, render::RenderError> {
    if (!m_active) [[unlikely]] {
        return std::unexpected(render::RenderError::RENDERER_NOT_READY);
    }
    if (m_clip_open) {
        m_body.append("</g>\n");
        m_clip_open = false;
    }
    m_active = false;

    if (m_budget_exceeded) [[unlikely]] {
        m_export_error = ExportError::OUTPUT_LIMIT_EXCEEDED;
        m_has_export_error = true;
        return std::unexpected(render::RenderError::BACKEND_DRAW_FAILURE);
    }

    std::string font_style{};
    if (m_options.m_svg_text_mode == SvgTextMode::EMBED_SUBSET_FONT &&
        m_options.m_font != nullptr && !m_used_codepoints.empty()) {
        auto subset_res = utilities::subset_ttf_font(*m_options.m_font, m_used_codepoints);
        if (!subset_res) [[unlikely]] {
            m_export_error = ExportError::FONT_ERROR;
            m_has_export_error = true;
            return std::unexpected(render::RenderError::BACKEND_DRAW_FAILURE);
        }
        font_style.append(
            "<style>@font-face{font-family:'ChartPlusEmbedded';src:url(data:font/ttf;base64,");
        append_base64(font_style, subset_res->m_ttf_bytes);
        font_style.append(") format('truetype');}</style>\n");
    }

    m_final_svg.reserve(m_defs.size() + m_body.size() + font_style.size() + 512U);
    m_final_svg.append("<svg xmlns=\"http://www.w3.org/2000/svg\"");
    if (!m_options.m_svg_responsive) {
        m_final_svg.append(" width=\"");
        AppendNumber(m_final_svg, m_vp_width);
        m_final_svg.append("\" height=\"");
        AppendNumber(m_final_svg, m_vp_height);
        m_final_svg.push_back('"');
    }
    m_final_svg.append(" viewBox=\"0 0 ");
    AppendNumber(m_final_svg, m_vp_width);
    m_final_svg.push_back(' ');
    AppendNumber(m_final_svg, m_vp_height);
    m_final_svg.append(R"(" role="img")");
    if (!m_options.m_title.empty()) {
        m_final_svg.append(" aria-label=\"");
        append_xml_escaped(m_final_svg, m_options.m_title);
        m_final_svg.push_back('"');
    }
    m_final_svg.append(">\n");

    if (!m_options.m_title.empty()) {
        m_final_svg.append("<title>");
        append_xml_escaped(m_final_svg, m_options.m_title);
        m_final_svg.append("</title>\n");
    }
    if (!m_options.m_description.empty()) {
        m_final_svg.append("<desc>");
        append_xml_escaped(m_final_svg, m_options.m_description);
        m_final_svg.append("</desc>\n");
    }
    if (!m_defs.empty() || !font_style.empty()) {
        m_final_svg.append("<defs>\n");
        m_final_svg.append(font_style);
        m_final_svg.append(m_defs);
        m_final_svg.append("</defs>\n");
    }
    m_final_svg.append(m_body);
    m_final_svg.append("</svg>\n");

    if (m_final_svg.size() > m_options.m_max_output_bytes) [[unlikely]] {
        m_final_svg.clear();
        m_export_error = ExportError::OUTPUT_LIMIT_EXCEEDED;
        m_has_export_error = true;
        return std::unexpected(render::RenderError::BACKEND_DRAW_FAILURE);
    }

    m_finalized = true;
    return {};
}

void SvgRenderer::Clear(const render::ClearCmd &cmd) {
    if (!m_active || m_budget_exceeded || m_options.m_transparent_background ||
        cmd.m_color.IsTransparent()) {
        return;
    }
    m_body.append(R"(<rect x="0" y="0" width=")");
    AppendNumber(m_body, m_vp_width);
    m_body.append("\" height=\"");
    AppendNumber(m_body, m_vp_height);
    m_body.push_back('"');
    AppendFillAttrs(m_body,
                    render::FillStyle{
                        .m_color = cmd.m_color,
                        .m_mode = render::FillMode::SOLID,
                    });
    m_body.append(" stroke=\"none\"/>\n");
    CheckBudget();
}

void SvgRenderer::SetClip(const render::SetClipCmd &cmd) {
    if (!m_active || m_budget_exceeded) {
        return;
    }
    if (m_clip_open) {
        m_body.append("</g>\n");
        m_clip_open = false;
    }
    ++m_clip_counter;
    const std::string CLIP_ID = std::format("cp{}", m_clip_counter);
    m_defs.append("<clipPath id=\"");
    m_defs.append(CLIP_ID);
    m_defs.append("\"><rect x=\"");
    AppendNumber(m_defs, cmd.m_clip_rect.m_left);
    m_defs.append("\" y=\"");
    AppendNumber(m_defs, cmd.m_clip_rect.m_top);
    m_defs.append("\" width=\"");
    AppendNumber(m_defs, cmd.m_clip_rect.m_width);
    m_defs.append("\" height=\"");
    AppendNumber(m_defs, cmd.m_clip_rect.m_height);
    m_defs.append("\"/></clipPath>\n");

    m_body.append("<g clip-path=\"url(#");
    m_body.append(CLIP_ID);
    m_body.append(")\">\n");
    m_clip_open = true;
    CheckBudget();
}

void SvgRenderer::ResetClip() {
    if (!m_active || !m_clip_open) {
        return;
    }
    m_body.append("</g>\n");
    m_clip_open = false;
}

void SvgRenderer::DrawLine(const render::DrawLineCmd &cmd) {
    if (!m_active || m_budget_exceeded || !cmd.m_stroke.IsVisible()) {
        return;
    }
    m_body.append("<line x1=\"");
    AppendNumber(m_body, cmd.m_segment.m_start.m_x_coord);
    m_body.append("\" y1=\"");
    AppendNumber(m_body, cmd.m_segment.m_start.m_y_coord);
    m_body.append("\" x2=\"");
    AppendNumber(m_body, cmd.m_segment.m_end.m_x_coord);
    m_body.append("\" y2=\"");
    AppendNumber(m_body, cmd.m_segment.m_end.m_y_coord);
    m_body.push_back('"');
    AppendStrokeAttrs(m_body, cmd.m_stroke);
    m_body.append("/>\n");
    CheckBudget();
}

void SvgRenderer::DrawRect(const render::DrawRectCmd &cmd) {
    if (!m_active || m_budget_exceeded || (!cmd.m_fill.IsVisible() && !cmd.m_stroke.IsVisible())) {
        return;
    }
    m_body.append("<rect x=\"");
    AppendNumber(m_body, cmd.m_rect.m_left);
    m_body.append("\" y=\"");
    AppendNumber(m_body, cmd.m_rect.m_top);
    m_body.append("\" width=\"");
    AppendNumber(m_body, cmd.m_rect.m_width);
    m_body.append("\" height=\"");
    AppendNumber(m_body, cmd.m_rect.m_height);
    m_body.push_back('"');
    AppendFillAttrs(m_body, cmd.m_fill);
    AppendStrokeAttrs(m_body, cmd.m_stroke);
    m_body.append("/>\n");
    CheckBudget();
}

void SvgRenderer::DrawCircle(const render::DrawCircleCmd &cmd) {
    if (!m_active || m_budget_exceeded || (!cmd.m_fill.IsVisible() && !cmd.m_stroke.IsVisible())) {
        return;
    }
    m_body.append("<circle cx=\"");
    AppendNumber(m_body, cmd.m_center.m_x_coord);
    m_body.append("\" cy=\"");
    AppendNumber(m_body, cmd.m_center.m_y_coord);
    m_body.append("\" r=\"");
    AppendNumber(m_body, cmd.m_radius);
    m_body.push_back('"');
    AppendFillAttrs(m_body, cmd.m_fill);
    AppendStrokeAttrs(m_body, cmd.m_stroke);
    m_body.append("/>\n");
    CheckBudget();
}

void SvgRenderer::DrawPolyline(std::span<const geometry::ScreenPoint> points,
                               const render::StrokeStyle &stroke) {
    if (!m_active || m_budget_exceeded || points.size() < 2U || !stroke.IsVisible()) {
        return;
    }
    m_body.append(R"(<polyline fill="none" points=")");
    bool first = true;
    for (const geometry::ScreenPoint &point : points) {
        if (!first) {
            m_body.push_back(' ');
        }
        first = false;
        AppendNumber(m_body, point.m_x_coord);
        m_body.push_back(',');
        AppendNumber(m_body, point.m_y_coord);
    }
    m_body.push_back('"');
    AppendStrokeAttrs(m_body, stroke);
    m_body.append("/>\n");
    CheckBudget();
}

void SvgRenderer::DrawPolygon(std::span<const geometry::ScreenPoint> points,
                              const render::FillStyle &fill,
                              const render::StrokeStyle &stroke) {
    if (!m_active || m_budget_exceeded || points.size() < 3U ||
        (!fill.IsVisible() && !stroke.IsVisible())) {
        return;
    }
    m_body.append("<polygon points=\"");
    bool first = true;
    for (const geometry::ScreenPoint &point : points) {
        if (!first) {
            m_body.push_back(' ');
        }
        first = false;
        AppendNumber(m_body, point.m_x_coord);
        m_body.push_back(',');
        AppendNumber(m_body, point.m_y_coord);
    }
    m_body.push_back('"');
    AppendFillAttrs(m_body, fill);
    AppendStrokeAttrs(m_body, stroke);
    m_body.append("/>\n");
    CheckBudget();
}

void SvgRenderer::DrawArcSector(const render::DrawArcSectorCmd &cmd) {
    if (!m_active || m_budget_exceeded || (!cmd.m_fill.IsVisible() && !cmd.m_stroke.IsVisible())) {
        return;
    }
    m_body.append("<path d=\"");
    m_body.append(compute_svg_arc_path(cmd, m_options.m_float_precision));
    m_body.append(R"(" fill-rule="evenodd")");
    AppendFillAttrs(m_body, cmd.m_fill);
    AppendStrokeAttrs(m_body, cmd.m_stroke);
    m_body.append("/>\n");
    CheckBudget();
}

void SvgRenderer::DrawTextAsPaths(const render::DrawTextCmd &cmd, std::string_view label) {
    const utilities::TtfFont &font = *m_options.m_font;
    const double FONT_PX = cmd.m_font_size_pt * PT_TO_PX_AT_96;
    const double SCALE = FONT_PX / static_cast<double>(font.Metrics().m_units_per_em);
    const double WIDTH_PX = font.MeasureTextWidthPx(label, FONT_PX);

    double offset_x = 0.0;
    if (cmd.m_align == render::TextAlign::CENTER) {
        offset_x = -0.5 * WIDTH_PX;
    } else if (cmd.m_align == render::TextAlign::RIGHT) {
        offset_x = -WIDTH_PX;
    }

    const double ASC_PX = static_cast<double>(font.Metrics().m_ascender) * SCALE;
    const double DESC_PX = static_cast<double>(font.Metrics().m_descender) * SCALE;
    double offset_y = 0.0;
    if (cmd.m_baseline == render::TextBaseline::TOP) {
        offset_y = ASC_PX;
    } else if (cmd.m_baseline == render::TextBaseline::MIDDLE) {
        offset_y = 0.5 * (ASC_PX + DESC_PX);
    } else {
        offset_y = DESC_PX;
    }

    std::vector<char32_t> codepoints{};
    utilities::decode_utf8_codepoints(label, codepoints);
    std::string path_data{};
    path_data.reserve(label.size() * 64U);

    double pen_x = cmd.m_anchor.m_x_coord + offset_x;
    const double BASE_Y = cmd.m_anchor.m_y_coord + offset_y;
    std::uint16_t prev_gid = 0U;
    bool has_prev = false;

    for (const char32_t CODEPOINT : codepoints) {
        const std::uint16_t GID = font.LookupGlyphId(CODEPOINT);
        if (has_prev) {
            pen_x += static_cast<double>(font.GetKerning(prev_gid, GID)) * SCALE;
        }
        if (const auto OUTLINE = font.ExtractGlyphOutline(GID); OUTLINE) {
            for (const utilities::TtfContour &contour : OUTLINE->m_contours) {
                append_contour_svg_path(
                    path_data, contour, pen_x, BASE_Y, SCALE, m_options.m_float_precision);
            }
        }
        pen_x += static_cast<double>(font.GetHorizontalMetric(GID).m_advance_width) * SCALE;
        prev_gid = GID;
        has_prev = true;
    }

    if (path_data.empty()) {
        return;
    }
    m_body.append("<path d=\"");
    m_body.append(path_data);
    m_body.push_back('"');
    if (std::abs(cmd.m_rotation_deg) > 1e-4) {
        m_body.append(" transform=\"rotate(");
        AppendNumber(m_body, cmd.m_rotation_deg);
        m_body.push_back(' ');
        AppendNumber(m_body, cmd.m_anchor.m_x_coord);
        m_body.push_back(' ');
        AppendNumber(m_body, cmd.m_anchor.m_y_coord);
        m_body.append(")\"");
    }
    AppendFillAttrs(m_body,
                    render::FillStyle{
                        .m_color = cmd.m_color,
                        .m_mode = render::FillMode::SOLID,
                    });
    m_body.append(" stroke=\"none\"/>\n");
    CheckBudget();
}

void SvgRenderer::DrawText(const render::DrawTextCmd &cmd, std::string_view label) {
    if (!m_active || m_budget_exceeded || label.empty() || cmd.m_color.IsTransparent()) {
        return;
    }

    if (m_options.m_svg_text_mode == SvgTextMode::OUTLINE_PATHS && m_options.m_font != nullptr) {
        DrawTextAsPaths(cmd, label);
        return;
    }

    if (m_options.m_svg_text_mode == SvgTextMode::EMBED_SUBSET_FONT &&
        m_options.m_font != nullptr) {
        std::vector<char32_t> cps{};
        utilities::decode_utf8_codepoints(label, cps);
        m_used_codepoints.insert(m_used_codepoints.end(), cps.begin(), cps.end());
    }

    std::string_view anchor = "start";
    if (cmd.m_align == render::TextAlign::CENTER) {
        anchor = "middle";
    } else if (cmd.m_align == render::TextAlign::RIGHT) {
        anchor = "end";
    }

    std::string_view baseline = "central";
    if (cmd.m_baseline == render::TextBaseline::TOP) {
        baseline = "text-before-edge";
    } else if (cmd.m_baseline == render::TextBaseline::BOTTOM) {
        baseline = "text-after-edge";
    }

    m_body.append("<text x=\"");
    AppendNumber(m_body, cmd.m_anchor.m_x_coord);
    m_body.append("\" y=\"");
    AppendNumber(m_body, cmd.m_anchor.m_y_coord);
    m_body.append("\" font-family=\"");
    if (m_options.m_svg_text_mode == SvgTextMode::EMBED_SUBSET_FONT &&
        m_options.m_font != nullptr) {
        m_body.append("ChartPlusEmbedded, ");
    }
    append_xml_escaped(m_body, m_options.m_font_family);
    m_body.append("\" font-size=\"");
    AppendNumber(m_body, cmd.m_font_size_pt * PT_TO_PX_AT_96);
    m_body.append("\" text-anchor=\"");
    m_body.append(anchor);
    m_body.append("\" dominant-baseline=\"");
    m_body.append(baseline);
    m_body.push_back('"');
    if (std::abs(cmd.m_rotation_deg) > 1e-4) {
        m_body.append(" transform=\"rotate(");
        AppendNumber(m_body, cmd.m_rotation_deg);
        m_body.push_back(' ');
        AppendNumber(m_body, cmd.m_anchor.m_x_coord);
        m_body.push_back(' ');
        AppendNumber(m_body, cmd.m_anchor.m_y_coord);
        m_body.append(")\"");
    }
    AppendFillAttrs(m_body,
                    render::FillStyle{
                        .m_color = cmd.m_color,
                        .m_mode = render::FillMode::SOLID,
                    });
    m_body.push_back('>');
    append_xml_escaped(m_body, label);
    m_body.append("</text>\n");
    CheckBudget();
}

auto SvgRenderer::TakeSvg() -> std::expected<std::string, ExportError> {
    if (m_has_export_error) [[unlikely]] {
        return std::unexpected(m_export_error);
    }
    if (!m_finalized) [[unlikely]] {
        return std::unexpected(ExportError::RENDER_FAILURE);
    }
    return std::move(m_final_svg);
}

auto ExportToSvg(const render::FrameList &frame, const ExportOptions &options)
    -> std::expected<std::string, ExportError> {
    if (frame.GetViewport().TotalWidth() <= 0.0 || frame.GetViewport().TotalHeight() <= 0.0)
        [[unlikely]] {
        return std::unexpected(ExportError::INVALID_VIEWPORT);
    }
    SvgRenderer renderer(options);
    if (const auto RES = frame.ReplayTo(renderer); !RES) [[unlikely]] {
        if (auto err_check = renderer.TakeSvg(); !err_check) {
            return std::unexpected(err_check.error());
        }
        return std::unexpected(ExportError::RENDER_FAILURE);
    }
    return renderer.TakeSvg();
}

}  // namespace chartplus::exporter
