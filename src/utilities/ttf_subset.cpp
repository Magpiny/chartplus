// /////////////////////////////////////////////////////////////////////////////
// Name:        src/utilities/ttf_subset.cpp
// Purpose:     Minimal TrueType (.ttf) subsetter implementation
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/ttf_subset.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <map>
#include <set>
#include <span>
#include <utility>
#include <vector>

namespace chartplus::utilities {

namespace {

inline constexpr std::uint32_t TAG_HEAD = make_sfnt_tag('h', 'e', 'a', 'd');
inline constexpr std::uint32_t TAG_HHEA = make_sfnt_tag('h', 'h', 'e', 'a');
inline constexpr std::uint32_t TAG_MAXP = make_sfnt_tag('m', 'a', 'x', 'p');
inline constexpr std::uint32_t TAG_HMTX = make_sfnt_tag('h', 'm', 't', 'x');
inline constexpr std::uint32_t TAG_CMAP = make_sfnt_tag('c', 'm', 'a', 'p');
inline constexpr std::uint32_t TAG_LOCA = make_sfnt_tag('l', 'o', 'c', 'a');
inline constexpr std::uint32_t TAG_GLYF = make_sfnt_tag('g', 'l', 'y', 'f');
inline constexpr std::uint32_t TAG_OS2 = make_sfnt_tag('O', 'S', '/', '2');
inline constexpr std::uint32_t TAG_POST = make_sfnt_tag('p', 'o', 's', 't');
inline constexpr std::uint32_t TAG_NAME = make_sfnt_tag('n', 'a', 'm', 'e');

inline constexpr std::uint16_t COMP_ARG_1_AND_2_ARE_WORDS = 0x0001U;
inline constexpr std::uint16_t COMP_WE_HAVE_A_SCALE = 0x0008U;
inline constexpr std::uint16_t COMP_MORE_COMPONENTS = 0x0020U;
inline constexpr std::uint16_t COMP_WE_HAVE_XY_SCALE = 0x0040U;
inline constexpr std::uint16_t COMP_WE_HAVE_2X2 = 0x0080U;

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

void write_be16(std::vector<std::uint8_t> &buf, std::size_t off, std::uint16_t val) {
    const auto WIDE = static_cast<std::uint32_t>(val);
    buf.at(off) = static_cast<std::uint8_t>((WIDE >> 8U) & 0xFFU);
    buf.at(off + 1U) = static_cast<std::uint8_t>(WIDE & 0xFFU);
}

void write_be32(std::vector<std::uint8_t> &buf, std::size_t off, std::uint32_t val) {
    buf.at(off) = static_cast<std::uint8_t>((val >> 24U) & 0xFFU);
    buf.at(off + 1U) = static_cast<std::uint8_t>((val >> 16U) & 0xFFU);
    buf.at(off + 2U) = static_cast<std::uint8_t>((val >> 8U) & 0xFFU);
    buf.at(off + 3U) = static_cast<std::uint8_t>(val & 0xFFU);
}

[[nodiscard]] auto read_be16(std::span<const std::uint8_t> buf, std::size_t off) noexcept
    -> std::uint16_t {
    const auto HI_BYTE = static_cast<std::uint32_t>(buf.subspan(off, 1U).front());
    const auto LO_BYTE = static_cast<std::uint32_t>(buf.subspan(off + 1U, 1U).front());
    return static_cast<std::uint16_t>((HI_BYTE << 8U) | LO_BYTE);
}

[[nodiscard]] auto compute_sfnt_checksum(std::span<const std::uint8_t> data) noexcept
    -> std::uint32_t {
    std::uint32_t sum = 0U;
    const std::size_t FULL_WORDS = data.size() / 4U;
    for (std::size_t idx = 0U; idx < FULL_WORDS; ++idx) {
        const std::size_t OFF = idx * 4U;
        const std::uint32_t WORD =
            (static_cast<std::uint32_t>(data.subspan(OFF, 1U).front()) << 24U) |
            (static_cast<std::uint32_t>(data.subspan(OFF + 1U, 1U).front()) << 16U) |
            (static_cast<std::uint32_t>(data.subspan(OFF + 2U, 1U).front()) << 8U) |
            static_cast<std::uint32_t>(data.subspan(OFF + 3U, 1U).front());
        sum += WORD;
    }
    const std::size_t REM = data.size() % 4U;
    if (REM > 0U) {
        std::uint32_t tail = 0U;
        for (std::size_t idx = 0U; idx < REM; ++idx) {
            tail |= static_cast<std::uint32_t>(data.subspan((FULL_WORDS * 4U) + idx, 1U).front())
                    << (24U - (idx * 8U));
        }
        sum += tail;
    }
    return sum;
}

[[nodiscard]] auto rewrite_composite_gids(std::vector<std::uint8_t> &glyph_bytes,
                                          const std::map<std::uint16_t, std::uint16_t> &old_to_new)
    -> std::expected<void, FontError> {
    if (glyph_bytes.size() < 10U) {
        return {};
    }
    const auto NUM_CONTOURS = static_cast<std::int16_t>(read_be16(glyph_bytes, 0U));
    if (NUM_CONTOURS >= 0) {
        return {};
    }

    std::size_t cursor = 10U;
    std::size_t guard = 0U;
    while (guard < 64U) {
        if (cursor + 4U > glyph_bytes.size()) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        const std::uint16_t FLAGS = read_be16(glyph_bytes, cursor);
        const std::uint16_t OLD_GID = read_be16(glyph_bytes, cursor + 2U);
        const auto FOUND = old_to_new.find(OLD_GID);
        const std::uint16_t NEW_GID = (FOUND != old_to_new.end()) ? FOUND->second : 0U;
        write_be16(glyph_bytes, cursor + 2U, NEW_GID);
        cursor += 4U;

        const std::size_t ARG_BYTES = ((FLAGS & COMP_ARG_1_AND_2_ARE_WORDS) != 0U) ? 4U : 2U;
        std::size_t xform_bytes = 0U;
        if ((FLAGS & COMP_WE_HAVE_A_SCALE) != 0U) {
            xform_bytes = 2U;
        } else if ((FLAGS & COMP_WE_HAVE_XY_SCALE) != 0U) {
            xform_bytes = 4U;
        } else if ((FLAGS & COMP_WE_HAVE_2X2) != 0U) {
            xform_bytes = 8U;
        }
        if (cursor + ARG_BYTES + xform_bytes > glyph_bytes.size()) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        cursor += ARG_BYTES + xform_bytes;
        if ((FLAGS & COMP_MORE_COMPONENTS) == 0U) {
            break;
        }
        ++guard;
    }
    return {};
}

[[nodiscard]] auto build_subset_cmap(
    const std::vector<std::pair<char32_t, std::uint16_t>> &unicode_map)
    -> std::vector<std::uint8_t> {
    // Build both Format 4 (BMP) and Format 12 (Full Unicode) subtables
    std::vector<std::pair<std::uint16_t, std::uint16_t>> bmp{};
    for (const auto &[CODEPOINT, GID] : unicode_map) {
        if (CODEPOINT <= 0xFFFFU) {
            bmp.emplace_back(static_cast<std::uint16_t>(CODEPOINT), GID);
        }
    }

    // Format 4: one segment per BMP codepoint + terminating 0xFFFF sentinel
    const auto SEG_COUNT = static_cast<std::uint16_t>(bmp.size() + 1U);
    const auto SEG_COUNT_X2 = static_cast<std::uint16_t>(SEG_COUNT * 2U);
    std::uint16_t entry_sel = 0U;
    std::uint16_t search_range = 2U;
    while ((search_range * 2U) <= SEG_COUNT_X2) {
        search_range = static_cast<std::uint16_t>(search_range * 2U);
        ++entry_sel;
    }
    const auto RANGE_SHIFT = static_cast<std::uint16_t>(SEG_COUNT_X2 - search_range);
    const auto FMT4_LEN = static_cast<std::uint16_t>(16U + (SEG_COUNT * 8U));

    std::vector<std::uint8_t> fmt4{};
    fmt4.reserve(FMT4_LEN);
    push_be16(fmt4, 4U);
    push_be16(fmt4, FMT4_LEN);
    push_be16(fmt4, 0U);
    push_be16(fmt4, SEG_COUNT_X2);
    push_be16(fmt4, search_range);
    push_be16(fmt4, entry_sel);
    push_be16(fmt4, RANGE_SHIFT);
    for (const auto &[CP16, GID] : bmp) {
        push_be16(fmt4, CP16);
    }
    push_be16(fmt4, 0xFFFFU);
    push_be16(fmt4, 0U);  // reservedPad
    for (const auto &[CP16, GID] : bmp) {
        push_be16(fmt4, CP16);
    }
    push_be16(fmt4, 0xFFFFU);
    for (const auto &[CP16, GID] : bmp) {
        const auto DELTA = static_cast<std::uint16_t>(GID - CP16);
        push_be16(fmt4, DELTA);
    }
    push_be16(fmt4, 1U);
    for (std::size_t idx = 0U; idx < SEG_COUNT; ++idx) {
        push_be16(fmt4, 0U);
    }

    // Format 12: one group per Unicode codepoint
    const auto FMT12_LEN = static_cast<std::uint32_t>(16U + (unicode_map.size() * 12U));
    std::vector<std::uint8_t> fmt12{};
    fmt12.reserve(FMT12_LEN);
    push_be16(fmt12, 12U);
    push_be16(fmt12, 0U);
    push_be32(fmt12, FMT12_LEN);
    push_be32(fmt12, 0U);
    push_be32(fmt12, static_cast<std::uint32_t>(unicode_map.size()));
    for (const auto &[CP32, GID] : unicode_map) {
        push_be32(fmt12, static_cast<std::uint32_t>(CP32));
        push_be32(fmt12, static_cast<std::uint32_t>(CP32));
        push_be32(fmt12, static_cast<std::uint32_t>(GID));
    }

    // cmap header with 2 encoding records: (3, 1 -> fmt4) and (3, 10 -> fmt12)
    std::vector<std::uint8_t> cmap{};
    const std::uint32_t FMT4_OFF = 4U + (2U * 8U);
    const std::uint32_t FMT12_OFF = FMT4_OFF + static_cast<std::uint32_t>(fmt4.size());
    cmap.reserve(FMT12_OFF + fmt12.size());
    push_be16(cmap, 0U);
    push_be16(cmap, 2U);
    push_be16(cmap, 3U);
    push_be16(cmap, 1U);
    push_be32(cmap, FMT4_OFF);
    push_be16(cmap, 3U);
    push_be16(cmap, 10U);
    push_be32(cmap, FMT12_OFF);
    cmap.insert(cmap.end(), fmt4.begin(), fmt4.end());
    cmap.insert(cmap.end(), fmt12.begin(), fmt12.end());
    return cmap;
}

struct TableBlob {
    std::uint32_t m_tag{
        0U,
    };
    std::vector<std::uint8_t> m_bytes;
};

[[nodiscard]] auto assemble_sfnt(std::vector<TableBlob> tables) -> std::vector<std::uint8_t> {
    std::ranges::sort(tables, [](const TableBlob &lhs, const TableBlob &rhs) noexcept {
        return lhs.m_tag < rhs.m_tag;
    });

    const auto NUM_TABLES = static_cast<std::uint16_t>(tables.size());
    std::uint16_t entry_sel = 0U;
    std::uint16_t search_range = 16U;
    while ((search_range * 2U) <= static_cast<std::uint16_t>(NUM_TABLES * 16U)) {
        search_range = static_cast<std::uint16_t>(search_range * 2U);
        ++entry_sel;
    }
    const auto RANGE_SHIFT = static_cast<std::uint16_t>((NUM_TABLES * 16U) - search_range);

    std::vector<std::uint8_t> sfnt{};
    push_be32(sfnt, 0x00010000U);
    push_be16(sfnt, NUM_TABLES);
    push_be16(sfnt, search_range);
    push_be16(sfnt, entry_sel);
    push_be16(sfnt, RANGE_SHIFT);

    std::size_t data_offset = 12U + (static_cast<std::size_t>(NUM_TABLES) * 16U);
    std::size_t head_offset = 0U;

    for (const TableBlob &tbl : tables) {
        if (tbl.m_tag == TAG_HEAD) {
            head_offset = data_offset;
        }
        push_be32(sfnt, tbl.m_tag);
        push_be32(sfnt, compute_sfnt_checksum(tbl.m_bytes));
        push_be32(sfnt, static_cast<std::uint32_t>(data_offset));
        push_be32(sfnt, static_cast<std::uint32_t>(tbl.m_bytes.size()));
        const std::size_t PADDED = (tbl.m_bytes.size() + 3U) & ~std::size_t{
                                                                   3U,
                                                               };
        data_offset += PADDED;
    }

    for (const TableBlob &tbl : tables) {
        sfnt.insert(sfnt.end(), tbl.m_bytes.begin(), tbl.m_bytes.end());
        while ((sfnt.size() % 4U) != 0U) {
            sfnt.push_back(0U);
        }
    }

    if (head_offset != 0U && head_offset + 12U <= sfnt.size()) {
        const std::uint32_t TOTAL_SUM = compute_sfnt_checksum(sfnt);
        const std::uint32_t ADJUST = 0xB1B0AFBAU - TOTAL_SUM;
        write_be32(sfnt, head_offset + 8U, ADJUST);
    }
    return sfnt;
}

[[nodiscard]] auto copy_source_table(const TtfFont &font, std::uint32_t tag)
    -> std::vector<std::uint8_t> {
    const auto SLICE = font.FindTable(tag);
    if (!SLICE) {
        return {};
    }
    const std::span<const std::uint8_t> SUB =
        font.RawBytes().subspan(SLICE->m_offset, SLICE->m_length);
    return {SUB.begin(), SUB.end()};
}

[[nodiscard]] auto collect_closure_gids(const TtfFont &font,
                                        std::span<const char32_t> used_codepoints,
                                        std::set<std::uint16_t> &used_gids)
    -> std::expected<void, FontError> {
    used_gids.insert(0U);  // Always include .notdef
    std::vector<std::uint16_t> queue{};
    for (const char32_t CODEPOINT : used_codepoints) {
        const std::uint16_t GID = font.LookupGlyphId(CODEPOINT);
        if (used_gids.insert(GID).second) {
            queue.push_back(GID);
        }
    }

    std::size_t head_idx = 0U;
    std::vector<std::uint16_t> comps{};
    while (head_idx < queue.size() && used_gids.size() < 16384U) {
        const std::uint16_t CUR = queue.at(head_idx);
        ++head_idx;
        comps.clear();
        if (const auto RES = font.CollectCompositeComponents(CUR, comps); !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
        for (const std::uint16_t COMP_GID : comps) {
            if (used_gids.insert(COMP_GID).second) {
                queue.push_back(COMP_GID);
            }
        }
    }
    return {};
}

}  // namespace

auto TtfSubsetResult::MapOldToNew(std::uint16_t old_gid) const noexcept -> std::uint16_t {
    for (std::size_t idx = 0U; idx < m_new_to_old_gid.size(); ++idx) {
        if (m_new_to_old_gid.at(idx) == old_gid) {
            return static_cast<std::uint16_t>(idx);
        }
    }
    return 0U;
}

auto subset_ttf_font(const TtfFont &font, std::span<const char32_t> used_codepoints)
    -> std::expected<TtfSubsetResult, FontError> {
    std::set<std::uint16_t> used_gids{};
    if (const auto RES = collect_closure_gids(font, used_codepoints, used_gids); !RES)
        [[unlikely]] {
        return std::unexpected(RES.error());
    }

    TtfSubsetResult result{};
    std::map<std::uint16_t, std::uint16_t> old_to_new{};
    result.m_new_to_old_gid.reserve(used_gids.size());
    for (const std::uint16_t OLD_GID : used_gids) {
        const auto NEW_GID = static_cast<std::uint16_t>(result.m_new_to_old_gid.size());
        old_to_new.emplace(OLD_GID, NEW_GID);
        result.m_new_to_old_gid.push_back(OLD_GID);
    }

    std::set<char32_t> unique_cps(used_codepoints.begin(), used_codepoints.end());
    for (const char32_t CODEPOINT : unique_cps) {
        const std::uint16_t OLD_GID = font.LookupGlyphId(CODEPOINT);
        const auto FOUND = old_to_new.find(OLD_GID);
        const std::uint16_t NEW_GID = (FOUND != old_to_new.end()) ? FOUND->second : 0U;
        result.m_unicode_to_new_gid.emplace_back(CODEPOINT, NEW_GID);
    }

    // Build glyf, loca (32-bit long), and hmtx
    std::vector<std::uint8_t> glyf{};
    std::vector<std::uint8_t> loca{};
    std::vector<std::uint8_t> hmtx{};
    loca.reserve((result.m_new_to_old_gid.size() + 1U) * 4U);
    hmtx.reserve(result.m_new_to_old_gid.size() * 4U);

    for (const std::uint16_t OLD_GID : result.m_new_to_old_gid) {
        push_be32(loca, static_cast<std::uint32_t>(glyf.size()));
        const auto RAW_GLYPH = font.GetRawGlyphData(OLD_GID);
        if (!RAW_GLYPH) [[unlikely]] {
            return std::unexpected(RAW_GLYPH.error());
        }
        if (!RAW_GLYPH->empty()) {
            std::vector<std::uint8_t> glyph_copy(RAW_GLYPH->begin(), RAW_GLYPH->end());
            if (const auto RW_RES = rewrite_composite_gids(glyph_copy, old_to_new); !RW_RES)
                [[unlikely]] {
                return std::unexpected(RW_RES.error());
            }
            glyf.insert(glyf.end(), glyph_copy.begin(), glyph_copy.end());
            while ((glyf.size() % 4U) != 0U) {
                glyf.push_back(0U);
            }
        }

        const TtfHorizontalMetric MET = font.GetHorizontalMetric(OLD_GID);
        push_be16(hmtx, MET.m_advance_width);
        push_be16(hmtx, static_cast<std::uint16_t>(MET.m_left_side_bearing));
    }
    push_be32(loca, static_cast<std::uint32_t>(glyf.size()));
    if (glyf.empty()) {
        glyf.resize(4U, 0U);
    }

    const auto NEW_NUM_GLYPHS = static_cast<std::uint16_t>(result.m_new_to_old_gid.size());

    // Patch head (checkSumAdjustment=0, indexToLocFormat=1)
    std::vector<std::uint8_t> head = copy_source_table(font, TAG_HEAD);
    if (head.size() < 54U) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    write_be32(head, 8U, 0U);
    write_be16(head, 50U, 1U);

    // Patch hhea (numberOfHMetrics = NEW_NUM_GLYPHS)
    std::vector<std::uint8_t> hhea = copy_source_table(font, TAG_HHEA);
    if (hhea.size() < 36U) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    write_be16(hhea, 34U, NEW_NUM_GLYPHS);

    // Patch maxp (numGlyphs = NEW_NUM_GLYPHS)
    std::vector<std::uint8_t> maxp = copy_source_table(font, TAG_MAXP);
    if (maxp.size() < 6U) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    write_be16(maxp, 4U, NEW_NUM_GLYPHS);

    // Minimal post v3.0 (no glyph name strings needed)
    std::vector<std::uint8_t> post(32U, 0U);
    write_be32(post, 0U, 0x00030000U);

    std::vector<TableBlob> tables{};
    tables.push_back(TableBlob{
        .m_tag = TAG_HEAD,
        .m_bytes = std::move(head),
    });
    tables.push_back(TableBlob{
        .m_tag = TAG_HHEA,
        .m_bytes = std::move(hhea),
    });
    tables.push_back(TableBlob{
        .m_tag = TAG_MAXP,
        .m_bytes = std::move(maxp),
    });
    tables.push_back(TableBlob{
        .m_tag = TAG_HMTX,
        .m_bytes = std::move(hmtx),
    });
    tables.push_back(TableBlob{
        .m_tag = TAG_CMAP,
        .m_bytes = build_subset_cmap(result.m_unicode_to_new_gid),
    });
    tables.push_back(TableBlob{
        .m_tag = TAG_LOCA,
        .m_bytes = std::move(loca),
    });
    tables.push_back(TableBlob{
        .m_tag = TAG_GLYF,
        .m_bytes = std::move(glyf),
    });
    tables.push_back(TableBlob{
        .m_tag = TAG_POST,
        .m_bytes = std::move(post),
    });

    if (std::vector<std::uint8_t> os2 = copy_source_table(font, TAG_OS2); !os2.empty()) {
        tables.push_back(TableBlob{
            .m_tag = TAG_OS2,
            .m_bytes = std::move(os2),
        });
    }
    if (std::vector<std::uint8_t> name_tbl = copy_source_table(font, TAG_NAME); !name_tbl.empty()) {
        tables.push_back(TableBlob{
            .m_tag = TAG_NAME,
            .m_bytes = std::move(name_tbl),
        });
    }

    result.m_ttf_bytes = assemble_sfnt(std::move(tables));
    return result;
}

}  // namespace chartplus::utilities
