// /////////////////////////////////////////////////////////////////////////////
// Name:        src/utilities/ttf_font.cpp
// Purpose:     Hardened TrueType (.ttf) parser, UTF-8 decoder & outline loader
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/ttf_font.hpp"

#include "chartplus/utilities/sanitize.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <fstream>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chartplus::utilities {

namespace {

inline constexpr std::uint32_t SFNT_TRUETYPE_1 = 0x00010000U;
inline constexpr std::uint32_t SFNT_TRUETYPE_MAC = 0x74727565U;  // 'true'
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
inline constexpr std::uint32_t TAG_KERN = make_sfnt_tag('k', 'e', 'r', 'n');

inline constexpr std::uint16_t COMP_ARG_1_AND_2_ARE_WORDS = 0x0001U;
inline constexpr std::uint16_t COMP_ARGS_ARE_XY_VALUES = 0x0002U;
inline constexpr std::uint16_t COMP_WE_HAVE_A_SCALE = 0x0008U;
inline constexpr std::uint16_t COMP_MORE_COMPONENTS = 0x0020U;
inline constexpr std::uint16_t COMP_WE_HAVE_XY_SCALE = 0x0040U;
inline constexpr std::uint16_t COMP_WE_HAVE_2X2 = 0x0080U;

[[nodiscard]] auto read_u8(std::span<const std::uint8_t> buf, std::size_t off) noexcept
    -> std::optional<std::uint8_t> {
    if (off >= buf.size()) {
        return std::nullopt;
    }
    return buf.subspan(off, 1U).front();
}

[[nodiscard]] auto read_u16(std::span<const std::uint8_t> buf, std::size_t off) noexcept
    -> std::optional<std::uint16_t> {
    if (off > buf.size() || (buf.size() - off) < 2U) {
        return std::nullopt;
    }
    const std::span<const std::uint8_t> SUB = buf.subspan(off, 2U);
    const auto HI_BYTE = static_cast<std::uint32_t>(SUB.front());
    const auto LO_BYTE = static_cast<std::uint32_t>(SUB.back());
    return static_cast<std::uint16_t>((HI_BYTE << 8U) | LO_BYTE);
}

[[nodiscard]] auto read_i16(std::span<const std::uint8_t> buf, std::size_t off) noexcept
    -> std::optional<std::int16_t> {
    const auto VAL = read_u16(buf, off);
    if (!VAL) {
        return std::nullopt;
    }
    return static_cast<std::int16_t>(*VAL);
}

[[nodiscard]] auto read_u32(std::span<const std::uint8_t> buf, std::size_t off) noexcept
    -> std::optional<std::uint32_t> {
    if (off > buf.size() || (buf.size() - off) < 4U) {
        return std::nullopt;
    }
    const std::span<const std::uint8_t> SUB = buf.subspan(off, 4U);
    const std::uint32_t BYTE0 = SUB.subspan(0U, 1U).front();
    const std::uint32_t BYTE1 = SUB.subspan(1U, 1U).front();
    const std::uint32_t BYTE2 = SUB.subspan(2U, 1U).front();
    const std::uint32_t BYTE3 = SUB.subspan(3U, 1U).front();
    return (BYTE0 << 24U) | (BYTE1 << 16U) | (BYTE2 << 8U) | BYTE3;
}

[[nodiscard]] auto read_i32(std::span<const std::uint8_t> buf, std::size_t off) noexcept
    -> std::optional<std::int32_t> {
    const auto VAL = read_u32(buf, off);
    if (!VAL) {
        return std::nullopt;
    }
    return static_cast<std::int32_t>(*VAL);
}

[[nodiscard]] auto read_f2dot14(std::span<const std::uint8_t> buf, std::size_t off) noexcept
    -> std::optional<double> {
    const auto RAW = read_i16(buf, off);
    if (!RAW) {
        return std::nullopt;
    }
    return static_cast<double>(*RAW) / 16384.0;
}

struct SimpleGlyphFlags {
    std::vector<std::uint8_t> m_flags;
    std::size_t m_next_offset{
        0U,
    };
};

[[nodiscard]] auto unpack_simple_flags(std::span<const std::uint8_t> glyph_data,
                                       std::size_t start_off,
                                       std::size_t point_count)
    -> std::expected<SimpleGlyphFlags, FontError> {
    SimpleGlyphFlags res{};
    res.m_flags.reserve(point_count);
    std::size_t cursor = start_off;
    while (res.m_flags.size() < point_count) {
        const auto FLAG = read_u8(glyph_data, cursor);
        if (!FLAG) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        ++cursor;
        res.m_flags.push_back(*FLAG);
        if ((*FLAG & 0x08U) != 0U) {
            const auto REPEAT = read_u8(glyph_data, cursor);
            if (!REPEAT) [[unlikely]] {
                return std::unexpected(FontError::CORRUPT_TABLE);
            }
            ++cursor;
            const std::size_t REMAIN = point_count - res.m_flags.size();
            if (static_cast<std::size_t>(*REPEAT) > REMAIN) [[unlikely]] {
                return std::unexpected(FontError::CORRUPT_TABLE);
            }
            res.m_flags.insert(res.m_flags.end(), static_cast<std::size_t>(*REPEAT), *FLAG);
        }
    }
    res.m_next_offset = cursor;
    return res;
}

[[nodiscard]] auto decode_simple_coords(std::span<const std::uint8_t> glyph_data,
                                        std::size_t &cursor,
                                        std::span<const std::uint8_t> flags,
                                        std::uint8_t short_bit,
                                        std::uint8_t same_or_pos_bit,
                                        std::vector<double> &out_coords)
    -> std::expected<void, FontError> {
    out_coords.clear();
    out_coords.reserve(flags.size());
    std::int32_t running = 0;
    for (const std::uint8_t FLAG : flags) {
        if ((FLAG & short_bit) != 0U) {
            const auto DELTA = read_u8(glyph_data, cursor);
            if (!DELTA) [[unlikely]] {
                return std::unexpected(FontError::CORRUPT_TABLE);
            }
            ++cursor;
            const auto SIGNED_D = static_cast<std::int32_t>(*DELTA);
            running += ((FLAG & same_or_pos_bit) != 0U) ? SIGNED_D : -SIGNED_D;
        } else if ((FLAG & same_or_pos_bit) == 0U) {
            const auto DELTA = read_i16(glyph_data, cursor);
            if (!DELTA) [[unlikely]] {
                return std::unexpected(FontError::CORRUPT_TABLE);
            }
            cursor += 2U;
            running += static_cast<std::int32_t>(*DELTA);
        }
        out_coords.push_back(static_cast<double>(running));
    }
    return {};
}

[[nodiscard]] auto parse_simple_glyph(std::span<const std::uint8_t> glyph_data,
                                      std::size_t contour_count,
                                      TtfGlyphOutline &out_outline)
    -> std::expected<void, FontError> {
    std::size_t cursor = 10U;
    std::vector<std::uint16_t> end_pts{};
    end_pts.reserve(contour_count);
    std::uint16_t prev_end = 0U;
    for (std::size_t idx = 0U; idx < contour_count; ++idx) {
        const auto END_PT = read_u16(glyph_data, cursor);
        if (!END_PT) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        if (idx > 0U && *END_PT < prev_end) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        prev_end = *END_PT;
        end_pts.push_back(*END_PT);
        cursor += 2U;
    }

    const std::size_t POINT_COUNT = static_cast<std::size_t>(end_pts.back()) + 1U;
    if (POINT_COUNT > MAX_TTF_GLYPH_POINTS) [[unlikely]] {
        return std::unexpected(FontError::GLYPH_LIMIT_EXCEEDED);
    }

    const auto INSTR_LEN = read_u16(glyph_data, cursor);
    if (!INSTR_LEN) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    cursor += 2U;
    if (cursor > glyph_data.size() ||
        static_cast<std::size_t>(*INSTR_LEN) > (glyph_data.size() - cursor)) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    cursor += static_cast<std::size_t>(*INSTR_LEN);

    auto flags_res = unpack_simple_flags(glyph_data, cursor, POINT_COUNT);
    if (!flags_res) [[unlikely]] {
        return std::unexpected(flags_res.error());
    }
    cursor = flags_res->m_next_offset;

    std::vector<double> x_coords{};
    std::vector<double> y_coords{};
    if (const auto X_RES =
            decode_simple_coords(glyph_data, cursor, flags_res->m_flags, 0x02U, 0x10U, x_coords);
        !X_RES) [[unlikely]] {
        return std::unexpected(X_RES.error());
    }
    if (const auto Y_RES =
            decode_simple_coords(glyph_data, cursor, flags_res->m_flags, 0x04U, 0x20U, y_coords);
        !Y_RES) [[unlikely]] {
        return std::unexpected(Y_RES.error());
    }

    std::size_t start_idx = 0U;
    for (const std::uint16_t END_PT : end_pts) {
        TtfContour contour{};
        const auto END_IDX = static_cast<std::size_t>(END_PT);
        contour.m_points.reserve((END_IDX - start_idx) + 1U);
        for (std::size_t pt_idx = start_idx; pt_idx <= END_IDX; ++pt_idx) {
            contour.m_points.push_back(TtfOutlinePoint{
                .m_x = x_coords.at(pt_idx),
                .m_y = y_coords.at(pt_idx),
                .m_on_curve = (flags_res->m_flags.at(pt_idx) & 0x01U) != 0U,
            });
        }
        if (contour.m_points.size() >= 2U) {
            out_outline.m_contours.push_back(std::move(contour));
        }
        start_idx = END_IDX + 1U;
    }
    return {};
}

struct CompositeComponent {
    std::uint16_t m_flags{
        0U,
    };
    std::uint16_t m_glyph_id{
        0U,
    };
    double m_dx{
        0.0,
    };
    double m_dy{
        0.0,
    };
    double m_a{
        1.0,
    };
    double m_b{
        0.0,
    };
    double m_c{
        0.0,
    };
    double m_d{
        1.0,
    };
};

[[nodiscard]] auto read_composite_component(std::span<const std::uint8_t> glyph_data,
                                            std::size_t &cursor)
    -> std::expected<CompositeComponent, FontError> {
    const auto FLAGS = read_u16(glyph_data, cursor);
    const auto GID = read_u16(glyph_data, cursor + 2U);
    if (!FLAGS || !GID) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    cursor += 4U;

    CompositeComponent comp{};
    comp.m_flags = *FLAGS;
    comp.m_glyph_id = *GID;

    if ((*FLAGS & COMP_ARG_1_AND_2_ARE_WORDS) != 0U) {
        const auto ARG1 = read_i16(glyph_data, cursor);
        const auto ARG2 = read_i16(glyph_data, cursor + 2U);
        if (!ARG1 || !ARG2) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        cursor += 4U;
        if ((*FLAGS & COMP_ARGS_ARE_XY_VALUES) != 0U) {
            comp.m_dx = static_cast<double>(*ARG1);
            comp.m_dy = static_cast<double>(*ARG2);
        }
    } else {
        const auto ARG1 = read_u8(glyph_data, cursor);
        const auto ARG2 = read_u8(glyph_data, cursor + 1U);
        if (!ARG1 || !ARG2) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        cursor += 2U;
        if ((*FLAGS & COMP_ARGS_ARE_XY_VALUES) != 0U) {
            comp.m_dx = static_cast<double>(static_cast<std::int8_t>(*ARG1));
            comp.m_dy = static_cast<double>(static_cast<std::int8_t>(*ARG2));
        }
    }

    if ((*FLAGS & COMP_WE_HAVE_A_SCALE) != 0U) {
        const auto SCALE = read_f2dot14(glyph_data, cursor);
        if (!SCALE) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        cursor += 2U;
        comp.m_a = *SCALE;
        comp.m_d = *SCALE;
    } else if ((*FLAGS & COMP_WE_HAVE_XY_SCALE) != 0U) {
        const auto SCALE_X = read_f2dot14(glyph_data, cursor);
        const auto SCALE_Y = read_f2dot14(glyph_data, cursor + 2U);
        if (!SCALE_X || !SCALE_Y) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        cursor += 4U;
        comp.m_a = *SCALE_X;
        comp.m_d = *SCALE_Y;
    } else if ((*FLAGS & COMP_WE_HAVE_2X2) != 0U) {
        const auto MAT_A = read_f2dot14(glyph_data, cursor);
        const auto MAT_B = read_f2dot14(glyph_data, cursor + 2U);
        const auto MAT_C = read_f2dot14(glyph_data, cursor + 4U);
        const auto MAT_D = read_f2dot14(glyph_data, cursor + 6U);
        if (!MAT_A || !MAT_B || !MAT_C || !MAT_D) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        cursor += 8U;
        comp.m_a = *MAT_A;
        comp.m_b = *MAT_B;
        comp.m_c = *MAT_C;
        comp.m_d = *MAT_D;
    }
    return comp;
}

[[nodiscard]] auto sanitize_ps_name(std::string_view raw) -> std::string {
    std::string clean{};
    clean.reserve(std::min<std::size_t>(raw.size(), 63U));
    for (const char CHR : raw) {
        if (clean.size() >= 63U) {
            break;
        }
        const auto VAL = static_cast<std::uint8_t>(CHR);
        const bool IS_ALNUM = (VAL >= 'A' && VAL <= 'Z') || (VAL >= 'a' && VAL <= 'z') ||
                              (VAL >= '0' && VAL <= '9') || VAL == '-' || VAL == '_';
        if (IS_ALNUM) {
            clean.push_back(CHR);
        }
    }
    if (clean.empty()) {
        return "ChartPlusFont";
    }
    return clean;
}

[[nodiscard]] constexpr bool is_utf8_cont(std::uint8_t byte_val) noexcept {
    return (byte_val & 0xC0U) == 0x80U;
}

[[nodiscard]] auto decode_utf8_multibyte(std::string_view utf8_text,
                                         std::size_t &idx,
                                         std::uint8_t lead,
                                         std::size_t seq_len,
                                         std::uint8_t lead_mask,
                                         char32_t min_valid) noexcept -> char32_t {
    if ((idx + seq_len) > utf8_text.size()) {
        ++idx;
        return U'\uFFFD';
    }
    auto codepoint = static_cast<char32_t>(lead & lead_mask);
    for (std::size_t step = 1U; step < seq_len; ++step) {
        const auto CONT = static_cast<std::uint8_t>(utf8_text.at(idx + step));
        if (!is_utf8_cont(CONT)) {
            ++idx;
            return U'\uFFFD';
        }
        codepoint = (codepoint << 6U) | static_cast<char32_t>(CONT & 0x3FU);
    }
    idx += seq_len;
    const bool IS_SURROGATE = (codepoint >= 0xD800U && codepoint <= 0xDFFFU);
    if (codepoint < min_valid || codepoint > 0x10FFFFU || IS_SURROGATE) {
        return U'\uFFFD';
    }
    return codepoint;
}

[[nodiscard]] auto decode_utf8_sequence(std::string_view utf8_text, std::size_t &idx) noexcept
    -> char32_t {
    const auto LEAD = static_cast<std::uint8_t>(utf8_text.at(idx));
    if (LEAD < 0x80U) {
        ++idx;
        return static_cast<char32_t>(LEAD);
    }
    if ((LEAD & 0xE0U) == 0xC0U) {
        return decode_utf8_multibyte(utf8_text, idx, LEAD, 2U, 0x1FU, 0x80U);
    }
    if ((LEAD & 0xF0U) == 0xE0U) {
        return decode_utf8_multibyte(utf8_text, idx, LEAD, 3U, 0x0FU, 0x800U);
    }
    if ((LEAD & 0xF8U) == 0xF0U) {
        return decode_utf8_multibyte(utf8_text, idx, LEAD, 4U, 0x07U, 0x10000U);
    }
    ++idx;
    return U'\uFFFD';
}

}  // namespace

