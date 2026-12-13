// /////////////////////////////////////////////////////////////////////////////
// Name:        src/export/raster_renderer.cpp
// Purpose:     Analytic AA RGBA8 software rasterizer & TrueType glyph renderer
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/export/png_exporter.hpp"
#include "chartplus/utilities/sanitize.hpp"
#include "chartplus/utilities/ttf_font.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <numbers>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace chartplus::exporter {

namespace {

inline constexpr double TWO_PI = 2.0 * std::numbers::pi;
inline constexpr double PT_TO_PX_AT_96 = 96.0 / 72.0;
inline constexpr int SUBPIXEL_ROWS = 8;
inline constexpr double INV_SUBPIXEL_ROWS = 1.0 / static_cast<double>(SUBPIXEL_ROWS);
inline constexpr std::size_t MAX_GLYPH_CACHE_BYTES = 262'144U;
inline constexpr std::size_t MAX_BEZIER_DEPTH = 6U;

struct Point2 {
    double m_x{
        0.0,
    };
    double m_y{
        0.0,
    };
};

struct GlyphTransform {
    double m_scale{
        1.0,
    };
    double m_cos{
        1.0,
    };
    double m_sin{
        0.0,
    };
    double m_origin_x{
        0.0,
    };
    double m_origin_y{
        0.0,
    };
    double m_anchor_x{
        0.0,
    };
    double m_anchor_y{
        0.0,
    };

