// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ffi/cp_exporter.cpp
// Purpose:     Flat C11 ABI implementation for TrueType fonts and SVG/PDF/PNG
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ffi/cp_exporter.h"

#include "ffi/ffi_bridge.hpp"

#include "chartplus/export/export_types.hpp"
#include "chartplus/export/pdf_exporter.hpp"
#include "chartplus/export/png_exporter.hpp"
#include "chartplus/export/svg_exporter.hpp"
#include "chartplus/utilities/ttf_font.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

struct CpFontFaceHandle_T {
    std::shared_ptr<const chartplus::utilities::TtfFont> m_font;
};

struct CpExportBufferHandle_T {
    std::vector<std::uint8_t> m_bytes;
};

struct CpPdfDocumentHandle_T {
    explicit CpPdfDocumentHandle_T(chartplus::exporter::ExportOptions options)
        : m_builder(std::move(options)) {}

    chartplus::exporter::PdfDocumentBuilder m_builder;
};

namespace {

using chartplus::exporter::ExportError;
using chartplus::exporter::ExportFormat;
using chartplus::exporter::ExportOptions;
using chartplus::exporter::PdfOrientation;
using chartplus::exporter::PdfPageSize;
using chartplus::exporter::SvgTextMode;
using chartplus::ffi_internal::copy_bounded_c_string;
using chartplus::ffi_internal::guard_ffi_call;
using chartplus::ffi_internal::record_error;
using chartplus::utilities::DeflateLevel;
using chartplus::utilities::FontError;

[[nodiscard]] auto map_font_error(FontError err) noexcept -> CpStatus {
    switch (err) {
        case FontError::EMPTY_DATA:
            return record_error(CP_STATUS_EMPTY_DATA, "TrueType font input was empty.");
        case FontError::FILE_IO_FAILED:
            return record_error(CP_STATUS_INVALID_ARGUMENT, "Failed to read TrueType font file.");
        case FontError::SIZE_LIMIT_EXCEEDED:
        case FontError::GLYPH_LIMIT_EXCEEDED:
            return record_error(CP_STATUS_OUT_OF_RANGE, "TrueType font exceeded safety limits.");
        case FontError::UNSUPPORTED_FONT_FORMAT:
            return record_error(CP_STATUS_UNSUPPORTED_OPERATION,
                                "Unsupported font format (expected TrueType glyf .ttf).");
        case FontError::CORRUPT_TABLE:
        case FontError::MISSING_REQUIRED_TABLE:
            return record_error(CP_STATUS_INVALID_ARGUMENT,
                                "Malformed or incomplete TrueType font table.");
    }
    return record_error(CP_STATUS_INTERNAL_ERROR, "Unknown TrueType font error.");
}

[[nodiscard]] auto map_export_error(ExportError err) noexcept -> CpStatus {
    switch (err) {
        case ExportError::INVALID_VIEWPORT:
            return record_error(CP_STATUS_GEOMETRY_ERROR, "Frame viewport is invalid for export.");
        case ExportError::INVALID_OPTIONS:
            return record_error(CP_STATUS_INVALID_ARGUMENT, "Export options are out of range.");
        case ExportError::RENDER_FAILURE:
            return record_error(CP_STATUS_RENDER_ERROR, "Frame replay failed during export.");
        case ExportError::FONT_ERROR:
            return record_error(CP_STATUS_INVALID_ARGUMENT,
                                "TrueType font error encountered during export.");
        case ExportError::COMPRESSION_FAILED:
            return record_error(CP_STATUS_INTERNAL_ERROR, "Stream compression failed.");
        case ExportError::OUTPUT_LIMIT_EXCEEDED:
            return record_error(CP_STATUS_OUT_OF_RANGE,
                                "Export output or raster size exceeded safety cap.");
        case ExportError::FILE_IO_FAILED:
            return record_error(CP_STATUS_INVALID_ARGUMENT, "Failed to write export file.");
        case ExportError::EMPTY_DOCUMENT:
            return record_error(CP_STATUS_EMPTY_DATA, "PDF document contains zero pages.");
    }
    return record_error(CP_STATUS_INTERNAL_ERROR, "Unknown export error.");
}

[[nodiscard]] auto to_cpp_export_options(const CpExportOptions *raw_opts)
    -> std::expected<ExportOptions, CpStatus> {
    if (raw_opts == nullptr) {
        return ExportOptions{};
    }

    ExportOptions opts{};
    opts.m_scale = raw_opts->m_scale;
    opts.m_dpi = raw_opts->m_dpi;
    opts.m_transparent_background = raw_opts->m_transparent_background;
    opts.m_deterministic = raw_opts->m_deterministic;
    opts.m_compress_pdf = raw_opts->m_compress_pdf;
    opts.m_svg_responsive = raw_opts->m_svg_responsive;
    opts.m_linear_alpha_blend = raw_opts->m_linear_alpha_blend;
    opts.m_float_precision = raw_opts->m_float_precision;
    opts.m_pdf_margin_mm = raw_opts->m_pdf_margin_mm;
    opts.m_pdf_custom_width_mm = raw_opts->m_pdf_custom_width_mm;
    opts.m_pdf_custom_height_mm = raw_opts->m_pdf_custom_height_mm;
    opts.m_max_pixel_dim = raw_opts->m_max_pixel_dim;
    opts.m_max_output_bytes = raw_opts->m_max_output_bytes;

    switch (raw_opts->m_compression) {
        case CP_DEFLATE_STORE_ONLY:
            opts.m_compression = DeflateLevel::STORE_ONLY;
            break;
        case CP_DEFLATE_FAST:
            opts.m_compression = DeflateLevel::FAST;
            break;
        case CP_DEFLATE_BALANCED:
            opts.m_compression = DeflateLevel::BALANCED;
            break;
        default:
            return std::unexpected(
                record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpDeflateLevel enumerator."));
    }

    switch (raw_opts->m_svg_text_mode) {
        case CP_SVG_TEXT_NATIVE:
            opts.m_svg_text_mode = SvgTextMode::NATIVE_TEXT;
            break;
        case CP_SVG_TEXT_EMBED_FONT:
            opts.m_svg_text_mode = SvgTextMode::EMBED_SUBSET_FONT;
            break;
        case CP_SVG_TEXT_OUTLINE_PATHS:
            opts.m_svg_text_mode = SvgTextMode::OUTLINE_PATHS;
            break;
        default:
            return std::unexpected(
                record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpSvgTextMode enumerator."));
    }

    switch (raw_opts->m_pdf_page_size) {
        case CP_PDF_PAGE_VIEWPORT:
            opts.m_pdf_page_size = PdfPageSize::VIEWPORT;
            break;
        case CP_PDF_PAGE_A4:
            opts.m_pdf_page_size = PdfPageSize::A4;
            break;
        case CP_PDF_PAGE_LETTER:
            opts.m_pdf_page_size = PdfPageSize::LETTER;
            break;
        case CP_PDF_PAGE_CUSTOM_MM:
            opts.m_pdf_page_size = PdfPageSize::CUSTOM_MM;
            break;
        default:
            return std::unexpected(
                record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpPdfPageSize enumerator."));
    }

    switch (raw_opts->m_pdf_orient) {
        case CP_PDF_ORIENT_AUTO:
            opts.m_pdf_orientation = PdfOrientation::AUTO;
            break;
        case CP_PDF_ORIENT_PORTRAIT:
            opts.m_pdf_orientation = PdfOrientation::PORTRAIT;
            break;
        case CP_PDF_ORIENT_LANDSCAPE:
            opts.m_pdf_orientation = PdfOrientation::LANDSCAPE;
            break;
        default:
            return std::unexpected(
                record_error(CP_STATUS_INVALID_ARGUMENT, "Invalid CpPdfOrientation enumerator."));
    }

    if (raw_opts->m_font != nullptr) {
        opts.m_font = raw_opts->m_font->m_font;
    }

    if (raw_opts->m_font_family != nullptr) {
        auto fam = copy_bounded_c_string(raw_opts->m_font_family);
        if (!fam) {
            return std::unexpected(fam.error());
        }
        if (!fam->empty()) {
            opts.m_font_family = std::move(*fam);
        }
    }
    if (raw_opts->m_title != nullptr) {
        auto title = copy_bounded_c_string(raw_opts->m_title);
        if (!title) {
            return std::unexpected(title.error());
        }
        opts.m_title = std::move(*title);
    }
    if (raw_opts->m_description != nullptr) {
        auto desc = copy_bounded_c_string(raw_opts->m_description);
        if (!desc) {
            return std::unexpected(desc.error());
        }
        opts.m_description = std::move(*desc);
    }
    if (raw_opts->m_author != nullptr) {
        auto author = copy_bounded_c_string(raw_opts->m_author);
        if (!author) {
            return std::unexpected(author.error());
        }
        opts.m_author = std::move(*author);
    }

    return opts;
}

}  // namespace

extern "C" {

CP_API CpExportOptions CP_CALL CpDefaultExportOptions(void) {
    return CpExportOptions{
        .m_scale = 1.0,
        .m_dpi = 96.0,
        .m_transparent_background = false,
        .m_deterministic = false,
        .m_compress_pdf = true,
        .m_svg_responsive = false,
        .m_linear_alpha_blend = true,
        .m_float_precision = 2U,
        .m_compression = CP_DEFLATE_BALANCED,
        .m_svg_text_mode = CP_SVG_TEXT_NATIVE,
        .m_pdf_page_size = CP_PDF_PAGE_VIEWPORT,
        .m_pdf_orient = CP_PDF_ORIENT_AUTO,
        .m_pdf_margin_mm = 10.0,
        .m_pdf_custom_width_mm = 210.0,
        .m_pdf_custom_height_mm = 297.0,
        .m_max_pixel_dim = 8192U,
        .m_max_output_bytes =
            std::size_t{
                64U,
            } *
            1024U * 1024U,
        .m_font = nullptr,
        .m_font_family = "sans-serif",
        .m_title = nullptr,
        .m_description = nullptr,
        .m_author = nullptr,
    };
}

CP_API CpStatus CP_CALL CpFontFaceCreateFromMemory(const uint8_t *ttf_bytes,
                                                   size_t byte_length,
                                                   CpFontFaceHandle *out_font) {
    return guard_ffi_call([&] -> CpStatus {
        if (ttf_bytes == nullptr || out_font == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "ttf_bytes and out_font must be non-NULL.");
        }
        *out_font = nullptr;
        auto font_res = chartplus::utilities::TtfFont::LoadFromMemory(
            std::span<const std::uint8_t>{ttf_bytes, byte_length});
        if (!font_res) {
            return map_font_error(font_res.error());
        }
        auto handle = std::make_unique<CpFontFaceHandle_T>();
        handle->m_font = std::move(*font_res);
        *out_font = handle.release();
        return CP_STATUS_OK;
    });
}

CP_API CpStatus CP_CALL CpFontFaceCreateFromFile(const char *file_path,
                                                 CpFontFaceHandle *out_font) {
    return guard_ffi_call([&] -> CpStatus {
        if (file_path == nullptr || out_font == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "file_path and out_font must be non-NULL.");
        }
        *out_font = nullptr;
        auto path_res = copy_bounded_c_string(file_path);
        if (!path_res) {
            return path_res.error();
        }
        auto font_res = chartplus::utilities::TtfFont::LoadFromFile(*path_res);
        if (!font_res) {
            return map_font_error(font_res.error());
        }
        auto handle = std::make_unique<CpFontFaceHandle_T>();
        handle->m_font = std::move(*font_res);
        *out_font = handle.release();
        return CP_STATUS_OK;
    });
}

CP_API void CP_CALL CpFontFaceDestroy(CpFontFaceHandle font) {
    const std::unique_ptr<CpFontFaceHandle_T> OWNER(font);
}

CP_API const uint8_t *CP_CALL CpExportBufferGetData(CpExportBufferHandle buffer) {
    if (buffer == nullptr || buffer->m_bytes.empty()) {
        return nullptr;
    }
    return buffer->m_bytes.data();
}

CP_API size_t CP_CALL CpExportBufferGetSize(CpExportBufferHandle buffer) {
    if (buffer == nullptr) {
        return 0U;
    }
    return buffer->m_bytes.size();
}

CP_API void CP_CALL CpExportBufferDestroy(CpExportBufferHandle buffer) {
    const std::unique_ptr<CpExportBufferHandle_T> OWNER(buffer);
}

CP_API CpStatus CP_CALL CpExportFrameToSvg(CpFrameListHandle frame,
                                           const CpExportOptions *options,
                                           CpExportBufferHandle *out_buffer) {
    return guard_ffi_call([&] -> CpStatus {
        if (frame == nullptr || out_buffer == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "frame and out_buffer must be non-NULL.");
        }
        *out_buffer = nullptr;
        auto opts_res = to_cpp_export_options(options);
        if (!opts_res) {
            return opts_res.error();
        }
        auto svg_res = chartplus::exporter::ExportToSvg(frame->m_frame, *opts_res);
        if (!svg_res) {
            return map_export_error(svg_res.error());
        }
        auto handle = std::make_unique<CpExportBufferHandle_T>();
        handle->m_bytes.resize(svg_res->size());
        for (std::size_t idx = 0U; idx < svg_res->size(); ++idx) {
            handle->m_bytes.at(idx) = static_cast<std::uint8_t>(svg_res->at(idx));
        }
        *out_buffer = handle.release();
        return CP_STATUS_OK;
    });
}

CP_API CpStatus CP_CALL CpExportFrameToPdf(CpFrameListHandle frame,
                                           const CpExportOptions *options,
                                           CpExportBufferHandle *out_buffer) {
    return guard_ffi_call([&] -> CpStatus {
        if (frame == nullptr || out_buffer == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "frame and out_buffer must be non-NULL.");
        }
        *out_buffer = nullptr;
        auto opts_res = to_cpp_export_options(options);
        if (!opts_res) {
            return opts_res.error();
        }
        auto pdf_res = chartplus::exporter::ExportToPdf(frame->m_frame, *opts_res);
        if (!pdf_res) {
            return map_export_error(pdf_res.error());
        }
        auto handle = std::make_unique<CpExportBufferHandle_T>();
        handle->m_bytes = std::move(*pdf_res);
        *out_buffer = handle.release();
        return CP_STATUS_OK;
    });
}

