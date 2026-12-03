// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/utilities/ttf_font.hpp
// Purpose:     Hardened, zero-dep TrueType (.ttf) parser, metrics & outlines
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
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chartplus::utilities {

/// @brief Error codes returned when loading or reading a TrueType (.ttf) font.
enum class FontError : std::uint8_t {
    EMPTY_DATA = 0,               ///< Input font buffer was empty.
    FILE_IO_FAILED = 1,           ///< Could not open or read the font file.
    SIZE_LIMIT_EXCEEDED = 2,      ///< Font exceeded MAX_TTF_FONT_BYTES safety cap.
    UNSUPPORTED_FONT_FORMAT = 3,  ///< Not a TrueType glyf font (e.g., CFF/OTF or WOFF).
    CORRUPT_TABLE = 4,            ///< SFNT directory or required table was malformed/truncated.
    MISSING_REQUIRED_TABLE =
        5,  ///< Required TrueType table (head/hhea/maxp/hmtx/cmap/loca/glyf) missing.
    GLYPH_LIMIT_EXCEEDED =
        6,  ///< Glyph contour count, point count, or composite depth exceeded cap.
};

/// @brief Global font metrics in design units (FUnits, Y-up).
struct TtfFontMetrics {
    std::uint16_t m_units_per_em{1000U};
    std::uint16_t m_num_glyphs{0U};
    std::int16_t m_ascender{800};
    std::int16_t m_descender{-200};
    std::int16_t m_line_gap{0};
    std::int16_t m_bbox_xmin{0};
    std::int16_t m_bbox_ymin{-200};
    std::int16_t m_bbox_xmax{1000};
    std::int16_t m_bbox_ymax{800};
    std::int16_t m_cap_height{700};
    std::int16_t m_x_height{500};
    double m_italic_angle{0.0};
    bool m_loca_is_long{false};
};

/// @brief Horizontal advance and left-side bearing for one glyph (FUnits).
struct TtfHorizontalMetric {
    std::uint16_t m_advance_width{0U};
    std::int16_t m_left_side_bearing{0};
};

/// @brief Single quadratic Bezier control point in TrueType design units (Y-up).
struct TtfOutlinePoint {
    double m_x{0.0};
    double m_y{0.0};
    bool m_on_curve{true};
};

/// @brief Closed glyph contour represented as on-curve/off-curve quadratic Bezier points.
struct TtfContour {
    std::vector<TtfOutlinePoint> m_points{};
};

/// @brief Extracted glyph outline and bounding box in FUnits (Y-up).
struct TtfGlyphOutline {
    std::vector<TtfContour> m_contours{};
    std::int16_t m_xmin{0};
    std::int16_t m_ymin{0};
    std::int16_t m_xmax{0};
    std::int16_t m_ymax{0};
};

/// @brief Located byte range for one SFNT table inside the raw font buffer.
struct TtfTableSlice {
    std::uint32_t m_tag{0U};
    std::uint32_t m_offset{0U};
    std::uint32_t m_length{0U};
};

/// @brief Hard safety limits preventing untrusted font DoS / OOM attacks.
inline constexpr std::size_t MAX_TTF_FONT_BYTES = 32U * 1024U * 1024U;
inline constexpr std::size_t MAX_TTF_GLYPH_POINTS = 4096U;
inline constexpr std::size_t MAX_TTF_COMPOSITE_DEPTH = 4U;

/// @brief Strictly decodes UTF-8 text into Unicode codepoints (RFC 3629).
/// Invalid byte sequences, overlong encodings, and surrogates map safely to U+FFFD.
void decode_utf8_codepoints(std::string_view utf8_text,
                            std::vector<char32_t> &out_codepoints,
                            std::size_t max_codepoints = 4096U);

/// @brief Immutable, thread-safe parsed TrueType (.ttf) font face.
///
/// Validates all table offsets and sizes upfront using overflow-checked arithmetic.
/// Safe to share concurrently across multiple SVG/PDF/PNG export threads.
class TtfFont {
public:
    /// @brief Parses a TrueType (.ttf) font from an in-memory byte buffer (copied internally).
    [[nodiscard]] static auto LoadFromMemory(std::span<const std::uint8_t> ttf_bytes)
        -> std::expected<std::shared_ptr<const TtfFont>, FontError>;

    /// @brief Reads and parses a TrueType (.ttf) font from a filesystem path.
    [[nodiscard]] static auto LoadFromFile(std::string_view file_path)
        -> std::expected<std::shared_ptr<const TtfFont>, FontError>;

    [[nodiscard]] const TtfFontMetrics &Metrics() const noexcept { return m_metrics; }
    [[nodiscard]] std::string_view PostScriptName() const noexcept { return m_ps_name; }
    [[nodiscard]] std::span<const std::uint8_t> RawBytes() const noexcept {
        return std::span<const std::uint8_t>{m_raw_data};
    }

    /// @brief Looks up a raw SFNT table slice by 4-character big-endian tag.
    [[nodiscard]] auto FindTable(std::uint32_t tag) const noexcept -> std::optional<TtfTableSlice>;

    /// @brief Maps a Unicode scalar value to its TrueType glyph index (0 = .notdef).
    [[nodiscard]] auto LookupGlyphId(char32_t codepoint) const noexcept -> std::uint16_t;

    /// @brief Returns horizontal advance width and LSB in FUnits for a glyph ID.
    [[nodiscard]] auto GetHorizontalMetric(std::uint16_t glyph_id) const noexcept
        -> TtfHorizontalMetric;

    /// @brief Returns Format-0 horizontal kerning adjustment in FUnits for a glyph pair.
    [[nodiscard]] auto GetKerning(std::uint16_t left_gid, std::uint16_t right_gid) const noexcept
        -> std::int16_t;

    /// @brief Measures exact advance width of a UTF-8 string in pixels at the given pixel em-size.
    [[nodiscard]] auto MeasureTextWidthPx(std::string_view utf8_text, double font_size_px) const
        -> double;

    /// @brief Returns raw glyf byte slice for a glyph ID (empty span for whitespace glyphs).
    [[nodiscard]] auto GetRawGlyphData(std::uint16_t glyph_id) const noexcept
        -> std::expected<std::span<const std::uint8_t>, FontError>;

    /// @brief Collects direct composite component glyph IDs referenced by a glyph.
    [[nodiscard]] auto CollectCompositeComponents(std::uint16_t glyph_id,
                                                  std::vector<std::uint16_t> &out_gids) const
        -> std::expected<void, FontError>;

    /// @brief Extracts quadratic Bezier contours for a glyph (simple or composite) in FUnits.
    [[nodiscard]] auto ExtractGlyphOutline(std::uint16_t glyph_id) const
        -> std::expected<TtfGlyphOutline, FontError>;

private:
    struct CmapFormat4Seg {
        std::uint16_t m_start_code{0U};
        std::uint16_t m_end_code{0U};
        std::int16_t m_id_delta{0};
        std::uint16_t m_id_range_offset{0U};
        std::uint32_t m_range_offset_pos{0U};
    };

    struct CmapFormat12Group {
        std::uint32_t m_start_char{0U};
        std::uint32_t m_end_char{0U};
        std::uint32_t m_start_gid{0U};
    };

    struct KernPair {
        std::uint32_t m_key{0U};  ///< (left_gid << 16) | right_gid
        std::int16_t m_value{0};
    };

    TtfFont() = default;

    [[nodiscard]] auto ParseTables() -> std::expected<void, FontError>;
    [[nodiscard]] auto ParseHeadMaxpHhea() -> std::expected<void, FontError>;
    [[nodiscard]] auto ParseHmtx() -> std::expected<void, FontError>;
    [[nodiscard]] auto ParseCmap() -> std::expected<void, FontError>;
    [[nodiscard]] auto ParseCmapFormat4(std::uint32_t subtable_offset)
        -> std::expected<void, FontError>;
    [[nodiscard]] auto ParseCmapFormat12(std::uint32_t subtable_offset)
        -> std::expected<void, FontError>;
    void ParseOptionalMetadata();
    void ParseKernTable();
    [[nodiscard]] auto ExtractGlyphRecursive(std::uint16_t glyph_id,
                                             std::size_t depth,
                                             TtfGlyphOutline &out_outline) const
        -> std::expected<void, FontError>;

    std::vector<std::uint8_t> m_raw_data{};
    std::vector<TtfTableSlice> m_tables{};
    TtfFontMetrics m_metrics{};
    std::string m_ps_name{"ChartPlusFont"};
    std::vector<TtfHorizontalMetric> m_hmtx{};
    TtfTableSlice m_loca_table{};
    TtfTableSlice m_glyf_table{};
    std::vector<CmapFormat4Seg> m_cmap4_segs{};
    std::vector<CmapFormat12Group> m_cmap12_groups{};
    std::vector<KernPair> m_kern_pairs{};
};

/// @brief Helper to construct a 4-byte big-endian SFNT table tag.
[[nodiscard]] constexpr auto make_sfnt_tag(char chr0, char chr1, char chr2, char chr3) noexcept
    -> std::uint32_t {
    return (static_cast<std::uint32_t>(static_cast<std::uint8_t>(chr0)) << 24U) |
           (static_cast<std::uint32_t>(static_cast<std::uint8_t>(chr1)) << 16U) |
           (static_cast<std::uint32_t>(static_cast<std::uint8_t>(chr2)) << 8U) |
           static_cast<std::uint32_t>(static_cast<std::uint8_t>(chr3));
}

}  // namespace chartplus::utilities
