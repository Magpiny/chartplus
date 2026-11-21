# cmake/compiler_options.cmake
# SPDX-License-Identifier: Apache-2.0

include_guard(GLOBAL)

function(chartplus_apply_compiler_flags target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE
            /W4
            /WX
            /permissive-
            /sdl
            /GS
            /guard:cf
            /utf-8
        )
        target_compile_definitions(${target_name} PRIVATE
            _CRT_SECURE_NO_WARNINGS
            NOMINMAX
            WIN32_LEAN_AND_MEAN
        )
    else()
        # Clang 22 & GCC 16 strict warnings + CVE mitigation flags
        target_compile_options(${target_name} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wshadow
            -Wconversion
            -Wsign-conversion
            -Wnull-dereference
            -Wdouble-promotion
            -Wformat=2
            -Werror
            -fstack-protector-strong
        )

        # Standard library bounds & iterator hardening
        if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
            target_compile_definitions(${target_name} PRIVATE
                _LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE
            )
        elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_compile_definitions(${target_name} PRIVATE
                _GLIBCXX_ASSERTIONS
            )
        endif()

        # Enable _FORTIFY_SOURCE=3 on optimized non-debug Linux builds
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
            target_compile_definitions(${target_name} PRIVATE
                $<$<NOT:$<CONFIG:Debug>>:_FORTIFY_SOURCE=3>
            )
        endif()

        # Host Zen 4 vectorization (opt-in so portable builds stay safe)
        if(CHARTPLUS_NATIVE_ARCH)
            target_compile_options(${target_name} PRIVATE -march=native)
        endif()
    endif()
endfunction()
