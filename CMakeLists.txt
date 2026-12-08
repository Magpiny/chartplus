cmake_minimum_required(VERSION 4.2)

project(chartplus
    VERSION 0.1.9
    DESCRIPTION "High-performance deterministic chart library"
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

# Audited Boost headers (isolated inside src/ implementations)
if(EMSCRIPTEN)
    # Symlink only boost/ into an isolated build-tree include dir so /usr/include
    # (host glibc headers) never pollutes Emscripten's libc++ sysroot search path.
    find_path(CHARTPLUS_BOOST_INCLUDE_DIR
        NAMES boost/version.hpp
        PATHS /usr/include /usr/local/include
        NO_CMAKE_FIND_ROOT_PATH
        REQUIRED
    )
    file(STRINGS "${CHARTPLUS_BOOST_INCLUDE_DIR}/boost/version.hpp" CHARTPLUS_BOOST_VER_LINE
        REGEX "^#define[ \t]+BOOST_VERSION[ \t]+[0-9]+"
    )
    string(REGEX MATCH "[0-9]+" CHARTPLUS_BOOST_VER_NUM "${CHARTPLUS_BOOST_VER_LINE}")
    if(NOT CHARTPLUS_BOOST_VER_NUM OR CHARTPLUS_BOOST_VER_NUM LESS 108000)
        message(FATAL_ERROR "Emscripten build requires Boost >= 1.80 headers (found: ${CHARTPLUS_BOOST_VER_NUM}).")
    endif()
    set(CHARTPLUS_WASM_BOOST_DIR "${CMAKE_BINARY_DIR}/_wasm_deps/include")
    file(MAKE_DIRECTORY "${CHARTPLUS_WASM_BOOST_DIR}")
    file(CREATE_LINK
        "${CHARTPLUS_BOOST_INCLUDE_DIR}/boost"
        "${CHARTPLUS_WASM_BOOST_DIR}/boost"
        SYMBOLIC
    )
    if(NOT TARGET Boost::headers)
        add_library(Boost::headers INTERFACE IMPORTED)
        set_target_properties(Boost::headers PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${CHARTPLUS_WASM_BOOST_DIR}"
        )
    endif()
else()
    set(Boost_USE_STATIC_LIBS ON)
    find_package(Boost 1.92 REQUIRED)
endif()

# 1. Headless Core & Flat C ABI (Zero UI dependencies)
add_subdirectory(src)

# 2. Optional UI Toolkits
if(CHARTPLUS_BUILD_WX)
    add_subdirectory(src/ui/wx)
endif()

# 3. Verification & Demos
if(CHARTPLUS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(CHARTPLUS_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

option(CHARTPLUS_BUILD_WASM "Build Emscripten WebAssembly bindings (chartplusjs)" ${EMSCRIPTEN})

if(CHARTPLUS_BUILD_WASM)
    add_subdirectory(bindings/js)
endif()

# 4. Technical Documentation (Doxygen + Graphviz SVG Diagrams)
option(CHARTPLUS_BUILD_DOCS "Enable Doxygen technical documentation target (chartplus_docs)" ON)
if(CHARTPLUS_BUILD_DOCS)
    find_package(Doxygen QUIET COMPONENTS dot)
    if(DOXYGEN_FOUND)
        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/docs/Doxyfile.in"
            "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
            @ONLY
        )
        add_custom_target(chartplus_docs
            COMMAND "${DOXYGEN_EXECUTABLE}" "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            COMMENT "Generating ChartPlus & libwxchartplus Doxygen technical documentation..."
            VERBATIM
        )
    endif()
endif()