    [[nodiscard]] auto Map(double font_x, double font_y) const noexcept -> Point2 {
        const double LOC_X = m_origin_x + (font_x * m_scale);
        const double LOC_Y = m_origin_y - (font_y * m_scale);
        return Point2{
            .m_x = m_anchor_x + (LOC_X * m_cos) - (LOC_Y * m_sin),
            .m_y = m_anchor_y + (LOC_X * m_sin) + (LOC_Y * m_cos),
        };
    }
};

struct Crossing {
    double m_x{
        0.0,
    };
    int m_dir{
        1,
    };
};

struct RawEdge {
    double m_x0{
        0.0,
    };
    double m_y0{
        0.0,
    };
    double m_x1{
        0.0,
    };
    double m_y1{
        0.0,
    };
    int m_dir{
        1,
    };
};

struct StrokeSeg {
    float m_x0{
        0.0F,
    };
    float m_y0{
        0.0F,
    };
    float m_x1{
        0.0F,
    };
    float m_y1{
        0.0F,
    };
};

[[nodiscard]] auto make_srgb_to_linear_lut() noexcept -> std::array<float, 256U> {
    std::array<float, 256U> lut{};
    for (std::size_t idx = 0U; idx < 256U; ++idx) {
        const double VAL = static_cast<double>(idx) / 255.0;
        const double LIN = (VAL <= 0.04045) ? (VAL / 12.92) : std::pow((VAL + 0.055) / 1.055, 2.4);
        lut.at(idx) = static_cast<float>(LIN);
    }
    return lut;
}

[[nodiscard]] auto linear_to_srgb_u8(float lin) noexcept -> std::uint8_t {
    const double CLAMPED = std::clamp(static_cast<double>(lin), 0.0, 1.0);
    const double SRGB = (CLAMPED <= 0.0031308) ? (CLAMPED * 12.92)
                                               : ((1.055 * std::pow(CLAMPED, 1.0 / 2.4)) - 0.055);
    return static_cast<std::uint8_t>(std::clamp(std::llround(SRGB * 255.0), 0LL, 255LL));
}

[[nodiscard]] auto dist_to_segment(Point2 probe, Point2 start_pt, Point2 end_pt) noexcept
    -> double {
    const double DELTA_X = end_pt.m_x - start_pt.m_x;
    const double DELTA_Y = end_pt.m_y - start_pt.m_y;
    const double LEN_SQ = (DELTA_X * DELTA_X) + (DELTA_Y * DELTA_Y);
    if (LEN_SQ < 1e-12) {
        return std::hypot(probe.m_x - start_pt.m_x, probe.m_y - start_pt.m_y);
    }
    const double PARAM = std::clamp(
        (((probe.m_x - start_pt.m_x) * DELTA_X) + ((probe.m_y - start_pt.m_y) * DELTA_Y)) / LEN_SQ,
        0.0,
        1.0);
    return std::hypot(probe.m_x - (start_pt.m_x + (PARAM * DELTA_X)),
                      probe.m_y - (start_pt.m_y + (PARAM * DELTA_Y)));
}

[[nodiscard]] auto normalize_angle_positive(double ang) noexcept -> double {
    double norm = std::fmod(ang, TWO_PI);
    if (norm < 0.0) {
        norm += TWO_PI;
    }
    return norm;
}

[[nodiscard]] bool angle_within_sweep(double ang, double start, double sweep) noexcept {
    if (sweep >= 0.0) {
        return normalize_angle_positive(ang - start) <= sweep;
    }
    return normalize_angle_positive(start - ang) <= (-sweep);
}

void push_oriented_edge(std::vector<RawEdge> &edges, Point2 start_pt, Point2 end_pt) {
    if (std::abs(end_pt.m_y - start_pt.m_y) < 1e-7) {
        return;
    }
    if (start_pt.m_y < end_pt.m_y) {
        edges.push_back(RawEdge{
            .m_x0 = start_pt.m_x,
            .m_y0 = start_pt.m_y,
            .m_x1 = end_pt.m_x,
            .m_y1 = end_pt.m_y,
            .m_dir = 1,
        });
    } else {
        edges.push_back(RawEdge{
            .m_x0 = end_pt.m_x,
            .m_y0 = end_pt.m_y,
            .m_x1 = start_pt.m_x,
            .m_y1 = start_pt.m_y,
            .m_dir = -1,
        });
    }
}

void flatten_quad_bezier(std::vector<RawEdge> &edges,
                         Point2 start_pt,
                         Point2 ctrl_pt,
                         Point2 end_pt,
                         std::size_t depth) {
    const double DEV_X = ctrl_pt.m_x - (0.5 * (start_pt.m_x + end_pt.m_x));
    const double DEV_Y = ctrl_pt.m_y - (0.5 * (start_pt.m_y + end_pt.m_y));
    if (depth >= MAX_BEZIER_DEPTH || ((DEV_X * DEV_X) + (DEV_Y * DEV_Y)) <= 0.12) {
        push_oriented_edge(edges, start_pt, end_pt);
        return;
    }
    const Point2 MID0{
        .m_x = 0.5 * (start_pt.m_x + ctrl_pt.m_x),
        .m_y = 0.5 * (start_pt.m_y + ctrl_pt.m_y),
    };
    const Point2 MID1{
        .m_x = 0.5 * (ctrl_pt.m_x + end_pt.m_x),
        .m_y = 0.5 * (ctrl_pt.m_y + end_pt.m_y),
    };
    const Point2 SPLIT{
        .m_x = 0.5 * (MID0.m_x + MID1.m_x),
        .m_y = 0.5 * (MID0.m_y + MID1.m_y),
    };
    flatten_quad_bezier(edges, start_pt, MID0, SPLIT, depth + 1U);
    flatten_quad_bezier(edges, SPLIT, MID1, end_pt, depth + 1U);
}

void append_ttf_contour_edges(std::vector<RawEdge> &edges,
                              const utilities::TtfContour &contour,
                              const GlyphTransform &xform) {
    const std::vector<utilities::TtfOutlinePoint> &pts = contour.m_points;
    if (pts.size() < 2U) {
        return;
    }

    const utilities::TtfOutlinePoint &first = pts.front();
    const utilities::TtfOutlinePoint &last = pts.back();
    double start_fx = 0.0;
    double start_fy = 0.0;
    std::size_t start_idx = 0U;
    if (first.m_on_curve) {
        start_fx = first.m_x;
        start_fy = first.m_y;
        start_idx = 1U;
    } else if (last.m_on_curve) {
        start_fx = last.m_x;
        start_fy = last.m_y;
        start_idx = 0U;
    } else {
        start_fx = 0.5 * (first.m_x + last.m_x);
        start_fy = 0.5 * (first.m_y + last.m_y);
        start_idx = 0U;
    }

    Point2 prev_pt = xform.Map(start_fx, start_fy);
    const std::size_t COUNT = pts.size();
    std::size_t step = 0U;
    while (step < COUNT) {
        const utilities::TtfOutlinePoint &cur = pts.at((start_idx + step) % COUNT);
        if (cur.m_on_curve) {
            const Point2 NEXT_PT = xform.Map(cur.m_x, cur.m_y);
            push_oriented_edge(edges, prev_pt, NEXT_PT);
            prev_pt = NEXT_PT;
            ++step;
        } else {
            const utilities::TtfOutlinePoint &nxt = pts.at((start_idx + step + 1U) % COUNT);
            double end_fx = nxt.m_x;
            double end_fy = nxt.m_y;
            if (!nxt.m_on_curve) {
                end_fx = 0.5 * (cur.m_x + nxt.m_x);
                end_fy = 0.5 * (cur.m_y + nxt.m_y);
                ++step;
            } else {
                step += 2U;
            }
            const Point2 CTRL_PT = xform.Map(cur.m_x, cur.m_y);
            const Point2 END_PT = xform.Map(end_fx, end_fy);
            flatten_quad_bezier(edges, prev_pt, CTRL_PT, END_PT, 0U);
            prev_pt = END_PT;
        }
    }
    push_oriented_edge(edges, prev_pt, xform.Map(start_fx, start_fy));
}

void accumulate_subpixel_span(
    std::vector<float> &row_cov, int min_x, int max_x, double x_start, double x_end) noexcept {
    if (x_end <= x_start) {
        return;
    }
    const double CLAMP_S = std::max(x_start, static_cast<double>(min_x));
    const double CLAMP_E = std::min(x_end, static_cast<double>(max_x));
    if (CLAMP_E <= CLAMP_S) {
        return;
    }
    const int FIRST_PX = static_cast<int>(std::floor(CLAMP_S));
    const int LAST_PX = static_cast<int>(std::floor(CLAMP_E));
    if (FIRST_PX == LAST_PX) {
        if (FIRST_PX >= min_x && FIRST_PX < max_x) {
            row_cov.at(static_cast<std::size_t>(FIRST_PX - min_x)) +=
                static_cast<float>((CLAMP_E - CLAMP_S) * INV_SUBPIXEL_ROWS);
        }
        return;
    }
    if (FIRST_PX >= min_x && FIRST_PX < max_x) {
        const double FRAC = static_cast<double>(FIRST_PX + 1) - CLAMP_S;
        row_cov.at(static_cast<std::size_t>(FIRST_PX - min_x)) +=
            static_cast<float>(FRAC * INV_SUBPIXEL_ROWS);
    }
    const int FULL_START = std::max(min_x, FIRST_PX + 1);
    const int FULL_END = std::min(max_x, LAST_PX);
    for (int col = FULL_START; col < FULL_END; ++col) {
        row_cov.at(static_cast<std::size_t>(col - min_x)) += static_cast<float>(INV_SUBPIXEL_ROWS);
    }
    if (LAST_PX >= min_x && LAST_PX < max_x) {
        const double FRAC = CLAMP_E - static_cast<double>(LAST_PX);
        row_cov.at(static_cast<std::size_t>(LAST_PX - min_x)) +=
            static_cast<float>(FRAC * INV_SUBPIXEL_ROWS);
    }
}

void accumulate_scanline_row(std::span<const RawEdge> edges,
                             double base_y,
                             int min_x,
                             int max_x,
                             std::vector<Crossing> &crossings,
                             std::vector<float> &row_cov) {
    for (int sub = 0; sub < SUBPIXEL_ROWS; ++sub) {
        const double SAMPLE_Y = base_y + ((static_cast<double>(sub) + 0.5) * INV_SUBPIXEL_ROWS);
        crossings.clear();
        for (const RawEdge &edge : edges) {
            if (SAMPLE_Y >= edge.m_y0 && SAMPLE_Y < edge.m_y1) {
                const double RATIO = (SAMPLE_Y - edge.m_y0) / (edge.m_y1 - edge.m_y0);
                crossings.push_back(Crossing{
                    .m_x = edge.m_x0 + (RATIO * (edge.m_x1 - edge.m_x0)),
                    .m_dir = edge.m_dir,
                });
            }
        }
        if (crossings.size() < 2U) {
            continue;
        }
        std::ranges::sort(crossings, [](const Crossing &lhs, const Crossing &rhs) noexcept {
            return lhs.m_x < rhs.m_x;
        });
        int winding = 0;
        double span_start = 0.0;
        for (const Crossing &cross : crossings) {
            const int PREV_W = winding;
            winding += cross.m_dir;
            if (PREV_W == 0 && winding != 0) {
                span_start = cross.m_x;
            } else if (PREV_W != 0 && winding == 0) {
                accumulate_subpixel_span(row_cov, min_x, max_x, span_start, cross.m_x);
            }
        }
    }
}

void rasterize_edges_to_mask(std::span<const RawEdge> edges,
                             int min_x,
                             int min_y,
                             int width,
                             int height,
                             std::vector<std::uint8_t> &out_alpha) {
    out_alpha.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), 0U);
    if (edges.empty() || width <= 0 || height <= 0) {
        return;
    }
    const int MAX_X = min_x + width;
    std::vector<float> row_cov(static_cast<std::size_t>(width), 0.0F);
    std::vector<Crossing> crossings{};
    crossings.reserve(edges.size());

    for (int row = 0; row < height; ++row) {
        std::ranges::fill(row_cov, 0.0F);
        accumulate_scanline_row(
            edges, static_cast<double>(min_y + row), min_x, MAX_X, crossings, row_cov);
        const std::size_t ROW_OFF = static_cast<std::size_t>(row) * static_cast<std::size_t>(width);
        for (int col = 0; col < width; ++col) {
            const float COV = std::clamp(row_cov.at(static_cast<std::size_t>(col)), 0.0F, 1.0F);
            out_alpha.at(ROW_OFF + static_cast<std::size_t>(col)) =
                static_cast<std::uint8_t>(std::llround(static_cast<double>(COV) * 255.0));
        }
    }
}

struct ArcSectorGeometry {
    Point2 m_center;
    double m_r_in{
        0.0,
    };
    double m_r_out{
        0.0,
    };
    double m_start{
        0.0,
    };
    double m_sweep{
        0.0,
    };
    bool m_is_full{
        false,
    };
    Point2 m_start_in;
    Point2 m_start_out;
    Point2 m_end_in;
    Point2 m_end_out;
};

