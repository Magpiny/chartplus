// /////////////////////////////////////////////////////////////////////////////
// Name:        tests/export_tests.cpp
// Purpose:     Verification suite for DEFLATE, PNG, TrueType, SVG, PDF & FFI
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/export/export_types.hpp"
#include "chartplus/export/pdf_exporter.hpp"
#include "chartplus/export/png_exporter.hpp"
#include "chartplus/export/svg_exporter.hpp"
#include "chartplus/kernel/chart_candlestick.hpp"
#include "chartplus/kernel/chart_line.hpp"
#include "chartplus/kernel/chart_pie.hpp"
#include "chartplus/utilities/deflate.hpp"
#include "chartplus/utilities/png_encoder.hpp"
#include "chartplus/utilities/ttf_font.hpp"
#include "chartplus/utilities/ttf_subset.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <source_location>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace {

using namespace chartplus;

class TestRunner {
public:
    void Check(bool condition,
               std::string_view message,
               std::source_location loc = std::source_location::current()) {
        ++m_total_checks;
        if (!condition) {
            ++m_failed_checks;
            std::cerr << std::format("[FAIL] {}:{} ({}): {}\n",
                                     loc.file_name(),
                                     loc.line(),
                                     loc.function_name(),
                                     message);
        }
    }

    [[nodiscard]] int Report(std::string_view suite_name) const {
        if (m_failed_checks == 0U) {
            std::cout << std::format("[PASS] {} ({} checks passed)\n", suite_name, m_total_checks);
            return 0;
        }
        std::cerr << std::format("[FAIL] {} ({}/{} checks failed)\n",
                                 suite_name,
                                 m_failed_checks,
                                 m_total_checks);
        return 1;
    }

private:
    std::size_t m_total_checks{
        0U,
    };
    std::size_t m_failed_checks{
        0U,
    };
};

void push_be16(std::vector<std::uint8_t> &buf, std::uint16_t val) {
    const auto WIDE = static_cast<std::uint32_t>(val);
    buf.push_back(static_cast<std::uint8_t>((WIDE >> 8U) & 0xFFU));
    buf.push_back(static_cast<std::uint8_t>(WIDE & 0xFFU));
}

void push_be32(std::vector<std::uint8_t> &buf, std::uint32_t val) {
    buf.push_back(static_cast<std::uint8_t>((val >> 24U) & 0xFFU));
    buf.push_back(static_cast<std::uint8_t>((val >> 16U) & 0xFFU));
    buf.push_back(static_cast<std::uint8_t>((val >> 8U) & 0xFFU));
    buf.push_back(static_cast<std::uint8_t>(val & 0xFFU));
}

[[nodiscard]] auto bytes_to_string(std::span<const std::uint8_t> bytes) -> std::string {
    std::string out(bytes.size(), '\0');
    for (std::size_t idx = 0U; idx < bytes.size(); ++idx) {
        out.at(idx) = static_cast<char>(bytes.subspan(idx, 1U).front());
    }
    return out;
}

[[nodiscard]] auto make_simple_box_glyph(std::int16_t min_x,
                                         std::int16_t min_y,
                                         std::int16_t max_x,
                                         std::int16_t max_y) -> std::vector<std::uint8_t> {
    // 1 contour, 4 on-curve points forming a rectangle (dx/dy encoded as 16-bit signed)
    std::vector<std::uint8_t> glyph{};
    push_be16(glyph, 1U);  // numberOfContours = 1
    push_be16(glyph, static_cast<std::uint16_t>(min_x));
    push_be16(glyph, static_cast<std::uint16_t>(min_y));
    push_be16(glyph, static_cast<std::uint16_t>(max_x));
    push_be16(glyph, static_cast<std::uint16_t>(max_y));
    push_be16(glyph, 3U);  // endPtsOfContours[0] = 3
    push_be16(glyph, 0U);  // instructionLength = 0
    // 4 flags: on-curve (0x01), 16-bit deltas (short bits 0, same bits 0)
    glyph.insert(glyph.end(), 4U, 0x01U);
    // X deltas: min_x, (max_x-min_x), 0, (min_x-max_x)
    push_be16(glyph, static_cast<std::uint16_t>(min_x));
    push_be16(glyph, static_cast<std::uint16_t>(max_x - min_x));
    push_be16(glyph, 0U);
    push_be16(glyph, static_cast<std::uint16_t>(min_x - max_x));
    // Y deltas: min_y, 0, (max_y-min_y), (min_y-max_y)
    push_be16(glyph, static_cast<std::uint16_t>(min_y));
    push_be16(glyph, 0U);
    push_be16(glyph, static_cast<std::uint16_t>(max_y - min_y));
    push_be16(glyph, static_cast<std::uint16_t>(min_y - max_y));
    while ((glyph.size() % 4U) != 0U) {
        glyph.push_back(0U);
    }
    return glyph;
}

