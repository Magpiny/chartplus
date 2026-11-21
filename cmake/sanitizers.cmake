# cmake/sanitizers.cmake
# SPDX-License-Identifier: Apache-2.0

include_guard(GLOBAL)

function(chartplus_apply_sanitizers target_name)
    if(MSVC)
        if(CHARTPLUS_ENABLE_ASAN)
            target_compile_options(${target_name} PRIVATE /fsanitize=address)
        endif()
        return()
    endif()

    if(CHARTPLUS_ENABLE_ASAN AND CHARTPLUS_ENABLE_TSAN)
        message(FATAL_ERROR "ASan and TSan cannot be enabled simultaneously.")
    endif()

    if(CHARTPLUS_ENABLE_ASAN)
        target_compile_options(${target_name} PRIVATE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
            -fno-optimize-sibling-calls
        )
        target_link_options(${target_name} PRIVATE -fsanitize=address,undefined)
    endif()

    if(CHARTPLUS_ENABLE_TSAN)
        target_compile_options(${target_name} PRIVATE
            -fsanitize=thread
            -fno-omit-frame-pointer
        )
        target_link_options(${target_name} PRIVATE -fsanitize=thread)
    endif()
endfunction()
