// /////////////////////////////////////////////////////////////////////////////
// Name:        src/export/png_exporter.cpp
// Purpose:     PNG export orchestration, streaming sink, file & ChartBase API
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/export/png_exporter.hpp"

#include "chartplus/export/pdf_exporter.hpp"
#include "chartplus/export/svg_exporter.hpp"
#include "chartplus/utilities/png_encoder.hpp"

#include <cstdint>
#include <expected>
#include <fstream>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace chartplus::exporter {

namespace {

class FileExportSink final : public IExportSink {
public:
    explicit FileExportSink(std::string_view file_path)
        : m_stream(std::string{file_path}, std::ios::binary | std::ios::trunc) {}

    [[nodiscard]] bool IsOpen() const noexcept { return m_stream.is_open(); }

    [[nodiscard]] auto Write(std::span<const std::uint8_t> bytes)
        -> std::expected<void, ExportError> override {
        if (!m_stream.is_open()) [[unlikely]] {
            return std::unexpected(ExportError::FILE_IO_FAILED);
        }
        if (!bytes.empty()) {
            std::string char_buf(bytes.size(), '\0');
            for (std::size_t idx = 0U; idx < bytes.size(); ++idx) {
                char_buf.at(idx) = static_cast<char>(bytes.subspan(idx, 1U).front());
            }
            m_stream.write(char_buf.data(), static_cast<std::streamsize>(char_buf.size()));
            if (!m_stream.good()) [[unlikely]] {
                return std::unexpected(ExportError::FILE_IO_FAILED);
            }
        }
        return {};
    }

    [[nodiscard]] bool FlushAndClose() {
        if (!m_stream.is_open()) {
            return false;
        }
        m_stream.flush();
        const bool STREAM_OK = m_stream.good();
        m_stream.close();
        return STREAM_OK;
    }

private:
    std::ofstream m_stream;
};

struct ThemeRestoreGuard {
    kernel::ChartBase &m_chart;
    kernel::ChartConfig m_saved_config;
    bool m_active{
        false,
    };

    ThemeRestoreGuard(kernel::ChartBase &chart, kernel::ChartConfig saved, bool active) noexcept
        : m_chart(chart), m_saved_config(std::move(saved)), m_active(active) {}

    ~ThemeRestoreGuard() {
        if (m_active) {
            m_chart.SetConfig(std::move(m_saved_config));
        }
    }

    ThemeRestoreGuard(const ThemeRestoreGuard &) = delete;
    ThemeRestoreGuard &operator=(const ThemeRestoreGuard &) = delete;
    ThemeRestoreGuard(ThemeRestoreGuard &&) = delete;
    ThemeRestoreGuard &operator=(ThemeRestoreGuard &&) = delete;
};

}  // namespace

auto ExportToPng(const render::FrameList &frame, const ExportOptions &options)
    -> std::expected<std::vector<std::uint8_t>, ExportError> {
    RasterRenderer renderer(options);
    if (const auto RES = frame.ReplayTo(renderer); !RES) [[unlikely]] {
        if (renderer.HasExportError()) {
            return std::unexpected(renderer.LastExportError());
        }
        return std::unexpected(ExportError::RENDER_FAILURE);
    }

    const utilities::PngEncodeOptions PNG_OPTS{
        .m_dpi = options.m_dpi * options.m_scale,
        .m_compression = options.m_compression,
        .m_max_output_bytes = options.m_max_output_bytes,
        .m_title = options.m_title,
        .m_software = "ChartPlus",
    };

    auto png_res = utilities::encode_png_rgba8(renderer.Pixels(),
                                               renderer.PixelWidth(),
                                               renderer.PixelHeight(),
                                               PNG_OPTS);
    if (!png_res) [[unlikely]] {
        if (png_res.error() == utilities::PngError::OUTPUT_LIMIT_EXCEEDED) {
            return std::unexpected(ExportError::OUTPUT_LIMIT_EXCEEDED);
        }
        return std::unexpected(ExportError::COMPRESSION_FAILED);
    }
    return *png_res;
}