void decode_utf8_codepoints(std::string_view utf8_text,
                            std::vector<char32_t> &out_codepoints,
                            std::size_t max_codepoints) {
    out_codepoints.clear();
    out_codepoints.reserve(std::min(utf8_text.size(), max_codepoints));
    std::size_t idx = 0U;
    while (idx < utf8_text.size() && out_codepoints.size() < max_codepoints) {
        out_codepoints.push_back(decode_utf8_sequence(utf8_text, idx));
    }
}

auto TtfFont::LoadFromMemory(std::span<const std::uint8_t> ttf_bytes)
    -> std::expected<std::shared_ptr<const TtfFont>, FontError> {
    if (ttf_bytes.empty()) [[unlikely]] {
        return std::unexpected(FontError::EMPTY_DATA);
    }
    if (ttf_bytes.size() > MAX_TTF_FONT_BYTES) [[unlikely]] {
        return std::unexpected(FontError::SIZE_LIMIT_EXCEEDED);
    }

    std::shared_ptr<TtfFont> font(new TtfFont());
    font->m_raw_data.assign(ttf_bytes.begin(), ttf_bytes.end());
    if (const auto RES = font->ParseTables(); !RES) [[unlikely]] {
        return std::unexpected(RES.error());
    }
    return std::static_pointer_cast<const TtfFont>(font);
}