[[nodiscard]] auto evaluate_arc_sector_sdf(Point2 probe, const ArcSectorGeometry &geo) noexcept
    -> double {
    const double DIST = std::hypot(probe.m_x - geo.m_center.m_x, probe.m_y - geo.m_center.m_y);
    const double RAD_SDF =
        (geo.m_r_in > 0.0) ? std::max(DIST - geo.m_r_out, geo.m_r_in - DIST) : (DIST - geo.m_r_out);
    if (geo.m_is_full) {
        return RAD_SDF;
    }
    const bool IN_ANG =
        angle_within_sweep(std::atan2(probe.m_y - geo.m_center.m_y, probe.m_x - geo.m_center.m_x),
                           geo.m_start,
                           geo.m_sweep);
    const double D_START = dist_to_segment(probe, geo.m_start_in, geo.m_start_out);
    const double D_END = dist_to_segment(probe, geo.m_end_in, geo.m_end_out);
    const double EDGE_DIST = std::min(D_START, D_END);
    return IN_ANG ? std::max(RAD_SDF, -EDGE_DIST) : std::max(RAD_SDF, EDGE_DIST);
}

[[nodiscard]] auto lookup_fallback_strokes(char32_t codepoint) -> std::vector<StrokeSeg> {
    const auto UPPER = (codepoint >= U'a' && codepoint <= U'z')
                           ? static_cast<char32_t>(codepoint - U'a' + U'A')
                           : codepoint;
    auto seg = [](float sx0, float sy0, float sx1, float sy1) noexcept {
        return StrokeSeg{
            .m_x0 = sx0,
            .m_y0 = sy0,
            .m_x1 = sx1,
            .m_y1 = sy1,
        };
    };
    switch (UPPER) {
        case U'0':
            return {
                seg(0.15F, 0.10F, 0.85F, 0.10F),
                seg(0.85F, 0.10F, 0.85F, 0.90F),
                seg(0.85F, 0.90F, 0.15F, 0.90F),
                seg(0.15F, 0.90F, 0.15F, 0.10F),
                seg(0.20F, 0.80F, 0.80F, 0.20F),
            };
        case U'1':
            return {
                seg(0.30F, 0.25F, 0.55F, 0.10F),
                seg(0.55F, 0.10F, 0.55F, 0.90F),
                seg(0.25F, 0.90F, 0.85F, 0.90F),
            };
        case U'2':
            return {
                seg(0.15F, 0.20F, 0.85F, 0.20F),
                seg(0.85F, 0.20F, 0.85F, 0.50F),
                seg(0.85F, 0.50F, 0.15F, 0.50F),
                seg(0.15F, 0.50F, 0.15F, 0.90F),
                seg(0.15F, 0.90F, 0.85F, 0.90F),
            };
        case U'3':
            return {
                seg(0.15F, 0.10F, 0.85F, 0.10F),
                seg(0.85F, 0.10F, 0.85F, 0.90F),
                seg(0.25F, 0.50F, 0.85F, 0.50F),
                seg(0.15F, 0.90F, 0.85F, 0.90F),
            };
        case U'4':
            return {
                seg(0.15F, 0.10F, 0.15F, 0.55F),
                seg(0.15F, 0.55F, 0.85F, 0.55F),
                seg(0.75F, 0.10F, 0.75F, 0.90F),
            };
        case U'5':
            return {
                seg(0.85F, 0.10F, 0.15F, 0.10F),
                seg(0.15F, 0.10F, 0.15F, 0.50F),
                seg(0.15F, 0.50F, 0.85F, 0.50F),
                seg(0.85F, 0.50F, 0.85F, 0.90F),
                seg(0.85F, 0.90F, 0.15F, 0.90F),
            };
        case U'6':
            return {
                seg(0.85F, 0.10F, 0.15F, 0.10F),
                seg(0.15F, 0.10F, 0.15F, 0.90F),
                seg(0.15F, 0.90F, 0.85F, 0.90F),
                seg(0.85F, 0.90F, 0.85F, 0.50F),
                seg(0.85F, 0.50F, 0.15F, 0.50F),
            };
        case U'7':
            return {
                seg(0.15F, 0.10F, 0.85F, 0.10F),
                seg(0.85F, 0.10F, 0.40F, 0.90F),
            };
        case U'8':
            return {
                seg(0.15F, 0.10F, 0.85F, 0.10F),
                seg(0.85F, 0.10F, 0.85F, 0.90F),
                seg(0.85F, 0.90F, 0.15F, 0.90F),
                seg(0.15F, 0.90F, 0.15F, 0.10F),
                seg(0.15F, 0.50F, 0.85F, 0.50F),
            };
        case U'9':
            return {
                seg(0.15F, 0.90F, 0.85F, 0.90F),
                seg(0.85F, 0.90F, 0.85F, 0.10F),
                seg(0.85F, 0.10F, 0.15F, 0.10F),
                seg(0.15F, 0.10F, 0.15F, 0.50F),
                seg(0.15F, 0.50F, 0.85F, 0.50F),
            };
        case U'-':
        case U'\u2212':
            return {
                seg(0.20F, 0.50F, 0.80F, 0.50F),
            };
        case U'+':
            return {
                seg(0.20F, 0.50F, 0.80F, 0.50F),
                seg(0.50F, 0.20F, 0.50F, 0.80F),
            };
        case U'.':
            return {
                seg(0.45F, 0.86F, 0.55F, 0.86F),
            };
        case U',':
            return {
                seg(0.55F, 0.82F, 0.42F, 0.98F),
            };
        case U':':
            return {
                seg(0.48F, 0.35F, 0.52F, 0.35F),
                seg(0.48F, 0.75F, 0.52F, 0.75F),
            };
        case U'/':
            return {
                seg(0.20F, 0.90F, 0.80F, 0.10F),
            };
        case U'%':
            return {
                seg(0.20F, 0.90F, 0.80F, 0.10F),
                seg(0.20F, 0.20F, 0.32F, 0.20F),
                seg(0.68F, 0.80F, 0.80F, 0.80F),
            };
        case U'\u00B0':
            return {
                seg(0.32F, 0.12F, 0.68F, 0.12F),
                seg(0.68F, 0.12F, 0.68F, 0.36F),
                seg(0.68F, 0.36F, 0.32F, 0.36F),
                seg(0.32F, 0.36F, 0.32F, 0.12F),
            };
        case U' ':
            return {};
        default:
            return {
                seg(0.18F, 0.12F, 0.82F, 0.12F),
                seg(0.82F, 0.12F, 0.82F, 0.88F),
                seg(0.82F, 0.88F, 0.18F, 0.88F),
                seg(0.18F, 0.88F, 0.18F, 0.12F),
            };
    }
}

[[nodiscard]] auto compute_ttf_text_offsets(const utilities::TtfFont &font,
                                            const render::DrawTextCmd &cmd,
                                            std::string_view label,
                                            double font_px) -> Point2 {
    const double SCALE = font_px / static_cast<double>(font.Metrics().m_units_per_em);
    const double TEXT_W = font.MeasureTextWidthPx(label, font_px);

    double off_x = 0.0;
    if (cmd.m_align == render::TextAlign::CENTER) {
        off_x = -0.5 * TEXT_W;
    } else if (cmd.m_align == render::TextAlign::RIGHT) {
        off_x = -TEXT_W;
    }

    const double ASC_PX = static_cast<double>(font.Metrics().m_ascender) * SCALE;
    const double DESC_PX = static_cast<double>(font.Metrics().m_descender) * SCALE;
    double off_y = DESC_PX;
    if (cmd.m_baseline == render::TextBaseline::TOP) {
        off_y = ASC_PX;
    } else if (cmd.m_baseline == render::TextBaseline::MIDDLE) {
        off_y = 0.5 * (ASC_PX + DESC_PX);
    }
    return Point2{
        .m_x = off_x,
        .m_y = off_y,
    };
}

}  // namespace

