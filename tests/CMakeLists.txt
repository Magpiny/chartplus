# tests/CMakeLists.txt
# SPDX-License-Identifier: Apache-2.0

add_executable(chartplus_ds_tests
    ds_tests.cpp
)

target_link_libraries(chartplus_ds_tests PRIVATE
    chartplus::core
)

chartplus_apply_compiler_flags(chartplus_ds_tests)
chartplus_apply_sanitizers(chartplus_ds_tests)

add_test(
    NAME chartplus_ds_tests
    COMMAND chartplus_ds_tests
)

add_executable(chartplus_geometry_render_tests
    geometry_render_tests.cpp
)

target_link_libraries(chartplus_geometry_render_tests PRIVATE
    chartplus::core
)

chartplus_apply_compiler_flags(chartplus_geometry_render_tests)
chartplus_apply_sanitizers(chartplus_geometry_render_tests)

add_test(
    NAME chartplus_geometry_render_tests
    COMMAND chartplus_geometry_render_tests
)

## kernel tests
add_executable(chartplus_kernel_tests
    kernel_tests.cpp
)

target_link_libraries(chartplus_kernel_tests PRIVATE
    chartplus::core
)

chartplus_apply_compiler_flags(chartplus_kernel_tests)
chartplus_apply_sanitizers(chartplus_kernel_tests)

add_test(
    NAME chartplus_kernel_tests
    COMMAND chartplus_kernel_tests
)

add_executable(chartplus_extended_charts_tests
    extended_charts_tests.cpp
)

target_link_libraries(chartplus_extended_charts_tests PRIVATE
    chartplus::core
)

chartplus_apply_compiler_flags(chartplus_extended_charts_tests)
chartplus_apply_sanitizers(chartplus_extended_charts_tests)

add_test(
    NAME chartplus_extended_charts_tests
    COMMAND chartplus_extended_charts_tests
)

add_executable(chartplus_export_tests
    export_tests.cpp
)

target_link_libraries(chartplus_export_tests PRIVATE
    chartplus::core
)

chartplus_apply_compiler_flags(chartplus_export_tests)
chartplus_apply_sanitizers(chartplus_export_tests)

add_test(
    NAME chartplus_export_tests
    COMMAND chartplus_export_tests
)

if(CHARTPLUS_BUILD_FFI)
    add_executable(chartplus_ffi_tests
        ffi_tests.cpp
    )

    target_link_libraries(chartplus_ffi_tests PRIVATE
        chartplus::ffi
    )

    chartplus_apply_compiler_flags(chartplus_ffi_tests)
    chartplus_apply_sanitizers(chartplus_ffi_tests)

    add_test(
        NAME chartplus_ffi_tests
        COMMAND chartplus_ffi_tests
    )
endif()