[[nodiscard]] auto make_synthetic_unicode_ttf() -> std::vector<std::uint8_t> {
    // 4 glyphs: 0=.notdef, 1='A'(U+0041), 2='€'(U+20AC), 3='Ω'(U+03A9 composite of gid 1)
    const std::vector<std::uint8_t> GLYPH0 = make_simple_box_glyph(50, 0, 550, 700);
    const std::vector<std::uint8_t> GLYPH1 = make_simple_box_glyph(60, 0, 540, 720);
    const std::vector<std::uint8_t> GLYPH2 = make_simple_box_glyph(40, 20, 560, 680);

    // Composite glyph #3 referencing glyph #1 with offset (+20, +10)
    std::vector<std::uint8_t> glyph3{};
    push_be16(glyph3, 0xFFFFU);  // numberOfContours = -1 (composite)
    push_be16(glyph3, 80U);
    push_be16(glyph3, 10U);
    push_be16(glyph3, 560U);
    push_be16(glyph3, 730U);
    push_be16(glyph3, 0x0003U);  // ARG_1_AND_2_ARE_WORDS | ARGS_ARE_XY_VALUES
    push_be16(glyph3, 1U);       // component glyphIndex = 1
    push_be16(glyph3, 20U);      // dx = 20
    push_be16(glyph3, 10U);      // dy = 10
    while ((glyph3.size() % 4U) != 0U) {
        glyph3.push_back(0U);
    }

    std::vector<std::uint8_t> glyf{};
    std::vector<std::uint8_t> loca{};
    auto add_g = [&](const std::vector<std::uint8_t> &blob) {
        push_be32(loca, static_cast<std::uint32_t>(glyf.size()));
        glyf.insert(glyf.end(), blob.begin(), blob.end());
    };
    add_g(GLYPH0);
    add_g(GLYPH1);
    add_g(GLYPH2);
    add_g(glyph3);
    push_be32(loca, static_cast<std::uint32_t>(glyf.size()));

    std::vector<std::uint8_t> head(54U, 0U);
    head.at(18U) = 0x03U;
    head.at(19U) = 0xE8U;  // unitsPerEm = 1000
    head.at(40U) = 0x02U;
    head.at(41U) = 0x58U;  // xMax = 600
    head.at(42U) = 0x03U;
    head.at(43U) = 0x20U;  // yMax = 800
    head.at(51U) = 1U;     // indexToLocFormat = 1 (long)

    std::vector<std::uint8_t> hhea(36U, 0U);
    hhea.at(4U) = 0x03U;
    hhea.at(5U) = 0x20U;  // ascender = 800
    hhea.at(6U) = 0xFFU;
    hhea.at(7U) = 0x38U;  // descender = -200
    hhea.at(35U) = 4U;    // numberOfHMetrics = 4

    std::vector<std::uint8_t> maxp(6U, 0U);
    maxp.at(1U) = 0x50U;
    maxp.at(5U) = 4U;  // numGlyphs = 4

    std::vector<std::uint8_t> hmtx{};
    for (std::size_t idx = 0U; idx < 4U; ++idx) {
        push_be16(hmtx, 600U);
        push_be16(hmtx, 50U);
    }

    // cmap Format 12 with 3 Unicode mappings: 'A'(0x41)->1, 'Ω'(0x03A9)->3, '€'(0x20AC)->2
    std::vector<std::uint8_t> cmap{};
    push_be16(cmap, 0U);
    push_be16(cmap, 1U);   // 1 encoding record
    push_be16(cmap, 3U);   // platform Windows
    push_be16(cmap, 10U);  // UCS-4
    push_be32(cmap, 12U);  // offset
    push_be16(cmap, 12U);  // format 12
    push_be16(cmap, 0U);
    push_be32(cmap, 16U + (3U * 12U));
    push_be32(cmap, 0U);
    push_be32(cmap, 3U);  // 3 groups
    push_be32(cmap, 0x0041U);
    push_be32(cmap, 0x0041U);
    push_be32(cmap, 1U);
    push_be32(cmap, 0x03A9U);
    push_be32(cmap, 0x03A9U);
    push_be32(cmap, 3U);
    push_be32(cmap, 0x20ACU);
    push_be32(cmap, 0x20ACU);
    push_be32(cmap, 2U);

    struct Tbl {
        std::uint32_t m_tag;
        std::vector<std::uint8_t> m_data;
    };
    std::vector<Tbl> tbls{
        {
            .m_tag = utilities::make_sfnt_tag('c', 'm', 'a', 'p'),
            .m_data = std::move(cmap),
        },
        {
            .m_tag = utilities::make_sfnt_tag('g', 'l', 'y', 'f'),
            .m_data = std::move(glyf),
        },
        {
            .m_tag = utilities::make_sfnt_tag('h', 'e', 'a', 'd'),
            .m_data = std::move(head),
        },
        {
            .m_tag = utilities::make_sfnt_tag('h', 'h', 'e', 'a'),
            .m_data = std::move(hhea),
        },
        {
            .m_tag = utilities::make_sfnt_tag('h', 'm', 't', 'x'),
            .m_data = std::move(hmtx),
        },
        {
            .m_tag = utilities::make_sfnt_tag('l', 'o', 'c', 'a'),
            .m_data = std::move(loca),
        },
        {
            .m_tag = utilities::make_sfnt_tag('m', 'a', 'x', 'p'),
            .m_data = std::move(maxp),
        },
    };

    std::vector<std::uint8_t> sfnt{};
    push_be32(sfnt, 0x00010000U);
    push_be16(sfnt, static_cast<std::uint16_t>(tbls.size()));
    push_be16(sfnt, 64U);
    push_be16(sfnt, 2U);
    push_be16(sfnt, 48U);

    std::size_t off = 12U + (tbls.size() * 16U);
    for (const Tbl &tbl : tbls) {
        push_be32(sfnt, tbl.m_tag);
        push_be32(sfnt, 0U);
        push_be32(sfnt, static_cast<std::uint32_t>(off));
        push_be32(sfnt, static_cast<std::uint32_t>(tbl.m_data.size()));
        off += (tbl.m_data.size() + 3U) & ~std::size_t{
                                              3U,
                                          };
    }
    for (const Tbl &tbl : tbls) {
        sfnt.insert(sfnt.end(), tbl.m_data.begin(), tbl.m_data.end());
        while ((sfnt.size() % 4U) != 0U) {
            sfnt.push_back(0U);
        }
    }
    return sfnt;
}

