// /////////////////////////////////////////////////////////////////////////////
// Name:        src/utilities/deflate.cpp
// Purpose:     Audited RFC 1950/1951 zlib/DEFLATE compressor implementation
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/deflate.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

namespace chartplus::utilities {

namespace {

inline constexpr std::uint32_t ADLER_MOD = 65521U;
inline constexpr std::size_t MAX_STORED_BLOCK = 65535U;
inline constexpr std::size_t WINDOW_SIZE = 32768U;
inline constexpr std::size_t WINDOW_MASK = WINDOW_SIZE - 1U;
inline constexpr std::size_t HASH_BITS = 12U;
inline constexpr std::size_t HASH_SIZE =
    std::size_t{
        1U,
    }
    << HASH_BITS;
inline constexpr std::size_t HASH_MASK = HASH_SIZE - 1U;
inline constexpr std::size_t MIN_MATCH_LEN = 3U;
inline constexpr std::size_t MAX_MATCH_LEN = 258U;
inline constexpr std::uint32_t INVALID_POS = 0xFFFFFFFFU;

struct CodeEntry {
    std::uint16_t m_base;
    std::uint8_t m_extra_bits;
};

inline constexpr std::array<CodeEntry, 29U> LEN_TABLE{
    {
        {
            .m_base = 3U,
            .m_extra_bits = 0U,
        },
        {
            .m_base = 4U,
            .m_extra_bits = 0U,
        },
        {
            .m_base = 5U,
            .m_extra_bits = 0U,
        },
        {
            .m_base = 6U,
            .m_extra_bits = 0U,
        },
        {
            .m_base = 7U,
            .m_extra_bits = 0U,
        },
        {
            .m_base = 8U,
            .m_extra_bits = 0U,
        },
        {
            .m_base = 9U,
            .m_extra_bits = 0U,
        },
        {
            .m_base = 10U,
            .m_extra_bits = 0U,
        },
        {
            .m_base = 11U,
            .m_extra_bits = 1U,
        },
        {
            .m_base = 13U,
            .m_extra_bits = 1U,
        },
        {
            .m_base = 15U,
            .m_extra_bits = 1U,
        },
        {
            .m_base = 17U,
            .m_extra_bits = 1U,
        },
        {
            .m_base = 19U,
            .m_extra_bits = 2U,
        },
        {
            .m_base = 23U,
            .m_extra_bits = 2U,
        },
        {
            .m_base = 27U,
            .m_extra_bits = 2U,
        },
        {
            .m_base = 31U,
            .m_extra_bits = 2U,
        },
        {
            .m_base = 35U,
            .m_extra_bits = 3U,
        },
        {
            .m_base = 43U,
            .m_extra_bits = 3U,
        },
        {
            .m_base = 51U,
            .m_extra_bits = 3U,
        },
        {
            .m_base = 59U,
            .m_extra_bits = 3U,
        },
        {
            .m_base = 67U,
            .m_extra_bits = 4U,
        },
        {
            .m_base = 83U,
            .m_extra_bits = 4U,
        },
        {
            .m_base = 99U,
            .m_extra_bits = 4U,
        },
        {
            .m_base = 115U,
            .m_extra_bits = 4U,
        },
        {
            .m_base = 131U,
            .m_extra_bits = 5U,
        },
        {
            .m_base = 163U,
            .m_extra_bits = 5U,
        },
        {
            .m_base = 195U,
            .m_extra_bits = 5U,
        },
        {
            .m_base = 227U,
            .m_extra_bits = 5U,
        },
        {
            .m_base = 258U,
            .m_extra_bits = 0U,
        },
    },
};

inline constexpr std::array<CodeEntry, 30U> DIST_TABLE{
    {
        {
            .m_base = 1U,
            .m_extra_bits = 0U,
        },
        {
            .m_base = 2U,
            .m_extra_bits = 0U,
        },
        {
            .m_base = 3U,
            .m_extra_bits = 0U,
        },
        {
            .m_base = 4U,
            .m_extra_bits = 0U,
        },
        {
            .m_base = 5U,
            .m_extra_bits = 1U,
        },
        {
            .m_base = 7U,
            .m_extra_bits = 1U,
        },
        {
            .m_base = 9U,
            .m_extra_bits = 2U,
        },
        {
            .m_base = 13U,
            .m_extra_bits = 2U,
        },
        {
            .m_base = 17U,
            .m_extra_bits = 3U,
        },
        {
            .m_base = 25U,
            .m_extra_bits = 3U,
        },
        {
            .m_base = 33U,
            .m_extra_bits = 4U,
        },
        {
            .m_base = 49U,
            .m_extra_bits = 4U,
        },
        {
            .m_base = 65U,
            .m_extra_bits = 5U,
        },
        {
            .m_base = 97U,
            .m_extra_bits = 5U,
        },
        {
            .m_base = 129U,
            .m_extra_bits = 6U,
        },
        {
            .m_base = 193U,
            .m_extra_bits = 6U,
        },
        {
            .m_base = 257U,
            .m_extra_bits = 7U,
        },
        {
            .m_base = 385U,
            .m_extra_bits = 7U,
        },
        {
            .m_base = 513U,
            .m_extra_bits = 8U,
        },
        {
            .m_base = 769U,
            .m_extra_bits = 8U,
        },
        {
            .m_base = 1025U,
            .m_extra_bits = 9U,
        },
        {
            .m_base = 1537U,
            .m_extra_bits = 9U,
        },
        {
            .m_base = 2049U,
            .m_extra_bits = 10U,
        },
        {
            .m_base = 3073U,
            .m_extra_bits = 10U,
        },
        {
            .m_base = 4097U,
            .m_extra_bits = 11U,
        },
        {
            .m_base = 6145U,
            .m_extra_bits = 11U,
        },
        {
            .m_base = 8193U,
            .m_extra_bits = 12U,
        },
        {
            .m_base = 12289U,
            .m_extra_bits = 12U,
        },
        {
            .m_base = 16385U,
            .m_extra_bits = 13U,
        },
        {
            .m_base = 24577U,
            .m_extra_bits = 13U,
        },
    },
};

[[nodiscard]] constexpr auto reverse_bits(std::uint32_t value, std::uint32_t bit_count) noexcept
    -> std::uint32_t {
    std::uint32_t result = 0U;
    for (std::uint32_t idx = 0U; idx < bit_count; ++idx) {
        result = (result << 1U) | (value & 1U);
        value >>= 1U;
    }
    return result;
}

class BitWriter {
public:
    BitWriter(std::vector<std::uint8_t> *out, std::size_t max_bytes) noexcept
        : m_out(out), m_max_bytes(max_bytes) {}

