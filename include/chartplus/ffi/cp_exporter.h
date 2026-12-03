// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ffi/cp_exporter.h
// Purpose:     Flat C11 ABI for TrueType fonts and SVG/PDF/PNG chart export
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#ifndef CHARTPLUS_FFI_CP_EXPORTER_H
#define CHARTPLUS_FFI_CP_EXPORTER_H

// SPDX-License-Identifier: Apache-2.0

/**
 * @file cp_exporter.h
 * @brief Flat C11 ABI for zero-dependency SVG, PDF 1.7, and PNG export with
 *        full Unicode TrueType (.ttf) font loading and subsetting.
 *
 * @details
 * Designed for native C/C++/Rust/Go/Python hosts and Emscripten WebAssembly
 * (`chartplusjs`). Export outputs are returned via opaque @ref CpExportBufferHandle
 * objects so callers can read bytes zero-copy and free them safely across DLL/WASM
 * allocator boundaries.
 */

#include "chartplus/ffi/cp_export.h"
#include "chartplus/ffi/cp_render.h"
#include "chartplus/ffi/cp_status.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

CP_EXTERN_C_BEGIN

/** @brief Opaque immutable TrueType (.ttf) font face handle (thread-safe). */
CP_DEFINE_HANDLE(CpFontFaceHandle);

/** @brief Opaque owned byte buffer holding exported SVG, PDF, or PNG data. */
CP_DEFINE_HANDLE(CpExportBufferHandle);

/** @brief Opaque multi-page PDF 1.7 document builder handle. */
CP_DEFINE_HANDLE(CpPdfDocumentHandle);

/** @brief Output format selector for file and buffer export functions. */
typedef enum CpExportFormat {
    CP_EXPORT_FORMAT_SVG = 0, /**< UTF-8 Scalable Vector Graphics. */
    CP_EXPORT_FORMAT_PDF = 1, /**< Vector PDF 1.7 with optional CIDFontType2 Unicode subset. */
    CP_EXPORT_FORMAT_PNG = 2, /**< Anti-aliased RGBA8 PNG bitmap. */
    CP_EXPORT_FORMAT_MAX_ENUM = 0x7FFFFFFF
} CpExportFormat;

/** @brief Text serialization mode for SVG export. */
typedef enum CpSvgTextMode {
    CP_SVG_TEXT_NATIVE = 0,        /**< Standard `<text>` elements. */
    CP_SVG_TEXT_EMBED_FONT = 1,    /**< `<text>` + inline Base64 subsetted `.ttf` `@font-face`. */
    CP_SVG_TEXT_OUTLINE_PATHS = 2, /**< Convert TrueType glyphs to exact `<path>` outlines. */
    CP_SVG_TEXT_MAX_ENUM = 0x7FFFFFFF
} CpSvgTextMode;

/** @brief Physical page size mode for PDF 1.7 export. */
typedef enum CpPdfPageSize {
    CP_PDF_PAGE_VIEWPORT = 0,  /**< Tight bounding box matching viewport dimensions (default). */
    CP_PDF_PAGE_A4 = 1,        /**< ISO A4 (210 x 297 mm) fit-to-page. */
    CP_PDF_PAGE_LETTER = 2,    /**< US Letter (8.5 x 11 in) fit-to-page. */
    CP_PDF_PAGE_CUSTOM_MM = 3, /**< Custom dimensions in millimeters. */
    CP_PDF_PAGE_MAX_ENUM = 0x7FFFFFFF
} CpPdfPageSize;

/** @brief Page orientation for fixed-size PDF sheets. */
typedef enum CpPdfOrientation {
    CP_PDF_ORIENT_AUTO = 0,      /**< Landscape when chart width > height, else portrait. */
    CP_PDF_ORIENT_PORTRAIT = 1,  /**< Shorter edge horizontal. */
    CP_PDF_ORIENT_LANDSCAPE = 2, /**< Longer edge horizontal. */
    CP_PDF_ORIENT_MAX_ENUM = 0x7FFFFFFF
} CpPdfOrientation;

/** @brief Compression preset for PNG IDAT and PDF FlateDecode streams. */
typedef enum CpDeflateLevel {
    CP_DEFLATE_STORE_ONLY = 0, /**< Uncompressed stored blocks. */
    CP_DEFLATE_FAST = 1,       /**< Fast LZ77 fixed-Huffman compression. */
    CP_DEFLATE_BALANCED = 2,   /**< Balanced LZ77 fixed-Huffman compression (default). */
    CP_DEFLATE_MAX_ENUM = 0x7FFFFFFF
} CpDeflateLevel;