[[nodiscard]] auto make_sample_pie_frame(bool hollow_doughnut) -> render::FrameList {
    kernel::ChartConfig cfg{};
    cfg.m_title = "Revenue € <Q4> & \"Net\"";
    cfg.m_theme_preset = kernel::ThemePreset::MIDNIGHT_PRO;
    kernel::PieChartOptions opts{};
    opts.m_inner_radius_ratio = hollow_doughnut ? 0.55 : 0.0;
    kernel::ChartPie chart(cfg, opts);
    chart.SetCenterLabels("€42.5k", "Ω +12%");
    const bool ADD1 = chart
                          .AddSlice(kernel::PieSliceSpec{
                              .m_label = "Alpha",
                              .m_value = 45.0,
                              .m_custom_color = std::nullopt,
                          })
                          .has_value();
    const bool ADD2 = chart
                          .AddSlice(kernel::PieSliceSpec{
                              .m_label = "Beta",
                              .m_value = 35.0,
                              .m_custom_color = std::nullopt,
                          })
                          .has_value();
    const bool ADD3 = chart
                          .AddSlice(kernel::PieSliceSpec{
                              .m_label = "Gamma",
                              .m_value = 20.0,
                              .m_custom_color = std::nullopt,
                          })
                          .has_value();

    const geometry::Viewport VIEWPORT = geometry::Viewport::Create(480.0, 320.0).value();
    render::FrameList frame(VIEWPORT);
    const bool BUILT = chart.BuildFrame(VIEWPORT, frame).has_value();
    (void)(ADD1 && ADD2 && ADD3 && BUILT);
    return frame;
}

