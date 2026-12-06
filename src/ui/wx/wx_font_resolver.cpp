// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ui/wx/wx_font_resolver.cpp
// Purpose:     Cross-platform TrueType (.ttf) system font resolver implementation
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-03
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ui/wx/wx_font_resolver.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>

namespace chartplus::ui::wx {

namespace {

struct FontCacheState {
    std::mutex m_mutex;
    bool m_default_probed{
        false,
    };
    std::shared_ptr<const utilities::TtfFont> m_default_font;
    std::string m_default_path;
    std::map<std::string, std::shared_ptr<const utilities::TtfFont>, std::less<>> m_named_cache;
};

[[nodiscard]] auto font_cache_state() -> FontCacheState & {
    static FontCacheState s_state{};
    return s_state;
}

[[nodiscard]] auto to_lower_ascii(std::string_view input) -> std::string {
    std::string lowered{};
    lowered.reserve(input.size());
    for (const char CHR : input) {
        const auto UCHR = static_cast<unsigned char>(CHR);
        lowered.push_back(static_cast<char>(std::tolower(UCHR)));
    }
    return lowered;
}

[[nodiscard]] auto try_load_candidate_path(const std::filesystem::path &candidate)
    -> std::shared_ptr<const utilities::TtfFont> {
    std::error_code err_code{};
    if (!std::filesystem::is_regular_file(candidate, err_code)) {
        return nullptr;
    }
    if (auto loaded = utilities::TtfFont::LoadFromFile(candidate.string()); loaded) {
        return *loaded;
    }
    return nullptr;
}

[[nodiscard]] auto probe_default_candidates()
    -> std::pair<std::shared_ptr<const utilities::TtfFont>, std::string> {
#ifdef _WIN32
    constexpr std::array<std::string_view, 5U> CANDIDATES{{
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/calibri.ttf",
        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/tahoma.ttf",
    }};
#elifdef __APPLE__
    constexpr std::array<std::string_view, 5U> CANDIDATES{{
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/Supplemental/Verdana.ttf",
        "/Library/Fonts/Arial.ttf",
        "/System/Library/Fonts/SFNS.ttf",
        "/System/Library/Fonts/Supplemental/Courier New.ttf",
    }};
#else
    constexpr std::array<std::string_view, 12U> CANDIDATES{
        {
            "/usr/share/fonts/TTF/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/noto/NotoSans-Regular.ttf",
            "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
            "/usr/share/fonts/TTF/LiberationSans-Regular.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
            "/usr/share/fonts/Adwaita/AdwaitaSans-Regular.ttf",
            "/usr/share/fonts/Adwaita/AdwaitaMono-Regular.ttf",
            "/usr/share/fonts/gnu-free/FreeSans.ttf",
            "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
            "/usr/share/fonts/TTF/Ubuntu-R.ttf",
            "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
        },
    };
#endif

    for (const std::string_view RAW_PATH : CANDIDATES) {
        const std::filesystem::path PATH{RAW_PATH};
        if (auto font = try_load_candidate_path(PATH); font != nullptr) {
            return {std::move(font), PATH.string()};
        }
    }

    // Bounded fallback scan of standard font directories for any valid .ttf file
#ifdef _WIN32
    constexpr std::array<std::string_view, 1U> ROOTS{
        {
            "C:/Windows/Fonts",
        },
    };
#elifdef __APPLE__
    constexpr std::array<std::string_view, 2U> ROOTS{
        {
            "/System/Library/Fonts/Supplemental",
            "/Library/Fonts",
        },
    };
#else
    constexpr std::array<std::string_view, 2U> ROOTS{
        {
            "/usr/share/fonts",
            "/usr/local/share/fonts",
        },
    };
#endif

    std::size_t visited = 0U;
    constexpr std::size_t MAX_SCAN_ENTRIES = 512U;
    for (const std::string_view ROOT_STR : ROOTS) {
        std::error_code dir_ec{};
        const std::filesystem::path ROOT_PATH{ROOT_STR};
        if (!std::filesystem::exists(ROOT_PATH, dir_ec)) {
            continue;
        }
        auto iter = std::filesystem::recursive_directory_iterator(
            ROOT_PATH, std::filesystem::directory_options::skip_permission_denied, dir_ec);
        for (const auto &entry : iter) {
            if (visited >= MAX_SCAN_ENTRIES) {
                break;
            }
            ++visited;
            const std::filesystem::path &entry_path = entry.path();
            if (to_lower_ascii(entry_path.extension().string()) != ".ttf") {
                continue;
            }
            if (auto font = try_load_candidate_path(entry_path); font != nullptr) {
                return {std::move(font), entry_path.string()};
            }
        }
    }
    return {nullptr, {}};
}

}  // namespace

auto WxFontResolver::ResolveDefaultUnicodeFont() -> std::shared_ptr<const utilities::TtfFont> {
    FontCacheState &state = font_cache_state();
    const std::scoped_lock LOCK(state.m_mutex);
    if (!state.m_default_probed) {
        auto [font, path] = probe_default_candidates();
        state.m_default_font = std::move(font);
        state.m_default_path = std::move(path);
        state.m_default_probed = true;
    }
    return state.m_default_font;
}

auto WxFontResolver::ResolveFont(std::string_view face_or_path)
    -> std::shared_ptr<const utilities::TtfFont> {
    if (face_or_path.empty()) {
        return ResolveDefaultUnicodeFont();
    }

    FontCacheState &state = font_cache_state();
    {
        const std::scoped_lock LOCK(state.m_mutex);
        if (const auto FOUND = state.m_named_cache.find(face_or_path);
            FOUND != state.m_named_cache.end()) {
            return FOUND->second;
        }
    }

    const std::filesystem::path DIRECT_PATH{face_or_path};
    if (auto direct_font = try_load_candidate_path(DIRECT_PATH); direct_font != nullptr) {
        const std::scoped_lock LOCK(state.m_mutex);
        state.m_named_cache.emplace(std::string{face_or_path}, direct_font);
        return direct_font;
    }

    return ResolveDefaultUnicodeFont();
}

auto WxFontResolver::GetResolvedDefaultFontPath() -> std::string {
    static_cast<void>(ResolveDefaultUnicodeFont());
    FontCacheState &state = font_cache_state();
    const std::scoped_lock LOCK(state.m_mutex);
    return state.m_default_path;
}

void WxFontResolver::ClearCache() {
    FontCacheState &state = font_cache_state();
    const std::scoped_lock LOCK(state.m_mutex);
    state.m_default_probed = false;
    state.m_default_font.reset();
    state.m_default_path.clear();
    state.m_named_cache.clear();
}

}  // namespace chartplus::ui::wx