auto TtfFont::LoadFromFile(std::string_view file_path)
    -> std::expected<std::shared_ptr<const TtfFont>, FontError> {
    if (file_path.empty()) [[unlikely]] {
        return std::unexpected(FontError::FILE_IO_FAILED);
    }
    std::ifstream stream(std::string{file_path}, std::ios::binary | std::ios::ate);
    if (!stream.is_open()) [[unlikely]] {
        return std::unexpected(FontError::FILE_IO_FAILED);
    }
    const std::streampos END_POS = stream.tellg();
    if (END_POS <= 0) [[unlikely]] {
        return std::unexpected(FontError::EMPTY_DATA);
    }
    const auto FILE_SIZE = static_cast<std::size_t>(END_POS);
    if (FILE_SIZE > MAX_TTF_FONT_BYTES) [[unlikely]] {
        return std::unexpected(FontError::SIZE_LIMIT_EXCEEDED);
    }
    stream.seekg(0, std::ios::beg);
    std::string raw_chars(FILE_SIZE, '\0');
    if (!stream.read(raw_chars.data(), static_cast<std::streamsize>(FILE_SIZE))) [[unlikely]] {
        return std::unexpected(FontError::FILE_IO_FAILED);
    }
    std::vector<std::uint8_t> bytes(FILE_SIZE);
    for (std::size_t idx = 0U; idx < FILE_SIZE; ++idx) {
        bytes.at(idx) = static_cast<std::uint8_t>(raw_chars.at(idx));
    }
    return LoadFromMemory(bytes);
}