void test_deflate_and_png_encoder(TestRunner &runner) {
    std::vector<std::uint8_t> repetitive(4096U, 0U);
    for (std::size_t idx = 0U; idx < repetitive.size(); ++idx) {
        repetitive.at(idx) = static_cast<std::uint8_t>((idx / 16U) % 8U);
    }

    const auto Z_BAL = utilities::compress_zlib(repetitive, utilities::DeflateLevel::BALANCED);
    runner.Check(Z_BAL.has_value(), "compress_zlib BALANCED succeeds");
    runner.Check(Z_BAL && Z_BAL->size() < repetitive.size() / 4U,
                 "compress_zlib achieves >4x compression on repetitive chart scanlines");
    runner.Check(Z_BAL && Z_BAL->at(0U) == 0x78U, "zlib header CMF == 0x78");

    const auto Z_CAP = utilities::compress_zlib(repetitive, utilities::DeflateLevel::BALANCED, 16U);
    runner.Check(!Z_CAP && Z_CAP.error() == utilities::DeflateError::OUTPUT_LIMIT_EXCEEDED,
                 "compress_zlib enforces max_output_bytes cap");

    std::vector<std::uint8_t> rgba(
        std::size_t{
            32U,
        } * 16U *
            4U,
        200U);
    const auto PNG = utilities::encode_png_rgba8(rgba, 32U, 16U);
    runner.Check(PNG.has_value(), "encode_png_rgba8 succeeds");
    if (PNG) {
        runner.Check(PNG->size() > 64U && PNG->at(0U) == 0x89U && PNG->at(1U) == 'P' &&
                         PNG->at(2U) == 'N' && PNG->at(3U) == 'G',
                     "PNG starts with valid 8-byte signature");
        const std::string AS_STR = bytes_to_string(*PNG);
        runner.Check(AS_STR.contains("IHDR"), "PNG contains IHDR");
        runner.Check(AS_STR.contains("sRGB"), "PNG contains sRGB");
        runner.Check(AS_STR.contains("pHYs"), "PNG contains pHYs");
        runner.Check(AS_STR.contains("IDAT"), "PNG contains IDAT");
        runner.Check(AS_STR.contains("IEND"), "PNG contains IEND");
    }

    const auto BAD_BUF = utilities::encode_png_rgba8(rgba, 33U, 16U);
    runner.Check(!BAD_BUF && BAD_BUF.error() == utilities::PngError::INVALID_BUFFER_SIZE,
                 "encode_png_rgba8 rejects mismatched buffer size");
}

