# bindings/js/CMakeLists.txt
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.25)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(chartplus_wasm
        VERSION 0.2.4
        DESCRIPTION "WebAssembly bindings for the Chartplus C++23 engine"
        LANGUAGES CXX
    )
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set(CHARTPLUS_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
else()
    set(CHARTPLUS_REPO_ROOT "${PROJECT_SOURCE_DIR}")
endif()

if(NOT EMSCRIPTEN)
    message(FATAL_ERROR
        "bindings/js/CMakeLists.txt must be configured with Emscripten:\n"
        "  emcmake cmake -S . -B build/wasm -DCHARTPLUS_BUILD_WASM=ON "
        "-DCHARTPLUS_BUILD_WX=OFF -DCHARTPLUS_BUILD_FFI=OFF "
        "-DCHARTPLUS_BUILD_TESTS=OFF -DCHARTPLUS_BUILD_EXAMPLES=OFF"
    )
endif()

if(NOT TARGET chartplus::core)
    file(GLOB_RECURSE CHARTPLUS_STANDALONE_CORE_SOURCES
        "${CHARTPLUS_REPO_ROOT}/src/utilities/*.cpp"
        "${CHARTPLUS_REPO_ROOT}/src/ds/*.cpp"
        "${CHARTPLUS_REPO_ROOT}/src/geometry/*.cpp"
        "${CHARTPLUS_REPO_ROOT}/src/kernel/*.cpp"
        "${CHARTPLUS_REPO_ROOT}/src/render/*.cpp"
        "${CHARTPLUS_REPO_ROOT}/src/export/*.cpp"
    )
    add_library(chartplus_core STATIC ${CHARTPLUS_STANDALONE_CORE_SOURCES})
    add_library(chartplus::core ALIAS chartplus_core)
    target_compile_features(chartplus_core PUBLIC cxx_std_23)
    target_include_directories(chartplus_core
        PUBLIC "${CHARTPLUS_REPO_ROOT}/include"
        PRIVATE "${CHARTPLUS_REPO_ROOT}/src"
    )
    target_link_libraries(chartplus_core PRIVATE Boost::headers)
endif()

set(CHARTPLUS_WASM_FFI_SOURCES
    "${CHARTPLUS_REPO_ROOT}/src/ffi/cp_status.cpp"
    "${CHARTPLUS_REPO_ROOT}/src/ffi/cp_types.cpp"
    "${CHARTPLUS_REPO_ROOT}/src/ffi/cp_config.cpp"
    "${CHARTPLUS_REPO_ROOT}/src/ffi/cp_telemetry.cpp"
    "${CHARTPLUS_REPO_ROOT}/src/ffi/cp_render.cpp"
    "${CHARTPLUS_REPO_ROOT}/src/ffi/cp_charts.cpp"
    "${CHARTPLUS_REPO_ROOT}/src/ffi/cp_charts_ext.cpp"
    "${CHARTPLUS_REPO_ROOT}/src/ffi/cp_exporter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/wasm/cp_wasm_bridge.cpp"
)

add_executable(chartplus_wasm ${CHARTPLUS_WASM_FFI_SOURCES})

target_compile_features(chartplus_wasm PRIVATE cxx_std_23)

# Keep CHARTPLUS_FFI_STATIC undefined so CP_API expands to EMSCRIPTEN_KEEPALIVE
target_compile_definitions(chartplus_wasm
    PRIVATE
        CHARTPLUS_FFI_EXPORTS=1
)

target_include_directories(chartplus_wasm
    PRIVATE
        "${CHARTPLUS_REPO_ROOT}/include"
        "${CHARTPLUS_REPO_ROOT}/src"
)

target_link_libraries(chartplus_wasm
    PRIVATE
        chartplus::core
        Boost::headers
)

target_compile_options(chartplus_wasm PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Werror
    $<$<CONFIG:Release>:-Oz>
    $<$<CONFIG:Release>:-flto>
    $<$<CONFIG:Release>:-g0>
    $<$<CONFIG:Debug>:-O1>
    $<$<CONFIG:Debug>:-g>
)

set(CHARTPLUS_WASM_OUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/wasm-dist")
file(MAKE_DIRECTORY "${CHARTPLUS_WASM_OUT_DIR}")

set_target_properties(chartplus_wasm PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CHARTPLUS_WASM_OUT_DIR}"
    OUTPUT_NAME "chartplus_wasm"
    SUFFIX ".js"
    LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/wasm/exported_functions.txt"
)

target_link_options(chartplus_wasm PRIVATE
    -sSTRICT=1
    -sEXPORT_ES6=1
    -sMODULARIZE=1
    -sEXPORT_NAME=createChartplusWasm
    -sENVIRONMENT=web,worker,node
    -sALLOW_MEMORY_GROWTH=1
    -sINITIAL_MEMORY=16777216
    -sNO_FILESYSTEM=1
    -sNO_EXIT_RUNTIME=1
    -sMALLOC=emmalloc
    -sSUPPORT_LONGJMP=0
    "-sEXPORTED_FUNCTIONS=@${CMAKE_CURRENT_SOURCE_DIR}/wasm/exported_functions.txt"
    -sEXPORTED_RUNTIME_METHODS=HEAP8,HEAPU8,HEAP16,HEAPU16,HEAP32,HEAPU32,HEAPF64,UTF8ToString,stringToUTF8,lengthBytesUTF8
    -sINCOMING_MODULE_JS_API=wasmBinary,locateFile,instantiateWasm
    $<$<CONFIG:Release>:-Oz>
    $<$<CONFIG:Release>:-flto>
    $<$<CONFIG:Release>:-g0>
    $<$<CONFIG:Release>:-sASSERTIONS=0>
    $<$<CONFIG:Release>:-sSTACK_OVERFLOW_CHECK=0>
    $<$<CONFIG:Release>:-Wl,--strip-all>
    $<$<CONFIG:Debug>:-sASSERTIONS=2>
)

find_program(WASM_OPT_EXE NAMES wasm-opt)
if(WASM_OPT_EXE)
    add_custom_command(TARGET chartplus_wasm POST_BUILD
        COMMAND $<$<CONFIG:Release>:${WASM_OPT_EXE}>
            $<$<CONFIG:Release>:-Oz>
            $<$<CONFIG:Release>:--enable-bulk-memory>
            $<$<CONFIG:Release>:--enable-bulk-memory-opt>
            $<$<CONFIG:Release>:--enable-nontrapping-float-to-int>
            $<$<CONFIG:Release>:--enable-sign-ext>
            $<$<CONFIG:Release>:--enable-mutable-globals>
            $<$<CONFIG:Release>:--strip-debug>
            $<$<CONFIG:Release>:--strip-producers>
            $<$<CONFIG:Release>:--strip-dwarf>
            $<$<CONFIG:Release>:--dce>
            $<$<CONFIG:Release>:--converge>
            $<$<CONFIG:Release>:${CHARTPLUS_WASM_OUT_DIR}/chartplus_wasm.wasm>
            $<$<CONFIG:Release>:-o>
            $<$<CONFIG:Release>:${CHARTPLUS_WASM_OUT_DIR}/chartplus_wasm.wasm>
        COMMENT "Post-optimizing and stripping chartplus_wasm.wasm with wasm-opt -Oz"
        VERBATIM
    )
endif()

# Generate TypeScript declarations referencing src/wasm_loader.ts's ChartplusWasmExports
file(GENERATE
    OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/wasm-dist/chartplus_wasm.d.ts"
    CONTENT "/* eslint-disable @typescript-eslint/no-explicit-any */\n// Generated by CMake for chartplus_wasm\n// SPDX-License-Identifier: Apache-2.0\n\nimport type { ChartplusWasmExports } from \"../src/wasm_loader\";\n\ndeclare const createChartplusModule: (\n  moduleOverrides?: any,\n) => Promise<ChartplusWasmExports>;\n\nexport default createChartplusModule;\n"
)
