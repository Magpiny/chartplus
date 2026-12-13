// /////////////////////////////////////////////////////////////////////////////
// Name:        tests/ffi_tests.cpp
// Purpose:     Flat C11 ABI & libchartplus.so verification suite under ASan/UBSan
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-28
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ffi/chartplus_c.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <iostream>
#include <limits>
#include <source_location>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

class TestRunner {
public:
    void Check(bool condition,
               std::string_view message,
               std::source_location loc = std::source_location::current()) {
        ++m_total_checks;
        if (!condition) {
            ++m_failed_checks;
            std::cerr << std::format("[FAIL] {}:{} ({}): {}\n",
                                     loc.file_name(),
                                     loc.line(),
                                     loc.function_name(),
                                     message);
        }
    }

    template<typename T>
    void CheckEqual(const T &actual,
                    const T &expected,
                    std::string_view message,
                    std::source_location loc = std::source_location::current()) {
        ++m_total_checks;
        if (!(actual == expected)) {
            ++m_failed_checks;
            std::cerr << std::format("[FAIL] {}:{} ({}): {} (mismatch)\n",
                                     loc.file_name(),
                                     loc.line(),
                                     loc.function_name(),
                                     message);
        }
    }

    void CheckNear(double actual,
                   double expected,
                   double tolerance,
                   std::string_view message,
                   std::source_location loc = std::source_location::current()) {
        ++m_total_checks;
        if (!std::isfinite(actual) || std::abs(actual - expected) > tolerance) {
            ++m_failed_checks;
            std::cerr << std::format("[FAIL] {}:{} ({}): {} (actual={}, expected={})\n",
                                     loc.file_name(),
                                     loc.line(),
                                     loc.function_name(),
                                     message,
                                     actual,
                                     expected);
        }
    }

    [[nodiscard]] int Report(std::string_view suite_name) const {
        if (m_failed_checks == 0U) {
            std::cout << std::format("[PASS] {}: {}/{} assertions passed.\n",
                                     suite_name,
                                     m_total_checks,
                                     m_total_checks);
            return 0;
        }
        std::cerr << std::format("[ERROR] {}: {}/{} assertions failed.\n",
                                 suite_name,
                                 m_failed_checks,
                                 m_total_checks);
        return 1;
    }

private:
    std::size_t m_total_checks = 0U;
    std::size_t m_failed_checks = 0U;
};

void verify_frame_arenas(TestRunner &runner,
                         CpFrameListHandle frame_list,
                         std::string_view context_label) {
    const CpDrawCommand *commands_ptr = nullptr;
    std::size_t command_count = 0U;
    const CpStatus CMD_STATUS = CpFrameListGetCommands(frame_list, &commands_ptr, &command_count);
    runner.CheckEqual(CMD_STATUS, CP_STATUS_OK, context_label);
    runner.Check(command_count > 0U && commands_ptr != nullptr, context_label);

    const CpScreenPoint *points_ptr = nullptr;
    std::size_t point_count = 0U;
    const CpStatus PTS_STATUS = CpFrameListGetPointArena(frame_list, &points_ptr, &point_count);
    runner.CheckEqual(PTS_STATUS, CP_STATUS_OK, context_label);

    const char *text_ptr = nullptr;
    std::size_t text_length = 0U;
    const CpStatus TXT_STATUS = CpFrameListGetTextArena(frame_list, &text_ptr, &text_length);
    runner.CheckEqual(TXT_STATUS, CP_STATUS_OK, context_label);

    if (commands_ptr == nullptr || command_count == 0U) {
        return;
    }

    const std::span<const CpDrawCommand> COMMANDS{commands_ptr, command_count};
    bool saw_clear = false;

    for (const CpDrawCommand &cmd : COMMANDS) {
        switch (cmd.m_type) {
            case CP_CMD_CLEAR:
                saw_clear = true;
                break;
            case CP_CMD_SET_CLIP:
                runner.Check(cmd.m_payload.m_set_clip.m_clip_rect.m_width > 0.0 &&
                                 cmd.m_payload.m_set_clip.m_clip_rect.m_height > 0.0,
                             "SetClip bounds must be positive");
                break;
            case CP_CMD_RESET_CLIP:
            case CP_CMD_DRAW_LINE:
            case CP_CMD_DRAW_RECT:
            case CP_CMD_DRAW_CIRCLE:
            case CP_CMD_DRAW_ARC_SECTOR:
                break;
            case CP_CMD_DRAW_POLYLINE:
                runner.Check(cmd.m_payload.m_polyline.m_point_offset +
                                     cmd.m_payload.m_polyline.m_point_count <=
                                 point_count,
                             "Polyline arena slice must stay within point arena bounds");
                break;
            case CP_CMD_DRAW_POLYGON:
                runner.Check(cmd.m_payload.m_polygon.m_point_offset +
                                     cmd.m_payload.m_polygon.m_point_count <=
                                 point_count,
                             "Polygon arena slice must stay within point arena bounds");
                break;
            case CP_CMD_DRAW_TEXT:
                runner.Check(cmd.m_payload.m_text.m_text_offset +
                                     cmd.m_payload.m_text.m_text_length <=
                                 text_length,
                             "Text arena slice must stay within UTF-8 text arena bounds");
                if (cmd.m_payload.m_text.m_text_length > 0U) {
                    runner.Check(text_ptr != nullptr, "Text arena pointer must be non-null");
                }
                break;
            case CP_CMD_MAX_ENUM:
                runner.Check(false, "Unexpected CP_CMD_MAX_ENUM discriminator");
                break;
        }
    }

    runner.Check(saw_clear, "Every rendered frame must begin with CP_CMD_CLEAR");
}

void test_abi_version_and_diagnostics(TestRunner &runner) {
    const CpAbiVersion VER = CpGetAbiVersion();
    runner.CheckEqual(VER.m_major, static_cast<uint32_t>(CP_ABI_VERSION_MAJOR), "ABI major");
    runner.CheckEqual(VER.m_minor, static_cast<uint32_t>(CP_ABI_VERSION_MINOR), "ABI minor");
    runner.CheckEqual(VER.m_patch, static_cast<uint32_t>(CP_ABI_VERSION_PATCH), "ABI patch");
    runner.Check(VER.m_struct_abi >= 1U, "Struct ABI revision must be >= 1");

    const std::string_view OK_STR{CpStatusToString(CP_STATUS_OK)};
    const std::string_view NULL_STR{CpStatusToString(CP_STATUS_NULL_POINTER)};
    const std::string_view NAN_STR{CpStatusToString(CP_STATUS_NON_FINITE_DATA)};
    runner.Check(!OK_STR.empty(), "CP_STATUS_OK string must be non-empty");
    runner.Check(OK_STR != NULL_STR, "Distinct status codes must have distinct messages");
    runner.Check(!NAN_STR.empty(), "CP_STATUS_NON_FINITE_DATA string must be non-empty");

    // Thread-local error isolation across concurrent threads
    CpClearLastError();
    runner.CheckEqual(std::strlen(CpGetLastErrorMessage()),
                      std::size_t{
                          0,
                      },
                      "Cleared error is empty");

    const CpStatus FAIL_STATUS = CpChartLineCreate(nullptr, nullptr);
    runner.CheckEqual(FAIL_STATUS, CP_STATUS_NULL_POINTER, "Null out_chart returns NULL_POINTER");
    const std::string MAIN_ERR{CpGetLastErrorMessage()};
    runner.Check(!MAIN_ERR.empty(), "Main thread recorded diagnostic error message");

    bool worker_isolated = false;
    std::jthread worker([&worker_isolated]() {
        const std::size_t INITIAL_LEN = std::strlen(CpGetLastErrorMessage());
        const CpStatus WORKER_STATUS = CpSpscQueueCreate(0U, nullptr);
        const std::size_t AFTER_LEN = std::strlen(CpGetLastErrorMessage());
        CpClearLastError();
        const std::size_t CLEARED_LEN = std::strlen(CpGetLastErrorMessage());
        worker_isolated = (INITIAL_LEN == 0U) && (WORKER_STATUS == CP_STATUS_NULL_POINTER) &&
                          (AFTER_LEN > 0U) && (CLEARED_LEN == 0U);
    });
    worker.join();

    runner.Check(worker_isolated, "Worker thread error state is strictly thread-local");
    runner.CheckEqual(std::string_view{CpGetLastErrorMessage()},
                      std::string_view{
                          MAIN_ERR,
                      },
                      "Worker thread did not clobber main thread diagnostic message");
    CpClearLastError();

    // Null destroy calls must be safe no-ops
    CpChartDestroy(nullptr);
    CpFrameListDestroy(nullptr);
    CpSpscQueueDestroy(nullptr);
    CpRingBufferDestroy(nullptr);
}

