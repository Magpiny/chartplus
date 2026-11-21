cmake_minimum_required(VERSION 4.2)

project(chartplus
    VERSION 0.1.0
    DESCRIPTION "High-performance deterministic C++23 charting engine"
    LANGUAGES CXX
)

# Enforce strict C++23 globally without compiler extensions
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile_commands.json for Neovim (clangd) and clang-tidy
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Hide internal C++ symbols by default; export explicitly via chartplus_export.h
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

# Build configuration options
option(CHARTPLUS_BUILD_WX        "Build wxWidgets 3.3 adapter and UI widget" ON)
option(CHARTPLUS_BUILD_FFI       "Build flat C ABI shared library"           ON)
option(CHARTPLUS_BUILD_TESTS     "Build unit and concurrency test suite"     ON)
option(CHARTPLUS_BUILD_EXAMPLES  "Build example applications"                ON)
option(CHARTPLUS_NATIVE_ARCH     "Optimize for host CPU (-march=native)"     OFF)
option(CHARTPLUS_ENABLE_ASAN     "Enable Address & Undefined Sanitizers"     OFF)
option(CHARTPLUS_ENABLE_TSAN     "Enable ThreadSanitizer"                    OFF)
option(CHARTPLUS_ENABLE_TIDY     "Run clang-tidy during compilation"         OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(compiler_options)
include(sanitizers)

# Optional static analysis integration
if(CHARTPLUS_ENABLE_TIDY)
    find_program(CLANG_TIDY_EXE NAMES clang-tidy REQUIRED)
    set(CMAKE_CXX_CLANG_TIDY "${CLANG_TIDY_EXE}")
endif()

# Force static Boost linkage on Windows/portable builds so chartplus_ffi is self-contained
set(Boost_USE_STATIC_LIBS ON)
find_package(Boost 1.92 REQUIRED)

# 1. Headless Core & Flat C ABI (Zero UI dependencies)
add_subdirectory(src)

# 2. Optional UI Toolkits
if(CHARTPLUS_BUILD_WX)
    add_subdirectory(ui/wx)
endif()

# 3. Verification & Demos
if(CHARTPLUS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(CHARTPLUS_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