void test_ttf_parser_and_subsetter(TestRunner &runner) {
    const std::vector<std::uint8_t> SYNTH_TTF = make_synthetic_unicode_ttf();
    const auto FONT_RES = utilities::TtfFont::LoadFromMemory(SYNTH_TTF);
    runner.Check(FONT_RES.has_value(), "Synthetic Unicode .ttf loads cleanly");

    if (FONT_RES) {
        const utilities::TtfFont &font = **FONT_RES;
        runner.Check(font.LookupGlyphId(U'A') == 1U, "cmap Format 12 maps 'A' -> 1");
        runner.Check(font.LookupGlyphId(U'\u20AC') == 2U, "cmap Format 12 maps '€' -> 2");
        runner.Check(font.LookupGlyphId(U'\u03A9') == 3U, "cmap Format 12 maps 'Ω' -> 3");

        const auto SIMPLE = font.ExtractGlyphOutline(1U);
        runner.Check(SIMPLE.has_value() && SIMPLE->m_contours.size() == 1U,
                     "Simple glyph outline extraction succeeds");
        const auto COMPOSITE = font.ExtractGlyphOutline(3U);
        runner.Check(COMPOSITE.has_value() && COMPOSITE->m_contours.size() == 1U,
                     "Composite glyph outline extraction resolves referenced component");

        const std::array<char32_t, 2U> USED{
            U'\u20AC',
            U'\u03A9',
        };
        const auto SUBSET = utilities::subset_ttf_font(font, USED);
        runner.Check(SUBSET.has_value(), "TrueType subsetter succeeds with composite closure");
        if (SUBSET) {
            // Re-parse the subsetted .ttf to verify 100% SFNT validity!
            const auto REPARSED = utilities::TtfFont::LoadFromMemory(SUBSET->m_ttf_bytes);
            runner.Check(REPARSED.has_value(), "Subsetted .ttf re-parses cleanly");
            if (REPARSED) {
                runner.Check((*REPARSED)->LookupGlyphId(U'\u20AC') != 0U,
                             "Subsetted .ttf retains Euro glyph");
                runner.Check((*REPARSED)->LookupGlyphId(U'\u03A9') != 0U,
                             "Subsetted .ttf retains composite Omega glyph");
                const auto SUB_COMP =
                    (*REPARSED)->ExtractGlyphOutline((*REPARSED)->LookupGlyphId(U'\u03A9'));
                runner.Check(SUB_COMP.has_value() && SUB_COMP->m_contours.size() == 1U,
                             "Subsetted composite glyph remaps component GID cleanly");
            }
        }
    }

    // Security tests: reject empty, OTF/CFF, truncated tables
    const std::array<std::uint8_t, 12U> OTF_MAGIC{
        'O',
        'T',
        'T',
        'O',
        0,
        1,
        0,
        0,
        0,
        0,
        0,
        0,
    };
    const auto OTF_RES = utilities::TtfFont::LoadFromMemory(OTF_MAGIC);
    runner.Check(!OTF_RES && OTF_RES.error() == utilities::FontError::UNSUPPORTED_FONT_FORMAT,
                 "Rejects CFF/OTF font cleanly");

    std::vector<std::uint8_t> trunc(SYNTH_TTF.begin(), SYNTH_TTF.begin() + 40);
    const auto TRUNC_RES = utilities::TtfFont::LoadFromMemory(trunc);
    runner.Check(!TRUNC_RES, "Rejects truncated .ttf cleanly");

    // Optional real system font smoke check when installed
    const std::string SYS_FONT = "/usr/share/fonts/Adwaita/AdwaitaMono-Regular.ttf";
    if (std::filesystem::exists(SYS_FONT)) {
        const auto REAL_FONT = utilities::TtfFont::LoadFromFile(SYS_FONT);
        runner.Check(REAL_FONT.has_value(), "Real system TrueType font parses cleanly");
        if (REAL_FONT) {
            const std::array<char32_t, 5U> CPS{
                U'A',
                U'0',
                U'%',
                U'\u03A9',
                U'\u20AC',
            };
            const auto REAL_SUB = utilities::subset_ttf_font(**REAL_FONT, CPS);
            runner.Check(REAL_SUB.has_value() &&
                             REAL_SUB->m_ttf_bytes.size() < (*REAL_FONT)->RawBytes().size(),
                         "Real system font subsets dramatically smaller than source");
        }
    }
}