void test_telemetry_ffi_handles(TestRunner &runner) {
    // 1. SPSC Queue FFI
    CpSpscQueueHandle spsc = nullptr;
    runner.CheckEqual(CpSpscQueueCreate(0U, &spsc),
                      CP_STATUS_INVALID_ARGUMENT,
                      "Zero-capacity SPSC queue rejected");
    runner.CheckEqual(spsc, static_cast<CpSpscQueueHandle>(nullptr), "Failed create nulls handle");

    runner.CheckEqual(CpSpscQueueCreate(8U, &spsc), CP_STATUS_OK, "Valid SPSC queue creation");
    runner.Check(spsc != nullptr, "SPSC handle non-null");
    runner.Check(CpSpscQueueWriteAvailable(spsc) >= 8U, "SPSC initial write capacity >= 8");

    // Reject NaN/Inf telemetry points
    runner.CheckEqual(CpSpscQueueTryPush(spsc,
                                         CpDataPoint2D{
                                             .m_x = 1.0,
                                             .m_y = std::numeric_limits<double>::quiet_NaN(),
                                         }),
                      CP_STATUS_NON_FINITE_DATA,
                      "SPSC rejects NaN Y sample");

    for (std::size_t idx = 0U; idx < 4U; ++idx) {
        const auto VAL = static_cast<double>(idx);
        runner.CheckEqual(CpSpscQueueTryPush(spsc,
                                             CpDataPoint2D{
                                                 .m_x = VAL,
                                                 .m_y = VAL * 10.0,
                                             }),
                          CP_STATUS_OK,
                          "SPSC push finite sample");
    }
    runner.CheckEqual(CpSpscQueueReadAvailable(spsc),
                      std::size_t{
                          4,
                      },
                      "SPSC read available == 4");

    CpDataPoint2D single_pop{
        .m_x = 0.0,
        .m_y = 0.0,
    };
    runner.CheckEqual(CpSpscQueueTryPop(spsc, &single_pop), CP_STATUS_OK, "SPSC single pop");
    runner.CheckNear(single_pop.m_x, 0.0, 1e-12, "Popped first sample X");
    runner.CheckNear(single_pop.m_y, 0.0, 1e-12, "Popped first sample Y");

    std::vector<CpDataPoint2D> drained(8U,
                                       CpDataPoint2D{
                                           .m_x = 0.0,
                                           .m_y = 0.0,
                                       });
    std::size_t drained_count = 0U;
    runner.CheckEqual(CpSpscQueueDrainTo(spsc, drained.data(), drained.size(), &drained_count),
                      CP_STATUS_OK,
                      "SPSC bulk DrainTo");
    runner.CheckEqual(drained_count,
                      std::size_t{
                          3,
                      },
                      "SPSC drained remaining 3 samples");
    runner.CheckNear(drained.at(2U).m_y, 30.0, 1e-12, "SPSC third drained sample Y == 30.0");

    runner.CheckEqual(CpSpscQueueTryPop(spsc, &single_pop),
                      CP_STATUS_BUFFER_EMPTY,
                      "SPSC pop on empty queue returns BUFFER_EMPTY");

    CpSpscQueueReset(spsc);
    CpSpscQueueDestroy(spsc);

    // 2. RingBuffer FFI (OVERWRITE_OLDEST & REJECT_NEW)
    CpRingBufferHandle ring_overwrite = nullptr;
    runner.CheckEqual(CpRingBufferCreate(3U, CP_OVERFLOW_OVERWRITE_OLDEST, &ring_overwrite),
                      CP_STATUS_OK,
                      "RingBuffer OVERWRITE_OLDEST create");
    runner.CheckEqual(CpRingBufferCapacity(ring_overwrite),
                      std::size_t{
                          3,
                      },
                      "RingBuffer capacity == 3");

    for (std::size_t idx = 1U; idx <= 5U; ++idx) {
        const auto VAL = static_cast<double>(idx);
        runner.CheckEqual(CpRingBufferTryPush(ring_overwrite,
                                              CpDataPoint2D{.m_x = VAL, .m_y = VAL * 2.0}),
                          CP_STATUS_OK,
                          "RingBuffer overwrite push");
    }
    runner.CheckEqual(CpRingBufferSize(ring_overwrite),
                      std::size_t{
                          3,
                      },
                      "RingBuffer size capped at 3");

    std::vector<CpDataPoint2D> tiny_buf(2U, CpDataPoint2D{.m_x = 0.0, .m_y = 0.0});
    std::size_t written = 0U;
    runner.CheckEqual(
        CpRingBufferCopySnapshotTo(ring_overwrite, tiny_buf.data(), tiny_buf.size(), &written),
        CP_STATUS_BUFFER_TOO_SMALL,
        "RingBuffer rejects undersized snapshot buffer");

    std::vector<CpDataPoint2D> snap_buf(3U,
                                        CpDataPoint2D{
                                            .m_x = 0.0,
                                            .m_y = 0.0,
                                        });
    runner.CheckEqual(
        CpRingBufferCopySnapshotTo(ring_overwrite, snap_buf.data(), snap_buf.size(), &written),
        CP_STATUS_OK,
        "RingBuffer copies chronological snapshot");
    runner.CheckEqual(written,
                      std::size_t{
                          3,
                      },
                      "Snapshot copied 3 items");
    runner.CheckNear(snap_buf.at(0U).m_x, 3.0, 1e-12, "Oldest retained sample X == 3.0");
    runner.CheckNear(snap_buf.at(2U).m_x, 5.0, 1e-12, "Newest retained sample X == 5.0");

    CpRingBufferClear(ring_overwrite);
    runner.CheckEqual(CpRingBufferSize(ring_overwrite),
                      std::size_t{
                          0,
                      },
                      "RingBuffer cleared");
    CpRingBufferDestroy(ring_overwrite);

    CpRingBufferHandle ring_reject = nullptr;
    runner.CheckEqual(CpRingBufferCreate(2U, CP_OVERFLOW_REJECT_NEW, &ring_reject),
                      CP_STATUS_OK,
                      "RingBuffer REJECT_NEW create");
    runner.CheckEqual(CpRingBufferTryPush(ring_reject,
                                          CpDataPoint2D{
                                              .m_x = 1.0,
                                              .m_y = 1.0,
                                          }),
                      CP_STATUS_OK,
                      "Reject-new push 1");
    runner.CheckEqual(CpRingBufferTryPush(ring_reject,
                                          CpDataPoint2D{
                                              .m_x = 2.0,
                                              .m_y = 2.0,
                                          }),
                      CP_STATUS_OK,
                      "Reject-new push 2");
    runner.CheckEqual(CpRingBufferTryPush(ring_reject,
                                          CpDataPoint2D{
                                              .m_x = 3.0,
                                              .m_y = 3.0,
                                          }),
                      CP_STATUS_BUFFER_FULL,
                      "Reject-new push 3 returns BUFFER_FULL");
    CpRingBufferDestroy(ring_reject);
}

void test_decimation_and_stats_ffi(TestRunner &runner) {
    std::vector<CpDataPoint2D> samples;
    samples.reserve(100U);
    for (std::size_t idx = 0U; idx < 100U; ++idx) {
        const auto X_VAL = static_cast<double>(idx);
        const double Y_VAL = (idx == 50U) ? 100.0 : std::sin(X_VAL * 0.1);
        samples.push_back(CpDataPoint2D{
            .m_x = X_VAL,
            .m_y = Y_VAL,
        });
    }

    std::vector<CpDataPoint2D> lttb_out(20U,
                                        CpDataPoint2D{
                                            .m_x = 0.0,
                                            .m_y = 0.0,
                                        });
    std::size_t lttb_written = 0U;
    runner.CheckEqual(CpDecimateLttb(samples.data(),
                                     samples.size(),
                                     lttb_out.data(),
                                     lttb_out.size(),
                                     20U,
                                     &lttb_written),
                      CP_STATUS_OK,
                      "CpDecimateLttb succeeds");
    runner.CheckEqual(lttb_written,
                      std::size_t{
                          20,
                      },
                      "LTTB wrote exact target count");
    runner.CheckNear(lttb_out.at(0U).m_x, 0.0, 1e-12, "LTTB preserves first X");
    runner.CheckNear(lttb_out.at(19U).m_x, 99.0, 1e-12, "LTTB preserves last X");

    std::vector<CpDataPoint2D> minmax_out(20U,
                                          CpDataPoint2D{
                                              .m_x = 0.0,
                                              .m_y = 0.0,
                                          });
    std::size_t minmax_written = 0U;
    runner.CheckEqual(CpDecimateMinMax(samples.data(),
                                       samples.size(),
                                       minmax_out.data(),
                                       minmax_out.size(),
                                       10U,
                                       &minmax_written),
                      CP_STATUS_OK,
                      "CpDecimateMinMax succeeds");
    runner.CheckEqual(minmax_written,
                      std::size_t{
                          20,
                      },
                      "MinMax wrote 2 * bucket_count");

    CpSeriesSummaryStats stats{};
    runner.CheckEqual(CpComputeSeriesStats(samples.data(), samples.size(), &stats),
                      CP_STATUS_OK,
                      "CpComputeSeriesStats succeeds");
    runner.CheckEqual(stats.m_count,
                      std::size_t{
                          100,
                      },
                      "Stats sample count == 100");
    runner.CheckNear(stats.m_max_y, 100.0, 1e-12, "Stats detects spike max Y == 100.0");
    runner.Check(stats.m_std_dev_y > 0.0, "Stats standard deviation > 0");
}