RasterRenderer::RasterRenderer(ExportOptions options) : m_options(std::move(options)) {}

auto RasterRenderer::BeginFrame(const geometry::Viewport &viewport)
    -> std::expected<void, render::RenderError> {
    m_has_export_error = false;
    if (viewport.TotalWidth() <= 0.0 || viewport.TotalHeight() <= 0.0) [[unlikely]] {
        m_export_error = ExportError::INVALID_VIEWPORT;
        m_has_export_error = true;
        return std::unexpected(render::RenderError::INVALID_VIEWPORT);
    }
    if (!std::isfinite(m_options.m_scale) || m_options.m_scale <= 0.0 || m_options.m_scale > 16.0)
        [[unlikely]] {
        m_export_error = ExportError::INVALID_OPTIONS;
        m_has_export_error = true;
        return std::unexpected(render::RenderError::INVALID_VIEWPORT);
    }

    m_scale = m_options.m_scale;
    const double RAW_W = std::ceil(viewport.TotalWidth() * m_scale);
    const double RAW_H = std::ceil(viewport.TotalHeight() * m_scale);
    const std::uint32_t MAX_DIM = std::min<std::uint32_t>(m_options.m_max_pixel_dim, 16384U);
    if (RAW_W < 1.0 || RAW_H < 1.0 || RAW_W > static_cast<double>(MAX_DIM) ||
        RAW_H > static_cast<double>(MAX_DIM)) [[unlikely]] {
        m_export_error = ExportError::OUTPUT_LIMIT_EXCEEDED;
        m_has_export_error = true;
        return std::unexpected(render::RenderError::INVALID_VIEWPORT);
    }

    m_width = static_cast<std::uint32_t>(RAW_W);
    m_height = static_cast<std::uint32_t>(RAW_H);
    const auto PIXEL_COUNT = utilities::checked_mul_size(static_cast<std::size_t>(m_width),
                                                         static_cast<std::size_t>(m_height));
    if (!PIXEL_COUNT) [[unlikely]] {
        m_export_error = ExportError::OUTPUT_LIMIT_EXCEEDED;
        m_has_export_error = true;
        return std::unexpected(render::RenderError::BACKEND_DRAW_FAILURE);
    }
    const auto BYTE_COUNT = utilities::checked_mul_size(*PIXEL_COUNT, 4U);
    if (!BYTE_COUNT || *BYTE_COUNT > m_options.m_max_output_bytes) [[unlikely]] {
        m_export_error = ExportError::OUTPUT_LIMIT_EXCEEDED;
        m_has_export_error = true;
        return std::unexpected(render::RenderError::BACKEND_DRAW_FAILURE);
    }

    m_pixels.assign(*BYTE_COUNT, 0U);
    m_row_coverage.assign(m_width, 0.0F);
    m_glyph_cache.clear();
    m_glyph_cache_bytes = 0U;
    m_clip = PixelClip{
        .m_min_x = 0,
        .m_min_y = 0,
        .m_max_x = static_cast<int>(m_width),
        .m_max_y = static_cast<int>(m_height),
    };
    m_active = true;
    return {};
}

auto RasterRenderer::EndFrame() -> std::expected<void, render::RenderError> {
    if (!m_active) [[unlikely]] {
        return std::unexpected(render::RenderError::RENDERER_NOT_READY);
    }
    m_active = false;
    return {};
}

void RasterRenderer::BlendPixel(int px_x,
                                int px_y,
                                render::ColorRgba color,
                                double coverage) noexcept {
    if (px_x < m_clip.m_min_x || px_x >= m_clip.m_max_x || px_y < m_clip.m_min_y ||
        px_y >= m_clip.m_max_y || coverage <= 1e-4) {
        return;
    }
    const double SRC_A =
        (static_cast<double>(color.m_alpha) / 255.0) * std::clamp(coverage, 0.0, 1.0);
    if (SRC_A <= 1e-5) {
        return;
    }

    const std::size_t OFF = ((static_cast<std::size_t>(px_y) * static_cast<std::size_t>(m_width)) +
                             static_cast<std::size_t>(px_x)) *
                            4U;

    if (SRC_A >= 0.9999) {
        m_pixels.at(OFF) = color.m_red;
        m_pixels.at(OFF + 1U) = color.m_green;
        m_pixels.at(OFF + 2U) = color.m_blue;
        m_pixels.at(OFF + 3U) = 255U;
        return;
    }

    const double DST_A = static_cast<double>(m_pixels.at(OFF + 3U)) / 255.0;
    const double INV_SA = 1.0 - SRC_A;
    const double OUT_A = SRC_A + (DST_A * INV_SA);
    if (OUT_A <= 1e-6) {
        return;
    }

    if (m_options.m_linear_alpha_blend) {
        static const std::array<float, 256U> SRGB_LUT = make_srgb_to_linear_lut();
        const float SRC_R = SRGB_LUT.at(color.m_red);
        const float SRC_G = SRGB_LUT.at(color.m_green);
        const float SRC_B = SRGB_LUT.at(color.m_blue);
        const float DST_R = SRGB_LUT.at(m_pixels.at(OFF));
        const float DST_G = SRGB_LUT.at(m_pixels.at(OFF + 1U));
        const float DST_B = SRGB_LUT.at(m_pixels.at(OFF + 2U));
        const auto SA_F = static_cast<float>(SRC_A);
        const auto DA_INV_F = static_cast<float>(DST_A * INV_SA);
        const auto INV_OA = static_cast<float>(1.0 / OUT_A);
        m_pixels.at(OFF) = linear_to_srgb_u8(((SRC_R * SA_F) + (DST_R * DA_INV_F)) * INV_OA);
        m_pixels.at(OFF + 1U) = linear_to_srgb_u8(((SRC_G * SA_F) + (DST_G * DA_INV_F)) * INV_OA);
        m_pixels.at(OFF + 2U) = linear_to_srgb_u8(((SRC_B * SA_F) + (DST_B * DA_INV_F)) * INV_OA);
    } else {
        const double W_DST = DST_A * INV_SA;
        const auto BLEND = [&](std::uint8_t src_c, std::uint8_t dst_c) noexcept {
            const double VAL =
                ((static_cast<double>(src_c) * SRC_A) + (static_cast<double>(dst_c) * W_DST)) /
                OUT_A;
            return static_cast<std::uint8_t>(std::clamp(std::llround(VAL), 0LL, 255LL));
        };
        m_pixels.at(OFF) = BLEND(color.m_red, m_pixels.at(OFF));
        m_pixels.at(OFF + 1U) = BLEND(color.m_green, m_pixels.at(OFF + 1U));
        m_pixels.at(OFF + 2U) = BLEND(color.m_blue, m_pixels.at(OFF + 2U));
    }
    m_pixels.at(OFF + 3U) =
        static_cast<std::uint8_t>(std::clamp(std::llround(OUT_A * 255.0), 0LL, 255LL));
}

