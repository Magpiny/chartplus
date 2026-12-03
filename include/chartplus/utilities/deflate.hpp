// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/utilities/deflate.hpp
// Purpose:     Zero-dependency RFC 1950/1951 zlib/DEFLATE stream compressor
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

namespace chartplus::utilities {

/// @brief Compression speed/ratio preset for zlib/DEFLATE encoding.
enum class DeflateLevel : std::uint8_t {
    STORE_ONLY = 0,  ///< Uncompressed RFC 1951 stored blocks (fastest, zero LZ77 search).
    FAST = 1,        ///< Fixed-Huffman LZ77 with short hash chains.
    BALANCED = 2,    ///< Fixed-Huffman LZ77 with deeper hash chains for compact charts.
};

/// @brief Error codes returned by zlib/DEFLATE stream compression.
enum class DeflateError : std::uint8_t {
    INVALID_ARGUMENT = 0,       ///< Output budget or input parameter was invalid.
    OUTPUT_LIMIT_EXCEEDED = 1,  ///< Compressed output exceeded caller-specified byte cap.
};

/// @brief Computes the RFC 1950 Adler-32 checksum over a byte span.
[[nodiscard]] auto compute_adler32(std::span<const std::uint8_t> data) noexcept -> std::uint32_t;

/// @brief Compresses raw bytes into a valid RFC 1950 zlib stream (RFC 1951 DEFLATE payload).
///
/// Automatically falls back to stored blocks if fixed-Huffman LZ77 expands incompressible data.
///
/// @param input            Uncompressed input bytes.
/// @param level            Compression level preset.
/// @param max_output_bytes Strict upper bound on output buffer size (DoS/OOM guard).
/// @return Valid zlib byte stream on success, or DeflateError.
[[nodiscard]] auto compress_zlib(std::span<const std::uint8_t> input,
                                 DeflateLevel level = DeflateLevel::BALANCED,
                                 std::size_t max_output_bytes = 64U * 1024U * 1024U)
    -> std::expected<std::vector<std::uint8_t>, DeflateError>;

}  // namespace chartplus::utilities
