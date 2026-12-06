// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/utilities/logger.hpp
// Purpose:     Thread-safe C++23 console diagnostic logger with ANSI colors
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-21
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include <atomic>
#include <cstdint>
#include <format>
#include <mutex>
#include <string_view>

#ifdef ERROR
#undef ERROR
#endif

namespace chartplus::utilities {

/// @brief Severity levels for diagnostic log output.
enum class LogLevel : std::uint8_t { INFO = 0, WARNING = 1, ERROR = 2 };

/// @brief Terminal ANSI color emission policy.
enum class ColorMode : std::uint8_t {
    AUTO = 0,    ///< Enable ANSI colors only when output stream is an interactive TTY.
    ALWAYS = 1,  ///< Force ANSI color escape sequences regardless of stream type.
    NEVER = 2    ///< Disable ANSI escape sequences (plain text output).
};

/// @brief Thread-safe, zero-dependency C++23 diagnostic logger.
///
/// Formats messages using compile-time verified std::format_string and renders
/// readable 256-color ANSI console badges:
/// - INFO:    Light Blue (stdout)
/// - WARNING: Orange (stdout)
/// - ERROR:   Magenta (stderr)
///
/// Thread-safety: All public methods are thread-safe. Level and color mode
///                queries use lock-free atomics; stream writes are serialized
///                via s_io_mutex to prevent interleaved multi-threaded lines.
class Logger {
public:
    Logger() = delete;

    /// @brief Sets the minimum severity threshold required to emit a message.
    /// @param level Minimum LogLevel to display.
    static void SetMinLevel(LogLevel level) noexcept;

    /// @brief Retrieves the active minimum severity threshold.
    /// @return Current minimum LogLevel.
    [[nodiscard]] static LogLevel GetMinLevel() noexcept;

    /// @brief Configures ANSI color output behavior.
    /// @param mode ColorMode policy (AUTO, ALWAYS, or NEVER).
    static void SetColorMode(ColorMode mode) noexcept;

    /// @brief Retrieves the active ANSI color output policy.
    /// @return Current ColorMode.
    [[nodiscard]] static ColorMode GetColorMode() noexcept;

    /// @brief Emits a formatted log message at the specified severity level.
    /// @tparam Args Variadic format argument types.
    /// @param level Severity level of the message.
    /// @param fmt   Compile-time checked std::format format string.
    /// @param args  Arguments substituted into fmt.
    template<typename... Args>
    static void Log(LogLevel level, std::format_string<Args...> fmt, Args &&...args) {
        if (static_cast<std::uint8_t>(level) <
            static_cast<std::uint8_t>(s_min_level.load(std::memory_order_relaxed))) {
            return;
        }
        WriteFormatted(level, fmt.get(), std::make_format_args(args...));
    }

    /// @brief Emits a formatted informational message (Light Blue).
    /// @tparam Args Variadic format argument types.
    /// @param fmt   Compile-time checked std::format format string.
    /// @param args  Arguments substituted into fmt.
    template<typename... Args>
    static void Info(std::format_string<Args...> fmt, Args &&...args) {
        Log(LogLevel::INFO, fmt, static_cast<Args &&>(args)...);
    }

    /// @brief Emits a formatted warning message (Orange).
    /// @tparam Args Variadic format argument types.
    /// @param fmt   Compile-time checked std::format format string.
    /// @param args  Arguments substituted into fmt.
    template<typename... Args>
    static void Warning(std::format_string<Args...> fmt, Args &&...args) {
        Log(LogLevel::WARNING, fmt, static_cast<Args &&>(args)...);
    }

    /// @brief Emits a formatted error message (Magenta).
    /// @tparam Args Variadic format argument types.
    /// @param fmt   Compile-time checked std::format format string.
    /// @param args  Arguments substituted into fmt.
    template<typename... Args>
    static void Error(std::format_string<Args...> fmt, Args &&...args) {
        Log(LogLevel::ERROR, fmt, static_cast<Args &&>(args)...);
    }

private:
    static void WriteFormatted(LogLevel level, std::string_view fmt, std::format_args args);

    static inline std::atomic<LogLevel> s_min_level{LogLevel::INFO};
    static inline std::atomic<ColorMode> s_color_mode{ColorMode::AUTO};
    static inline std::mutex s_io_mutex;
};

}  // namespace chartplus::utilities
