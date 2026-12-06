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

    if(WIN32)
        add_custom_command(TARGET chartplus_ffi_tests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:chartplus::ffi>
                $<TARGET_FILE_DIR:chartplus_ffi_tests>
            COMMENT "Copying chartplus.dll alongside chartplus_ffi_tests.exe"
        )
    endif()

    add_test(
        NAME chartplus_ffi_tests
        COMMAND chartplus_ffi_tests
    )
    if(WIN32)
        set_tests_properties(chartplus_ffi_tests PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:chartplus::ffi>"
        )
    endif()
endif()

find_package(GTest QUIET)
if(GTest_FOUND)
    add_executable(chartplus_composite_perf_security_tests
        composite_perf_security_tests.cpp
    )

    target_link_libraries(chartplus_composite_perf_security_tests PRIVATE
        chartplus::core
        GTest::gtest_main
    )

    chartplus_apply_compiler_flags(chartplus_composite_perf_security_tests)
    chartplus_apply_sanitizers(chartplus_composite_perf_security_tests)

    add_test(
        NAME chartplus_composite_perf_security_tests
        COMMAND chartplus_composite_perf_security_tests
    )

    if(CHARTPLUS_BUILD_WX)
        add_executable(chartplus_wx_renderer_tests
            ui/wx/wx_renderer_tests.cpp
        )

        target_link_libraries(chartplus_wx_renderer_tests PRIVATE
            chartplus::wx
            GTest::gtest
        )

        chartplus_apply_compiler_flags(chartplus_wx_renderer_tests)
        chartplus_apply_sanitizers(chartplus_wx_renderer_tests)

        add_test(
            NAME chartplus_wx_renderer_tests
            COMMAND chartplus_wx_renderer_tests
        )
        set_tests_properties(chartplus_wx_renderer_tests PROPERTIES
            ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0"
        )

        add_executable(chartplus_wx_ctrl_tests
            ui/wx/wx_chart_ctrl_tests.cpp
        )

        target_link_libraries(chartplus_wx_ctrl_tests PRIVATE
            chartplus::wx
            GTest::gtest
        )

        chartplus_apply_compiler_flags(chartplus_wx_ctrl_tests)
        chartplus_apply_sanitizers(chartplus_wx_ctrl_tests)

        add_test(
            NAME chartplus_wx_ctrl_tests
            COMMAND chartplus_wx_ctrl_tests
        )
        set_tests_properties(chartplus_wx_ctrl_tests PROPERTIES
            ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0"
        )
    endif()
else()
    message(STATUS "GTest not found; skipping GTest-based core perf/security and wx UI test targets.")
endif()
