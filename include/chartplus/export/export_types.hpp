// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/export/export_types.hpp
// Purpose:     Shared types, options, errors, and streaming sink for exporters
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/kernel/theme.hpp"
#include "chartplus/utilities/deflate.hpp"
#include "chartplus/utilities/ttf_font.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <string>

namespace chartplus::exporter {

/// @brief Supported headless chart export formats.
enum class ExportFormat : std::uint8_t {
    SVG = 0,  ///< Scalable Vector Graphics (UTF-8 XML).
    PDF = 1,  ///< Portable Document Format 1.7 (vector + optional embedded TTF subset).
    PNG = 2,  ///< Portable Network Graphics (anti-aliased RGBA8 raster).
};

/// @brief Error codes returned by SVG, PDF, PNG, and file export operations.
enum class ExportError : std::uint8_t {
    INVALID_VIEWPORT = 0,       ///< Frame viewport dimensions were non-positive or non-finite.
    INVALID_OPTIONS = 1,        ///< Export options (scale, DPI, margins, page size) were invalid.
    RENDER_FAILURE = 2,         ///< FrameList replay encountered malformed geometry or state.
    FONT_ERROR = 3,             ///< TrueType font parsing, glyph lookup, or subsetting failed.
    COMPRESSION_FAILED = 4,     ///< Internal zlib/DEFLATE compression failed.
    OUTPUT_LIMIT_EXCEEDED = 5,  ///< Output buffer or pixel grid exceeded safety caps.
    FILE_IO_FAILED = 6,         ///< Failed to open, write, or flush output file.
    EMPTY_DOCUMENT = 7,         ///< Multi-page PDF finalized with zero pages added.
};

/// @brief Controls how text labels are serialized inside exported SVG documents.
enum class SvgTextMode : std::uint8_t {
    NATIVE_TEXT = 0,        ///< Standard selectable `<text>` elements using CSS `font-family`.
    EMBED_SUBSET_FONT = 1,  ///< `<text>` elements + inline Base64 subsetted `.ttf` `@font-face`.
    OUTLINE_PATHS = 2,      ///< Converts TrueType glyphs directly into exact `<path>` outlines.
};

/// @brief Physical page size selection for PDF export.
enum class PdfPageSize : std::uint8_t {
    VIEWPORT = 0,   ///< Tight bounding box matching chart viewport dimensions (default).
    A4 = 1,         ///< ISO A4 (210 x 297 mm) with aspect-preserving fit-to-page.
    LETTER = 2,     ///< US Letter (8.5 x 11 in) with aspect-preserving fit-to-page.
    CUSTOM_MM = 3,  ///< Caller-specified dimensions in millimeters.
};

/// @brief Page orientation for fixed-size PDF sheets (A4, Letter, Custom).
enum class PdfOrientation : std::uint8_t {
    AUTO = 0,       ///< Picks landscape when chart width > height, otherwise portrait.
    PORTRAIT = 1,   ///< Shorter edge horizontal.
    LANDSCAPE = 2,  ///< Longer edge horizontal.
};

/// @brief Optional streaming output sink for writing large exports without extra copies.
class IExportSink {
public:
    IExportSink() = default;
    virtual ~IExportSink() = default;

    IExportSink(const IExportSink &) = delete;
    IExportSink &operator=(const IExportSink &) = delete;
    IExportSink(IExportSink &&) = delete;
    IExportSink &operator=(IExportSink &&) = delete;

    [[nodiscard]] virtual auto Write(std::span<const std::uint8_t> bytes)
        -> std::expected<void, ExportError> = 0;
};

/// @brief Unified configuration options for SVG, PDF, and PNG export.
struct ExportOptions {
    double m_scale = 1.0;  ///< Raster DPI scale multiplier (PNG: 1.0, 2.0, 3.0).
    double m_dpi = 96.0;   ///< Logical CSS DPI (affects PDF viewport pt & PNG pHYs).
    bool m_transparent_background = false;  ///< Omits opaque Clear background in SVG/PNG.
    bool m_deterministic = false;           ///< Omits wall-clock metadata for reproducible hashes.
    bool m_compress_pdf = true;             ///< Applies FlateDecode compression to PDF streams.
    bool m_svg_responsive = false;          ///< Emits viewBox-only SVG without fixed width/height.
    bool m_linear_alpha_blend = true;       ///< Gamma-correct sRGB<->linear blending in PNG.
    std::uint8_t m_float_precision = 2U;    ///< Decimal digits in SVG/PDF coordinates (0..6).
    utilities::DeflateLevel m_compression = utilities::DeflateLevel::BALANCED;
    SvgTextMode m_svg_text_mode = SvgTextMode::NATIVE_TEXT;
    PdfPageSize m_pdf_page_size = PdfPageSize::VIEWPORT;
    PdfOrientation m_pdf_orientation = PdfOrientation::AUTO;
    double m_pdf_margin_mm = 10.0;          ///< Margin on A4/Letter/Custom PDF pages.
    double m_pdf_custom_width_mm = 210.0;   ///< Custom PDF sheet width in mm.
    double m_pdf_custom_height_mm = 297.0;  ///< Custom PDF sheet height in mm.
    std::uint32_t m_max_pixel_dim = 8192U;  ///< Hard safety cap on PNG width/height in pixels.
    std::size_t m_max_output_bytes = 64U * 1024U * 1024U;  ///< Hard safety cap on output size.
    std::shared_ptr<const utilities::TtfFont> m_font{};    ///< Optional full-Unicode TrueType font.
    std::string m_font_family{"sans-serif"};  ///< CSS font-family stack for SVG native text.
    std::string m_title{};                    ///< Document/chart title metadata.
    std::string m_description{};              ///< Accessible SVG `<desc>` / PDF `/Subject`.
    std::string m_author{};                   ///< PDF `/Author` metadata.
    std::optional<kernel::ThemePreset> m_theme_override{};  ///< Temporary theme for print export.
};

}  // namespace chartplus::exporter
