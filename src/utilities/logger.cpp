// /////////////////////////////////////////////////////////////////////////////
// Name:        src/utilities/logger.cpp
// Purpose:     Implementation of thread-safe C++23 console diagnostic logger
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-22
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/utilities/logger.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iterator>
#include <print>
#include <string>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#ifdef ERROR
#undef ERROR
#endif
#else
#include <unistd.h>
#endif

namespace chartplus::utilities {

namespace {

// High-contrast 256-color ANSI SGR sequences readable on both dark and light terminals
constexpr std::string_view COLOR_RESET = "\033[0m";
constexpr std::string_view COLOR_TIMESTAMP = "\033[38;5;245m";

// Light Blue (Sky Blue badge + soft Ice Blue body)
constexpr std::string_view COLOR_INFO_BADGE = "\033[1;38;5;75m";
constexpr std::string_view COLOR_INFO_TEXT = "\033[38;5;117m";

// Orange (Vibrant Orange badge + warm Amber-Orange body)
constexpr std::string_view COLOR_WARN_BADGE = "\033[1;38;5;208m";
constexpr std::string_view COLOR_WARN_TEXT = "\033[38;5;214m";

// Magenta (Bright Magenta badge + soft Magenta body)
constexpr std::string_view COLOR_ERROR_BADGE = "\033[1;95m";
constexpr std::string_view COLOR_ERROR_TEXT = "\033[38;5;213m";

struct LevelPresentation {
    std::string_view m_tag;
    std::string_view m_badge_color;
    std::string_view m_text_color;
    std::FILE *m_stream;
};

#if !defined(_WIN32) && defined(__linux__)
/// @brief Scans /proc/self/environ without fixed-buffer truncation for a non-empty NO_COLOR entry.
[[nodiscard]] bool read_linux_no_color_env() noexcept {
    try {
        std::ifstream environ_file("/proc/self/environ", std::ios::binary);
        if (!environ_file.is_open()) {
            return false;
        }

        constexpr std::string_view TARGET_PREFIX = "NO_COLOR=";
        std::string entry{};
        while (std::getline(environ_file, entry, '\0')) {
            const std::string_view ENTRY_VIEW = entry;
            if (ENTRY_VIEW.starts_with(TARGET_PREFIX)) {
                return ENTRY_VIEW.size() > TARGET_PREFIX.size();
            }
        }
    } catch (...) {
        return false;
    }
    return false;
}
#endif

[[nodiscard]] bool contains_control_bytes(std::string_view text) noexcept {
    return std::ranges::any_of(text, [](char chr) noexcept {
        const auto BYTE = static_cast<unsigned char>(chr);
        return (BYTE < 0x20U) || (BYTE == 0x7FU);
    });
}

/// @brief Scrubs ASCII control characters and ESC sequences to prevent terminal log injection.
[[nodiscard]] std::string sanitize_control_bytes(std::string_view text) {
    std::string sanitized{};
    sanitized.reserve(text.size());
    for (const char CHR : text) {
        const auto BYTE = static_cast<unsigned char>(CHR);
        if (CHR == '\t' || CHR == '\n' || CHR == '\r') {
            sanitized.push_back(' ');
        } else if ((BYTE < 0x20U) || (BYTE == 0x7FU)) {
            sanitized.push_back('?');
        } else {
            sanitized.push_back(CHR);
        }
    }
    return sanitized;
}

[[nodiscard]] LevelPresentation get_level_presentation(LogLevel level) noexcept {
    switch (level) {
        case LogLevel::INFO:
            return LevelPresentation{
                .m_tag = "[INFO]",
                .m_badge_color = COLOR_INFO_BADGE,
                .m_text_color = COLOR_INFO_TEXT,
                .m_stream = stdout,
            };
        case LogLevel::WARNING:
            return LevelPresentation{
                .m_tag = "[WARN]",
                .m_badge_color = COLOR_WARN_BADGE,
                .m_text_color = COLOR_WARN_TEXT,
                .m_stream = stdout,
            };
        case LogLevel::ERROR:
            return LevelPresentation{
                .m_tag = "[ERRO]",
                .m_badge_color = COLOR_ERROR_BADGE,
                .m_text_color = COLOR_ERROR_TEXT,
                .m_stream = stderr,
            };
    }
    return LevelPresentation{
        .m_tag = "[INFO]",
        .m_badge_color = COLOR_INFO_BADGE,
        .m_text_color = COLOR_INFO_TEXT,
        .m_stream = stdout,
    };
}

[[nodiscard]] bool query_no_color_env_once() noexcept {
#ifdef _WIN32
    std::array<char, 8> env_buffer{};
    const DWORD CHAR_COUNT = GetEnvironmentVariableA("NO_COLOR",
                                                     env_buffer.data(),
                                                     static_cast<DWORD>(env_buffer.size()));
    return CHAR_COUNT > 0UL;
#elifdef __linux__
    return read_linux_no_color_env();
#elif defined(__APPLE__) || defined(__unix__)
    // Queried once during C++11 thread-safe static local initialization on Darwin/BSD
    const char *env_val = std::getenv("NO_COLOR");  // NOLINT(concurrency-mt-unsafe)
    return (env_val != nullptr) && (*env_val != '\0');
#else
    return false;
#endif
}

[[nodiscard]] bool is_no_color_env_set() noexcept {
    static const bool S_NO_COLOR_SET = query_no_color_env_once();
    return S_NO_COLOR_SET;
}

[[nodiscard]] bool query_interactive_tty_once(std::FILE *stream_ptr) noexcept {
    if (stream_ptr == nullptr) [[unlikely]] {
        return false;
    }
#ifdef _WIN32
    const int FILE_DESCRIPTOR = _fileno(stream_ptr);
    if (FILE_DESCRIPTOR < 0 || _isatty(FILE_DESCRIPTOR) == 0) {
        return false;
    }
    const HANDLE CONSOLE_HANDLE = reinterpret_cast<HANDLE>(_get_osfhandle(FILE_DESCRIPTOR));
    if (CONSOLE_HANDLE == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD console_mode = 0;
    if (GetConsoleMode(CONSOLE_HANDLE, &console_mode) == 0) {
        return false;
    }
    SetConsoleMode(CONSOLE_HANDLE, console_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    return true;
#else
    const int FILE_DESCRIPTOR = ::fileno(stream_ptr);
    return (FILE_DESCRIPTOR >= 0) && (::isatty(FILE_DESCRIPTOR) != 0);
#endif
}

[[nodiscard]] bool is_interactive_tty(std::FILE *stream_ptr) noexcept {
    if (stream_ptr == stdout) {
        static const bool S_STDOUT_TTY = query_interactive_tty_once(stdout);
        return S_STDOUT_TTY;
    }
    if (stream_ptr == stderr) {
        static const bool S_STDERR_TTY = query_interactive_tty_once(stderr);
        return S_STDERR_TTY;
    }
    return query_interactive_tty_once(stream_ptr);
}

[[nodiscard]] bool should_use_color(ColorMode mode, std::FILE *stream_ptr) noexcept {
    switch (mode) {
        case ColorMode::ALWAYS:
            return true;
        case ColorMode::NEVER:
            return false;
        case ColorMode::AUTO:
            return !is_no_color_env_set() && is_interactive_tty(stream_ptr);
    }
    return false;
}

[[nodiscard]] std::string_view format_timestamp(std::array<char, 16> &buffer) noexcept {
    try {
        const auto NOW = std::chrono::system_clock::now();
        const auto SECS = std::chrono::floor<std::chrono::seconds>(NOW);
        const auto MILLIS =
            std::chrono::duration_cast<std::chrono::milliseconds>(NOW - SECS).count();
        const std::time_t RAW_TIME = std::chrono::system_clock::to_time_t(SECS);

        std::tm local_tm{};
#ifdef _WIN32
        localtime_s(&local_tm, &RAW_TIME);
#else
        localtime_r(&RAW_TIME, &local_tm);
#endif

        const auto RESULT = std::format_to_n(buffer.data(),
                                             static_cast<std::ptrdiff_t>(buffer.size() - 1U),
                                             "{:02}:{:02}:{:02}.{:03}",
                                             local_tm.tm_hour,
                                             local_tm.tm_min,
                                             local_tm.tm_sec,
                                             MILLIS);
        *RESULT.out = '\0';

        const auto LENGTH = static_cast<std::size_t>(std::distance(buffer.data(), RESULT.out));
        return std::string_view{buffer.data(), LENGTH};
    } catch (...) {
        return "00:00:00.000";
    }
}

}  // namespace

void Logger::SetMinLevel(LogLevel level) noexcept {
    s_min_level.store(level, std::memory_order_relaxed);
}

LogLevel Logger::GetMinLevel() noexcept {
    return s_min_level.load(std::memory_order_relaxed);
}

void Logger::SetColorMode(ColorMode mode) noexcept {
    s_color_mode.store(mode, std::memory_order_relaxed);
}

ColorMode Logger::GetColorMode() noexcept {
    return s_color_mode.load(std::memory_order_relaxed);
}

void Logger::WriteFormatted(LogLevel level, std::string_view fmt, std::format_args args) {
    const LevelPresentation PRES = get_level_presentation(level);
    const std::string FORMATTED_MSG = std::vformat(fmt, args);
    std::string scrubbed_storage{};
    std::string_view safe_msg = FORMATTED_MSG;
    if (contains_control_bytes(safe_msg)) [[unlikely]] {
        scrubbed_storage = sanitize_control_bytes(safe_msg);
        safe_msg = scrubbed_storage;
    }

    std::array<char, 16> time_buf{};
    const std::string_view TIMESTAMP = format_timestamp(time_buf);
    const bool USE_COLOR = should_use_color(GetColorMode(), PRES.m_stream);

    std::scoped_lock lock(s_io_mutex);
    if (USE_COLOR) {
        std::println(PRES.m_stream,
                     "{}[{}]{} {}{}{} {}{}{}",
                     COLOR_TIMESTAMP,
                     TIMESTAMP,
                     COLOR_RESET,
                     PRES.m_badge_color,
                     PRES.m_tag,
                     COLOR_RESET,
                     PRES.m_text_color,
                     safe_msg,
                     COLOR_RESET);
    } else {
        std::println(PRES.m_stream, "[{}] {} {}", TIMESTAMP, PRES.m_tag, safe_msg);
    }

    if (level == LogLevel::ERROR) [[unlikely]] {
        static_cast<void>(std::fflush(PRES.m_stream));
    }
}

}  // namespace chartplus::utilities
