// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/export/pdf_exporter.hpp
// Purpose:     Zero-dep vector PDF 1.7 exporter with Unicode TTF subsetting
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/export/export_types.hpp"
#include "chartplus/render/frame_list.hpp"

#include <cstdint>
#include <expected>
#include <vector>

namespace chartplus::exporter {

/// @brief Multi-page PDF 1.7 document builder sharing one deduplicated font subset across pages.
///
/// Supports tight viewport bounding boxes (default, ideal for LaTeX/reports) as well as
/// A4, US Letter, and custom millimeter sheets with automatic or manual orientation.
class PdfDocumentBuilder {
public:
    explicit PdfDocumentBuilder(ExportOptions options = {});
    ~PdfDocumentBuilder() = default;

    PdfDocumentBuilder(const PdfDocumentBuilder &) = delete;
    PdfDocumentBuilder &operator=(const PdfDocumentBuilder &) = delete;
    PdfDocumentBuilder(PdfDocumentBuilder &&) noexcept = default;
    PdfDocumentBuilder &operator=(PdfDocumentBuilder &&) noexcept = default;

    /// @brief Appends one chart FrameList as a new page in the PDF document.
    [[nodiscard]] auto AddFrame(const render::FrameList &frame) -> std::expected<void, ExportError>;

    /// @brief Returns the number of pages currently queued in the document.
    [[nodiscard]] std::size_t PageCount() const noexcept { return m_frames.size(); }

    /// @brief Serializes all queued pages, shared font subset, and xref table into PDF 1.7 bytes.
    [[nodiscard]] auto Finalize() const -> std::expected<std::vector<std::uint8_t>, ExportError>;

private:
    ExportOptions m_options;
    std::vector<render::FrameList> m_frames{};
};

/// @brief Exports a single compiled FrameList directly to a vector PDF 1.7 byte buffer.
[[nodiscard]] auto ExportToPdf(const render::FrameList &frame, const ExportOptions &options = {})
    -> std::expected<std::vector<std::uint8_t>, ExportError>;

}  // namespace chartplus::exporter