void RasterRenderer::Clear(const render::ClearCmd &cmd) {
    if (!m_active || m_options.m_transparent_background) {
        return;
    }
    for (std::size_t off = 0U; off < m_pixels.size(); off += 4U) {
        m_pixels.at(off) = cmd.m_color.m_red;
        m_pixels.at(off + 1U) = cmd.m_color.m_green;
        m_pixels.at(off + 2U) = cmd.m_color.m_blue;
        m_pixels.at(off + 3U) = cmd.m_color.m_alpha;
    }
}

void RasterRenderer::SetClip(const render::SetClipCmd &cmd) {
    if (!m_active) {
        return;
    }
    const int MIN_X = static_cast<int>(std::floor(cmd.m_clip_rect.m_left * m_scale));
    const int MIN_Y = static_cast<int>(std::floor(cmd.m_clip_rect.m_top * m_scale));
    const int MAX_X = static_cast<int>(std::ceil(cmd.m_clip_rect.Right() * m_scale));
    const int MAX_Y = static_cast<int>(std::ceil(cmd.m_clip_rect.Bottom() * m_scale));
    m_clip = PixelClip{
        .m_min_x = std::clamp(MIN_X, 0, static_cast<int>(m_width)),
        .m_min_y = std::clamp(MIN_Y, 0, static_cast<int>(m_height)),
        .m_max_x = std::clamp(MAX_X, 0, static_cast<int>(m_width)),
        .m_max_y = std::clamp(MAX_Y, 0, static_cast<int>(m_height)),
    };
}

void RasterRenderer::ResetClip() {
    m_clip = PixelClip{
        .m_min_x = 0,
        .m_min_y = 0,
        .m_max_x = static_cast<int>(m_width),
        .m_max_y = static_cast<int>(m_height),
    };
}

void RasterRenderer::DrawAaSegment(double start_x,
                                   double start_y,
                                   double end_x,
                                   double end_y,
                                   const render::StrokeStyle &stroke) noexcept {
    if (!stroke.IsVisible()) {
        return;
    }
    const double HALF_W = std::max(0.5, 0.5 * stroke.m_width * m_scale);
    const double PAD = HALF_W + 1.25;
    const int MIN_X =
        std::max(m_clip.m_min_x, static_cast<int>(std::floor(std::min(start_x, end_x) - PAD)));
    const int MAX_X =
        std::min(m_clip.m_max_x, static_cast<int>(std::ceil(std::max(start_x, end_x) + PAD)));
    const int MIN_Y =
        std::max(m_clip.m_min_y, static_cast<int>(std::floor(std::min(start_y, end_y) - PAD)));
    const int MAX_Y =
        std::min(m_clip.m_max_y, static_cast<int>(std::ceil(std::max(start_y, end_y) + PAD)));

    const Point2 START_PT{
        .m_x = start_x,
        .m_y = start_y,
    };
    const Point2 END_PT{
        .m_x = end_x,
        .m_y = end_y,
    };

    for (int row = MIN_Y; row < MAX_Y; ++row) {
        const double CENTER_Y = static_cast<double>(row) + 0.5;
        for (int col = MIN_X; col < MAX_X; ++col) {
            const Point2 PROBE{
                .m_x = static_cast<double>(col) + 0.5,
                .m_y = CENTER_Y,
            };
            const double DIST = dist_to_segment(PROBE, START_PT, END_PT);
            const double COV = std::clamp(HALF_W + 0.5 - DIST, 0.0, 1.0);
            if (COV > 0.0) {
                BlendPixel(col, row, stroke.m_color, COV);
            }
        }
    }
}

void RasterRenderer::DrawDashedSegment(double start_x,
                                       double start_y,
                                       double end_x,
                                       double end_y,
                                       const render::StrokeStyle &stroke,
                                       double &dash_phase) noexcept {
    if (stroke.m_dash == render::LineDashStyle::SOLID) {
        DrawAaSegment(start_x, start_y, end_x, end_y, stroke);
        return;
    }
    const double ON_LEN = ((stroke.m_dash == render::LineDashStyle::DASHED) ? 6.0 : 2.0) * m_scale;
    const double OFF_LEN = ((stroke.m_dash == render::LineDashStyle::DASHED) ? 4.0 : 3.0) * m_scale;
    const double PERIOD = ON_LEN + OFF_LEN;

    const double DELTA_X = end_x - start_x;
    const double DELTA_Y = end_y - start_y;
    const double SEG_LEN = std::hypot(DELTA_X, DELTA_Y);
    if (SEG_LEN < 1e-6) {
        return;
    }
    const double UNIT_X = DELTA_X / SEG_LEN;
    const double UNIT_Y = DELTA_Y / SEG_LEN;

    double pos = 0.0;
    while (pos < SEG_LEN) {
        const double PHASE = std::fmod(dash_phase, PERIOD);
        if (PHASE < ON_LEN) {
            const double STEP = std::min(SEG_LEN - pos, ON_LEN - PHASE);
            DrawAaSegment(start_x + (UNIT_X * pos),
                          start_y + (UNIT_Y * pos),
                          start_x + (UNIT_X * (pos + STEP)),
                          start_y + (UNIT_Y * (pos + STEP)),
                          stroke);
            pos += STEP;
            dash_phase += STEP;
        } else {
            const double STEP = std::min(SEG_LEN - pos, PERIOD - PHASE);
            pos += STEP;
            dash_phase += STEP;
        }
    }
}

void RasterRenderer::DrawLine(const render::DrawLineCmd &cmd) {
    if (!m_active || !cmd.m_stroke.IsVisible()) {
        return;
    }
    double phase = 0.0;
    DrawDashedSegment(cmd.m_segment.m_start.m_x_coord * m_scale,
                      cmd.m_segment.m_start.m_y_coord * m_scale,
                      cmd.m_segment.m_end.m_x_coord * m_scale,
                      cmd.m_segment.m_end.m_y_coord * m_scale,
                      cmd.m_stroke,
                      phase);
}

void RasterRenderer::DrawRect(const render::DrawRectCmd &cmd) {
    if (!m_active) {
        return;
    }
    const double LEFT_X = cmd.m_rect.m_left * m_scale;
    const double TOP_Y = cmd.m_rect.m_top * m_scale;
    const double RIGHT_X = cmd.m_rect.Right() * m_scale;
    const double BOT_Y = cmd.m_rect.Bottom() * m_scale;

    if (cmd.m_fill.IsVisible()) {
        const int MIN_X = std::max(m_clip.m_min_x, static_cast<int>(std::floor(LEFT_X)));
        const int MAX_X = std::min(m_clip.m_max_x, static_cast<int>(std::ceil(RIGHT_X)));
        const int MIN_Y = std::max(m_clip.m_min_y, static_cast<int>(std::floor(TOP_Y)));
        const int MAX_Y = std::min(m_clip.m_max_y, static_cast<int>(std::ceil(BOT_Y)));
        for (int row = MIN_Y; row < MAX_Y; ++row) {
            const double COV_Y = std::clamp(std::min(static_cast<double>(row + 1), BOT_Y) -
                                                std::max(static_cast<double>(row), TOP_Y),
                                            0.0,
                                            1.0);
            for (int col = MIN_X; col < MAX_X; ++col) {
                const double COV_X = std::clamp(std::min(static_cast<double>(col + 1), RIGHT_X) -
                                                    std::max(static_cast<double>(col), LEFT_X),
                                                0.0,
                                                1.0);
                BlendPixel(col, row, cmd.m_fill.m_color, COV_X * COV_Y);
            }
        }
    }

    if (cmd.m_stroke.IsVisible()) {
        double phase = 0.0;
        DrawDashedSegment(LEFT_X, TOP_Y, RIGHT_X, TOP_Y, cmd.m_stroke, phase);
        DrawDashedSegment(RIGHT_X, TOP_Y, RIGHT_X, BOT_Y, cmd.m_stroke, phase);
        DrawDashedSegment(RIGHT_X, BOT_Y, LEFT_X, BOT_Y, cmd.m_stroke, phase);
        DrawDashedSegment(LEFT_X, BOT_Y, LEFT_X, TOP_Y, cmd.m_stroke, phase);
    }
}