CP_API CpStatus CP_CALL CpExportFrameToPng(CpFrameListHandle frame,
                                           const CpExportOptions *options,
                                           CpExportBufferHandle *out_buffer) {
    return guard_ffi_call([&] -> CpStatus {
        if (frame == nullptr || out_buffer == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "frame and out_buffer must be non-NULL.");
        }
        *out_buffer = nullptr;
        auto opts_res = to_cpp_export_options(options);
        if (!opts_res) {
            return opts_res.error();
        }
        auto png_res = chartplus::exporter::ExportToPng(frame->m_frame, *opts_res);
        if (!png_res) {
            return map_export_error(png_res.error());
        }
        auto handle = std::make_unique<CpExportBufferHandle_T>();
        handle->m_bytes = std::move(*png_res);
        *out_buffer = handle.release();
        return CP_STATUS_OK;
    });
}

CP_API CpStatus CP_CALL CpExportFrameToFile(CpFrameListHandle frame,
                                            const char *file_path,
                                            CpExportFormat format,
                                            const CpExportOptions *options) {
    return guard_ffi_call([&] -> CpStatus {
        if (frame == nullptr || file_path == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "frame and file_path must be non-NULL.");
        }
        auto path_res = copy_bounded_c_string(file_path);
        if (!path_res) {
            return path_res.error();
        }
        auto opts_res = to_cpp_export_options(options);
        if (!opts_res) {
            return opts_res.error();
        }
        ExportFormat cpp_fmt = ExportFormat::SVG;
        switch (format) {
            case CP_EXPORT_FORMAT_SVG:
                cpp_fmt = ExportFormat::SVG;
                break;
            case CP_EXPORT_FORMAT_PDF:
                cpp_fmt = ExportFormat::PDF;
                break;
            case CP_EXPORT_FORMAT_PNG:
                cpp_fmt = ExportFormat::PNG;
                break;
            default:
                return record_error(CP_STATUS_INVALID_ARGUMENT,
                                    "Invalid CpExportFormat enumerator.");
        }
        const auto RES =
            chartplus::exporter::ExportToFile(frame->m_frame, *path_res, cpp_fmt, *opts_res);
        if (!RES) {
            return map_export_error(RES.error());
        }
        return CP_STATUS_OK;
    });
}