auto ExportToStream(const render::FrameList &frame,
                    ExportFormat format,
                    IExportSink &sink,
                    const ExportOptions &options) -> std::expected<void, ExportError> {
    if (format == ExportFormat::SVG) {
        auto svg_res = ExportToSvg(frame, options);
        if (!svg_res) [[unlikely]] {
            return std::unexpected(svg_res.error());
        }
        std::vector<std::uint8_t> bytes(svg_res->size());
        for (std::size_t idx = 0U; idx < svg_res->size(); ++idx) {
            bytes.at(idx) = static_cast<std::uint8_t>(svg_res->at(idx));
        }
        return sink.Write(bytes);
    }
    if (format == ExportFormat::PDF) {
        auto pdf_res = ExportToPdf(frame, options);
        if (!pdf_res) [[unlikely]] {
            return std::unexpected(pdf_res.error());
        }
        return sink.Write(*pdf_res);
    }
    auto png_res = ExportToPng(frame, options);
    if (!png_res) [[unlikely]] {
        return std::unexpected(png_res.error());
    }
    return sink.Write(*png_res);
}

auto ExportToFile(const render::FrameList &frame,
                  std::string_view file_path,
                  ExportFormat format,
                  const ExportOptions &options) -> std::expected<void, ExportError> {
    if (file_path.empty()) [[unlikely]] {
        return std::unexpected(ExportError::FILE_IO_FAILED);
    }
    FileExportSink sink(file_path);
    if (!sink.IsOpen()) [[unlikely]] {
        return std::unexpected(ExportError::FILE_IO_FAILED);
    }
    if (const auto RES = ExportToStream(frame, format, sink, options); !RES) [[unlikely]] {
        return std::unexpected(RES.error());
    }
    if (!sink.FlushAndClose()) [[unlikely]] {
        return std::unexpected(ExportError::FILE_IO_FAILED);
    }
    return {};
}

auto ExportChart(kernel::ChartBase &chart,
                 const geometry::Viewport &viewport,
                 ExportFormat format,
                 const ExportOptions &options)
    -> std::expected<std::vector<std::uint8_t>, ExportError> {
    if (viewport.TotalWidth() <= 0.0 || viewport.TotalHeight() <= 0.0) [[unlikely]] {
        return std::unexpected(ExportError::INVALID_VIEWPORT);
    }

    ExportOptions effective_opts = options;
    if (effective_opts.m_title.empty()) {
        effective_opts.m_title = chart.GetConfig().m_title;
    }

    kernel::ChartConfig original_cfg = chart.GetConfig();
    const bool APPLY_OVERRIDE = options.m_theme_override.has_value();
    if (APPLY_OVERRIDE) {
        kernel::ChartConfig override_cfg = original_cfg;
        override_cfg.m_theme_preset = *options.m_theme_override;
        chart.SetConfig(std::move(override_cfg));
    }
    const ThemeRestoreGuard GUARD(chart, std::move(original_cfg), APPLY_OVERRIDE);

    render::FrameList frame(viewport);
    if (const auto BUILD_RES = chart.BuildFrame(viewport, frame); !BUILD_RES) [[unlikely]] {
        return std::unexpected(ExportError::RENDER_FAILURE);
    }

    if (format == ExportFormat::SVG) {
        auto svg_res = ExportToSvg(frame, effective_opts);
        if (!svg_res) [[unlikely]] {
            return std::unexpected(svg_res.error());
        }
        std::vector<std::uint8_t> bytes(svg_res->size());
        for (std::size_t idx = 0U; idx < svg_res->size(); ++idx) {
            bytes.at(idx) = static_cast<std::uint8_t>(svg_res->at(idx));
        }
        return bytes;
    }
    if (format == ExportFormat::PDF) {
        return ExportToPdf(frame, effective_opts);
    }
    return ExportToPng(frame, effective_opts);
}

}  // namespace chartplus::exporter