auto TtfFont::FindTable(std::uint32_t tag) const noexcept -> std::optional<TtfTableSlice> {
    for (const TtfTableSlice &tbl : m_tables) {
        if (tbl.m_tag == tag) {
            return tbl;
        }
    }
    return std::nullopt;
}

auto TtfFont::ParseTables() -> std::expected<void, FontError> {
    const std::span<const std::uint8_t> RAW{m_raw_data};
    const auto SFNT_VER = read_u32(RAW, 0U);
    const auto NUM_TABLES = read_u16(RAW, 4U);
    if (!SFNT_VER || !NUM_TABLES) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    if (*SFNT_VER != SFNT_TRUETYPE_1 && *SFNT_VER != SFNT_TRUETYPE_MAC) [[unlikely]] {
        return std::unexpected(FontError::UNSUPPORTED_FONT_FORMAT);
    }
    if (*NUM_TABLES == 0U || *NUM_TABLES > 256U) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }

    m_tables.reserve(*NUM_TABLES);
    for (std::size_t idx = 0U; idx < static_cast<std::size_t>(*NUM_TABLES); ++idx) {
        const std::size_t REC_OFF = 12U + (idx * 16U);
        const auto TAG = read_u32(RAW, REC_OFF);
        const auto OFFSET = read_u32(RAW, REC_OFF + 8U);
        const auto LENGTH = read_u32(RAW, REC_OFF + 12U);
        if (!TAG || !OFFSET || !LENGTH) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        const auto END_RES =
            checked_add_size(static_cast<std::size_t>(*OFFSET), static_cast<std::size_t>(*LENGTH));
        if (!END_RES || *END_RES > RAW.size()) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        m_tables.push_back(TtfTableSlice{
            .m_tag = *TAG,
            .m_offset = *OFFSET,
            .m_length = *LENGTH,
        });
    }

    const auto LOCA = FindTable(TAG_LOCA);
    const auto GLYF = FindTable(TAG_GLYF);
    if (!LOCA || !GLYF) [[unlikely]] {
        return std::unexpected(FontError::MISSING_REQUIRED_TABLE);
    }
    m_loca_table = *LOCA;
    m_glyf_table = *GLYF;

    if (const auto RES = ParseHeadMaxpHhea(); !RES) [[unlikely]] {
        return std::unexpected(RES.error());
    }
    if (const auto RES = ParseHmtx(); !RES) [[unlikely]] {
        return std::unexpected(RES.error());
    }
    if (const auto RES = ParseCmap(); !RES) [[unlikely]] {
        return std::unexpected(RES.error());
    }

    ParseOptionalMetadata();
    ParseKernTable();
    return {};
}

auto TtfFont::ParseHeadMaxpHhea() -> std::expected<void, FontError> {
    const std::span<const std::uint8_t> RAW{m_raw_data};
    const auto HEAD = FindTable(TAG_HEAD);
    const auto HHEA = FindTable(TAG_HHEA);
    const auto MAXP = FindTable(TAG_MAXP);
    if (!HEAD || !HHEA || !MAXP) [[unlikely]] {
        return std::unexpected(FontError::MISSING_REQUIRED_TABLE);
    }
    if (HEAD->m_length < 54U || HHEA->m_length < 36U || MAXP->m_length < 6U) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }

    const auto UPEM = read_u16(RAW, HEAD->m_offset + 18U);
    const auto XMIN = read_i16(RAW, HEAD->m_offset + 36U);
    const auto YMIN = read_i16(RAW, HEAD->m_offset + 38U);
    const auto XMAX = read_i16(RAW, HEAD->m_offset + 40U);
    const auto YMAX = read_i16(RAW, HEAD->m_offset + 42U);
    const auto LOCA_FMT = read_i16(RAW, HEAD->m_offset + 50U);
    const auto ASC = read_i16(RAW, HHEA->m_offset + 4U);
    const auto DESC = read_i16(RAW, HHEA->m_offset + 6U);
    const auto LGAP = read_i16(RAW, HHEA->m_offset + 8U);
    const auto NUM_GLYPHS = read_u16(RAW, MAXP->m_offset + 4U);

    if (!UPEM || *UPEM < 16U || !XMIN || !YMIN || !XMAX || !YMAX || !LOCA_FMT || !ASC || !DESC ||
        !LGAP || !NUM_GLYPHS || *NUM_GLYPHS == 0U) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    if (*LOCA_FMT != 0 && *LOCA_FMT != 1) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }

    m_metrics.m_units_per_em = *UPEM;
    m_metrics.m_num_glyphs = *NUM_GLYPHS;
    m_metrics.m_ascender = *ASC;
    m_metrics.m_descender = *DESC;
    m_metrics.m_line_gap = *LGAP;
    m_metrics.m_bbox_xmin = *XMIN;
    m_metrics.m_bbox_ymin = *YMIN;
    m_metrics.m_bbox_xmax = *XMAX;
    m_metrics.m_bbox_ymax = *YMAX;
    m_metrics.m_cap_height = static_cast<std::int16_t>((static_cast<int>(*ASC) * 7) / 10);
    m_metrics.m_x_height = static_cast<std::int16_t>(static_cast<int>(*ASC) / 2);
    m_metrics.m_loca_is_long = (*LOCA_FMT == 1);

    const std::size_t ENTRY_SIZE = m_metrics.m_loca_is_long ? 4U : 2U;
    const std::size_t REQUIRED_LOCA = (static_cast<std::size_t>(*NUM_GLYPHS) + 1U) * ENTRY_SIZE;
    if (m_loca_table.m_length < REQUIRED_LOCA) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    return {};
}