void test_all_chart_families_2d_and_3d(TestRunner &runner) {
    const CpViewport VIEWPORT = CpMakeViewport(1280.0, 720.0);
    CpFrameListHandle frame_list = nullptr;
    runner.CheckEqual(CpFrameListCreate(VIEWPORT, &frame_list), CP_STATUS_OK, "Create FrameList");
    runner.CheckEqual(CpFrameListReserve(frame_list, 2048U, 8192U, 4096U),
                      CP_STATUS_OK,
                      "Pre-reserve FrameList arenas");

    CpChartConfig cfg_2d = CpDefaultChartConfig();
    cfg_2d.m_title = "C ABI Verification Chart";
    cfg_2d.m_subtitle = "2D & 3D FFI Parity";
    cfg_2d.m_x_axis_title = "Domain";
    cfg_2d.m_y_axis_title = "Primary";

    CpChartConfig cfg_3d = cfg_2d;
    cfg_3d.m_projection_3d.m_dimension = CP_DIM_3D;
    cfg_3d.m_theme_preset = CP_THEME_CLINICAL_LIGHT;

    // -------------------------------------------------------------------------
    // Family 1 & 10: Line/Area + Live Telemetry Sliding Window + Hit Testing
    // -------------------------------------------------------------------------
    {
        CpChartHandle line_chart = nullptr;
        runner.CheckEqual(CpChartLineCreate(&cfg_2d, &line_chart),
                          CP_STATUS_OK,
                          "Create Line chart");

        CpChartType chart_type = CP_CHART_MAX_ENUM;
        runner.CheckEqual(CpChartGetType(line_chart, &chart_type), CP_STATUS_OK, "Get Line type");
        runner.CheckEqual(chart_type, CP_CHART_LINE, "Type discriminator is CP_CHART_LINE");

        const std::vector<CpDataPoint2D> LINE_PTS{
            CpDataPoint2D{
                .m_x = 0.0,
                .m_y = 12.0,
            },
            CpDataPoint2D{
                .m_x = 1.0,
                .m_y = 28.0,
            },
            CpDataPoint2D{
                .m_x = 2.0,
                .m_y = 19.0,
            },
            CpDataPoint2D{
                .m_x = 3.0,
                .m_y = 42.0,
            },
        };
        const CpLineSeriesSpec LINE_SPEC{
            .m_name = "ECG Lead II",
            .m_has_custom_color = false,
            .m_custom_color =
                CpColorRgba{
                    .m_red = 0U,
                    .m_green = 0U,
                    .m_blue = 0U,
                    .m_alpha = 255U,
                },
            .m_mode = CP_LINE_MODE_AREA_FILLED,
            .m_dash_style = CP_DASH_SOLID,
            .m_line_width = 2.0,
            .m_show_markers = true,
            .m_visible = true,
            .m_decimation = CP_DECIMATE_LTTB,
            .m_max_render_points = 1000U,
            .m_max_retained_samples = 500U,
        };
        std::size_t series_idx = 99U;
        runner.CheckEqual(CpChartLineAddSeries(line_chart,
                                               &LINE_SPEC,
                                               LINE_PTS.data(),
                                               LINE_PTS.size(),
                                               &series_idx),
                          CP_STATUS_OK,
                          "Add Line/Area series");
        runner.CheckEqual(series_idx,
                          std::size_t{
                              0,
                          },
                          "First series index == 0");

        const CpHoverOverlay HOVER{
            .m_active = true,
            .m_cursor_pos =
                CpScreenPoint{
                    .m_x_coord = 420.0,
                    .m_y_coord = 310.0,
                },
            .m_readout_text = "t=2.0s | 19.0 mV",
        };
        runner.CheckEqual(CpChartSetHoverOverlay(line_chart, &HOVER),
                          CP_STATUS_OK,
                          "Set hover overlay");
        runner.CheckEqual(CpChartBuildFrame(line_chart, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "Build 2D Line/Area frame with hover");
        verify_frame_arenas(runner, frame_list, "2D Line/Area arenas");

        // Legend hit-test query
        std::size_t legend_count = 0U;
        runner.CheckEqual(
            CpChartComputeLegendItems(line_chart, VIEWPORT, nullptr, 0U, &legend_count),
            CP_STATUS_OK,
            "Query legend count");
        runner.CheckEqual(legend_count,
                          std::size_t{
                              1,
                          },
                          "Line chart has 1 legend item");
        std::vector<CpLegendItemInfo> legend_items(legend_count);
        runner.CheckEqual(CpChartComputeLegendItems(line_chart,
                                                    VIEWPORT,
                                                    legend_items.data(),
                                                    legend_items.size(),
                                                    &legend_count),
                          CP_STATUS_OK,
                          "Populate legend items");
        runner.Check(legend_items.at(0U).m_hit_rect.m_width > 0.0, "Legend hit rect width > 0");

        // Nearest point query
        bool found = false;
        CpLineHitResult hit{};
        runner.CheckEqual(CpChartLineFindNearestPoint(line_chart,
                                                      VIEWPORT,
                                                      CpScreenPoint{
                                                          .m_x_coord = 420.0,
                                                          .m_y_coord = 310.0,
                                                      },
                                                      2000.0,
                                                      &found,
                                                      &hit),
                          CP_STATUS_OK,
                          "Nearest point query succeeds");
        runner.Check(found, "Found nearest sample within generous radius");

        // Switch to 3D + Live Sliding Window mode (Family 10)
        CpChartConfig live_3d = cfg_3d;
        live_3d.m_scale_mode = CP_SCALE_MODE_LIVE_SLIDING;
        runner.CheckEqual(CpChartSetConfig(line_chart, &live_3d),
                          CP_STATUS_OK,
                          "Switch Line to 3D live");
        runner.CheckEqual(CpChartLinePushLiveSample(line_chart,
                                                    0U,
                                                    CpDataPoint2D{
                                                        .m_x = 4.0,
                                                        .m_y = 55.0,
                                                    }),
                          CP_STATUS_OK,
                          "Push live sample");
        runner.CheckEqual(CpChartBuildFrame(line_chart, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "Build 3D Live Line frame");
        verify_frame_arenas(runner, frame_list, "3D Live Line arenas");

        CpChartDestroy(line_chart);
    }

    // -------------------------------------------------------------------------
    // Family 2: Scatter Plot (2D & 3D Drop Stems)
    // -------------------------------------------------------------------------
    {
        CpChartHandle scatter = nullptr;
        runner.CheckEqual(CpChartScatterCreate(&cfg_2d, &scatter), CP_STATUS_OK, "Create Scatter");
        const std::vector<CpDataPoint2D> PTS{
            CpDataPoint2D{
                .m_x = 1.0,
                .m_y = 4.5,
            },
            CpDataPoint2D{
                .m_x = 2.5,
                .m_y = 8.2,
            },
            CpDataPoint2D{
                .m_x = 4.0,
                .m_y = 3.1,
            },
        };
        const CpScatterSeriesSpec SPEC{
            .m_name = "Cluster A",
            .m_has_custom_color = false,
            .m_custom_color =
                CpColorRgba{
                    .m_red = 0U,
                    .m_green = 0U,
                    .m_blue = 0U,
                    .m_alpha = 255U,
                },
            .m_point_radius = 5.0,
            .m_fill_alpha = 200U,
            .m_show_drop_stems_in_3d = true,
            .m_visible = true,
            .m_decimation = CP_DECIMATE_NONE,
            .m_max_render_points = 1000U,
        };
        std::size_t idx = 0U;
        runner.CheckEqual(CpChartScatterAddSeries(scatter, &SPEC, PTS.data(), PTS.size(), &idx),
                          CP_STATUS_OK,
                          "Add Scatter series");
        runner.CheckEqual(CpChartBuildFrame(scatter, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "2D Scatter frame");
        verify_frame_arenas(runner, frame_list, "2D Scatter arenas");

        runner.CheckEqual(CpChartSetConfig(scatter, &cfg_3d), CP_STATUS_OK, "Switch Scatter to 3D");
        runner.CheckEqual(CpChartBuildFrame(scatter, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "3D Scatter frame");
        verify_frame_arenas(runner, frame_list, "3D Scatter arenas");
        CpChartDestroy(scatter);
    }

    // -------------------------------------------------------------------------
    // Families 3 & 4: Column & Horizontal Bar (Grouped & Stacked, 2D & 3D)
    // -------------------------------------------------------------------------
    {
        const CpBarColumnOptions OPTS{
            .m_stack_mode = CP_STACK_GROUPED,
            .m_category_fill_ratio = 0.72,
            .m_group_gap_ratio = 0.12,
            .m_show_category_labels = true,
            .m_show_value_labels = true,
        };
        const char *const CATS[] = {"Q1", "Q2", "Q3"};
        const double VALS_A[] = {120.0, 150.0, 180.0};
        const double VALS_B[] = {90.0, 110.0, 140.0};
        const CpCategoricalSeriesSpec SER_A{
            .m_name = "2025",
            .m_has_custom_color = false,
            .m_custom_color =
                CpColorRgba{.m_red = 0U, .m_green = 0U, .m_blue = 0U, .m_alpha = 255U},
            .m_visible = true,
            .m_values = VALS_A,
            .m_value_count = 3U,
        };
        const CpCategoricalSeriesSpec SER_B{
            .m_name = "2026",
            .m_has_custom_color = false,
            .m_custom_color =
                CpColorRgba{.m_red = 0U, .m_green = 0U, .m_blue = 0U, .m_alpha = 255U},
            .m_visible = true,
            .m_values = VALS_B,
            .m_value_count = 3U,
        };

        CpChartHandle col_chart = nullptr;
        runner.CheckEqual(CpChartColumnCreate(&cfg_2d, &OPTS, &col_chart),
                          CP_STATUS_OK,
                          "Create Column");
        runner.CheckEqual(CpChartCategoricalSetCategories(col_chart, CATS, 3U),
                          CP_STATUS_OK,
                          "Set Column cats");
        std::size_t idx = 0U;
        runner.CheckEqual(CpChartBarColumnAddSeries(col_chart, &SER_A, &idx),
                          CP_STATUS_OK,
                          "Add Col A");
        runner.CheckEqual(CpChartBarColumnAddSeries(col_chart, &SER_B, &idx),
                          CP_STATUS_OK,
                          "Add Col B");
        runner.CheckEqual(CpChartBuildFrame(col_chart, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "2D Column frame");
        verify_frame_arenas(runner, frame_list, "2D Column arenas");

        runner.CheckEqual(CpChartSetConfig(col_chart, &cfg_3d),
                          CP_STATUS_OK,
                          "Switch Column to 3D");
        runner.CheckEqual(CpChartBuildFrame(col_chart, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "3D Column frame");
        verify_frame_arenas(runner, frame_list, "3D Column arenas");
        CpChartDestroy(col_chart);

        CpChartHandle bar_chart = nullptr;
        runner.CheckEqual(CpChartBarCreate(&cfg_3d, &OPTS, &bar_chart),
                          CP_STATUS_OK,
                          "Create 3D Bar");
        runner.CheckEqual(CpChartCategoricalSetCategories(bar_chart, CATS, 3U),
                          CP_STATUS_OK,
                          "Set Bar cats");
        runner.CheckEqual(CpChartBarColumnAddSeries(bar_chart, &SER_A, &idx),
                          CP_STATUS_OK,
                          "Add Bar A");
        runner.CheckEqual(CpChartBuildFrame(bar_chart, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "3D Bar frame");
        verify_frame_arenas(runner, frame_list, "3D Bar arenas");
        CpChartDestroy(bar_chart);
    }

    // -------------------------------------------------------------------------
    // Family 5: Mixed Combo Chart (Dual Axis Column + Line)
    // -------------------------------------------------------------------------
    {
        CpChartConfig combo_cfg = cfg_2d;
        combo_cfg.m_has_secondary_y_axis = true;
        combo_cfg.m_secondary_y_axis_title = "Margin %";

        CpChartHandle combo = nullptr;
        runner.CheckEqual(CpChartComboCreate(&combo_cfg, CP_STACK_GROUPED, &combo),
                          CP_STATUS_OK,
                          "Create Combo chart");
        const char *const MONTHS[] = {"Jan", "Feb", "Mar"};
        const double REV[] = {40.0, 55.0, 62.0};
        const double MARGIN[] = {18.0, 22.5, 25.0};
        runner.CheckEqual(CpChartCategoricalSetCategories(combo, MONTHS, 3U),
                          CP_STATUS_OK,
                          "Combo cats");

        const CpCategoricalSeriesSpec COL_SPEC{
            .m_name = "Revenue",
            .m_has_custom_color = false,
            .m_custom_color =
                CpColorRgba{.m_red = 0U, .m_green = 0U, .m_blue = 0U, .m_alpha = 255U},
            .m_visible = true,
            .m_values = REV,
            .m_value_count = 3U,
        };
        const CpComboLineSeriesSpec LINE_OVERLAY{
            .m_name = "Net Margin",
            .m_has_custom_color = false,
            .m_custom_color =
                CpColorRgba{.m_red = 0U, .m_green = 0U, .m_blue = 0U, .m_alpha = 255U},
            .m_mode = CP_LINE_MODE_LINE_ONLY,
            .m_dash_style = CP_DASH_SOLID,
            .m_line_width = 2.5,
            .m_show_markers = true,
            .m_use_secondary_y_axis = true,
            .m_visible = true,
            .m_values = MARGIN,
            .m_value_count = 3U,
        };
        std::size_t idx = 0U;
        runner.CheckEqual(CpChartComboAddColumnSeries(combo, &COL_SPEC, &idx),
                          CP_STATUS_OK,
                          "Combo col");
        runner.CheckEqual(CpChartComboAddLineSeries(combo, &LINE_OVERLAY, &idx),
                          CP_STATUS_OK,
                          "Combo line");
        runner.CheckEqual(CpChartBuildFrame(combo, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "2D Combo frame");
        verify_frame_arenas(runner, frame_list, "2D Combo arenas");
        CpChartDestroy(combo);
    }

    // -------------------------------------------------------------------------
    // Family 6: Financial Candlestick & OHLC (2D, 3D & Price Invariant Rejection)
    // -------------------------------------------------------------------------
    {
        CpChartHandle candle = nullptr;
        runner.CheckEqual(CpChartCandlestickCreate(&cfg_2d, nullptr, &candle),
                          CP_STATUS_OK,
                          "Create Candlestick");

        // Reject invalid OHLC candle where High < Open
        const CpOhlcSample BAD_CANDLE{
            .m_open = 105.0,
            .m_high = 102.0,
            .m_low = 99.0,
            .m_close = 101.0,
            .m_label = "BAD",
        };
        runner.CheckEqual(CpChartCandlestickSetSamples(candle, &BAD_CANDLE, 1U),
                          CP_STATUS_NON_FINITE_DATA,
                          "Candlestick rejects High < Open invariant violation");

        const std::vector<CpOhlcSample> CANDLES{
            CpOhlcSample{
                .m_open = 100.0, .m_high = 108.0, .m_low = 98.5, .m_close = 106.0, .m_label = "D1"},
            CpOhlcSample{.m_open = 106.0,
                         .m_high = 109.0,
                         .m_low = 101.0,
                         .m_close = 102.5,
                         .m_label = "D2"},
        };
        runner.CheckEqual(CpChartCandlestickSetSamples(candle, CANDLES.data(), CANDLES.size()),
                          CP_STATUS_OK,
                          "Candlestick accepts valid OHLC batch");
        runner.CheckEqual(CpChartBuildFrame(candle, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "2D Candle frame");
        verify_frame_arenas(runner, frame_list, "2D Candlestick arenas");

        runner.CheckEqual(CpChartSetConfig(candle, &cfg_3d), CP_STATUS_OK, "Switch Candle to 3D");
        runner.CheckEqual(CpChartBuildFrame(candle, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "3D Candle frame");
        verify_frame_arenas(runner, frame_list, "3D Candlestick arenas");
        CpChartDestroy(candle);
    }

    // -------------------------------------------------------------------------
    // Family 7: Pie & Annular Doughnut + Cross-Kind Guard Verification
    // -------------------------------------------------------------------------
    {
        const CpPieChartOptions PIE_OPTS{
            .m_inner_radius_ratio = 0.45,
            .m_start_angle_deg = -90.0,
            .m_explode_offset_px = 12.0,
            .m_extrude_depth_px = 18.0,
            .m_show_slice_labels = true,
            .m_show_percentages = true,
        };
        CpChartHandle pie = nullptr;
        runner.CheckEqual(CpChartPieCreate(&cfg_2d, &PIE_OPTS, &pie),
                          CP_STATUS_OK,
                          "Create Doughnut");

        // Cross-kind type safety check: calling Line API on a Pie handle must fail cleanly
        runner.CheckEqual(CpChartLineResetLiveSessionYBounds(pie),
                          CP_STATUS_UNSUPPORTED_OPERATION,
                          "Cross-kind call returns UNSUPPORTED_OPERATION");

        const std::vector<CpPieSliceSpec> SLICES{
            CpPieSliceSpec{
                .m_label = "Compute",
                .m_value = 55.0,
                .m_has_custom_color = false,
                .m_custom_color =
                    CpColorRgba{.m_red = 0U, .m_green = 0U, .m_blue = 0U, .m_alpha = 255U},
                .m_exploded = true,
                .m_visible = true,
            },
            CpPieSliceSpec{
                .m_label = "Storage",
                .m_value = 30.0,
                .m_has_custom_color = false,
                .m_custom_color =
                    CpColorRgba{.m_red = 0U, .m_green = 0U, .m_blue = 0U, .m_alpha = 255U},
                .m_exploded = false,
                .m_visible = true,
            },
            CpPieSliceSpec{
                .m_label = "Network",
                .m_value = 15.0,
                .m_has_custom_color = false,
                .m_custom_color =
                    CpColorRgba{.m_red = 0U, .m_green = 0U, .m_blue = 0U, .m_alpha = 255U},
                .m_exploded = false,
                .m_visible = true,
            },
        };
        runner.CheckEqual(CpChartPieSetSlices(pie, SLICES.data(), SLICES.size()),
                          CP_STATUS_OK,
                          "Set Pie slices");
        runner.CheckEqual(CpChartBuildFrame(pie, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "2D Doughnut frame");
        verify_frame_arenas(runner, frame_list, "2D Doughnut arenas");

        runner.CheckEqual(CpChartSetConfig(pie, &cfg_3d), CP_STATUS_OK, "Switch Doughnut to 3D");
        runner.CheckEqual(CpChartBuildFrame(pie, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "3D Doughnut frame");
        verify_frame_arenas(runner, frame_list, "3D Doughnut arenas");
        CpChartDestroy(pie);
    }

    // -------------------------------------------------------------------------
    // Family 8: Matrix Heatmap (2D & 3D Extruded Prism Surface)
    // -------------------------------------------------------------------------
    {
        const CpColorRgba RAMP_MID = CpHeatmapSamplePalette(CP_HEATMAP_VIRIDIS, 0.5);
        runner.CheckEqual(RAMP_MID.m_alpha,
                          static_cast<uint8_t>(255U),
                          "Heatmap sample alpha == 255");

        CpChartHandle heatmap = nullptr;
        runner.CheckEqual(CpChartHeatmapCreate(&cfg_2d, nullptr, &heatmap),
                          CP_STATUS_OK,
                          "Create Heatmap");
        const std::vector<double> MATRIX{
            1.0,
            2.0,
            3.0,
            4.0,
            5.0,
            6.0,
        };
        runner.CheckEqual(CpChartHeatmapSetMatrix(heatmap, 2U, 3U, MATRIX.data(), MATRIX.size()),
                          CP_STATUS_OK,
                          "Set 2x3 Heatmap matrix");
        runner.CheckEqual(CpChartHeatmapSetCellValue(heatmap, 1U, 2U, 9.5),
                          CP_STATUS_OK,
                          "Update cell");
        runner.CheckEqual(CpChartBuildFrame(heatmap, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "2D Heatmap frame");
        verify_frame_arenas(runner, frame_list, "2D Heatmap arenas");

        runner.CheckEqual(CpChartSetConfig(heatmap, &cfg_3d), CP_STATUS_OK, "Switch Heatmap to 3D");
        runner.CheckEqual(CpChartBuildFrame(heatmap, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "3D Heatmap frame");
        verify_frame_arenas(runner, frame_list, "3D Heatmap arenas");
        CpChartDestroy(heatmap);
    }

    // -------------------------------------------------------------------------
    // Family 9: Statistical Histogram (Sturges / Density / Bin Readback)
    // -------------------------------------------------------------------------
    {
        const CpHistogramOptions HIST_OPTS{
            .m_series_name = "Latency (ms)",
            .m_bin_rule = CP_HIST_BIN_STURGES,
            .m_normalization = CP_HIST_NORM_DENSITY,
            .m_fixed_bin_count = 8U,
            .m_max_bin_count = 64U,
            .m_bin_gap_px = 2.0,
            .m_has_custom_color = false,
            .m_custom_color =
                CpColorRgba{.m_red = 0U, .m_green = 0U, .m_blue = 0U, .m_alpha = 255U},
            .m_show_bin_labels = true,
        };
        CpChartHandle hist = nullptr;
        runner.CheckEqual(CpChartHistogramCreate(&cfg_2d, &HIST_OPTS, &hist),
                          CP_STATUS_OK,
                          "Create Histogram");

        const std::vector<double> SAMPLES{
            10.2, 11.5, 12.1, 12.8, 13.0, 14.4, 15.1, 18.7, 21.0, 24.5};
        runner.CheckEqual(CpChartHistogramSetSamples(hist, SAMPLES.data(), SAMPLES.size()),
                          CP_STATUS_OK,
                          "Set Histogram samples");
        runner.CheckEqual(CpChartHistogramAppendSample(hist, 16.3),
                          CP_STATUS_OK,
                          "Append 1 sample");

        std::size_t bin_count = 0U;
        runner.CheckEqual(CpChartHistogramGetBins(hist, nullptr, 0U, &bin_count),
                          CP_STATUS_OK,
                          "Query Histogram bin count");
        runner.Check(bin_count > 0U, "Computed bin count > 0");

        std::vector<CpHistogramBin> bins(bin_count);
        runner.CheckEqual(CpChartHistogramGetBins(hist, bins.data(), bins.size(), &bin_count),
                          CP_STATUS_OK,
                          "Read back computed Histogram bins");

        std::size_t total_binned = 0U;
        for (const CpHistogramBin &BIN : bins) {
            total_binned += BIN.m_count;
            runner.Check(BIN.m_normalized_value >= 0.0, "Bin density >= 0.0");
        }
        runner.CheckEqual(total_binned,
                          std::size_t{11},
                          "All 11 observations accounted for across bins");

        runner.CheckEqual(CpChartBuildFrame(hist, VIEWPORT, frame_list),
                          CP_STATUS_OK,
                          "2D Histogram frame");
        verify_frame_arenas(runner, frame_list, "2D Histogram arenas");
        runner.Check(CpFrameListGetFrameIndex(frame_list) > 0U,
                     "Frame index incremented across frames");

        CpChartDestroy(hist);
    }

    CpFrameListDestroy(frame_list);
}

void test_ffi_security_and_caching_guards(TestRunner &runner) {
    const CpViewport VIEWPORT = CpMakeViewport(800.0, 600.0);
    constexpr std::size_t HALF_MAX_PLUS_ONE = (std::numeric_limits<std::size_t>::max() / 2U) + 1U;
    constexpr std::size_t OVER_CAP = 70'000'000U;

    // 1. Reject oversized FFI reserve / queue / ring capacities before allocation
    CpSpscQueueHandle over_q = nullptr;
    runner.CheckEqual(CpSpscQueueCreate(OVER_CAP, &over_q),
                      CP_STATUS_INVALID_ARGUMENT,
                      "CpSpscQueueCreate rejects excessive capacity");

    CpRingBufferHandle over_rb = nullptr;
    runner.CheckEqual(CpRingBufferCreate(OVER_CAP, CP_OVERFLOW_OVERWRITE_OLDEST, &over_rb),
                      CP_STATUS_INVALID_ARGUMENT,
                      "CpRingBufferCreate rejects excessive capacity");

    CpFrameListHandle frame_list = nullptr;
    runner.CheckEqual(CpFrameListCreate(VIEWPORT, &frame_list),
                      CP_STATUS_OK,
                      "Create FrameList for guard tests");
    runner.CheckEqual(CpFrameListReserve(frame_list, OVER_CAP, 64U, 64U),
                      CP_STATUS_INVALID_ARGUMENT,
                      "CpFrameListReserve rejects excessive command capacity");

    // 2. Reject unbounded C strings (> 16 KiB)
    const std::string HUGE_TITLE(20000U, 'X');
    CpChartConfig bad_cfg = CpDefaultChartConfig();
    bad_cfg.m_title = HUGE_TITLE.c_str();
    CpChartHandle rejected_chart = nullptr;
    runner.CheckEqual(CpChartLineCreate(&bad_cfg, &rejected_chart),
                      CP_STATUS_INVALID_ARGUMENT,
                      "CpChartLineCreate rejects oversized C string title");

    // 3. Reject integer overflow in CpDecimateMinMax and CpChartHeatmapSetMatrix
    const std::vector<CpDataPoint2D> SRC_PTS{
        CpDataPoint2D{.m_x = 0.0, .m_y = 1.0},
        CpDataPoint2D{.m_x = 1.0, .m_y = 2.0},
        CpDataPoint2D{.m_x = 2.0, .m_y = 3.0},
        CpDataPoint2D{.m_x = 3.0, .m_y = 4.0},
    };
    std::vector<CpDataPoint2D> dst_pts(4U, CpDataPoint2D{.m_x = 0.0, .m_y = 0.0});
    std::size_t written = 0U;
    runner.CheckEqual(CpDecimateMinMax(SRC_PTS.data(),
                                       SRC_PTS.size(),
                                       dst_pts.data(),
                                       dst_pts.size(),
                                       HALF_MAX_PLUS_ONE,
                                       &written),
                      CP_STATUS_INVALID_ARGUMENT,
                      "CpDecimateMinMax rejects bucket_count * 2 overflow");

    CpChartHandle heatmap = nullptr;
    runner.CheckEqual(CpChartHeatmapCreate(nullptr, nullptr, &heatmap),
                      CP_STATUS_OK,
                      "Create Heatmap for overflow check");
    const std::vector<double> TINY_MAT{1.0, 2.0};
    runner.CheckEqual(
        CpChartHeatmapSetMatrix(heatmap, HALF_MAX_PLUS_ONE, 2U, TINY_MAT.data(), TINY_MAT.size()),
        CP_STATUS_INVALID_ARGUMENT,
        "CpChartHeatmapSetMatrix rejects rows * cols overflow");
    CpChartDestroy(heatmap);

    // 4. Verify CpFrameListGetCommands caching & CpFrameListReset cache invalidation
    CpChartHandle line_chart = nullptr;
    runner.CheckEqual(CpChartLineCreate(nullptr, &line_chart), CP_STATUS_OK, "Create LineChart");
    const CpLineSeriesSpec LINE_SPEC{
        .m_name = "FastSeries",
        .m_has_custom_color = false,
        .m_custom_color = CpColorRgba{.m_red = 0U, .m_green = 0U, .m_blue = 0U, .m_alpha = 255U},
        .m_mode = CP_LINE_MODE_LINE_ONLY,
        .m_dash_style = CP_DASH_SOLID,
        .m_line_width = 1.5,
        .m_show_markers = false,
        .m_visible = true,
        .m_decimation = CP_DECIMATE_LTTB,
        .m_max_render_points = 256U,
        .m_max_retained_samples = 1024U,
    };
    std::size_t ser_idx = 0U;
    runner.CheckEqual(
        CpChartLineAddSeries(line_chart, &LINE_SPEC, SRC_PTS.data(), SRC_PTS.size(), &ser_idx),
        CP_STATUS_OK,
        "Add series via zero-copy span");
    runner.CheckEqual(CpChartBuildFrame(line_chart, VIEWPORT, frame_list),
                      CP_STATUS_OK,
                      "Build frame for command cache check");

    const CpDrawCommand *cmds_first = nullptr;
    const CpDrawCommand *cmds_second = nullptr;
    std::size_t count_first = 0U;
    std::size_t count_second = 0U;
    runner.CheckEqual(CpFrameListGetCommands(frame_list, &cmds_first, &count_first),
                      CP_STATUS_OK,
                      "First CpFrameListGetCommands");
    runner.CheckEqual(CpFrameListGetCommands(frame_list, &cmds_second, &count_second),
                      CP_STATUS_OK,
                      "Second CpFrameListGetCommands");
    runner.Check(cmds_first != nullptr && cmds_first == cmds_second && count_first == count_second,
                 "Repeated CpFrameListGetCommands reuses cached C command buffer");

    runner.CheckEqual(CpFrameListReset(frame_list, VIEWPORT), CP_STATUS_OK, "Reset FrameList");
    const CpDrawCommand *cmds_after_reset = nullptr;
    std::size_t count_after_reset = 99U;
    runner.CheckEqual(CpFrameListGetCommands(frame_list, &cmds_after_reset, &count_after_reset),
                      CP_STATUS_OK,
                      "CpFrameListGetCommands after reset");
    runner.Check(cmds_after_reset == nullptr && count_after_reset == 0U,
                 "CpFrameListReset invalidates cached C commands");

    CpChartDestroy(line_chart);
    CpFrameListDestroy(frame_list);
}

void test_ffi_svg_pdf_png_export(TestRunner &runner) {
    CpChartConfig cfg = CpDefaultChartConfig();
    cfg.m_title = "FFI Export Test";
    CpChartHandle chart = nullptr;
    runner.CheckEqual(CpChartLineCreate(&cfg, &chart), CP_STATUS_OK, "Create chart for FFI export");

    const std::array<CpDataPoint2D, 3U> PTS{{
        {.m_x = 0.0, .m_y = 1.0},
        {.m_x = 1.0, .m_y = 3.0},
        {.m_x = 2.0, .m_y = 2.0},
    }};
    CpLineSeriesSpec spec{};
    spec.m_name = "Series";
    spec.m_mode = CP_LINE_MODE_LINE_ONLY;
    spec.m_visible = true;
    std::size_t idx = 0U;
    runner.CheckEqual(CpChartLineAddSeries(chart, &spec, PTS.data(), PTS.size(), &idx),
                      CP_STATUS_OK,
                      "Add series for FFI export");

    const CpViewport VIEWPORT = CpMakeViewport(320.0, 200.0);
    CpFrameListHandle frame = nullptr;
    runner.CheckEqual(CpFrameListCreate(VIEWPORT, &frame), CP_STATUS_OK, "Create FFI frame");
    runner.CheckEqual(CpChartBuildFrame(chart, VIEWPORT, frame), CP_STATUS_OK, "Build FFI frame");

    CpExportOptions opts = CpDefaultExportOptions();
    opts.m_title = "FFI Export";
    opts.m_deterministic = true;

    CpExportBufferHandle svg_buf = nullptr;
    runner.CheckEqual(CpExportFrameToSvg(frame, &opts, &svg_buf),
                      CP_STATUS_OK,
                      "CpExportFrameToSvg");
    runner.Check(CpExportBufferGetSize(svg_buf) > 50U && CpExportBufferGetData(svg_buf) != nullptr,
                 "FFI SVG buffer non-empty");
    CpExportBufferDestroy(svg_buf);

    CpExportBufferHandle pdf_buf = nullptr;
    opts.m_pdf_page_size = CP_PDF_PAGE_LETTER;
    runner.CheckEqual(CpExportFrameToPdf(frame, &opts, &pdf_buf),
                      CP_STATUS_OK,
                      "CpExportFrameToPdf");
    runner.Check(CpExportBufferGetSize(pdf_buf) > 100U && CpExportBufferGetData(pdf_buf) != nullptr,
                 "FFI PDF buffer non-empty");
    CpExportBufferDestroy(pdf_buf);

    CpExportBufferHandle png_buf = nullptr;
    runner.CheckEqual(CpExportFrameToPng(frame, &opts, &png_buf),
                      CP_STATUS_OK,
                      "CpExportFrameToPng");
    runner.Check(CpExportBufferGetSize(png_buf) > 64U && CpExportBufferGetData(png_buf) != nullptr,
                 "FFI PNG buffer non-empty");
    CpExportBufferDestroy(png_buf);

    // Multi-page PDF via C ABI
    CpPdfDocumentHandle doc = nullptr;
    runner.CheckEqual(CpPdfDocumentCreate(&opts, &doc), CP_STATUS_OK, "CpPdfDocumentCreate");
    runner.CheckEqual(CpPdfDocumentAddFrame(doc, frame), CP_STATUS_OK, "CpPdfDocumentAddFrame");
    CpExportBufferHandle multi_buf = nullptr;
    runner.CheckEqual(CpPdfDocumentFinalize(doc, &multi_buf),
                      CP_STATUS_OK,
                      "CpPdfDocumentFinalize");
    runner.Check(CpExportBufferGetSize(multi_buf) > 100U, "FFI multi-page PDF non-empty");
    CpExportBufferDestroy(multi_buf);
    CpPdfDocumentDestroy(doc);

    // Null-pointer safety
    runner.CheckEqual(CpExportFrameToSvg(nullptr, &opts, &svg_buf),
                      CP_STATUS_NULL_POINTER,
                      "Null frame guard");
    CpFontFaceHandle bad_font = nullptr;
    runner.CheckEqual(CpFontFaceCreateFromMemory(nullptr, 0U, &bad_font),
                      CP_STATUS_NULL_POINTER,
                      "Null font buffer guard");

    CpFrameListDestroy(frame);
    CpChartDestroy(chart);
}

void test_ffi_wind_rose_and_sunburst(TestRunner &runner) {
    const CpViewport VIEWPORT = CpMakeViewport(640.0, 400.0);
    CpFrameListHandle frame = nullptr;
    runner.CheckEqual(CpFrameListCreate(VIEWPORT, &frame),
                      CP_STATUS_OK,
                      "Create frame for new FFI");

    // 1. Wind Rose FFI
    CpChartConfig cfg = CpDefaultChartConfig();
    cfg.m_title = "FFI Wind Rose";
    CpChartHandle rose = nullptr;
    runner.CheckEqual(CpChartWindRoseCreate(&cfg, 8U, 0.1, &rose), CP_STATUS_OK, "WindRoseCreate");
    CpChartType chart_type = CP_CHART_LINE;
    runner.CheckEqual(CpChartGetType(rose, &chart_type), CP_STATUS_OK, "WindRose GetType");
    runner.CheckEqual(chart_type, CP_CHART_WIND_ROSE, "WindRose type discriminator");

    const std::array<double, 8U> BAND_VALS{3.0, 2.0, 1.5, 2.5, 4.0, 5.0, 3.5, 2.0};
    std::size_t band_idx = 99U;
    runner.CheckEqual(
        CpChartWindRoseAddBand(
            rose, "0-10 kt", BAND_VALS.data(), BAND_VALS.size(), false, {}, &band_idx),
        CP_STATUS_OK,
        "WindRoseAddBand");
    runner.CheckEqual(band_idx, std::size_t{0U}, "WindRose band index 0");
    runner.CheckEqual(CpChartBuildFrame(rose, VIEWPORT, frame),
                      CP_STATUS_OK,
                      "WindRose BuildFrame");
    runner.CheckEqual(CpChartClearData(rose), CP_STATUS_OK, "WindRose ClearData");
    CpChartDestroy(rose);

    // 2. Sunburst FFI
    cfg.m_title = "FFI Sunburst";
    CpChartHandle sun = nullptr;
    runner.CheckEqual(CpChartSunburstCreate(&cfg, 0.2, true, &sun), CP_STATUS_OK, "SunburstCreate");
    runner.CheckEqual(CpChartGetType(sun, &chart_type), CP_STATUS_OK, "Sunburst GetType");
    runner.CheckEqual(chart_type, CP_CHART_SUNBURST, "Sunburst type discriminator");

    std::size_t n0 = 99U;
    runner.CheckEqual(CpChartSunburstAddNode(sun, "root_a", "", "Root A", 0.0, false, {}, &n0),
                      CP_STATUS_OK,
                      "SunburstAddNode root");
    runner.CheckEqual(
        CpChartSunburstAddNode(sun, "child_1", "root_a", "Child 1", 40.0, false, {}, nullptr),
        CP_STATUS_OK,
        "SunburstAddNode child 1");
    runner.CheckEqual(
        CpChartSunburstAddNode(sun, "child_2", "root_a", "Child 2", 60.0, false, {}, nullptr),
        CP_STATUS_OK,
        "SunburstAddNode child 2");
    // Duplicate ID must fail
    runner.CheckEqual(
        CpChartSunburstAddNode(sun, "child_1", "root_a", "Dup", 10.0, false, {}, nullptr),
        CP_STATUS_INVALID_ARGUMENT,
        "Sunburst rejects duplicate node ID");
    runner.CheckEqual(CpChartBuildFrame(sun, VIEWPORT, frame), CP_STATUS_OK, "Sunburst BuildFrame");
    runner.CheckEqual(CpChartClearData(sun), CP_STATUS_OK, "Sunburst ClearData");
    CpChartDestroy(sun);

    CpFrameListDestroy(frame);
}

void test_ffi_cartesian_axis_queries(TestRunner &runner) {
    const CpViewport VIEWPORT = CpMakeViewport(640.0, 400.0);
    CpChartConfig cfg = CpDefaultChartConfig();
    cfg.m_title = "Axis Query Check";
    cfg.m_x_axis_title = "SHOULD_NOT_APPEAR_X";
    cfg.m_y_axis_title = "SHOULD_NOT_APPEAR_Y";
    cfg.m_x_axis_config.m_scale_type = CP_SCALE_LOGARITHMIC;
    cfg.m_y_axis_config.m_scale_type = CP_SCALE_LOGARITHMIC;

    // Null guard checks
    bool has_axes = true;
    runner.CheckEqual(CpChartHasCartesianAxes(nullptr, &has_axes),
                      CP_STATUS_NULL_POINTER,
                      "CpChartHasCartesianAxes rejects null handle");

    // Cartesian Line chart reports true
    CpChartHandle line = nullptr;
    runner.CheckEqual(CpChartLineCreate(&cfg, &line), CP_STATUS_OK, "LineCreate axis query");
    runner.CheckEqual(CpChartHasCartesianAxes(line, nullptr),
                      CP_STATUS_NULL_POINTER,
                      "CpChartHasCartesianAxes rejects null out pointer");
    runner.CheckEqual(CpChartHasCartesianAxes(line, &has_axes),
                      CP_STATUS_OK,
                      "Line HasCartesianAxes");
    runner.Check(has_axes, "Line reports has_cartesian_axes == true");
    CpChartDestroy(line);

    auto verify_non_cartesian = [&runner, VIEWPORT](CpChartHandle handle, const char *label) {
        bool axes_flag = true;
        runner.CheckEqual(CpChartHasCartesianAxes(handle, &axes_flag), CP_STATUS_OK, label);
        runner.Check(!axes_flag, label);

        bool has_bounds = true;
        CpDataBounds bounds{1.0, 2.0, 3.0, 4.0};
        runner.CheckEqual(CpChartGetPrimaryDataBounds(handle, &has_bounds, &bounds),
                          CP_STATUS_OK,
                          label);
        runner.Check(!has_bounds, label);

        CpFrameListHandle frame = nullptr;
        runner.CheckEqual(CpFrameListCreate(VIEWPORT, &frame), CP_STATUS_OK, label);
        runner.CheckEqual(CpChartBuildFrame(handle, VIEWPORT, frame), CP_STATUS_OK, label);
        CpExportOptions exp_opts = CpDefaultExportOptions();
        CpExportBufferHandle svg = nullptr;
        runner.CheckEqual(CpExportFrameToSvg(frame, &exp_opts, &svg), CP_STATUS_OK, label);
        const std::string SVG_STR(reinterpret_cast<const char *>(CpExportBufferGetData(svg)),
                                  CpExportBufferGetSize(svg));
        runner.Check(SVG_STR.find("SHOULD_NOT_APPEAR_X") == std::string::npos, label);
        runner.Check(SVG_STR.find("SHOULD_NOT_APPEAR_Y") == std::string::npos, label);
        CpExportBufferDestroy(svg);
        CpFrameListDestroy(frame);
    };

    // 1. Pie
    CpChartHandle pie = nullptr;
    runner.CheckEqual(CpChartPieCreate(&cfg, nullptr, &pie), CP_STATUS_OK, "FFI Pie axis check");
    const CpPieSliceSpec SLICE{
        .m_label = "A",
        .m_value = 60.0,
        .m_has_custom_color = false,
        .m_custom_color = CpColorRgba{.m_red = 0U, .m_green = 0U, .m_blue = 0U, .m_alpha = 255U},
        .m_exploded = false,
        .m_visible = true,
    };
    runner.CheckEqual(CpChartPieSetSlices(pie, &SLICE, 1U), CP_STATUS_OK, "FFI Pie SetSlices");
    verify_non_cartesian(pie, "FFI Pie omits Cartesian axes & bounds");
    CpChartDestroy(pie);

    // 2. Radar
    CpChartHandle radar = nullptr;
    runner.CheckEqual(CpChartRadarCreate(&cfg, false, 4U, &radar), CP_STATUS_OK, "FFI Radar");
    const char *const AX_LABELS[] = {"A", "B", "C"};
    const double AX_MIN[] = {0.0, 0.0, 0.0};
    const double AX_MAX[] = {100.0, 100.0, 100.0};
    const double RADAR_VALS[] = {80.0, 60.0, 90.0};
    runner.CheckEqual(CpChartRadarSetAxes(radar, AX_LABELS, AX_MIN, AX_MAX, 3U),
                      CP_STATUS_OK,
                      "FFI Radar SetAxes");
    runner.CheckEqual(
        CpChartRadarAddSeries(radar, "S1", RADAR_VALS, 3U, true, false, CpColorRgba{}, nullptr),
        CP_STATUS_OK,
        "FFI Radar AddSeries");
    verify_non_cartesian(radar, "FFI Radar omits Cartesian axes & bounds");
    CpChartDestroy(radar);

    // 3. Polar
    CpChartHandle polar = nullptr;
    runner.CheckEqual(CpChartPolarCreate(&cfg, false, false, &polar), CP_STATUS_OK, "FFI Polar");
    const std::array<CpPolarPoint, 2U> POLAR_PTS{
        CpPolarPoint{.m_angle = 0.0, .m_radius = 5.0},
        CpPolarPoint{.m_angle = 90.0, .m_radius = 8.0},
    };
    runner.CheckEqual(CpChartPolarAddSeries(polar,
                                            "Gain",
                                            POLAR_PTS.data(),
                                            POLAR_PTS.size(),
                                            false,
                                            false,
                                            false,
                                            CpColorRgba{},
                                            nullptr),
                      CP_STATUS_OK,
                      "FFI Polar AddSeries");
    verify_non_cartesian(polar, "FFI Polar omits Cartesian axes & bounds");
    CpChartDestroy(polar);

    // 4. Smith
    CpChartHandle smith = nullptr;
    runner.CheckEqual(CpChartSmithCreate(&cfg, &smith), CP_STATUS_OK, "FFI Smith");
    const std::array<CpSmithPoint, 2U> SMITH_PTS{
        CpSmithPoint{.m_real_part = 0.5, .m_imag_part = -0.5},
        CpSmithPoint{.m_real_part = 1.0, .m_imag_part = 0.2},
    };
    runner.CheckEqual(CpChartSmithAddTrace(smith,
                                           "S11",
                                           0,
                                           SMITH_PTS.data(),
                                           SMITH_PTS.size(),
                                           true,
                                           false,
                                           CpColorRgba{},
                                           nullptr),
                      CP_STATUS_OK,
                      "FFI Smith AddTrace");
    verify_non_cartesian(smith, "FFI Smith omits Cartesian axes & bounds");
    CpChartDestroy(smith);

    // 5. Funnel
    CpChartHandle funnel = nullptr;
    runner.CheckEqual(CpChartFunnelCreate(&cfg, false, &funnel), CP_STATUS_OK, "FFI Funnel");
    runner.CheckEqual(CpChartFunnelAddStage(funnel, "Visit", 100.0, false, CpColorRgba{}),
                      CP_STATUS_OK,
                      "FFI Funnel AddStage");
    runner.CheckEqual(CpChartFunnelAddStage(funnel, "Paid", 25.0, false, CpColorRgba{}),
                      CP_STATUS_OK,
                      "FFI Funnel AddStage 2");
    verify_non_cartesian(funnel, "FFI Funnel omits Cartesian axes & bounds");
    runner.CheckEqual(CpChartFunnelSetStageVisible(funnel, 1U, false),
                      CP_STATUS_OK,
                      "FFI Funnel SetStageVisible");
    runner.CheckEqual(CpChartSetLegendItemVisible(funnel, 1U, true),
                      CP_STATUS_OK,
                      "FFI Funnel SetLegendItemVisible");
    CpChartDestroy(funnel);

    // 6. WindRose
    CpChartHandle rose = nullptr;
    runner.CheckEqual(CpChartWindRoseCreate(&cfg, 8U, 0.1, &rose), CP_STATUS_OK, "FFI Rose");
    const std::array<double, 8U> ROSE_VALS{2.0, 3.0, 4.0, 1.5, 2.5, 5.0, 3.5, 2.0};
    runner.CheckEqual(
        CpChartWindRoseAddBand(
            rose, "Band 1", ROSE_VALS.data(), ROSE_VALS.size(), false, CpColorRgba{}, nullptr),
        CP_STATUS_OK,
        "FFI Rose AddBand 1");
    runner.CheckEqual(
        CpChartWindRoseAddBand(
            rose, "Band 2", ROSE_VALS.data(), ROSE_VALS.size(), false, CpColorRgba{}, nullptr),
        CP_STATUS_OK,
        "FFI Rose AddBand 2");
    verify_non_cartesian(rose, "FFI WindRose omits Cartesian axes & bounds");
    runner.CheckEqual(CpChartWindRoseSetBandVisible(rose, 1U, false),
                      CP_STATUS_OK,
                      "FFI WindRose SetBandVisible");
    runner.CheckEqual(CpChartSetLegendItemVisible(rose, 1U, true),
                      CP_STATUS_OK,
                      "FFI WindRose SetLegendItemVisible");
    CpChartDestroy(rose);

    // 7. Sunburst
    CpChartHandle sun = nullptr;
    runner.CheckEqual(CpChartSunburstCreate(&cfg, 0.2, true, &sun), CP_STATUS_OK, "FFI Sunburst");
    runner.CheckEqual(
        CpChartSunburstAddNode(sun, "root", "", "Root", 50.0, false, CpColorRgba{}, nullptr),
        CP_STATUS_OK,
        "FFI Sunburst AddNode");
    runner.CheckEqual(
        CpChartSunburstAddNode(sun, "root2", "", "Root2", 30.0, false, CpColorRgba{}, nullptr),
        CP_STATUS_OK,
        "FFI Sunburst AddNode 2");
    verify_non_cartesian(sun, "FFI Sunburst omits Cartesian axes & bounds");
    runner.CheckEqual(CpChartSunburstSetNodeVisible(sun, 1U, false),
                      CP_STATUS_OK,
                      "FFI Sunburst SetNodeVisible");
    runner.CheckEqual(CpChartSetLegendItemVisible(sun, 1U, true),
                      CP_STATUS_OK,
                      "FFI Sunburst SetLegendItemVisible");
    CpChartDestroy(sun);
}

void test_ffi_v021_abi_stability_and_new_charts(TestRunner &runner) {
    // 1. Runtime ABI compatibility & capabilities handshake
    const CpAbiVersion VER = CpGetAbiVersion();
    runner.CheckEqual(CpCheckAbiCompatibility(VER.m_major, VER.m_minor, VER.m_struct_abi),
                      CP_STATUS_OK,
                      "CpCheckAbiCompatibility succeeds for matching header");
    runner.CheckEqual(CpCheckAbiCompatibility(VER.m_major, 0U, VER.m_struct_abi),
                      CP_STATUS_OK,
                      "CpCheckAbiCompatibility succeeds for older minor version");
    runner.CheckEqual(CpCheckAbiCompatibility(VER.m_major, VER.m_minor + 1U, VER.m_struct_abi),
                      CP_STATUS_UNSUPPORTED_OPERATION,
                      "CpCheckAbiCompatibility rejects newer required minor version");
    runner.CheckEqual(CpCheckAbiCompatibility(VER.m_major + 1U, 0U, VER.m_struct_abi),
                      CP_STATUS_UNSUPPORTED_OPERATION,
                      "CpCheckAbiCompatibility rejects major version mismatch");
    runner.CheckEqual(CpCheckAbiCompatibility(VER.m_major, VER.m_minor, VER.m_struct_abi + 1U),
                      CP_STATUS_UNSUPPORTED_OPERATION,
                      "CpCheckAbiCompatibility rejects struct ABI mismatch");

    CpAbiCapabilities caps{};
    caps.m_struct_size = static_cast<uint32_t>(sizeof(CpAbiCapabilities));
    runner.CheckEqual(CpGetAbiCapabilities(&caps), CP_STATUS_OK, "CpGetAbiCapabilities succeeds");
    runner.CheckEqual(caps.m_chart_type_count, 31U, "Capabilities report 31 concrete chart types");
    runner.CheckEqual(caps.m_pointer_width_bytes,
                      static_cast<uint32_t>(sizeof(void *)),
                      "Capabilities report exact runtime pointer width");
    runner.Check((caps.m_feature_flags & CP_FEATURE_LEGEND_TOGGLE) != 0U,
                 "Capabilities advertise legend toggle feature");

    CpAbiCapabilities bad_caps{};
    bad_caps.m_struct_size = 12345U;
    runner.CheckEqual(CpGetAbiCapabilities(&bad_caps),
                      CP_STATUS_INVALID_ARGUMENT,
                      "CpGetAbiCapabilities rejects corrupted m_struct_size");
    runner.CheckEqual(CpGetAbiCapabilities(nullptr),
                      CP_STATUS_NULL_POINTER,
                      "CpGetAbiCapabilities rejects NULL");

    const CpViewport VP = CpMakeViewport(960.0, 540.0);
    CpChartConfig cfg = CpDefaultChartConfig();
    cfg.m_title = "v0.2.1 FFI Test";

    // 2. Sankey FFI + data-corruption & security guards
    {
        CpSankeyOptions opts = CpSankeyOptionsDefault();
        CpChartHandle sankey = nullptr;
        runner.CheckEqual(CpChartSankeyCreate(&cfg, &opts, &sankey),
                          CP_STATUS_OK,
                          "CpChartSankeyCreate succeeds");

        CpChartType ctype = CP_CHART_LINE;
        runner.CheckEqual(CpChartGetType(sankey, &ctype), CP_STATUS_OK, "Sankey GetType");
        runner.CheckEqual(ctype, CP_CHART_SANKEY, "Sankey concrete CpChartType");
        bool has_axes = true;
        runner.CheckEqual(CpChartHasCartesianAxes(sankey, &has_axes), CP_STATUS_OK, "Sankey axes");
        runner.Check(!has_axes, "FFI Sankey omits Cartesian axes");

        // Mutable caller buffers overwritten immediately after FFI call to test copy isolation
        std::array<char, 16U> id_a{"src_a"};
        std::array<char, 16U> id_b{"mid_b"};
        std::array<char, 16U> id_c{"dst_c"};
        std::array<char, 16U> lbl_a{"Solar"};
        const std::array<CpSankeyNodeSpec, 3U> NODES{
            CpSankeyNodeSpec{.m_id = id_a.data(),
                             .m_label = lbl_a.data(),
                             .m_layer = 0U,
                             .m_has_layer = 0U,
                             .m_has_custom_color = 0U,
                             .m_visible = 1U,
                             .m_reserved = 0U,
                             .m_custom_color = {}},
            CpSankeyNodeSpec{.m_id = id_b.data(),
                             .m_label = "Grid",
                             .m_layer = 0U,
                             .m_has_layer = 0U,
                             .m_has_custom_color = 0U,
                             .m_visible = 1U,
                             .m_reserved = 0U,
                             .m_custom_color = {}},
            CpSankeyNodeSpec{.m_id = id_c.data(),
                             .m_label = "Homes",
                             .m_layer = 0U,
                             .m_has_layer = 0U,
                             .m_has_custom_color = 0U,
                             .m_visible = 1U,
                             .m_reserved = 0U,
                             .m_custom_color = {}},
        };
        const std::array<CpSankeyLinkSpec, 2U> LINKS{
            CpSankeyLinkSpec{.m_source_id = id_a.data(),
                             .m_target_id = id_b.data(),
                             .m_label = nullptr,
                             .m_value = 40.0,
                             .m_has_custom_color = 0U,
                             .m_visible = 1U,
                             .m_reserved = {0U, 0U},
                             .m_custom_color = {}},
            CpSankeyLinkSpec{.m_source_id = id_b.data(),
                             .m_target_id = id_c.data(),
                             .m_label = nullptr,
                             .m_value = 40.0,
                             .m_has_custom_color = 0U,
                             .m_visible = 1U,
                             .m_reserved = {0U, 0U},
                             .m_custom_color = {}},
        };
        runner.CheckEqual(
            CpChartSankeySetGraph(sankey, NODES.data(), NODES.size(), LINKS.data(), LINKS.size()),
            CP_STATUS_OK,
            "CpChartSankeySetGraph batch succeeds");

        // Clobber caller stack buffers to verify zero dangling references / corruption
        id_a.fill('X');
        id_b.fill('Y');
        id_c.fill('Z');
        lbl_a.fill('!');

        CpFrameListHandle frame = nullptr;
        runner.CheckEqual(CpFrameListCreate(VP, &frame), CP_STATUS_OK, "Sankey FrameListCreate");
        runner.CheckEqual(CpChartBuildFrame(sankey, VP, frame),
                          CP_STATUS_OK,
                          "Sankey BuildFrame survives caller buffer clobber");
        const CpDrawCommand *cmds = nullptr;
        size_t cmd_count = 0U;
        runner.CheckEqual(CpFrameListGetCommands(frame, &cmds, &cmd_count),
                          CP_STATUS_OK,
                          "GetCommands");
        runner.Check((cmds != nullptr) && (cmd_count > 5U), "Sankey emitted draw commands");
        runner.CheckEqual(CpChartSetLegendItemVisible(sankey, 0U, false),
                          CP_STATUS_OK,
                          "Sankey SetLegendItemVisible");
        runner.CheckEqual(CpChartSankeySetNodeVisible(sankey, 0U, true),
                          CP_STATUS_OK,
                          "Sankey SetNodeVisible");
        runner.CheckEqual(CpChartClearData(sankey), CP_STATUS_OK, "Sankey ClearData");
        CpFrameListDestroy(frame);

        // Security & corruption guards
        CpSankeyOptions bad_opts = CpSankeyOptionsDefault();
        bad_opts.m_struct_size = 777U;
        CpChartHandle bad_h = nullptr;
        runner.CheckEqual(CpChartSankeyCreate(&cfg, &bad_opts, &bad_h),
                          CP_STATUS_INVALID_ARGUMENT,
                          "SankeyCreate rejects corrupted m_struct_size");
        bad_opts = CpSankeyOptionsDefault();
        bad_opts.m_color_mode = static_cast<CpSankeyLinkColorMode>(999);
        runner.CheckEqual(CpChartSankeyCreate(&cfg, &bad_opts, &bad_h),
                          CP_STATUS_INVALID_ARGUMENT,
                          "SankeyCreate rejects corrupted enum value");
        CpSankeyLinkSpec nan_link = LINKS[0];
        nan_link.m_source_id = "a";
        nan_link.m_target_id = "b";
        nan_link.m_value = std::numeric_limits<double>::quiet_NaN();
        runner.CheckEqual(CpChartSankeyAddLink(sankey, &nan_link, nullptr),
                          CP_STATUS_NON_FINITE_DATA,
                          "SankeyAddLink rejects NaN value");

        CpChartDestroy(sankey);
    }

    // 3. Treemap FFI + security guards
    {
        CpTreemapOptions opts = CpTreemapOptionsDefault();
        CpChartHandle tm = nullptr;
        runner.CheckEqual(CpChartTreemapCreate(&cfg, &opts, &tm),
                          CP_STATUS_OK,
                          "CpChartTreemapCreate succeeds");

        CpChartType ctype = CP_CHART_LINE;
        runner.CheckEqual(CpChartGetType(tm, &ctype), CP_STATUS_OK, "Treemap GetType");
        runner.CheckEqual(ctype, CP_CHART_TREEMAP, "Treemap concrete CpChartType");
        bool has_axes = true;
        runner.CheckEqual(CpChartHasCartesianAxes(tm, &has_axes), CP_STATUS_OK, "Treemap axes");
        runner.Check(!has_axes, "FFI Treemap omits Cartesian axes");

        const std::array<CpTreemapNodeSpec, 4U> NODES{
            CpTreemapNodeSpec{.m_id = "comp",
                              .m_parent_id = nullptr,
                              .m_label = "Compute",
                              .m_value = 0.0,
                              .m_has_custom_color = 0U,
                              .m_visible = 1U,
                              .m_reserved = {0U, 0U},
                              .m_custom_color = {}},
            CpTreemapNodeSpec{.m_id = "k8s",
                              .m_parent_id = "comp",
                              .m_label = "K8s",
                              .m_value = 55.0,
                              .m_has_custom_color = 0U,
                              .m_visible = 1U,
                              .m_reserved = {0U, 0U},
                              .m_custom_color = {}},
            CpTreemapNodeSpec{.m_id = "gpu",
                              .m_parent_id = "comp",
                              .m_label = "GPU",
                              .m_value = 35.0,
                              .m_has_custom_color = 0U,
                              .m_visible = 1U,
                              .m_reserved = {0U, 0U},
                              .m_custom_color = {}},
            CpTreemapNodeSpec{.m_id = "net",
                              .m_parent_id = nullptr,
                              .m_label = "Network",
                              .m_value = 20.0,
                              .m_has_custom_color = 0U,
                              .m_visible = 1U,
                              .m_reserved = {0U, 0U},
                              .m_custom_color = {}},
        };
        runner.CheckEqual(CpChartTreemapSetNodes(tm, NODES.data(), NODES.size()),
                          CP_STATUS_OK,
                          "CpChartTreemapSetNodes batch succeeds");

        CpFrameListHandle frame = nullptr;
        runner.CheckEqual(CpFrameListCreate(VP, &frame), CP_STATUS_OK, "Treemap FrameListCreate");
        runner.CheckEqual(CpChartBuildFrame(tm, VP, frame), CP_STATUS_OK, "Treemap BuildFrame");
        runner.CheckEqual(CpChartSetLegendItemVisible(tm, 0U, false),
                          CP_STATUS_OK,
                          "Treemap SetLegendItemVisible");
        runner.CheckEqual(CpChartTreemapSetNodeVisible(tm, 0U, true),
                          CP_STATUS_OK,
                          "Treemap SetNodeVisible");
        runner.CheckEqual(CpChartClearData(tm), CP_STATUS_OK, "Treemap ClearData");
        CpFrameListDestroy(frame);

        CpTreemapOptions bad_opts = CpTreemapOptionsDefault();
        bad_opts.m_struct_size = 4U;
        CpChartHandle bad_h = nullptr;
        runner.CheckEqual(CpChartTreemapCreate(&cfg, &bad_opts, &bad_h),
                          CP_STATUS_INVALID_ARGUMENT,
                          "TreemapCreate rejects corrupted m_struct_size");
        CpChartDestroy(tm);
    }

    // 4. Calendar Heatmap FFI + leap-year & security guards
    {
        CpCalendarHeatmapOptions opts = CpCalendarHeatmapOptionsDefault();
        opts.m_week_starts_monday = 1U;
        opts.m_color_ramp = CP_CALENDAR_RAMP_VIRIDIS;
        CpChartHandle cal = nullptr;
        runner.CheckEqual(CpChartCalendarHeatmapCreate(&cfg, &opts, &cal),
                          CP_STATUS_OK,
                          "CpChartCalendarHeatmapCreate succeeds");

        CpChartType ctype = CP_CHART_LINE;
        runner.CheckEqual(CpChartGetType(cal, &ctype), CP_STATUS_OK, "Calendar GetType");
        runner.CheckEqual(ctype, CP_CHART_CALENDAR_HEATMAP, "Calendar concrete CpChartType");
        bool has_axes = true;
        runner.CheckEqual(CpChartHasCartesianAxes(cal, &has_axes), CP_STATUS_OK, "Calendar axes");
        runner.Check(!has_axes, "FFI CalendarHeatmap omits Cartesian axes");

        const std::array<CpCalendarDaySample, 3U> SAMPLES{
            CpCalendarDaySample{.m_year = 2024,
                                .m_month = 2U,
                                .m_day = 28U,
                                .m_reserved = {0U, 0U},
                                .m_value = 3.0},
            CpCalendarDaySample{.m_year = 2024,
                                .m_month = 2U,
                                .m_day = 29U,
                                .m_reserved = {0U, 0U},
                                .m_value = 9.0},
            CpCalendarDaySample{
                .m_year = 2024, .m_month = 3U, .m_day = 1U, .m_reserved = {0U, 0U}, .m_value = 6.0},
        };
        runner.CheckEqual(CpChartCalendarHeatmapSetSamples(cal, SAMPLES.data(), SAMPLES.size()),
                          CP_STATUS_OK,
                          "CpChartCalendarHeatmapSetSamples accepts leap year batch");

        CpFrameListHandle frame = nullptr;
        runner.CheckEqual(CpFrameListCreate(VP, &frame), CP_STATUS_OK, "Calendar FrameListCreate");
        runner.CheckEqual(CpChartBuildFrame(cal, VP, frame), CP_STATUS_OK, "Calendar BuildFrame");
        CpFrameListDestroy(frame);

        // Invalid non-leap date & NaN guards
        const CpCalendarDaySample BAD_DATE{
            .m_year = 2025, .m_month = 2U, .m_day = 29U, .m_reserved = {0U, 0U}, .m_value = 2.0};
        runner.CheckEqual(CpChartCalendarHeatmapAddSample(cal, &BAD_DATE),
                          CP_STATUS_INVALID_ARGUMENT,
                          "CalendarHeatmap rejects non-leap 2025-02-29");
        const CpCalendarDaySample NAN_DAY{.m_year = 2025,
                                          .m_month = 3U,
                                          .m_day = 1U,
                                          .m_reserved = {0U, 0U},
                                          .m_value = std::numeric_limits<double>::quiet_NaN()};
        runner.CheckEqual(CpChartCalendarHeatmapAddSample(cal, &NAN_DAY),
                          CP_STATUS_NON_FINITE_DATA,
                          "CalendarHeatmap rejects NaN sample");
        runner.CheckEqual(CpChartClearData(cal), CP_STATUS_OK, "Calendar ClearData");
        CpChartDestroy(cal);
    }
}

}  // namespace

int main() {
    TestRunner runner;
    test_abi_version_and_diagnostics(runner);
    test_telemetry_ffi_handles(runner);
    test_decimation_and_stats_ffi(runner);
    test_all_chart_families_2d_and_3d(runner);
    test_ffi_security_and_caching_guards(runner);
    test_ffi_svg_pdf_png_export(runner);
    test_ffi_wind_rose_and_sunburst(runner);
    test_ffi_cartesian_axis_queries(runner);
    test_ffi_v021_abi_stability_and_new_charts(runner);
    return runner.Report("chartplus_ffi_tests");
}