void RasterRenderer::DrawCircle(const render::DrawCircleCmd &cmd) {
    if (!m_active || (!cmd.m_fill.IsVisible() && !cmd.m_stroke.IsVisible())) {
        return;
    }
    const double CTR_X = cmd.m_center.m_x_coord * m_scale;
    const double CTR_Y = cmd.m_center.m_y_coord * m_scale;
    const double RAD = cmd.m_radius * m_scale;
    const double HALF_SW =
        cmd.m_stroke.IsVisible() ? std::max(0.5, 0.5 * cmd.m_stroke.m_width * m_scale) : 0.0;
    const double BOUND = RAD + HALF_SW + 1.5;

    const int MIN_X = std::max(m_clip.m_min_x, static_cast<int>(std::floor(CTR_X - BOUND)));
    const int MAX_X = std::min(m_clip.m_max_x, static_cast<int>(std::ceil(CTR_X + BOUND)));
    const int MIN_Y = std::max(m_clip.m_min_y, static_cast<int>(std::floor(CTR_Y - BOUND)));
    const int MAX_Y = std::min(m_clip.m_max_y, static_cast<int>(std::ceil(CTR_Y + BOUND)));

    for (int row = MIN_Y; row < MAX_Y; ++row) {
        const double DELTA_Y = (static_cast<double>(row) + 0.5) - CTR_Y;
        for (int col = MIN_X; col < MAX_X; ++col) {
            const double DIST = std::hypot((static_cast<double>(col) + 0.5) - CTR_X, DELTA_Y);
            if (cmd.m_fill.IsVisible()) {
                const double FILL_COV = std::clamp(RAD + 0.5 - DIST, 0.0, 1.0);
                if (FILL_COV > 0.0) {
                    BlendPixel(col, row, cmd.m_fill.m_color, FILL_COV);
                }
            }
            if (cmd.m_stroke.IsVisible()) {
                const double STROKE_COV =
                    std::clamp(HALF_SW + 0.5 - std::abs(DIST - RAD), 0.0, 1.0);
                if (STROKE_COV > 0.0) {
                    BlendPixel(col, row, cmd.m_stroke.m_color, STROKE_COV);
                }
            }
        }
    }
}

void RasterRenderer::DrawPolyline(std::span<const geometry::ScreenPoint> points,
                                  const render::StrokeStyle &stroke) {
    if (!m_active || points.size() < 2U || !stroke.IsVisible()) {
        return;
    }
    double phase = 0.0;
    for (std::size_t idx = 0U; idx + 1U < points.size(); ++idx) {
        const geometry::ScreenPoint &pt0 = points.subspan(idx, 1U).front();
        const geometry::ScreenPoint &pt1 = points.subspan(idx + 1U, 1U).front();
        DrawDashedSegment(pt0.m_x_coord * m_scale,
                          pt0.m_y_coord * m_scale,
                          pt1.m_x_coord * m_scale,
                          pt1.m_y_coord * m_scale,
                          stroke,
                          phase);
    }
}

void RasterRenderer::RasterizeEdges(std::span<const EdgeSegment> edges, render::ColorRgba color) {
    if (edges.empty() || color.IsTransparent()) {
        return;
    }
    std::vector<RawEdge> raw_edges{};
    raw_edges.reserve(edges.size());
    double min_y_f = edges.front().m_y0;
    double max_y_f = edges.front().m_y1;
    for (const EdgeSegment &edge : edges) {
        min_y_f = std::min(min_y_f, edge.m_y0);
        max_y_f = std::max(max_y_f, edge.m_y1);
        raw_edges.push_back(RawEdge{
            .m_x0 = edge.m_x0,
            .m_y0 = edge.m_y0,
            .m_x1 = edge.m_x1,
            .m_y1 = edge.m_y1,
            .m_dir = edge.m_dir,
        });
    }
    const int MIN_Y = std::max(m_clip.m_min_y, static_cast<int>(std::floor(min_y_f)));
    const int MAX_Y = std::min(m_clip.m_max_y, static_cast<int>(std::ceil(max_y_f)));
    const int CLIP_W = m_clip.m_max_x - m_clip.m_min_x;
    if (MIN_Y >= MAX_Y || CLIP_W <= 0) {
        return;
    }

    std::vector<Crossing> crossings{};
    crossings.reserve(raw_edges.size());
    for (int row = MIN_Y; row < MAX_Y; ++row) {
        std::fill_n(m_row_coverage.begin(), CLIP_W, 0.0F);
        accumulate_scanline_row(raw_edges,
                                static_cast<double>(row),
                                m_clip.m_min_x,
                                m_clip.m_max_x,
                                crossings,
                                m_row_coverage);
        for (int col = 0; col < CLIP_W; ++col) {
            const float COV = m_row_coverage.at(static_cast<std::size_t>(col));
            if (COV > 1e-4F) {
                BlendPixel(m_clip.m_min_x + col, row, color, static_cast<double>(COV));
            }
        }
    }
}

void RasterRenderer::DrawPolygon(std::span<const geometry::ScreenPoint> points,
                                 const render::FillStyle &fill,
                                 const render::StrokeStyle &stroke) {
    if (!m_active || points.size() < 3U) {
        return;
    }

    if (fill.IsVisible()) {
        std::vector<EdgeSegment> edges{};
        edges.reserve(points.size());
        for (std::size_t idx = 0U; idx < points.size(); ++idx) {
            const geometry::ScreenPoint &pt0 = points.subspan(idx, 1U).front();
            const geometry::ScreenPoint &pt1 =
                points.subspan((idx + 1U) % points.size(), 1U).front();
            const double START_X = pt0.m_x_coord * m_scale;
            const double START_Y = pt0.m_y_coord * m_scale;
            const double END_X = pt1.m_x_coord * m_scale;
            const double END_Y = pt1.m_y_coord * m_scale;
            if (std::abs(END_Y - START_Y) >= 1e-7) {
                if (START_Y < END_Y) {
                    edges.push_back(EdgeSegment{
                        .m_x0 = START_X,
                        .m_y0 = START_Y,
                        .m_x1 = END_X,
                        .m_y1 = END_Y,
                        .m_dir = 1,
                    });
                } else {
                    edges.push_back(EdgeSegment{
                        .m_x0 = END_X,
                        .m_y0 = END_Y,
                        .m_x1 = START_X,
                        .m_y1 = START_Y,
                        .m_dir = -1,
                    });
                }
            }
        }
        RasterizeEdges(edges, fill.m_color);
    }

    if (stroke.IsVisible()) {
        double phase = 0.0;
        for (std::size_t idx = 0U; idx < points.size(); ++idx) {
            const geometry::ScreenPoint &pt0 = points.subspan(idx, 1U).front();
            const geometry::ScreenPoint &pt1 =
                points.subspan((idx + 1U) % points.size(), 1U).front();
            DrawDashedSegment(pt0.m_x_coord * m_scale,
                              pt0.m_y_coord * m_scale,
                              pt1.m_x_coord * m_scale,
                              pt1.m_y_coord * m_scale,
                              stroke,
                              phase);
        }
    }
}

