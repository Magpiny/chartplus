// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ui/wx/wx_font_resolver.hpp
// Purpose:     Cross-platform TrueType (.ttf) system font resolver for exports
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

/// @file wx_font_resolver.hpp
/// @ingroup ui_wx
/// @brief Cross-platform system TrueType (`.ttf`) font locator for full-Unicode exports.
///
/// @details
/// When `wxChartPlusCtrl` exports a chart to PDF 1.7, SVG (embedded/outlined text), or PNG,
/// `chartplus::exporter` can embed or rasterize any TrueType (`.ttf`) font face for complete
/// Unicode coverage (Latin, Greek, Cyrillic, math symbols, currency glyphs, CJK).
/// `WxFontResolver` discovers clean sans-serif or monospace `.ttf` files across Linux, macOS,
/// and Windows and caches parsed immutable `utilities::TtfFont` instances safely across threads.

#include "chartplus/utilities/ttf_font.hpp"

#include <memory>
#include <string>
#include <string_view>

namespace chartplus::ui::wx {

/// @ingroup ui_wx
/// @brief Thread-safe system TrueType (`.ttf`) font discovery and cache for `libwxchartplus`.
///
/// @details
/// Avoids coupling `libwxchartplus` to Fontconfig or DirectWrite by probing standard OS font
/// directories (Linux `/usr/share/fonts`, macOS `/System/Library/Fonts`, Windows
/// `C:/Windows/Fonts`) and validating candidates through the hardened `utilities::TtfFont` parser.
///
/// @par Thread Safety
/// All static methods are internally synchronized and return immutable
/// `std::shared_ptr<const utilities::TtfFont>` handles safe to share across worker threads.
class WxFontResolver {
public:
    WxFontResolver() = delete;

    /// @brief Resolves and caches a default full-Unicode system TrueType (`.ttf`) font.
    ///
    /// @details
    /// Probes well-known sans-serif and monospace TrueType families installed on the host OS
    /// (for example, DejaVu Sans, Noto Sans, Liberation Sans, Adwaita, Segoe UI, Arial, Helvetica).
    /// Returns `nullptr` if no readable `.ttf` font exists on the system (in which case exporters
    /// seamlessly fall back to Standard-14 Helvetica / geometric vector strokes).
    ///
    /// @return Cached immutable `TtfFont` handle, or `nullptr` if none was found.
    [[nodiscard]] static auto ResolveDefaultUnicodeFont()
        -> std::shared_ptr<const utilities::TtfFont>;

    /// @brief Attempts to resolve a specific TrueType font by family/face name or file path.
    ///
    /// @details
    /// If `face_or_path` points directly to a readable `.ttf` file on disk, loads it directly;
    /// otherwise performs a case-insensitive filename stem match in standard OS font directories.
    /// Falls back to `ResolveDefaultUnicodeFont()` when no specific match is found.
    ///
    /// @param face_or_path Font face name (e.g., `"DejaVuSans"`, `"Inter"`) or explicit `.ttf`
    /// path.
    /// @return Cached immutable `TtfFont` handle, or `nullptr` if unavailable.
    [[nodiscard]] static auto ResolveFont(std::string_view face_or_path)
        -> std::shared_ptr<const utilities::TtfFont>;

    /// @brief Returns the filesystem path of the cached default TrueType font, if resolved.
    /// @return UTF-8 path string, or empty string if no system `.ttf` was located.
    [[nodiscard]] static auto GetResolvedDefaultFontPath() -> std::string;

    /// @brief Clears the internal font cache (primarily useful for deterministic unit tests).
    static void ClearCache();
};

}  // namespace chartplus::ui::wx
