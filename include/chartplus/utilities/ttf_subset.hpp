// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/utilities/ttf_subset.hpp
// Purpose:     Minimal TrueType (.ttf) subsetter for compact PDF & SVG fonts
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/ttf_font.hpp"

#include <cstdint>
#include <expected>
#include <span>
#include <utility>
#include <vector>

namespace chartplus::utilities {

/// @brief Output of TrueType font subsetting with old->new glyph ID remapping.
struct TtfSubsetResult {
    std::vector<std::uint8_t> m_ttf_bytes{};
    std::vector<std::uint16_t> m_new_to_old_gid{};  ///< new_gid -> original glyph_id
    std::vector<std::pair<char32_t, std::uint16_t>> m_unicode_to_new_gid{};

    /// @brief Looks up the subsetted glyph ID for an original font glyph ID (0 if absent).
    [[nodiscard]] auto MapOldToNew(std::uint16_t old_gid) const noexcept -> std::uint16_t;
};

/// @brief Builds a compact, checksum-valid subset TrueType (.ttf) font containing only
///        the glyphs required for the supplied Unicode codepoints (plus .notdef and any
///        transitive composite glyph components).
///
/// The emitted font includes `head`, `hhea`, `maxp`, `hmtx`, `cmap` (Format 4 + Format 12),
/// `loca` (32-bit long), `glyf`, `post`, `name`, and `OS/2` (if present in source) so it is
/// accepted by both PDF Type0/CIDFontType2 (`/FontFile2`) and browser SVG `@font-face`.
[[nodiscard]] auto subset_ttf_font(const TtfFont &font, std::span<const char32_t> used_codepoints)
    -> std::expected<TtfSubsetResult, FontError>;

}  // namespace chartplus::utilities