void RasterRenderer::DrawArcSector(const render::DrawArcSectorCmd &cmd) {
    if (!m_active || (!cmd.m_fill.IsVisible() && !cmd.m_stroke.IsVisible())) {
        return;
    }
    const double CTR_X = cmd.m_center.m_x_coord * m_scale;
    const double CTR_Y = cmd.m_center.m_y_coord * m_scale;
    const double R_IN = std::max(0.0, cmd.m_inner_radius * m_scale);
    const double R_OUT = cmd.m_outer_radius * m_scale;
    const double SWEEP = std::clamp(cmd.m_sweep_angle_rad, -TWO_PI, TWO_PI);
    const double START = cmd.m_start_angle_rad;
    const double END = START + SWEEP;

    const ArcSectorGeometry GEO{
        .m_center =
            Point2{
                .m_x = CTR_X,
                .m_y = CTR_Y,
            },
        .m_r_in = R_IN,
        .m_r_out = R_OUT,
        .m_start = START,
        .m_sweep = SWEEP,
        .m_is_full = std::abs(SWEEP) >= (TWO_PI - 1e-4),
        .m_start_in =
            Point2{
                .m_x = CTR_X + (R_IN * std::cos(START)),
                .m_y = CTR_Y + (R_IN * std::sin(START)),
            },
        .m_start_out =
            Point2{
                .m_x = CTR_X + (R_OUT * std::cos(START)),
                .m_y = CTR_Y + (R_OUT * std::sin(START)),
            },
        .m_end_in =
            Point2{
                .m_x = CTR_X + (R_IN * std::cos(END)),
                .m_y = CTR_Y + (R_IN * std::sin(END)),
            },
        .m_end_out =
            Point2{
                .m_x = CTR_X + (R_OUT * std::cos(END)),
                .m_y = CTR_Y + (R_OUT * std::sin(END)),
            },
    };

    const double HALF_SW =
        cmd.m_stroke.IsVisible() ? std::max(0.5, 0.5 * cmd.m_stroke.m_width * m_scale) : 0.0;
    const double BOUND = R_OUT + HALF_SW + 1.5;
    const int MIN_X = std::max(m_clip.m_min_x, static_cast<int>(std::floor(CTR_X - BOUND)));
    const int MAX_X = std::min(m_clip.m_max_x, static_cast<int>(std::ceil(CTR_X + BOUND)));
    const int MIN_Y = std::max(m_clip.m_min_y, static_cast<int>(std::floor(CTR_Y - BOUND)));
    const int MAX_Y = std::min(m_clip.m_max_y, static_cast<int>(std::ceil(CTR_Y + BOUND)));

    for (int row = MIN_Y; row < MAX_Y; ++row) {
        const double PROBE_Y = static_cast<double>(row) + 0.5;
        for (int col = MIN_X; col < MAX_X; ++col) {
            const double SDF = evaluate_arc_sector_sdf(
                Point2{
                    .m_x = static_cast<double>(col) + 0.5,
                    .m_y = PROBE_Y,
                },
                GEO);

            if (cmd.m_fill.IsVisible()) {
                const double FILL_COV = std::clamp(0.5 - SDF, 0.0, 1.0);
                if (FILL_COV > 0.0) {
                    BlendPixel(col, row, cmd.m_fill.m_color, FILL_COV);
                }
            }
            if (cmd.m_stroke.IsVisible()) {
                const double STROKE_COV = std::clamp(HALF_SW + 0.5 - std::abs(SDF), 0.0, 1.0);
                if (STROKE_COV > 0.0) {
                    BlendPixel(col, row, cmd.m_stroke.m_color, STROKE_COV);
                }
            }
        }
    }
}

auto RasterRenderer::GetOrRasterizeGlyph(std::uint16_t gid, double font_px)
    -> const CachedGlyphMask * {
    const auto QUANT =
        static_cast<std::uint16_t>(std::clamp(std::llround(font_px * 10.0), 10LL, 65000LL));
    const GlyphCacheKey KEY{
        .m_gid = gid,
        .m_size_tenths = QUANT,
    };
    if (const auto FOUND = m_glyph_cache.find(KEY); FOUND != m_glyph_cache.end()) {
        return &FOUND->second;
    }

    const utilities::TtfFont &font = *m_options.m_font;
    const auto OUTLINE = font.ExtractGlyphOutline(gid);
    if (!OUTLINE || OUTLINE->m_contours.empty()) {
        return nullptr;
    }

    const GlyphTransform IDENT{
        .m_scale = font_px / static_cast<double>(font.Metrics().m_units_per_em),
    };
    std::vector<RawEdge> edges{};
    for (const utilities::TtfContour &contour : OUTLINE->m_contours) {
        append_ttf_contour_edges(edges, contour, IDENT);
    }
    if (edges.empty()) {
        return nullptr;
    }

    double min_x = edges.front().m_x0;
    double max_x = edges.front().m_x0;
    double min_y = edges.front().m_y0;
    double max_y = edges.front().m_y1;
    for (const RawEdge &edge : edges) {
        min_x = std::min({
            min_x,
            edge.m_x0,
            edge.m_x1,
        });
        max_x = std::max({
            max_x,
            edge.m_x0,
            edge.m_x1,
        });
        min_y = std::min(min_y, edge.m_y0);
        max_y = std::max(max_y, edge.m_y1);
    }

    const int IX0 = static_cast<int>(std::floor(min_x)) - 1;
    const int IY0 = static_cast<int>(std::floor(min_y)) - 1;
    const int WIDTH = static_cast<int>(std::ceil(max_x)) - IX0 + 1;
    const int HEIGHT = static_cast<int>(std::ceil(max_y)) - IY0 + 1;
    if (WIDTH <= 0 || HEIGHT <= 0 || WIDTH > 1024 || HEIGHT > 1024) {
        return nullptr;
    }

    CachedGlyphMask mask{};
    mask.m_origin_x = IX0;
    mask.m_origin_y = IY0;
    mask.m_width = WIDTH;
    mask.m_height = HEIGHT;
    rasterize_edges_to_mask(edges, IX0, IY0, WIDTH, HEIGHT, mask.m_alpha);

    if (m_glyph_cache_bytes + mask.m_alpha.size() > MAX_GLYPH_CACHE_BYTES) {
        m_glyph_cache.clear();
        m_glyph_cache_bytes = 0U;
    }
    m_glyph_cache_bytes += mask.m_alpha.size();
    const auto [ITER, INSERTED] = m_glyph_cache.emplace(KEY, std::move(mask));
    return &ITER->second;
}