/** @brief Unified export configuration passed to SVG, PDF, and PNG export functions. */
typedef struct CpExportOptions {
    double m_scale;                /**< PNG HiDPI scale multiplier (default 1.0). */
    double m_dpi;                  /**< Logical DPI (default 96.0). */
    bool m_transparent_background; /**< Skip opaque Clear background in SVG/PNG. */
    bool m_deterministic;          /**< Omit wall-clock timestamps for reproducible output. */
    bool m_compress_pdf;           /**< Compress PDF streams with FlateDecode. */
    bool m_svg_responsive;         /**< Emit viewBox-only SVG without fixed pixel width/height. */
    bool m_linear_alpha_blend;     /**< Gamma-correct sRGB<->linear alpha blending in PNG. */
    uint8_t m_float_precision;     /**< Decimal digits in SVG/PDF coordinates (0..6). */
    CpDeflateLevel m_compression;  /**< Compression preset. */
    CpSvgTextMode m_svg_text_mode; /**< SVG text serialization mode. */
    CpPdfPageSize m_pdf_page_size; /**< PDF page size selector. */
    CpPdfOrientation m_pdf_orient; /**< PDF page orientation selector. */
    double m_pdf_margin_mm;        /**< Page margin in millimeters for fixed PDF pages. */
    double m_pdf_custom_width_mm;  /**< Custom PDF width in mm (when CP_PDF_PAGE_CUSTOM_MM). */
    double m_pdf_custom_height_mm; /**< Custom PDF height in mm (when CP_PDF_PAGE_CUSTOM_MM). */
    uint32_t m_max_pixel_dim;      /**< Hard safety cap on PNG width/height in pixels. */
    size_t m_max_output_bytes;     /**< Hard safety cap on output buffer bytes. */
    CpFontFaceHandle m_font;       /**< Optional borrowed TrueType font handle (NULL = fallback). */
    const char *m_font_family;     /**< Optional CSS font-family for SVG native text. */
    const char *m_title;           /**< Optional UTF-8 title metadata. */
    const char *m_description;     /**< Optional UTF-8 description/subject metadata. */
    const char *m_author;          /**< Optional UTF-8 PDF author metadata. */
} CpExportOptions;

/** @brief Returns a CpExportOptions struct populated with safe, high-quality defaults. */
CP_API CpExportOptions CP_CALL CpDefaultExportOptions(void);

/* ------------------------------------------------------------------------- */
/* TrueType Font Face Lifecycle                                              */
/* ------------------------------------------------------------------------- */

/** @brief Parses a TrueType (.ttf) font from an in-memory byte buffer. */
CP_API CpStatus CP_CALL CpFontFaceCreateFromMemory(const uint8_t *ttf_bytes,
                                                   size_t byte_length,
                                                   CpFontFaceHandle *out_font);

/** @brief Reads and parses a TrueType (.ttf) font from a filesystem path. */
CP_API CpStatus CP_CALL CpFontFaceCreateFromFile(const char *file_path, CpFontFaceHandle *out_font);

/** @brief Releases a CpFontFaceHandle (safe to call with NULL). */
CP_API void CP_CALL CpFontFaceDestroy(CpFontFaceHandle font);

/* ------------------------------------------------------------------------- */
/* Owned Export Byte Buffer Inspection                                       */
/* ------------------------------------------------------------------------- */

/** @brief Returns a read-only pointer to the exported bytes (NULL if handle is NULL/empty). */
CP_API const uint8_t *CP_CALL CpExportBufferGetData(CpExportBufferHandle buffer);

/** @brief Returns the byte length of the exported buffer (0 if handle is NULL). */
CP_API size_t CP_CALL CpExportBufferGetSize(CpExportBufferHandle buffer);

/** @brief Frees an exported byte buffer handle (safe to call with NULL). */
CP_API void CP_CALL CpExportBufferDestroy(CpExportBufferHandle buffer);

/* ------------------------------------------------------------------------- */
/* Single-Frame SVG / PDF / PNG Export                                       */
/* ------------------------------------------------------------------------- */

/** @brief Exports a compiled FrameList into a UTF-8 SVG byte buffer. */
CP_API CpStatus CP_CALL CpExportFrameToSvg(CpFrameListHandle frame,
                                           const CpExportOptions *options,
                                           CpExportBufferHandle *out_buffer);

/** @brief Exports a compiled FrameList into a vector PDF 1.7 byte buffer. */
CP_API CpStatus CP_CALL CpExportFrameToPdf(CpFrameListHandle frame,
                                           const CpExportOptions *options,
                                           CpExportBufferHandle *out_buffer);

/** @brief Rasterizes and exports a compiled FrameList into a PNG byte buffer. */
CP_API CpStatus CP_CALL CpExportFrameToPng(CpFrameListHandle frame,
                                           const CpExportOptions *options,
                                           CpExportBufferHandle *out_buffer);

/** @brief Exports a compiled FrameList directly to a file in SVG, PDF, or PNG format. */
CP_API CpStatus CP_CALL CpExportFrameToFile(CpFrameListHandle frame,
                                            const char *file_path,
                                            CpExportFormat format,
                                            const CpExportOptions *options);

/* ------------------------------------------------------------------------- */
/* Multi-Page PDF Document Builder                                           */
/* ------------------------------------------------------------------------- */

/** @brief Creates a multi-page PDF document builder sharing one subsetted font across pages. */
CP_API CpStatus CP_CALL CpPdfDocumentCreate(const CpExportOptions *options,
                                            CpPdfDocumentHandle *out_doc);

/** @brief Appends a compiled FrameList as the next page in the PDF document. */
CP_API CpStatus CP_CALL CpPdfDocumentAddFrame(CpPdfDocumentHandle doc, CpFrameListHandle frame);

/** @brief Finalizes all queued pages into an owned PDF byte buffer. */
CP_API CpStatus CP_CALL CpPdfDocumentFinalize(CpPdfDocumentHandle doc,
                                              CpExportBufferHandle *out_buffer);

/** @brief Releases a CpPdfDocumentHandle (safe to call with NULL). */
CP_API void CP_CALL CpPdfDocumentDestroy(CpPdfDocumentHandle doc);

CP_EXTERN_C_END

#endif /* CHARTPLUS_FFI_CP_EXPORTER_H */
