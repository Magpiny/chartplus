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
        # Clang 22+ & GCC 16+ strict warnings + CVE mitigation flags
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
            -ftrivial-auto-var-init=zero
        )

        # Standard library bounds & iterator hardening across both libc++ and libstdc++
        target_compile_definitions(${target_name} PRIVATE
            _GLIBCXX_ASSERTIONS
        )
        if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            if(EMSCRIPTEN)
                target_compile_definitions(${target_name} PRIVATE
                    $<$<CONFIG:Debug>:_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE>
                    $<$<NOT:$<CONFIG:Debug>>:_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_FAST>
                )
                target_compile_options(${target_name} PRIVATE
                    $<$<CONFIG:Release>:-Oz>
                    $<$<CONFIG:Release>:-flto>
                    $<$<CONFIG:Release>:-g0>
                )
            else()
                target_compile_definitions(${target_name} PRIVATE
                    _LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE
                )
            endif()
        elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            # Suppress GCC 14/15 libstdc++ false positive on std::vector::reserve() + push_back() at -O3
            target_compile_options(${target_name} PRIVATE -Wno-free-nonheap-object)
        endif()

        # Enable _FORTIFY_SOURCE=3 and ELF binary hardening on Linux builds
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
            target_compile_definitions(${target_name} PRIVATE
                $<$<NOT:$<CONFIG:Debug>>:_FORTIFY_SOURCE=3>
            )
            target_compile_options(${target_name} PRIVATE
                -fstack-clash-protection
            )
            if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
                target_compile_options(${target_name} PRIVATE -fcf-protection=full)
            elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
                target_compile_options(${target_name} PRIVATE -mbranch-protection=standard)
            endif()
            target_link_options(${target_name} PRIVATE
                -Wl,-z,relro,-z,now
                -Wl,-z,noexecstack
            )
        endif()

        if(NOT EMSCRIPTEN)
            target_compile_options(${target_name} PRIVATE -fstack-protector-strong)
        endif()

        # Host Zen 4 vectorization (opt-in so portable builds stay safe)
        if(CHARTPLUS_NATIVE_ARCH)
            target_compile_options(${target_name} PRIVATE -march=native)
        endif()
    endif()
endfunction()