auto TtfFont::ParseHmtx() -> std::expected<void, FontError> {
    const std::span<const std::uint8_t> RAW{m_raw_data};
    const auto HHEA = FindTable(TAG_HHEA);
    const auto HMTX = FindTable(TAG_HMTX);
    if (!HHEA || !HMTX) [[unlikely]] {
        return std::unexpected(FontError::MISSING_REQUIRED_TABLE);
    }

    const auto NUM_HMETRICS = read_u16(RAW, HHEA->m_offset + 34U);
    if (!NUM_HMETRICS || *NUM_HMETRICS == 0U || *NUM_HMETRICS > m_metrics.m_num_glyphs)
        [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }

    const std::size_t LONG_BYTES = static_cast<std::size_t>(*NUM_HMETRICS) * 4U;
    const auto EXTRA_COUNT = static_cast<std::size_t>(m_metrics.m_num_glyphs - *NUM_HMETRICS);
    if (HMTX->m_length < LONG_BYTES + (EXTRA_COUNT * 2U)) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }

    m_hmtx.resize(m_metrics.m_num_glyphs);
    std::uint16_t last_adv = 0U;
    for (std::size_t idx = 0U; idx < static_cast<std::size_t>(*NUM_HMETRICS); ++idx) {
        const std::size_t OFF = HMTX->m_offset + (idx * 4U);
        const auto ADV = read_u16(RAW, OFF);
        const auto LSB = read_i16(RAW, OFF + 2U);
        if (!ADV || !LSB) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        last_adv = *ADV;
        m_hmtx.at(idx) = TtfHorizontalMetric{
            .m_advance_width = *ADV,
            .m_left_side_bearing = *LSB,
        };
    }

    for (std::size_t idx = 0U; idx < EXTRA_COUNT; ++idx) {
        const std::size_t OFF = HMTX->m_offset + LONG_BYTES + (idx * 2U);
        const auto LSB = read_i16(RAW, OFF);
        if (!LSB) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        m_hmtx.at(static_cast<std::size_t>(*NUM_HMETRICS) + idx) = TtfHorizontalMetric{
            .m_advance_width = last_adv,
            .m_left_side_bearing = *LSB,
        };
    }
    return {};
}

struct CmapSubtableSelection {
    std::optional<std::uint32_t> m_fmt12_offset;
    std::optional<std::uint32_t> m_fmt4_offset;
};

[[nodiscard]] auto scan_cmap_subtables(std::span<const std::uint8_t> raw,
                                       TtfTableSlice cmap_slice,
                                       std::uint16_t num_recs)
    -> std::expected<CmapSubtableSelection, FontError> {
    CmapSubtableSelection sel{};
    for (std::size_t idx = 0U; idx < static_cast<std::size_t>(num_recs); ++idx) {
        const std::size_t REC_OFF = cmap_slice.m_offset + 4U + (idx * 8U);
        const auto PLAT = read_u16(raw, REC_OFF);
        const auto ENC = read_u16(raw, REC_OFF + 2U);
        const auto SUB_OFF = read_u32(raw, REC_OFF + 4U);
        if (!PLAT || !ENC || !SUB_OFF) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        const bool IS_UNICODE = (*PLAT == 0U) || (*PLAT == 3U && (*ENC == 1U || *ENC == 10U));
        if (!IS_UNICODE) {
            continue;
        }
        const auto ABS_OFF = checked_add_size(static_cast<std::size_t>(cmap_slice.m_offset),
                                              static_cast<std::size_t>(*SUB_OFF));
        if (!ABS_OFF || *ABS_OFF >= raw.size()) {
            continue;
        }
        const auto FMT = read_u16(raw, *ABS_OFF);
        if (FMT && *FMT == 12U && !sel.m_fmt12_offset) {
            sel.m_fmt12_offset = static_cast<std::uint32_t>(*ABS_OFF);
        } else if (FMT && *FMT == 4U && !sel.m_fmt4_offset) {
            sel.m_fmt4_offset = static_cast<std::uint32_t>(*ABS_OFF);
        }
    }
    return sel;
}

auto TtfFont::ParseCmap() -> std::expected<void, FontError> {
    const std::span<const std::uint8_t> RAW{m_raw_data};
    const auto CMAP = FindTable(TAG_CMAP);
    if (!CMAP || CMAP->m_length < 4U) [[unlikely]] {
        return std::unexpected(FontError::MISSING_REQUIRED_TABLE);
    }

    const auto NUM_RECS = read_u16(RAW, CMAP->m_offset + 2U);
    if (!NUM_RECS) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }

    const auto SEL = scan_cmap_subtables(RAW, *CMAP, *NUM_RECS);
    if (!SEL) [[unlikely]] {
        return std::unexpected(SEL.error());
    }
    if (SEL->m_fmt12_offset) {
        if (const auto RES = ParseCmapFormat12(*SEL->m_fmt12_offset); !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }
    if (SEL->m_fmt4_offset) {
        if (const auto RES = ParseCmapFormat4(*SEL->m_fmt4_offset); !RES) [[unlikely]] {
            return std::unexpected(RES.error());
        }
    }
    if (m_cmap12_groups.empty() && m_cmap4_segs.empty()) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    return {};
}

auto TtfFont::ParseCmapFormat4(std::uint32_t subtable_offset) -> std::expected<void, FontError> {
    const std::span<const std::uint8_t> RAW{m_raw_data};
    const auto SEG_COUNT_X2 = read_u16(RAW, subtable_offset + 6U);
    if (!SEG_COUNT_X2 || (*SEG_COUNT_X2 % 2U) != 0U || *SEG_COUNT_X2 == 0U) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    const std::size_t SEG_COUNT = static_cast<std::size_t>(*SEG_COUNT_X2) / 2U;
    const std::size_t END_BASE = subtable_offset + 14U;
    const std::size_t START_BASE = END_BASE + (SEG_COUNT * 2U) + 2U;
    const std::size_t DELTA_BASE = START_BASE + (SEG_COUNT * 2U);
    const std::size_t RANGE_BASE = DELTA_BASE + (SEG_COUNT * 2U);
    if (RANGE_BASE + (SEG_COUNT * 2U) > RAW.size()) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }

    m_cmap4_segs.reserve(SEG_COUNT);
    for (std::size_t idx = 0U; idx < SEG_COUNT; ++idx) {
        const auto END_CODE = read_u16(RAW, END_BASE + (idx * 2U));
        const auto START_CODE = read_u16(RAW, START_BASE + (idx * 2U));
        const auto DELTA = read_i16(RAW, DELTA_BASE + (idx * 2U));
        const auto RANGE_OFF = read_u16(RAW, RANGE_BASE + (idx * 2U));
        if (!END_CODE || !START_CODE || !DELTA || !RANGE_OFF) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        m_cmap4_segs.push_back(CmapFormat4Seg{
            .m_start_code = *START_CODE,
            .m_end_code = *END_CODE,
            .m_id_delta = *DELTA,
            .m_id_range_offset = *RANGE_OFF,
            .m_range_offset_pos = static_cast<std::uint32_t>(RANGE_BASE + (idx * 2U)),
        });
    }
    return {};
}