void RasterRenderer::BlitGlyphMask(const CachedGlyphMask &mask,
                                   int base_x,
                                   int base_y,
                                   render::ColorRgba color) noexcept {
    for (int row = 0; row < mask.m_height; ++row) {
        const std::size_t ROW_OFF =
            static_cast<std::size_t>(row) * static_cast<std::size_t>(mask.m_width);
        for (int col = 0; col < mask.m_width; ++col) {
            const std::uint8_t ALPHA = mask.m_alpha.at(ROW_OFF + static_cast<std::size_t>(col));
            if (ALPHA > 0U) {
                BlendPixel(base_x + col, base_y + row, color, static_cast<double>(ALPHA) / 255.0);
            }
        }
    }
}

void RasterRenderer::DrawTextWithTtf(const render::DrawTextCmd &cmd, std::string_view label) {
    const utilities::TtfFont &font = *m_options.m_font;
    const double FONT_PX = cmd.m_font_size_pt * PT_TO_PX_AT_96 * m_scale;
    const double SCALE = FONT_PX / static_cast<double>(font.Metrics().m_units_per_em);
    const Point2 OFFSETS = compute_ttf_text_offsets(font, cmd, label, FONT_PX);
    const double ANCHOR_X = cmd.m_anchor.m_x_coord * m_scale;
    const double ANCHOR_Y = cmd.m_anchor.m_y_coord * m_scale;

    std::vector<char32_t> codepoints{};
    utilities::decode_utf8_codepoints(label, codepoints);

    double pen_x = OFFSETS.m_x;
    std::uint16_t prev_gid = 0U;
    bool has_prev = false;

    if (std::abs(cmd.m_rotation_deg) <= 1e-4) {
        for (const char32_t CODEPOINT : codepoints) {
            const std::uint16_t GID = font.LookupGlyphId(CODEPOINT);
            if (has_prev) {
                pen_x += static_cast<double>(font.GetKerning(prev_gid, GID)) * SCALE;
            }
            if (const CachedGlyphMask *mask = GetOrRasterizeGlyph(GID, FONT_PX)) {
                const int BASE_X =
                    static_cast<int>(std::llround(ANCHOR_X + pen_x)) + mask->m_origin_x;
                const int BASE_Y =
                    static_cast<int>(std::llround(ANCHOR_Y + OFFSETS.m_y)) + mask->m_origin_y;
                BlitGlyphMask(*mask, BASE_X, BASE_Y, cmd.m_color);
            }
            pen_x += static_cast<double>(font.GetHorizontalMetric(GID).m_advance_width) * SCALE;
            prev_gid = GID;
            has_prev = true;
        }
        return;
    }

    const double RAD = cmd.m_rotation_deg * (std::numbers::pi / 180.0);
    std::vector<RawEdge> raw_edges{};
    for (const char32_t CODEPOINT : codepoints) {
        const std::uint16_t GID = font.LookupGlyphId(CODEPOINT);
        if (has_prev) {
            pen_x += static_cast<double>(font.GetKerning(prev_gid, GID)) * SCALE;
        }
        if (const auto OUTLINE = font.ExtractGlyphOutline(GID); OUTLINE) {
            const GlyphTransform XFORM{
                .m_scale = SCALE,
                .m_cos = std::cos(RAD),
                .m_sin = std::sin(RAD),
                .m_origin_x = pen_x,
                .m_origin_y = OFFSETS.m_y,
                .m_anchor_x = ANCHOR_X,
                .m_anchor_y = ANCHOR_Y,
            };
            for (const utilities::TtfContour &contour : OUTLINE->m_contours) {
                append_ttf_contour_edges(raw_edges, contour, XFORM);
            }
        }
        pen_x += static_cast<double>(font.GetHorizontalMetric(GID).m_advance_width) * SCALE;
        prev_gid = GID;
        has_prev = true;
    }

    std::vector<EdgeSegment> edges{};
    edges.reserve(raw_edges.size());
    for (const RawEdge &raw : raw_edges) {
        edges.push_back(EdgeSegment{
            .m_x0 = raw.m_x0,
            .m_y0 = raw.m_y0,
            .m_x1 = raw.m_x1,
            .m_y1 = raw.m_y1,
            .m_dir = raw.m_dir,
        });
    }
    RasterizeEdges(edges, cmd.m_color);
}

void RasterRenderer::DrawTextWithFallback(const render::DrawTextCmd &cmd, std::string_view label) {
    std::vector<char32_t> codepoints{};
    utilities::decode_utf8_codepoints(label, codepoints);
    if (codepoints.empty()) {
        return;
    }

    const double CELL_H = cmd.m_font_size_pt * PT_TO_PX_AT_96 * m_scale * 0.78;
    const double CELL_W = CELL_H * 0.58;
    const double ADV = CELL_W * 1.18;
    const double TOTAL_W = ADV * static_cast<double>(codepoints.size());

    double off_x = 0.0;
    if (cmd.m_align == render::TextAlign::CENTER) {
        off_x = -0.5 * TOTAL_W;
    } else if (cmd.m_align == render::TextAlign::RIGHT) {
        off_x = -TOTAL_W;
    }

    double off_y = 0.0;
    if (cmd.m_baseline == render::TextBaseline::MIDDLE) {
        off_y = -0.5 * CELL_H;
    } else if (cmd.m_baseline == render::TextBaseline::BOTTOM) {
        off_y = -CELL_H;
    }

    const double ANCHOR_X = cmd.m_anchor.m_x_coord * m_scale;
    const double ANCHOR_Y = cmd.m_anchor.m_y_coord * m_scale;
    const double RAD = cmd.m_rotation_deg * (std::numbers::pi / 180.0);
    const double COS_A = std::cos(RAD);
    const double SIN_A = std::sin(RAD);
    const render::StrokeStyle GLYPH_STROKE{
        .m_color = cmd.m_color,
        .m_width = std::max(0.85, cmd.m_font_size_pt * 0.09),
        .m_dash = render::LineDashStyle::SOLID,
    };

    double pen_x = off_x;
    for (const char32_t CODEPOINT : codepoints) {
        const std::vector<StrokeSeg> SEGS = lookup_fallback_strokes(CODEPOINT);
        for (const StrokeSeg &seg : SEGS) {
            const double LX0 = pen_x + (static_cast<double>(seg.m_x0) * CELL_W);
            const double LY0 = off_y + (static_cast<double>(seg.m_y0) * CELL_H);
            const double LX1 = pen_x + (static_cast<double>(seg.m_x1) * CELL_W);
            const double LY1 = off_y + (static_cast<double>(seg.m_y1) * CELL_H);
            const double SX0 = ANCHOR_X + (LX0 * COS_A) - (LY0 * SIN_A);
            const double SY0 = ANCHOR_Y + (LX0 * SIN_A) + (LY0 * COS_A);
            const double SX1 = ANCHOR_X + (LX1 * COS_A) - (LY1 * SIN_A);
            const double SY1 = ANCHOR_Y + (LX1 * SIN_A) + (LY1 * COS_A);
            DrawAaSegment(SX0, SY0, SX1, SY1, GLYPH_STROKE);
        }
        pen_x += ADV;
    }
}

void RasterRenderer::DrawText(const render::DrawTextCmd &cmd, std::string_view label) {
    if (!m_active || label.empty() || cmd.m_color.IsTransparent()) {
        return;
    }
    if (m_options.m_font != nullptr) {
        DrawTextWithTtf(cmd, label);
    } else {
        DrawTextWithFallback(cmd, label);
    }
}

}  // namespace chartplus::exporter