void test_svg_pdf_png_exporters(TestRunner &runner) {
    const auto FONT = utilities::TtfFont::LoadFromMemory(make_synthetic_unicode_ttf()).value();
    const render::FrameList PIE_FRAME = make_sample_pie_frame(true);

    // 1. SVG Native + XML escaping + responsive + embedded subset + outline paths
    exporter::ExportOptions svg_opts{};
    svg_opts.m_title = "Revenue <script> & \"Test\"";
    svg_opts.m_description = "Accessible chart desc";
    svg_opts.m_svg_responsive = true;
    const auto SVG_NATIVE = exporter::ExportToSvg(PIE_FRAME, svg_opts);
    runner.Check(SVG_NATIVE.has_value(), "ExportToSvg native succeeds");
    if (SVG_NATIVE) {
        runner.Check(SVG_NATIVE->starts_with("<svg "), "SVG starts with <svg");
        runner.Check(!SVG_NATIVE->contains("<script>"), "SVG strictly XML-escapes <script> tags");
        runner.Check(SVG_NATIVE->contains("&lt;script&gt;"), "SVG contains escaped &lt;script&gt;");
        runner.Check(SVG_NATIVE->contains("viewBox=\"0 0 480 320\""),
                     "Responsive SVG emits viewBox");
        runner.Check(SVG_NATIVE->contains("<title>"), "SVG emits <title>");
    }

    svg_opts.m_font = FONT;
    svg_opts.m_svg_text_mode = exporter::SvgTextMode::EMBED_SUBSET_FONT;
    const auto SVG_EMBED = exporter::ExportToSvg(PIE_FRAME, svg_opts);
    runner.Check(SVG_EMBED.has_value() && SVG_EMBED->contains("data:font/ttf;base64,"),
                 "SVG EMBED_SUBSET_FONT embeds Base64 subset TTF");

    svg_opts.m_svg_text_mode = exporter::SvgTextMode::OUTLINE_PATHS;
    const auto SVG_PATHS = exporter::ExportToSvg(PIE_FRAME, svg_opts);
    runner.Check(SVG_PATHS.has_value() && !SVG_PATHS->contains("<text "),
                 "SVG OUTLINE_PATHS converts text to vector <path> outlines");

    // 2. PDF 1.7: Viewport tight bbox + A4 fit-to-page + Type0 Unicode + multi-page + deterministic
    exporter::ExportOptions pdf_opts{};
    pdf_opts.m_font = FONT;
    pdf_opts.m_deterministic = true;
    pdf_opts.m_pdf_page_size = exporter::PdfPageSize::VIEWPORT;
    pdf_opts.m_title = "Q4 (Report)";
    const auto PDF_VP_1 = exporter::ExportToPdf(PIE_FRAME, pdf_opts);
    const auto PDF_VP_2 = exporter::ExportToPdf(PIE_FRAME, pdf_opts);
    runner.Check(PDF_VP_1.has_value() && PDF_VP_2.has_value() && (*PDF_VP_1 == *PDF_VP_2),
                 "Deterministic PDF export is bit-for-bit reproducible");
    if (PDF_VP_1) {
        const std::string PDF_STR = bytes_to_string(*PDF_VP_1);
        runner.Check(PDF_STR.starts_with("%PDF-1.7"), "PDF starts with %PDF-1.7");
        runner.Check(PDF_STR.contains("/Subtype /Type0"), "PDF embeds Type0 Unicode font");
        runner.Check(PDF_STR.contains("/Subtype /CIDFontType2"), "PDF embeds CIDFontType2");
        runner.Check(PDF_STR.contains("/ToUnicode"), "PDF embeds /ToUnicode CMap");
        runner.Check(PDF_STR.contains("/MediaBox [0 0 360.00 240.00]"),
                     "PDF VIEWPORT defaults to exact tight bbox (480x320 @ 96dpi -> 360x240pt)");
        runner.Check(PDF_STR.contains("%%EOF"), "PDF ends with %%EOF");
    }

    pdf_opts.m_pdf_page_size = exporter::PdfPageSize::A4;
    pdf_opts.m_pdf_orientation = exporter::PdfOrientation::AUTO;
    const auto PDF_A4 = exporter::ExportToPdf(PIE_FRAME, pdf_opts);
    runner.Check(PDF_A4.has_value(), "PDF A4 fit-to-page succeeds");
    if (PDF_A4) {
        const std::string PDF_STR = bytes_to_string(*PDF_A4);
        runner.Check(PDF_STR.contains("/MediaBox [0 0 841.89 595.28]"),
                     "PDF A4 AUTO picks landscape for 480x320 chart");
    }

    exporter::PdfDocumentBuilder doc(pdf_opts);
    runner.Check(doc.AddFrame(PIE_FRAME).has_value() && doc.AddFrame(PIE_FRAME).has_value(),
                 "Multi-page PdfDocumentBuilder queues 2 frames");
    const auto PDF_MULTI = doc.Finalize();
    runner.Check(PDF_MULTI.has_value(), "Multi-page PDF finalizes cleanly");
    if (PDF_MULTI) {
        const std::string PDF_STR = bytes_to_string(*PDF_MULTI);
        runner.Check(PDF_STR.contains("/Count 2"), "Multi-page PDF records /Count 2");
    }

    // 3. PNG RasterRenderer + HiDPI + transparent background + pixel coverage + ExportChart theme
    // override
    exporter::ExportOptions png_opts{};
    png_opts.m_font = FONT;
    png_opts.m_scale = 2.0;
    png_opts.m_transparent_background = true;

    exporter::RasterRenderer raster(png_opts);
    runner.Check(PIE_FRAME.ReplayTo(raster).has_value(), "RasterRenderer replays doughnut frame");
    runner.Check(raster.PixelWidth() == 960U && raster.PixelHeight() == 640U,
                 "HiDPI 2x PNG scales 480x320 -> 960x640");
    // Top-left corner (0,0) should remain transparent (alpha==0) under m_transparent_background
    runner.Check(raster.Pixels().subspan(3U, 1U).front() == 0U,
                 "Transparent background leaves corner alpha == 0");

    const auto PNG_BYTES = exporter::ExportToPng(PIE_FRAME, png_opts);
    runner.Check(PNG_BYTES.has_value() && PNG_BYTES->size() > 100U, "ExportToPng 2x succeeds");

    // DoS / pixel-bomb rejection
    exporter::ExportOptions bomb_opts{};
    bomb_opts.m_scale = 16.0;
    bomb_opts.m_max_pixel_dim = 2048U;
    const auto BOMB_RES = exporter::ExportToPng(PIE_FRAME, bomb_opts);
    runner.Check(!BOMB_RES && BOMB_RES.error() == exporter::ExportError::OUTPUT_LIMIT_EXCEEDED,
                 "ExportToPng rejects oversized raster dimensions");

    // ExportChart temporary theme override leaves live chart theme untouched
    kernel::ChartConfig candle_cfg{};
    candle_cfg.m_title = "BTC 3D";
    candle_cfg.m_theme_preset = kernel::ThemePreset::MIDNIGHT_PRO;
    candle_cfg.m_projection_3d.m_dimension = kernel::RenderDimension::DIM_3D;
    kernel::ChartCandlestick candle_chart(candle_cfg);
    runner.Check(candle_chart
                     .AppendSample(kernel::OhlcSample{
                         .m_open = 100.0,
                         .m_high = 112.0,
                         .m_low = 96.0,
                         .m_close = 108.0,
                         .m_label = "D1",
                     })
                     .has_value(),
                 "Append candle D1");
    runner.Check(candle_chart
                     .AppendSample(kernel::OhlcSample{
                         .m_open = 108.0,
                         .m_high = 115.0,
                         .m_low = 102.0,
                         .m_close = 104.0,
                         .m_label = "D2",
                     })
                     .has_value(),
                 "Append candle D2");

    exporter::ExportOptions theme_opts{};
    theme_opts.m_theme_override = kernel::ThemePreset::CLINICAL_LIGHT;
    const geometry::Viewport SMALL_VP = geometry::Viewport::Create(320.0, 200.0).value();
    const auto LIGHT_PNG =
        exporter::ExportChart(candle_chart, SMALL_VP, exporter::ExportFormat::PNG, theme_opts);
    runner.Check(LIGHT_PNG.has_value(), "ExportChart with print theme override succeeds");
    runner.Check(candle_chart.GetConfig().m_theme_preset == kernel::ThemePreset::MIDNIGHT_PRO,
                 "ExportChart restores original chart theme after export");

    // ExportToFile smoke test in temp directory
    const std::filesystem::path TMP_SVG =
        std::filesystem::temp_directory_path() / "chartplus_test_export.svg";
    const auto FILE_RES =
        exporter::ExportToFile(PIE_FRAME, TMP_SVG.string(), exporter::ExportFormat::SVG);
    runner.Check(FILE_RES.has_value() && std::filesystem::exists(TMP_SVG) &&
                     std::filesystem::file_size(TMP_SVG) > 100U,
                 "ExportToFile writes non-empty SVG file");
    std::error_code rm_ec{};
    std::filesystem::remove(TMP_SVG, rm_ec);
}

}  // namespace

int main() {
    try {
        TestRunner runner;
        test_deflate_and_png_encoder(runner);
        test_ttf_parser_and_subsetter(runner);
        test_svg_pdf_png_exporters(runner);
        return runner.Report("chartplus_export_tests");
    } catch (...) {
        return 1;
    }
}
