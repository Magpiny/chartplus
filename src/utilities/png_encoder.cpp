// /////////////////////////////////////////////////////////////////////////////
// Name:        src/utilities/png_encoder.cpp
// Purpose:     Standard RGBA8 PNG encoder using Boost CRC-32 and internal zlib
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/png_encoder.hpp"

#include "chartplus/utilities/sanitize.hpp"
#include <boost/crc.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <expected>
#include <limits>
#include <span>
#include <string_view>
#include <vector>

namespace chartplus::utilities {

namespace {

inline constexpr std::array<std::uint8_t, 8U> PNG_SIGNATURE{
    0x89U,
    0x50U,
    0x4EU,
    0x47U,
    0x0DU,
    0x0AU,
    0x1AU,
    0x0AU,
};

inline constexpr std::uint32_t MAX_PNG_DIMENSION = 16384U;
inline constexpr std::size_t MAX_IDAT_CHUNK_BYTES = 65536U;
inline constexpr std::size_t BYTES_PER_PIXEL = 4U;

void append_be32(std::vector<std::uint8_t> &out, std::uint32_t val) {
    out.push_back(static_cast<std::uint8_t>((val >> 24U) & 0xFFU));
    out.push_back(static_cast<std::uint8_t>((val >> 16U) & 0xFFU));
    out.push_back(static_cast<std::uint8_t>((val >> 8U) & 0xFFU));
    out.push_back(static_cast<std::uint8_t>(val & 0xFFU));
}

[[nodiscard]] bool append_png_chunk(std::vector<std::uint8_t> &out,
                                    std::array<char, 4U> chunk_type,
                                    std::span<const std::uint8_t> payload,
                                    std::size_t max_output_bytes) {
    const std::size_t CHUNK_TOTAL = 12U + payload.size();
    if (out.size() > max_output_bytes || CHUNK_TOTAL > (max_output_bytes - out.size()))
        [[unlikely]] {
        return false;
    }

    append_be32(out, static_cast<std::uint32_t>(payload.size()));
    std::array<std::uint8_t, 4U> type_bytes{};
    for (std::size_t idx = 0U; idx < 4U; ++idx) {
        type_bytes.at(idx) = static_cast<std::uint8_t>(chunk_type.at(idx));
        out.push_back(type_bytes.at(idx));
    }
    out.insert(out.end(), payload.begin(), payload.end());

    boost::crc_32_type crc{};
    crc.process_bytes(type_bytes.data(), type_bytes.size());
    if (!payload.empty()) {
        crc.process_bytes(payload.data(), payload.size());
    }
    append_be32(out, static_cast<std::uint32_t>(crc.checksum()));
    return true;
}

[[nodiscard]] constexpr auto paeth_predictor(int left_val, int up_val, int diag_val) noexcept
    -> std::uint8_t {
    const int PRED = left_val + up_val - diag_val;
    const int DIST_A = std::abs(PRED - left_val);
    const int DIST_B = std::abs(PRED - up_val);
    const int DIST_C = std::abs(PRED - diag_val);
    if (DIST_A <= DIST_B && DIST_A <= DIST_C) {
        return static_cast<std::uint8_t>(left_val);
    }
    if (DIST_B <= DIST_C) {
        return static_cast<std::uint8_t>(up_val);
    }
    return static_cast<std::uint8_t>(diag_val);
}

[[nodiscard]] auto compute_filtered_row(std::span<const std::uint8_t> curr_row,
                                        std::span<const std::uint8_t> prev_row,
                                        std::uint8_t filter_type,
                                        std::vector<std::uint8_t> &dest) -> std::uint64_t {
    dest.resize(curr_row.size());
    std::uint64_t score = 0U;
    for (std::size_t idx = 0U; idx < curr_row.size(); ++idx) {
        const std::uint8_t RAW = curr_row.subspan(idx, 1U).front();
        const std::uint8_t LEFT =
            (idx >= BYTES_PER_PIXEL) ? curr_row.subspan(idx - BYTES_PER_PIXEL, 1U).front() : 0U;
        const std::uint8_t ABOVE = prev_row.empty() ? 0U : prev_row.subspan(idx, 1U).front();
        const std::uint8_t DIAG = (!prev_row.empty() && idx >= BYTES_PER_PIXEL)
                                      ? prev_row.subspan(idx - BYTES_PER_PIXEL, 1U).front()
                                      : 0U;

        std::uint8_t pred = 0U;
        if (filter_type == 1U) {
            pred = LEFT;
        } else if (filter_type == 2U) {
            pred = ABOVE;
        } else if (filter_type == 3U) {
            pred = static_cast<std::uint8_t>((static_cast<unsigned>(LEFT) + ABOVE) >> 1U);
        } else if (filter_type == 4U) {
            pred = paeth_predictor(LEFT, ABOVE, DIAG);
        }

        const auto DIFF = static_cast<std::uint8_t>(RAW - pred);
        dest.at(idx) = DIFF;
        const auto SIGNED_DIFF = static_cast<std::int8_t>(DIFF);
        score += static_cast<std::uint64_t>(std::abs(static_cast<int>(SIGNED_DIFF)));
    }
    return score;
}

[[nodiscard]] auto build_filtered_image(std::span<const std::uint8_t> rgba_pixels,
                                        std::uint32_t width,
                                        std::uint32_t height,
                                        DeflateLevel compression)
    -> std::expected<std::vector<std::uint8_t>, PngError> {
    const std::size_t STRIDE = static_cast<std::size_t>(width) * BYTES_PER_PIXEL;
    const auto TOTAL_RES = checked_mul_size(STRIDE + 1U, static_cast<std::size_t>(height));
    if (!TOTAL_RES) [[unlikely]] {
        return std::unexpected(PngError::INVALID_DIMENSIONS);
    }

    std::vector<std::uint8_t> filtered{};
    filtered.reserve(*TOTAL_RES);
    std::vector<std::uint8_t> cand_row{};
    std::vector<std::uint8_t> best_row{};
    cand_row.reserve(STRIDE);
    best_row.reserve(STRIDE);

    const std::uint8_t MAX_FILTER = (compression == DeflateLevel::STORE_ONLY) ? 0U : 4U;

    for (std::uint32_t row = 0U; row < height; ++row) {
        const std::span<const std::uint8_t> CURR =
            rgba_pixels.subspan(static_cast<std::size_t>(row) * STRIDE, STRIDE);
        const std::span<const std::uint8_t> PREV =
            (row > 0U) ? rgba_pixels.subspan(static_cast<std::size_t>(row - 1U) * STRIDE, STRIDE)
                       : std::span<const std::uint8_t>{};

        if (MAX_FILTER == 0U) {
            filtered.push_back(0U);
            filtered.insert(filtered.end(), CURR.begin(), CURR.end());
            continue;
        }

        std::uint8_t best_type = 0U;
        std::uint64_t best_score = std::numeric_limits<std::uint64_t>::max();
        for (std::uint8_t ftype = 0U; ftype <= MAX_FILTER; ++ftype) {
            const std::uint64_t SCORE = compute_filtered_row(CURR, PREV, ftype, cand_row);
            if (SCORE < best_score) {
                best_score = SCORE;
                best_type = ftype;
                best_row.swap(cand_row);
            }
        }
        filtered.push_back(best_type);
        filtered.insert(filtered.end(), best_row.begin(), best_row.end());
    }
    return filtered;
}

[[nodiscard]] bool append_text_chunk(std::vector<std::uint8_t> &out,
                                     std::string_view keyword,
                                     std::string_view text,
                                     std::size_t max_output_bytes) {
    if (keyword.empty() || text.empty()) {
        return true;
    }
    std::vector<std::uint8_t> payload{};
    payload.reserve(keyword.size() + 1U + std::min<std::size_t>(text.size(), 1024U));
    for (const char CHR : keyword) {
        const auto BYTE_VAL = static_cast<std::uint8_t>(CHR);
        if (BYTE_VAL >= 32U && BYTE_VAL <= 126U) {
            payload.push_back(BYTE_VAL);
        }
    }
    payload.push_back(0U);
    std::size_t count = 0U;
    for (const char CHR : text) {
        if (count >= 1024U) {
            break;
        }
        const auto BYTE_VAL = static_cast<std::uint8_t>(CHR);
        if (BYTE_VAL >= 32U && BYTE_VAL <= 126U) {
            payload.push_back(BYTE_VAL);
            ++count;
        }
    }
    return append_png_chunk(out,
                            {
                                't',
                                'E',
                                'X',
                                't',
                            },
                            payload,
                            max_output_bytes);
}

}  // namespace

auto encode_png_rgba8(std::span<const std::uint8_t> rgba_pixels,
                      std::uint32_t width,
                      std::uint32_t height,
                      const PngEncodeOptions &options)
    -> std::expected<std::vector<std::uint8_t>, PngError> {
    if (width == 0U || height == 0U || width > MAX_PNG_DIMENSION || height > MAX_PNG_DIMENSION)
        [[unlikely]] {
        return std::unexpected(PngError::INVALID_DIMENSIONS);
    }
    const auto PIXEL_COUNT =
        checked_mul_size(static_cast<std::size_t>(width), static_cast<std::size_t>(height));
    if (!PIXEL_COUNT) [[unlikely]] {
        return std::unexpected(PngError::INVALID_DIMENSIONS);
    }
    const auto EXPECTED_BYTES = checked_mul_size(*PIXEL_COUNT, BYTES_PER_PIXEL);
    if (!EXPECTED_BYTES || rgba_pixels.size() != *EXPECTED_BYTES) [[unlikely]] {
        return std::unexpected(PngError::INVALID_BUFFER_SIZE);
    }

    auto filtered_res = build_filtered_image(rgba_pixels, width, height, options.m_compression);
    if (!filtered_res) [[unlikely]] {
        return std::unexpected(filtered_res.error());
    }

    auto zlib_res = compress_zlib(*filtered_res, options.m_compression, options.m_max_output_bytes);
    if (!zlib_res) [[unlikely]] {
        if (zlib_res.error() == DeflateError::OUTPUT_LIMIT_EXCEEDED) {
            return std::unexpected(PngError::OUTPUT_LIMIT_EXCEEDED);
        }
        return std::unexpected(PngError::COMPRESSION_FAILED);
    }

    std::vector<std::uint8_t> png{};
    png.reserve(std::min(options.m_max_output_bytes, zlib_res->size() + 256U));
    png.insert(png.end(), PNG_SIGNATURE.begin(), PNG_SIGNATURE.end());

    // IHDR: width, height, bit_depth=8, color_type=6 (RGBA), comp=0, filter=0, interlace=0
    std::vector<std::uint8_t> ihdr{};
    ihdr.reserve(13U);
    append_be32(ihdr, width);
    append_be32(ihdr, height);
    ihdr.push_back(8U);
    ihdr.push_back(6U);
    ihdr.push_back(0U);
    ihdr.push_back(0U);
    ihdr.push_back(0U);
    if (!append_png_chunk(png,
                          {
                              'I',
                              'H',
                              'D',
                              'R',
                          },
                          ihdr,
                          options.m_max_output_bytes)) [[unlikely]] {
        return std::unexpected(PngError::OUTPUT_LIMIT_EXCEEDED);
    }

    // sRGB chunk: 0 = Perceptual rendering intent
    const std::array<std::uint8_t, 1U> SRGB_DATA{
        0U,
    };
    if (!append_png_chunk(png,
                          {
                              's',
                              'R',
                              'G',
                              'B',
                          },
                          SRGB_DATA,
                          options.m_max_output_bytes)) [[unlikely]] {
        return std::unexpected(PngError::OUTPUT_LIMIT_EXCEEDED);
    }

    // pHYs chunk: physical pixels per meter (unit = 1)
    const double CLAMPED_DPI =
        (std::isfinite(options.m_dpi) && options.m_dpi > 0.0) ? options.m_dpi : 96.0;
    const auto PPM = static_cast<std::uint32_t>(std::llround(CLAMPED_DPI / 0.0254));
    std::vector<std::uint8_t> phys{};
    phys.reserve(9U);
    append_be32(phys, PPM);
    append_be32(phys, PPM);
    phys.push_back(1U);
    if (!append_png_chunk(png,
                          {
                              'p',
                              'H',
                              'Y',
                              's',
                          },
                          phys,
                          options.m_max_output_bytes)) [[unlikely]] {
        return std::unexpected(PngError::OUTPUT_LIMIT_EXCEEDED);
    }

    if (!append_text_chunk(png, "Software", options.m_software, options.m_max_output_bytes) ||
        !append_text_chunk(png, "Title", options.m_title, options.m_max_output_bytes))
        [[unlikely]] {
        return std::unexpected(PngError::OUTPUT_LIMIT_EXCEEDED);
    }

    // IDAT chunks (split at 64 KiB boundaries)
    const std::span<const std::uint8_t> ZLIB_SPAN{*zlib_res};
    for (std::size_t off = 0U; off < ZLIB_SPAN.size(); off += MAX_IDAT_CHUNK_BYTES) {
        const std::size_t LEN = std::min(MAX_IDAT_CHUNK_BYTES, ZLIB_SPAN.size() - off);
        if (!append_png_chunk(png,
                              {
                                  'I',
                                  'D',
                                  'A',
                                  'T',
                              },
                              ZLIB_SPAN.subspan(off, LEN),
                              options.m_max_output_bytes)) [[unlikely]] {
            return std::unexpected(PngError::OUTPUT_LIMIT_EXCEEDED);
        }
    }

    if (!append_png_chunk(png,
                          {
                              'I',
                              'E',
                              'N',
                              'D',
                          },
                          std::span<const std::uint8_t>{},
                          options.m_max_output_bytes)) [[unlikely]] {
        return std::unexpected(PngError::OUTPUT_LIMIT_EXCEEDED);
    }

    return png;
}

}  // namespace chartplus::utilities
