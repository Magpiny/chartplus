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