auto TtfFont::ParseCmapFormat12(std::uint32_t subtable_offset) -> std::expected<void, FontError> {
    const std::span<const std::uint8_t> RAW{m_raw_data};
    const auto NUM_GROUPS = read_u32(RAW, subtable_offset + 12U);
    if (!NUM_GROUPS || *NUM_GROUPS > 1'000'000U) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    const auto GROUPS_BYTES = checked_mul_size(static_cast<std::size_t>(*NUM_GROUPS), 12U);
    if (!GROUPS_BYTES || (static_cast<std::size_t>(subtable_offset) + 16U + *GROUPS_BYTES) >
                             RAW.size()) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }

    m_cmap12_groups.reserve(*NUM_GROUPS);
    for (std::size_t idx = 0U; idx < static_cast<std::size_t>(*NUM_GROUPS); ++idx) {
        const std::size_t OFF = static_cast<std::size_t>(subtable_offset) + 16U + (idx * 12U);
        const auto START_CP = read_u32(RAW, OFF);
        const auto END_CP = read_u32(RAW, OFF + 4U);
        const auto START_GID = read_u32(RAW, OFF + 8U);
        if (!START_CP || !END_CP || !START_GID) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        m_cmap12_groups.push_back(CmapFormat12Group{
            .m_start_char = *START_CP,
            .m_end_char = *END_CP,
            .m_start_gid = *START_GID,
        });
    }
    return {};
}

[[nodiscard]] auto decode_ps_name_record(std::span<const std::uint8_t> str_bytes,
                                         std::uint16_t platform) -> std::string {
    std::string extracted{};
    if (platform == 3U && (str_bytes.size() % 2U) == 0U) {
        for (std::size_t pos = 0U; pos + 1U < str_bytes.size(); pos += 2U) {
            const std::uint8_t HI_BYTE = str_bytes.subspan(pos, 1U).front();
            const std::uint8_t LO_BYTE = str_bytes.subspan(pos + 1U, 1U).front();
            if (HI_BYTE == 0U) {
                extracted.push_back(static_cast<char>(LO_BYTE));
            }
        }
    } else if (platform == 1U) {
        for (const std::uint8_t BYTE_VAL : str_bytes) {
            extracted.push_back(static_cast<char>(BYTE_VAL));
        }
    }
    return extracted;
}

[[nodiscard]] auto extract_ps_name_from_table(std::span<const std::uint8_t> raw,
                                              TtfTableSlice name_tbl) -> std::string {
    const auto COUNT = read_u16(raw, name_tbl.m_offset + 2U);
    const auto STR_OFF = read_u16(raw, name_tbl.m_offset + 4U);
    if (!COUNT || !STR_OFF) {
        return {};
    }
    for (std::size_t idx = 0U; idx < static_cast<std::size_t>(*COUNT); ++idx) {
        const std::size_t REC = name_tbl.m_offset + 6U + (idx * 12U);
        const auto PLAT = read_u16(raw, REC);
        const auto NAME_ID = read_u16(raw, REC + 6U);
        const auto LEN = read_u16(raw, REC + 8U);
        const auto OFF = read_u16(raw, REC + 10U);
        if (!PLAT || !NAME_ID || !LEN || !OFF || *NAME_ID != 6U) {
            continue;
        }
        const std::size_t ABS = static_cast<std::size_t>(name_tbl.m_offset) + *STR_OFF + *OFF;
        if (ABS > raw.size() || static_cast<std::size_t>(*LEN) > (raw.size() - ABS)) {
            continue;
        }
        std::string extracted = decode_ps_name_record(raw.subspan(ABS, *LEN), *PLAT);
        if (!extracted.empty()) {
            return sanitize_ps_name(extracted);
        }
    }
    return {};
}

void TtfFont::ParseOptionalMetadata() {
    const std::span<const std::uint8_t> RAW{m_raw_data};

    if (const auto OS2 = FindTable(TAG_OS2); OS2 && OS2->m_length >= 90U) {
        const auto VER = read_u16(RAW, OS2->m_offset);
        if (VER && *VER >= 2U) {
            if (const auto X_HEIGHT = read_i16(RAW, OS2->m_offset + 86U);
                X_HEIGHT && *X_HEIGHT > 0) {
                m_metrics.m_x_height = *X_HEIGHT;
            }
            if (const auto CAP_H = read_i16(RAW, OS2->m_offset + 88U); CAP_H && *CAP_H > 0) {
                m_metrics.m_cap_height = *CAP_H;
            }
        }
    }

    if (const auto POST = FindTable(TAG_POST); POST && POST->m_length >= 8U) {
        if (const auto FIXED_ANGLE = read_i32(RAW, POST->m_offset + 4U)) {
            m_metrics.m_italic_angle = static_cast<double>(*FIXED_ANGLE) / 65536.0;
        }
    }

    if (const auto NAME = FindTable(TAG_NAME); NAME && NAME->m_length >= 6U) {
        if (std::string ps_name = extract_ps_name_from_table(RAW, *NAME); !ps_name.empty()) {
            m_ps_name = std::move(ps_name);
        }
    }
}

