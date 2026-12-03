// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/utilities/png_encoder.hpp
// Purpose:     Zero-external-dep RGBA8 PNG encoder with adaptive filtering
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/deflate.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string_view>
#include <vector>

namespace chartplus::utilities {

/// @brief Error codes returned by RGBA8 PNG encoding.
enum class PngError : std::uint8_t {
    INVALID_DIMENSIONS = 0,     ///< Width or height was zero or exceeded safety bounds.
    INVALID_BUFFER_SIZE = 1,    ///< Pixel span size did not match width * height * 4.
    OUTPUT_LIMIT_EXCEEDED = 2,  ///< Encoded PNG exceeded caller-specified output byte cap.
    COMPRESSION_FAILED = 3,     ///< Underlying zlib stream compression failed.
};

/// @brief Encoding parameters for RGBA8 PNG serialization.
struct PngEncodeOptions {
    double m_dpi = 96.0;
    DeflateLevel m_compression = DeflateLevel::BALANCED;
    std::size_t m_max_output_bytes = 64U * 1024U * 1024U;
    std::string_view m_title{};
    std::string_view m_software = "ChartPlus";
};

/// @brief Encodes an RGBA8 top-to-bottom pixel buffer into a standard PNG byte stream.
///
/// Emits PNG signature, IHDR, sRGB (Perceptual), pHYs (physical DPI), optional tEXt
/// metadata chunks, adaptively filtered IDAT chunks, and IEND with Boost CRC-32 checksums.
///
/// @param rgba_pixels Contiguous RGBA8 pixel data (size must equal width * height * 4).
/// @param width       Image width in pixels (1..16384).
/// @param height      Image height in pixels (1..16384).
/// @param options     DPI, compression level, metadata, and output size cap.
/// @return Valid PNG byte buffer on success, or PngError.
[[nodiscard]] auto encode_png_rgba8(std::span<const std::uint8_t> rgba_pixels,
                                    std::uint32_t width,
                                    std::uint32_t height,
                                    const PngEncodeOptions &options = {})
    -> std::expected<std::vector<std::uint8_t>, PngError>;

}  // namespace chartplus::utilities