    [[nodiscard]] bool WriteBitsLsb(std::uint32_t bits, std::uint32_t count) {
        m_bit_buf |= (static_cast<std::uint64_t>(bits) << m_bit_count);
        m_bit_count += count;
        while (m_bit_count >= 8U) {
            if (m_out->size() >= m_max_bytes) [[unlikely]] {
                return false;
            }
            m_out->push_back(static_cast<std::uint8_t>(m_bit_buf & 0xFFU));
            m_bit_buf >>= 8U;
            m_bit_count -= 8U;
        }
        return true;
    }

    [[nodiscard]] bool WriteHuffmanMsb(std::uint32_t code, std::uint32_t bit_len) {
        return WriteBitsLsb(reverse_bits(code, bit_len), bit_len);
    }

    [[nodiscard]] bool FlushToByte() {
        if (m_bit_count > 0U) {
            if (m_out->size() >= m_max_bytes) [[unlikely]] {
                return false;
            }
            m_out->push_back(static_cast<std::uint8_t>(m_bit_buf & 0xFFU));
            m_bit_buf = 0U;
            m_bit_count = 0U;
        }
        return true;
    }

private:
    std::vector<std::uint8_t> *m_out{
        nullptr,
    };
    std::size_t m_max_bytes{
        0U,
    };
    std::uint64_t m_bit_buf{
        0U,
    };
    std::uint32_t m_bit_count{
        0U,
    };
};

[[nodiscard]] bool emit_fixed_lit_len(BitWriter &writer, std::uint32_t symbol) {
    if (symbol <= 143U) {
        return writer.WriteHuffmanMsb(0x30U + symbol, 8U);
    }
    if (symbol <= 255U) {
        return writer.WriteHuffmanMsb(0x190U + (symbol - 144U), 9U);
    }
    if (symbol <= 279U) {
        return writer.WriteHuffmanMsb(symbol - 256U, 7U);
    }
    return writer.WriteHuffmanMsb(0xC0U + (symbol - 280U), 8U);
}

[[nodiscard]] bool emit_fixed_match(BitWriter &writer, std::size_t match_len, std::size_t dist) {
    std::size_t len_idx = LEN_TABLE.size() - 1U;
    for (std::size_t idx = 0U; idx + 1U < LEN_TABLE.size(); ++idx) {
        if (match_len < static_cast<std::size_t>(LEN_TABLE.at(idx + 1U).m_base)) {
            len_idx = idx;
            break;
        }
    }
    const CodeEntry LEN_ENTRY = LEN_TABLE.at(len_idx);
    if (!emit_fixed_lit_len(writer, static_cast<std::uint32_t>(257U + len_idx))) {
        return false;
    }
    if (LEN_ENTRY.m_extra_bits > 0U) {
        const auto EXTRA = static_cast<std::uint32_t>(match_len - LEN_ENTRY.m_base);
        if (!writer.WriteBitsLsb(EXTRA, LEN_ENTRY.m_extra_bits)) {
            return false;
        }
    }

    std::size_t dist_idx = DIST_TABLE.size() - 1U;
    for (std::size_t idx = 0U; idx + 1U < DIST_TABLE.size(); ++idx) {
        if (dist < static_cast<std::size_t>(DIST_TABLE.at(idx + 1U).m_base)) {
            dist_idx = idx;
            break;
        }
    }
    const CodeEntry DIST_ENTRY = DIST_TABLE.at(dist_idx);
    if (!writer.WriteHuffmanMsb(static_cast<std::uint32_t>(dist_idx), 5U)) {
        return false;
    }
    if (DIST_ENTRY.m_extra_bits > 0U) {
        const auto EXTRA = static_cast<std::uint32_t>(dist - DIST_ENTRY.m_base);
        if (!writer.WriteBitsLsb(EXTRA, DIST_ENTRY.m_extra_bits)) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] auto hash_three_bytes(std::span<const std::uint8_t> data, std::size_t pos) noexcept
    -> std::size_t {
    const std::uint32_t BYTE0 = data.subspan(pos, 1U).front();
    const std::uint32_t BYTE1 = data.subspan(pos + 1U, 1U).front();
    const std::uint32_t BYTE2 = data.subspan(pos + 2U, 1U).front();
    const std::uint32_t MIX = ((BYTE0 << 10U) ^ (BYTE1 << 5U) ^ BYTE2) * 2654435761U;
    return static_cast<std::size_t>((MIX >> (32U - HASH_BITS)) & HASH_MASK);
}

struct MatchResult {
    std::size_t m_length{
        0U,
    };
    std::size_t m_distance{
        0U,
    };
};

[[nodiscard]] auto find_best_match(std::span<const std::uint8_t> input,
                                   std::size_t pos,
                                   std::uint32_t candidate,
                                   const std::vector<std::uint32_t> &prev_chain,
                                   std::size_t max_chain) noexcept -> MatchResult {
    MatchResult best{};
    const std::size_t REMAINING = input.size() - pos;
    const std::size_t MAX_LEN = std::min(MAX_MATCH_LEN, REMAINING);
    if (MAX_LEN < MIN_MATCH_LEN) {
        return best;
    }

    std::size_t steps = 0U;
    std::uint32_t cur = candidate;
    while (cur != INVALID_POS && steps < max_chain) {
        const auto CUR_POS = static_cast<std::size_t>(cur);
        if (pos <= CUR_POS) {
            break;
        }
        const std::size_t DIST = pos - CUR_POS;
        if (DIST > WINDOW_SIZE) {
            break;
        }

        std::size_t match_len = 0U;
        while (match_len < MAX_LEN && input.subspan(CUR_POS + match_len, 1U).front() ==
                                          input.subspan(pos + match_len, 1U).front()) {
            ++match_len;
        }
        if (match_len > best.m_length) {
            best.m_length = match_len;
            best.m_distance = DIST;
            if (match_len == MAX_LEN) {
                break;
            }
        }
        cur = prev_chain.at(CUR_POS & WINDOW_MASK);
        ++steps;
    }
    return best;
}

void append_be32(std::vector<std::uint8_t> &out, std::uint32_t val) {
    out.push_back(static_cast<std::uint8_t>((val >> 24U) & 0xFFU));
    out.push_back(static_cast<std::uint8_t>((val >> 16U) & 0xFFU));
    out.push_back(static_cast<std::uint8_t>((val >> 8U) & 0xFFU));
    out.push_back(static_cast<std::uint8_t>(val & 0xFFU));
}

[[nodiscard]] auto encode_stored_zlib(std::span<const std::uint8_t> input,
                                      std::uint32_t adler,
                                      std::size_t max_output_bytes)
    -> std::expected<std::vector<std::uint8_t>, DeflateError> {
    const std::size_t BLOCK_COUNT =
        input.empty() ? 1U : ((input.size() + MAX_STORED_BLOCK - 1U) / MAX_STORED_BLOCK);
    const std::size_t TOTAL_BYTES = 2U + input.size() + (BLOCK_COUNT * 5U) + 4U;
    if (TOTAL_BYTES > max_output_bytes) [[unlikely]] {
        return std::unexpected(DeflateError::OUTPUT_LIMIT_EXCEEDED);
    }

    std::vector<std::uint8_t> out{};
    out.reserve(TOTAL_BYTES);
    out.push_back(0x78U);
    out.push_back(0x01U);

    std::size_t offset = 0U;
    for (std::size_t blk = 0U; blk < BLOCK_COUNT; ++blk) {
        const std::size_t CHUNK_LEN = std::min(MAX_STORED_BLOCK, input.size() - offset);
        const bool IS_FINAL = (blk + 1U) == BLOCK_COUNT;
        out.push_back(IS_FINAL ? 0x01U : 0x00U);
        const auto LEN16 = static_cast<std::uint32_t>(CHUNK_LEN) & 0xFFFFU;
        const std::uint32_t NLEN16 = (~LEN16) & 0xFFFFU;
        out.push_back(static_cast<std::uint8_t>(LEN16 & 0xFFU));
        out.push_back(static_cast<std::uint8_t>((LEN16 >> 8U) & 0xFFU));
        out.push_back(static_cast<std::uint8_t>(NLEN16 & 0xFFU));
        out.push_back(static_cast<std::uint8_t>((NLEN16 >> 8U) & 0xFFU));
        const std::span<const std::uint8_t> SLICE = input.subspan(offset, CHUNK_LEN);
        out.insert(out.end(), SLICE.begin(), SLICE.end());
        offset += CHUNK_LEN;
    }

    append_be32(out, adler);
    return out;
}

[[nodiscard]] auto encode_fixed_huffman_zlib(std::span<const std::uint8_t> input,
                                             std::uint32_t adler,
                                             std::size_t max_chain,
                                             std::size_t max_output_bytes)
    -> std::expected<std::vector<std::uint8_t>, DeflateError> {
    if (max_output_bytes < 8U) [[unlikely]] {
        return std::unexpected(DeflateError::OUTPUT_LIMIT_EXCEEDED);
    }

    std::vector<std::uint8_t> out{};
    out.reserve(std::min(max_output_bytes, (input.size() / 2U) + 64U));
    out.push_back(0x78U);
    out.push_back(0x9CU);

    const std::size_t PAYLOAD_LIMIT = max_output_bytes - 4U;
    BitWriter writer(&out, PAYLOAD_LIMIT);
    // BFINAL=1, BTYPE=01 (fixed Huffman) -> LSB-first bits: 1, 1, 0 -> 0b011 == 3
    if (!writer.WriteBitsLsb(3U, 3U)) [[unlikely]] {
        return std::unexpected(DeflateError::OUTPUT_LIMIT_EXCEEDED);
    }

    std::vector<std::uint32_t> head(HASH_SIZE, INVALID_POS);
    std::vector<std::uint32_t> prev(WINDOW_SIZE, INVALID_POS);

    std::size_t pos = 0U;
    while (pos < input.size()) {
        MatchResult match{};
        if (pos + MIN_MATCH_LEN <= input.size()) {
            const std::size_t HASH_IDX = hash_three_bytes(input, pos);
            const std::uint32_t CAND = head.at(HASH_IDX);
            prev.at(pos & WINDOW_MASK) = CAND;
            head.at(HASH_IDX) = static_cast<std::uint32_t>(pos);
            match = find_best_match(input, pos, CAND, prev, max_chain);
        }

        if (match.m_length >= MIN_MATCH_LEN) {
            if (!emit_fixed_match(writer, match.m_length, match.m_distance)) [[unlikely]] {
                return std::unexpected(DeflateError::OUTPUT_LIMIT_EXCEEDED);
            }
            const std::size_t END_POS = pos + match.m_length;
            for (std::size_t ins = pos + 1U; ins < END_POS && ins + MIN_MATCH_LEN <= input.size();
                 ++ins) {
                const std::size_t HASH_IDX = hash_three_bytes(input, ins);
                prev.at(ins & WINDOW_MASK) = head.at(HASH_IDX);
                head.at(HASH_IDX) = static_cast<std::uint32_t>(ins);
            }
            pos = END_POS;
        } else {
            const std::uint8_t LIT = input.subspan(pos, 1U).front();
            if (!emit_fixed_lit_len(writer, static_cast<std::uint32_t>(LIT))) [[unlikely]] {
                return std::unexpected(DeflateError::OUTPUT_LIMIT_EXCEEDED);
            }
            ++pos;
        }
    }

    if (!emit_fixed_lit_len(writer, 256U) || !writer.FlushToByte()) [[unlikely]] {
        return std::unexpected(DeflateError::OUTPUT_LIMIT_EXCEEDED);
    }
    append_be32(out, adler);
    return out;
}

}  // namespace

auto compute_adler32(std::span<const std::uint8_t> data) noexcept -> std::uint32_t {
    std::uint32_t sum_a = 1U;
    std::uint32_t sum_b = 0U;
    for (const std::uint8_t BYTE_VAL : data) {
        sum_a = (sum_a + BYTE_VAL) % ADLER_MOD;
        sum_b = (sum_b + sum_a) % ADLER_MOD;
    }
    return (sum_b << 16U) | sum_a;
}

auto compress_zlib(std::span<const std::uint8_t> input,
                   DeflateLevel level,
                   std::size_t max_output_bytes)
    -> std::expected<std::vector<std::uint8_t>, DeflateError> {
    if (max_output_bytes == 0U) [[unlikely]] {
        return std::unexpected(DeflateError::INVALID_ARGUMENT);
    }

    const std::uint32_t ADLER = compute_adler32(input);
    if (level == DeflateLevel::STORE_ONLY || input.empty()) {
        return encode_stored_zlib(input, ADLER, max_output_bytes);
    }

    const std::size_t MAX_CHAIN = (level == DeflateLevel::FAST) ? 8U : 24U;
    const std::size_t STORED_OVERHEAD =
        6U + (((input.size() + MAX_STORED_BLOCK - 1U) / MAX_STORED_BLOCK) * 5U);
    const std::size_t FIXED_CAP = std::min(max_output_bytes, input.size() + STORED_OVERHEAD);

    auto fixed_res = encode_fixed_huffman_zlib(input, ADLER, MAX_CHAIN, FIXED_CAP);
    if (fixed_res) {
        return fixed_res;
    }
    return encode_stored_zlib(input, ADLER, max_output_bytes);
}

}  // namespace chartplus::utilities