void TtfFont::ParseKernTable() {
    const std::span<const std::uint8_t> RAW{m_raw_data};
    const auto KERN = FindTable(TAG_KERN);
    if (!KERN || KERN->m_length < 18U) {
        return;
    }
    const auto VER = read_u16(RAW, KERN->m_offset);
    const auto NTABLES = read_u16(RAW, KERN->m_offset + 2U);
    if (!VER || *VER != 0U || !NTABLES || *NTABLES == 0U) {
        return;
    }
    const std::size_t SUB = KERN->m_offset + 4U;
    const auto COV = read_u16(RAW, SUB + 4U);
    const auto NPAIRS = read_u16(RAW, SUB + 6U);
    if (!COV || !NPAIRS || ((*COV & 0xFF00U) != 0U) || ((*COV & 0x0001U) == 0U)) {
        return;
    }
    const std::size_t PAIR_BASE = SUB + 14U;
    const std::size_t NEEDED = static_cast<std::size_t>(*NPAIRS) * 6U;
    if (PAIR_BASE > RAW.size() || NEEDED > (RAW.size() - PAIR_BASE)) {
        return;
    }
    m_kern_pairs.reserve(*NPAIRS);
    for (std::size_t idx = 0U; idx < static_cast<std::size_t>(*NPAIRS); ++idx) {
        const auto LEFT = read_u16(RAW, PAIR_BASE + (idx * 6U));
        const auto RIGHT = read_u16(RAW, PAIR_BASE + (idx * 6U) + 2U);
        const auto VAL = read_i16(RAW, PAIR_BASE + (idx * 6U) + 4U);
        if (LEFT && RIGHT && VAL) {
            m_kern_pairs.push_back(KernPair{
                .m_key = (static_cast<std::uint32_t>(*LEFT) << 16U) | *RIGHT,
                .m_value = *VAL,
            });
        }
    }
    std::ranges::sort(m_kern_pairs, [](const KernPair &lhs, const KernPair &rhs) noexcept {
        return lhs.m_key < rhs.m_key;
    });
}

auto TtfFont::LookupGlyphId(char32_t codepoint) const noexcept -> std::uint16_t {
    const auto CP32 = static_cast<std::uint32_t>(codepoint);
    if (!m_cmap12_groups.empty()) {
        const auto FOUND = std::ranges::lower_bound(m_cmap12_groups,
                                                    CP32,
                                                    {},
                                                    [](const CmapFormat12Group &grp) noexcept {
                                                        return grp.m_end_char;
                                                    });
        if (FOUND != m_cmap12_groups.end() && CP32 >= FOUND->m_start_char &&
            CP32 <= FOUND->m_end_char) {
            const std::uint32_t GID = FOUND->m_start_gid + (CP32 - FOUND->m_start_char);
            if (GID < m_metrics.m_num_glyphs) {
                return static_cast<std::uint16_t>(GID);
            }
        }
    }

    if (CP32 <= 0xFFFFU && !m_cmap4_segs.empty()) {
        const auto CP16 = static_cast<std::uint16_t>(CP32);
        const auto FOUND = std::ranges::lower_bound(m_cmap4_segs,
                                                    CP16,
                                                    {},
                                                    [](const CmapFormat4Seg &seg) noexcept {
                                                        return seg.m_end_code;
                                                    });
        if (FOUND != m_cmap4_segs.end() && CP16 >= FOUND->m_start_code &&
            CP16 <= FOUND->m_end_code) {
            std::uint16_t gid = 0U;
            if (FOUND->m_id_range_offset == 0U) {
                gid = static_cast<std::uint16_t>(CP16 +
                                                 static_cast<std::uint16_t>(FOUND->m_id_delta));
            } else {
                const std::size_t ADDR =
                    static_cast<std::size_t>(FOUND->m_range_offset_pos) + FOUND->m_id_range_offset +
                    (static_cast<std::size_t>(CP16 - FOUND->m_start_code) * 2U);
                const auto RAW_GID = read_u16(m_raw_data, ADDR);
                if (RAW_GID && *RAW_GID != 0U) {
                    gid = static_cast<std::uint16_t>(*RAW_GID +
                                                     static_cast<std::uint16_t>(FOUND->m_id_delta));
                }
            }
            if (gid < m_metrics.m_num_glyphs) {
                return gid;
            }
        }
    }
    return 0U;
}

auto TtfFont::GetHorizontalMetric(std::uint16_t glyph_id) const noexcept -> TtfHorizontalMetric {
    if (m_hmtx.empty()) {
        return {};
    }
    if (glyph_id < m_hmtx.size()) {
        return m_hmtx.at(glyph_id);
    }
    return m_hmtx.front();
}

auto TtfFont::GetKerning(std::uint16_t left_gid, std::uint16_t right_gid) const noexcept
    -> std::int16_t {
    if (m_kern_pairs.empty()) {
        return 0;
    }
    const std::uint32_t KEY = (static_cast<std::uint32_t>(left_gid) << 16U) | right_gid;
    const auto FOUND =
        std::ranges::lower_bound(m_kern_pairs, KEY, {}, [](const KernPair &pair) noexcept {
            return pair.m_key;
        });
    if (FOUND != m_kern_pairs.end() && FOUND->m_key == KEY) {
        return FOUND->m_value;
    }
    return 0;
}

auto TtfFont::MeasureTextWidthPx(std::string_view utf8_text, double font_size_px) const -> double {
    if (utf8_text.empty() || font_size_px <= 0.0) {
        return 0.0;
    }
    std::vector<char32_t> codepoints{};
    decode_utf8_codepoints(utf8_text, codepoints);
    double total_funits = 0.0;
    std::uint16_t prev_gid = 0U;
    bool has_prev = false;
    for (const char32_t CODEPOINT : codepoints) {
        const std::uint16_t GID = LookupGlyphId(CODEPOINT);
        if (has_prev) {
            total_funits += static_cast<double>(GetKerning(prev_gid, GID));
        }
        total_funits += static_cast<double>(GetHorizontalMetric(GID).m_advance_width);
        prev_gid = GID;
        has_prev = true;
    }
    return (total_funits * font_size_px) / static_cast<double>(m_metrics.m_units_per_em);
}