CP_API CpStatus CP_CALL CpPdfDocumentCreate(const CpExportOptions *options,
                                            CpPdfDocumentHandle *out_doc) {
    return guard_ffi_call([&] -> CpStatus {
        if (out_doc == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "out_doc must be non-NULL.");
        }
        *out_doc = nullptr;
        auto opts_res = to_cpp_export_options(options);
        if (!opts_res) {
            return opts_res.error();
        }
        auto handle = std::make_unique<CpPdfDocumentHandle_T>(std::move(*opts_res));
        *out_doc = handle.release();
        return CP_STATUS_OK;
    });
}

CP_API CpStatus CP_CALL CpPdfDocumentAddFrame(CpPdfDocumentHandle doc, CpFrameListHandle frame) {
    return guard_ffi_call([&] -> CpStatus {
        if (doc == nullptr || frame == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "doc and frame must be non-NULL.");
        }
        const auto RES = doc->m_builder.AddFrame(frame->m_frame);
        if (!RES) {
            return map_export_error(RES.error());
        }
        return CP_STATUS_OK;
    });
}

CP_API CpStatus CP_CALL CpPdfDocumentFinalize(CpPdfDocumentHandle doc,
                                              CpExportBufferHandle *out_buffer) {
    return guard_ffi_call([&] -> CpStatus {
        if (doc == nullptr || out_buffer == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "doc and out_buffer must be non-NULL.");
        }
        *out_buffer = nullptr;
        auto pdf_res = doc->m_builder.Finalize();
        if (!pdf_res) {
            return map_export_error(pdf_res.error());
        }
        auto handle = std::make_unique<CpExportBufferHandle_T>();
        handle->m_bytes = std::move(*pdf_res);
        *out_buffer = handle.release();
        return CP_STATUS_OK;
    });
}

CP_API void CP_CALL CpPdfDocumentDestroy(CpPdfDocumentHandle doc) {
    const std::unique_ptr<CpPdfDocumentHandle_T> OWNER(doc);
}

}  // extern "C"