auto TtfFont::GetRawGlyphData(std::uint16_t glyph_id) const noexcept
    -> std::expected<std::span<const std::uint8_t>, FontError> {
    if (glyph_id >= m_metrics.m_num_glyphs) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    const std::span<const std::uint8_t> RAW{m_raw_data};
    std::size_t off_start = 0U;
    std::size_t off_end = 0U;
    if (m_metrics.m_loca_is_long) {
        const auto S_VAL =
            read_u32(RAW, m_loca_table.m_offset + (static_cast<std::size_t>(glyph_id) * 4U));
        const auto E_VAL =
            read_u32(RAW, m_loca_table.m_offset + ((static_cast<std::size_t>(glyph_id) + 1U) * 4U));
        if (!S_VAL || !E_VAL) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        off_start = *S_VAL;
        off_end = *E_VAL;
    } else {
        const auto S_VAL =
            read_u16(RAW, m_loca_table.m_offset + (static_cast<std::size_t>(glyph_id) * 2U));
        const auto E_VAL =
            read_u16(RAW, m_loca_table.m_offset + ((static_cast<std::size_t>(glyph_id) + 1U) * 2U));
        if (!S_VAL || !E_VAL) [[unlikely]] {
            return std::unexpected(FontError::CORRUPT_TABLE);
        }
        off_start = static_cast<std::size_t>(*S_VAL) * 2U;
        off_end = static_cast<std::size_t>(*E_VAL) * 2U;
    }
    if (off_end < off_start || off_end > m_glyf_table.m_length) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    const std::size_t LEN = off_end - off_start;
    if (LEN == 0U) {
        return std::span<const std::uint8_t>{};
    }
    return RAW.subspan(static_cast<std::size_t>(m_glyf_table.m_offset) + off_start, LEN);
}

auto TtfFont::CollectCompositeComponents(std::uint16_t glyph_id,
                                         std::vector<std::uint16_t> &out_gids) const
    -> std::expected<void, FontError> {
    const auto GLYPH_RES = GetRawGlyphData(glyph_id);
    if (!GLYPH_RES) [[unlikely]] {
        return std::unexpected(GLYPH_RES.error());
    }
    if (GLYPH_RES->size() < 10U) {
        return {};
    }
    const auto NUM_CONTOURS = read_i16(*GLYPH_RES, 0U);
    if (!NUM_CONTOURS || *NUM_CONTOURS >= 0) {
        return {};
    }

    std::size_t cursor = 10U;
    std::size_t guard = 0U;
    while (guard < 64U) {
        const auto COMP = read_composite_component(*GLYPH_RES, cursor);
        if (!COMP) [[unlikely]] {
            return std::unexpected(COMP.error());
        }
        if (COMP->m_glyph_id < m_metrics.m_num_glyphs) {
            out_gids.push_back(COMP->m_glyph_id);
        }
        if ((COMP->m_flags & COMP_MORE_COMPONENTS) == 0U) {
            break;
        }
        ++guard;
    }
    return {};
}

auto TtfFont::ExtractGlyphOutline(std::uint16_t glyph_id) const
    -> std::expected<TtfGlyphOutline, FontError> {
    TtfGlyphOutline outline{};
    if (const auto RES = ExtractGlyphRecursive(glyph_id, 0U, outline); !RES) [[unlikely]] {
        return std::unexpected(RES.error());
    }
    return outline;
}

auto TtfFont::ExtractGlyphRecursive(std::uint16_t glyph_id,
                                    std::size_t depth,
                                    TtfGlyphOutline &out_outline) const
    -> std::expected<void, FontError> {
    if (depth > MAX_TTF_COMPOSITE_DEPTH) [[unlikely]] {
        return std::unexpected(FontError::GLYPH_LIMIT_EXCEEDED);
    }
    const auto GLYPH_RES = GetRawGlyphData(glyph_id);
    if (!GLYPH_RES) [[unlikely]] {
        return std::unexpected(GLYPH_RES.error());
    }
    const std::span<const std::uint8_t> DATA = *GLYPH_RES;
    if (DATA.empty()) {
        return {};
    }
    if (DATA.size() < 10U) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }

    const auto NUM_CONTOURS = read_i16(DATA, 0U);
    const auto XMIN = read_i16(DATA, 2U);
    const auto YMIN = read_i16(DATA, 4U);
    const auto XMAX = read_i16(DATA, 6U);
    const auto YMAX = read_i16(DATA, 8U);
    if (!NUM_CONTOURS || !XMIN || !YMIN || !XMAX || !YMAX) [[unlikely]] {
        return std::unexpected(FontError::CORRUPT_TABLE);
    }
    if (depth == 0U) {
        out_outline.m_xmin = *XMIN;
        out_outline.m_ymin = *YMIN;
        out_outline.m_xmax = *XMAX;
        out_outline.m_ymax = *YMAX;
    }

    if (*NUM_CONTOURS > 0) {
        return parse_simple_glyph(DATA, static_cast<std::size_t>(*NUM_CONTOURS), out_outline);
    }
    if (*NUM_CONTOURS == 0) {
        return {};
    }

    std::size_t cursor = 10U;
    std::size_t comp_count = 0U;
    while (comp_count < 64U) {
        const auto COMP = read_composite_component(DATA, cursor);
        if (!COMP) [[unlikely]] {
            return std::unexpected(COMP.error());
        }
        TtfGlyphOutline sub_outline{};
        if (const auto SUB_RES = ExtractGlyphRecursive(COMP->m_glyph_id, depth + 1U, sub_outline);
            !SUB_RES) [[unlikely]] {
            return std::unexpected(SUB_RES.error());
        }
        for (TtfContour &contour : sub_outline.m_contours) {
            for (TtfOutlinePoint &point : contour.m_points) {
                const double NEW_X = (COMP->m_a * point.m_x) + (COMP->m_c * point.m_y) + COMP->m_dx;
                const double NEW_Y = (COMP->m_b * point.m_x) + (COMP->m_d * point.m_y) + COMP->m_dy;
                point.m_x = NEW_X;
                point.m_y = NEW_Y;
            }
            out_outline.m_contours.push_back(std::move(contour));
        }
        if ((COMP->m_flags & COMP_MORE_COMPONENTS) == 0U) {
            break;
        }
        ++comp_count;
    }
    return {};
}

}  // namespace chartplus::utilities
