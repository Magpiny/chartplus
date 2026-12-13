// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ffi/cp_charts_ext.cpp
// Purpose:     Flat C11 ABI implementation for 17 extended charts & ChartComposite
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-07
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ffi/cp_charts_ext.h"

#include "ffi/ffi_bridge.hpp"

#include "chartplus/kernel/chart_box_whisker.hpp"
#include "chartplus/kernel/chart_bubble.hpp"
#include "chartplus/kernel/chart_calendar_heatmap.hpp"
#include "chartplus/kernel/chart_composite.hpp"
#include "chartplus/kernel/chart_contour.hpp"
#include "chartplus/kernel/chart_error_bar.hpp"
#include "chartplus/kernel/chart_funnel.hpp"
#include "chartplus/kernel/chart_gantt.hpp"
#include "chartplus/kernel/chart_heikin_ashi.hpp"
#include "chartplus/kernel/chart_horizon.hpp"
#include "chartplus/kernel/chart_kagi.hpp"
#include "chartplus/kernel/chart_polar.hpp"
#include "chartplus/kernel/chart_radar.hpp"
#include "chartplus/kernel/chart_renko.hpp"
#include "chartplus/kernel/chart_sankey.hpp"
#include "chartplus/kernel/chart_smith.hpp"
#include "chartplus/kernel/chart_sunburst.hpp"
#include "chartplus/kernel/chart_treemap.hpp"
#include "chartplus/kernel/chart_violin.hpp"
#include "chartplus/kernel/chart_volume_profile.hpp"
#include "chartplus/kernel/chart_waterfall.hpp"
#include "chartplus/kernel/chart_wind_rose.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace chartplus::ffi_internal {

namespace {

template<typename ChartT>
[[nodiscard]] auto require_chart(CpChartHandle chart, CpChartType expected_type)
    -> std::expected<ChartT *, CpStatus> {
    if (chart == nullptr || chart->m_chart == nullptr) {
        return std::unexpected(record_error(CP_STATUS_NULL_POINTER, "chart must not be NULL."));
    }
    if (chart->m_type != expected_type) {
        return std::unexpected(record_error(CP_STATUS_INVALID_ARGUMENT, "Mismatched CpChartType."));
    }
    return static_cast<ChartT *>(chart->m_chart.get());
}

[[nodiscard]] auto resolve_config(const CpChartConfig *config)
    -> std::expected<kernel::ChartConfig, CpStatus> {
    if (config == nullptr) {
        return kernel::ChartConfig{};
    }
    return to_cpp_chart_config(*config);
}

template<typename ChartT>
[[nodiscard]] CpStatus wrap_new_chart(CpChartType chart_type,
                                      std::shared_ptr<ChartT> instance,
                                      CpChartHandle *out_chart) {
    if (out_chart == nullptr) {
        return record_error(CP_STATUS_NULL_POINTER, "out_chart must not be NULL.");
    }
    *out_chart = nullptr;
    auto handle = std::make_unique<CpChartHandle_T>();
    handle->m_type = chart_type;
    handle->m_chart = std::move(instance);
    *out_chart = handle.release();
    return CP_STATUS_OK;
}

[[nodiscard]] auto optional_color(bool has_color, CpColorRgba color) noexcept
    -> std::optional<render::ColorRgba> {
    if (!has_color) {
        return std::nullopt;
    }
    return to_cpp_color(color);
}

[[nodiscard]] auto validate_buffer_args(const void *ptr, std::size_t count) noexcept -> CpStatus {
    if (count > MAX_FFI_ELEMENT_CAPACITY) {
        return record_error(CP_STATUS_OUT_OF_RANGE, "Element count exceeds FFI safety limit.");
    }
    if (count > 0U && ptr == nullptr) {
        return record_error(CP_STATUS_NULL_POINTER,
                            "Input buffer must not be NULL when count > 0.");
    }
    return CP_STATUS_OK;
}

}  // namespace

CpStatus clear_extended_chart(CpChartHandle chart) {
    switch (chart->m_type) {
        case CP_CHART_HEIKIN_ASHI:
            static_cast<kernel::ChartHeikinAshi *>(chart->m_chart.get())->ClearSamples();
            return CP_STATUS_OK;
        case CP_CHART_RENKO:
            static_cast<kernel::ChartRenko *>(chart->m_chart.get())->ClearData();
            return CP_STATUS_OK;
        case CP_CHART_KAGI:
            static_cast<kernel::ChartKagi *>(chart->m_chart.get())->ClearData();
            return CP_STATUS_OK;
        case CP_CHART_VOLUME_PROFILE:
            static_cast<kernel::ChartVolumeProfile *>(chart->m_chart.get())->ClearData();
            return CP_STATUS_OK;
        case CP_CHART_BOX_WHISKER:
            static_cast<kernel::ChartBoxWhisker *>(chart->m_chart.get())->ClearGroups();
            return CP_STATUS_OK;
        case CP_CHART_VIOLIN:
            static_cast<kernel::ChartViolin *>(chart->m_chart.get())->ClearGroups();
            return CP_STATUS_OK;
        case CP_CHART_BUBBLE:
            static_cast<kernel::ChartBubble *>(chart->m_chart.get())->ClearSeries();
            return CP_STATUS_OK;
        case CP_CHART_CONTOUR:
            static_cast<kernel::ChartContour *>(chart->m_chart.get())->ClearGrid();
            return CP_STATUS_OK;
        case CP_CHART_RADAR:
            static_cast<kernel::ChartRadar *>(chart->m_chart.get())->ClearSeries();
            return CP_STATUS_OK;
        case CP_CHART_GANTT:
            static_cast<kernel::ChartGantt *>(chart->m_chart.get())->ClearTasks();
            return CP_STATUS_OK;
        case CP_CHART_ERROR_BAR:
            static_cast<kernel::ChartErrorBar *>(chart->m_chart.get())->ClearSeries();
            return CP_STATUS_OK;
        case CP_CHART_HORIZON:
            static_cast<kernel::ChartHorizon *>(chart->m_chart.get())->ClearSeries();
            return CP_STATUS_OK;
        case CP_CHART_WATERFALL:
            static_cast<kernel::ChartWaterfall *>(chart->m_chart.get())->ClearSteps();
            return CP_STATUS_OK;
        case CP_CHART_POLAR:
            static_cast<kernel::ChartPolar *>(chart->m_chart.get())->ClearSeries();
            return CP_STATUS_OK;
        case CP_CHART_SMITH:
            static_cast<kernel::ChartSmith *>(chart->m_chart.get())->ClearTraces();
            return CP_STATUS_OK;
        case CP_CHART_FUNNEL:
            static_cast<kernel::ChartFunnel *>(chart->m_chart.get())->ClearStages();
            return CP_STATUS_OK;
        case CP_CHART_COMPOSITE:
            static_cast<kernel::ChartComposite *>(chart->m_chart.get())->ClearLayers();
            return CP_STATUS_OK;
        case CP_CHART_WIND_ROSE:
            static_cast<kernel::ChartWindRose *>(chart->m_chart.get())->ClearBands();
            return CP_STATUS_OK;
        case CP_CHART_SUNBURST:
            static_cast<kernel::ChartSunburst *>(chart->m_chart.get())->ClearNodes();
            return CP_STATUS_OK;
        case CP_CHART_SANKEY:
            static_cast<kernel::ChartSankey *>(chart->m_chart.get())->Clear();
            return CP_STATUS_OK;
        case CP_CHART_TREEMAP:
            static_cast<kernel::ChartTreemap *>(chart->m_chart.get())->ClearNodes();
            return CP_STATUS_OK;
        case CP_CHART_CALENDAR_HEATMAP:
            static_cast<kernel::ChartCalendarHeatmap *>(chart->m_chart.get())->ClearSamples();
            return CP_STATUS_OK;
        default:
            return record_error(CP_STATUS_INTERNAL_ERROR, "Unknown extended CpChartType.");
    }
}

}  // namespace chartplus::ffi_internal

extern "C" {

using namespace chartplus;
using namespace chartplus::ffi_internal;

// =============================================================================
// 1. Financial Extended Charts
// =============================================================================

CpStatus CpChartHeikinAshiCreate(const CpChartConfig *config, CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        return wrap_new_chart(CP_CHART_HEIKIN_ASHI,
                              std::make_shared<kernel::ChartHeikinAshi>(*CFG),
                              out_chart);
    });
}

CpStatus CpChartHeikinAshiSetSamples(CpChartHandle chart,
                                     const CpOhlcSample *samples,
                                     size_t count) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartHeikinAshi>(chart, CP_CHART_HEIKIN_ASHI);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(samples, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        std::vector<kernel::OhlcSample> cpp_samples;
        cpp_samples.reserve(count);
        for (const CpOhlcSample &item : std::span<const CpOhlcSample>{samples, count}) {
            auto label_res = copy_bounded_c_string(item.m_label);
            if (!label_res) {
                return label_res.error();
            }
            cpp_samples.push_back(kernel::OhlcSample{
                .m_open = item.m_open,
                .m_high = item.m_high,
                .m_low = item.m_low,
                .m_close = item.m_close,
                .m_label = std::move(*label_res),
            });
        }
        const auto RES = (*TARGET)->SetSamples(std::span<const kernel::OhlcSample>{cpp_samples});
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartHeikinAshiAppendSample(CpChartHandle chart, CpOhlcSample sample) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartHeikinAshi>(chart, CP_CHART_HEIKIN_ASHI);
        if (!TARGET) {
            return TARGET.error();
        }
        auto label_res = copy_bounded_c_string(sample.m_label);
        if (!label_res) {
            return label_res.error();
        }
        const auto RES = (*TARGET)->AppendSample(kernel::OhlcSample{
            .m_open = sample.m_open,
            .m_high = sample.m_high,
            .m_low = sample.m_low,
            .m_close = sample.m_close,
            .m_label = std::move(*label_res),
        });
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartRenkoCreate(const CpChartConfig *config,
                            double brick_size,
                            CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::RenkoOptions opts{};
        if (std::isfinite(brick_size) && brick_size > 0.0) {
            opts.m_brick_size = brick_size;
        }
        return wrap_new_chart(CP_CHART_RENKO,
                              std::make_shared<kernel::ChartRenko>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartRenkoSetPrices(CpChartHandle chart, const double *close_prices, size_t count) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartRenko>(chart, CP_CHART_RENKO);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(close_prices, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        const auto RES = (*TARGET)->SetPrices(std::span<const double>{close_prices, count});
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartKagiCreate(const CpChartConfig *config,
                           bool use_percentage,
                           double reversal_value,
                           CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::KagiOptions opts{};
        opts.m_reversal_mode = use_percentage ? kernel::KagiReversalMode::PERCENTAGE
                                              : kernel::KagiReversalMode::FIXED_AMOUNT;
        if (std::isfinite(reversal_value) && reversal_value > 0.0) {
            opts.m_reversal_value = reversal_value;
        }
        return wrap_new_chart(CP_CHART_KAGI,
                              std::make_shared<kernel::ChartKagi>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartKagiSetPrices(CpChartHandle chart, const double *prices, size_t count) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartKagi>(chart, CP_CHART_KAGI);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(prices, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        const auto RES = (*TARGET)->SetPrices(std::span<const double>{prices, count});
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartVolumeProfileCreate(const CpChartConfig *config,
                                    size_t row_count,
                                    double value_area_ratio,
                                    CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::VolumeProfileOptions opts{};
        if (row_count > 0U) {
            opts.m_row_count = row_count;
        }
        if (std::isfinite(value_area_ratio) && value_area_ratio > 0.0 && value_area_ratio <= 1.0) {
            opts.m_value_area_ratio = value_area_ratio;
        }
        return wrap_new_chart(CP_CHART_VOLUME_PROFILE,
                              std::make_shared<kernel::ChartVolumeProfile>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartVolumeProfileSetBars(CpChartHandle chart,
                                     const CpOhlcVolumeSample *bars,
                                     size_t count) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET =
            require_chart<kernel::ChartVolumeProfile>(chart, CP_CHART_VOLUME_PROFILE);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(bars, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        std::vector<kernel::OhlcVolumeSample> cpp_bars;
        cpp_bars.reserve(count);
        for (const CpOhlcVolumeSample &item : std::span<const CpOhlcVolumeSample>{bars, count}) {
            cpp_bars.push_back(kernel::OhlcVolumeSample{
                .m_open = item.m_open,
                .m_high = item.m_high,
                .m_low = item.m_low,
                .m_close = item.m_close,
                .m_volume = item.m_volume,
            });
        }
        const auto RES = (*TARGET)->SetBars(std::span<const kernel::OhlcVolumeSample>{cpp_bars});
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

// =============================================================================
// 2. Statistical & Scientific Charts
// =============================================================================

CpStatus CpChartBoxWhiskerCreate(const CpChartConfig *config,
                                 bool notched,
                                 bool show_outliers,
                                 CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::BoxWhiskerOptions opts{};
        opts.m_notched = notched;
        opts.m_show_outliers = show_outliers;
        return wrap_new_chart(CP_CHART_BOX_WHISKER,
                              std::make_shared<kernel::ChartBoxWhisker>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartBoxWhiskerAddGroup(CpChartHandle chart,
                                   const char *label,
                                   const double *samples,
                                   size_t count,
                                   bool has_custom_color,
                                   CpColorRgba custom_color) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartBoxWhisker>(chart, CP_CHART_BOX_WHISKER);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(samples, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        auto label_res = copy_bounded_c_string(label);
        if (!label_res) {
            return label_res.error();
        }
        const auto RES =
            (*TARGET)->AddGroupFromSamples(*label_res,
                                           std::span<const double>{samples, count},
                                           optional_color(has_custom_color, custom_color));
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartViolinCreate(const CpChartConfig *config,
                             bool show_inner_box,
                             CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::ViolinOptions opts{};
        opts.m_show_inner_box = show_inner_box;
        return wrap_new_chart(CP_CHART_VIOLIN,
                              std::make_shared<kernel::ChartViolin>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartViolinAddGroup(CpChartHandle chart,
                               const char *label,
                               const double *samples,
                               size_t count,
                               bool has_custom_color,
                               CpColorRgba custom_color) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartViolin>(chart, CP_CHART_VIOLIN);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(samples, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        auto label_res = copy_bounded_c_string(label);
        if (!label_res) {
            return label_res.error();
        }
        const auto RES =
            (*TARGET)->AddGroupFromSamples(*label_res,
                                           std::span<const double>{samples, count},
                                           optional_color(has_custom_color, custom_color));
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartBubbleCreate(const CpChartConfig *config,
                             double min_radius_px,
                             double max_radius_px,
                             CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::BubbleOptions opts{};
        if (std::isfinite(min_radius_px) && min_radius_px > 0.0) {
            opts.m_min_radius_px = min_radius_px;
        }
        if (std::isfinite(max_radius_px) && max_radius_px > opts.m_min_radius_px) {
            opts.m_max_radius_px = max_radius_px;
        }
        return wrap_new_chart(CP_CHART_BUBBLE,
                              std::make_shared<kernel::ChartBubble>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartBubbleAddSeries(CpChartHandle chart,
                                const char *name,
                                const CpBubblePoint *points,
                                size_t count,
                                bool has_custom_color,
                                CpColorRgba custom_color,
                                size_t *out_series_idx) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartBubble>(chart, CP_CHART_BUBBLE);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(points, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        auto name_res = copy_bounded_c_string(name);
        if (!name_res) {
            return name_res.error();
        }
        std::vector<kernel::BubblePoint> cpp_pts;
        cpp_pts.reserve(count);
        for (const CpBubblePoint &item : std::span<const CpBubblePoint>{points, count}) {
            cpp_pts.push_back(kernel::BubblePoint{
                .m_x = item.m_x,
                .m_y = item.m_y,
                .m_size = item.m_size,
                .m_color_value = std::nullopt,
                .m_label = {},
            });
        }
        kernel::BubbleSeriesSpec spec{};
        spec.m_name = std::move(*name_res);
        spec.m_custom_color = optional_color(has_custom_color, custom_color);
        const auto RES =
            (*TARGET)->AddSeries(std::move(spec), std::span<const kernel::BubblePoint>{cpp_pts});
        if (!RES) {
            return map_chart_error(RES.error());
        }
        if (out_series_idx != nullptr) {
            *out_series_idx = *RES;
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartContourCreate(const CpChartConfig *config,
                              size_t level_count,
                              int32_t render_mode,
                              CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::ContourOptions opts{};
        if (level_count > 0U) {
            opts.m_level_count = level_count;
        }
        if (render_mode == 1) {
            opts.m_render_mode = kernel::ContourRenderMode::FILLED_ONLY;
        } else if (render_mode == 2) {
            opts.m_render_mode = kernel::ContourRenderMode::LINES_ONLY;
        } else {
            opts.m_render_mode = kernel::ContourRenderMode::FILLED_AND_LINES;
        }
        return wrap_new_chart(CP_CHART_CONTOUR,
                              std::make_shared<kernel::ChartContour>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartContourSetUniformGrid(CpChartHandle chart,
                                      size_t rows,
                                      size_t cols,
                                      double x_min,
                                      double x_max,
                                      double y_min,
                                      double y_max,
                                      const double *row_major_values,
                                      size_t value_count) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartContour>(chart, CP_CHART_CONTOUR);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(row_major_values, value_count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        const auto RES =
            (*TARGET)->SetUniformGrid(rows,
                                      cols,
                                      x_min,
                                      x_max,
                                      y_min,
                                      y_max,
                                      std::span<const double>{row_major_values, value_count});
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartErrorBarCreate(const CpChartConfig *config, CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        return wrap_new_chart(CP_CHART_ERROR_BAR,
                              std::make_shared<kernel::ChartErrorBar>(*CFG),
                              out_chart);
    });
}

CpStatus CpChartErrorBarAddSeries(CpChartHandle chart,
                                  const char *name,
                                  const CpErrorBarPoint *points,
                                  size_t count,
                                  bool connect_line,
                                  bool show_confidence_band,
                                  bool has_custom_color,
                                  CpColorRgba custom_color,
                                  size_t *out_series_idx) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartErrorBar>(chart, CP_CHART_ERROR_BAR);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(points, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        auto name_res = copy_bounded_c_string(name);
        if (!name_res) {
            return name_res.error();
        }
        std::vector<kernel::ErrorBarPoint> cpp_pts;
        cpp_pts.reserve(count);
        for (const CpErrorBarPoint &item : std::span<const CpErrorBarPoint>{points, count}) {
            cpp_pts.push_back(kernel::ErrorBarPoint{
                .m_x = item.m_x,
                .m_y = item.m_y,
                .m_y_err_low = item.m_y_err_low,
                .m_y_err_high = item.m_y_err_high,
                .m_x_err_low = item.m_x_err_low,
                .m_x_err_high = item.m_x_err_high,
            });
        }
        kernel::ErrorBarSeriesSpec spec{};
        spec.m_name = std::move(*name_res);
        spec.m_connect_line = connect_line;
        spec.m_show_confidence_band = show_confidence_band;
        spec.m_custom_color = optional_color(has_custom_color, custom_color);
        const auto RES =
            (*TARGET)->AddSeries(std::move(spec), std::span<const kernel::ErrorBarPoint>{cpp_pts});
        if (!RES) {
            return map_chart_error(RES.error());
        }
        if (out_series_idx != nullptr) {
            *out_series_idx = *RES;
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartHorizonCreate(const CpChartConfig *config,
                              size_t band_count,
                              double baseline,
                              CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::HorizonOptions opts{};
        if (band_count > 0U) {
            opts.m_band_count = band_count;
        }
        if (std::isfinite(baseline)) {
            opts.m_baseline = baseline;
        }
        return wrap_new_chart(CP_CHART_HORIZON,
                              std::make_shared<kernel::ChartHorizon>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartHorizonAddSeries(CpChartHandle chart,
                                 const char *name,
                                 const CpDataPoint2D *points,
                                 size_t count,
                                 size_t *out_lane_idx) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartHorizon>(chart, CP_CHART_HORIZON);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(points, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        auto name_res = copy_bounded_c_string(name);
        if (!name_res) {
            return name_res.error();
        }
        std::vector<ds::DataPoint2D> cpp_pts;
        cpp_pts.reserve(count);
        for (const CpDataPoint2D &item : std::span<const CpDataPoint2D>{points, count}) {
            cpp_pts.push_back(ds::DataPoint2D{.m_x = item.m_x, .m_y = item.m_y});
        }
        const auto RES = (*TARGET)->AddSeries(*name_res, std::span<const ds::DataPoint2D>{cpp_pts});
        if (!RES) {
            return map_chart_error(RES.error());
        }
        if (out_lane_idx != nullptr) {
            *out_lane_idx = *RES;
        }
        return CP_STATUS_OK;
    });
}

// =============================================================================
// 3. Engineering, Radial, Planning & Financial Bridge Charts
// =============================================================================

CpStatus CpChartRadarCreate(const CpChartConfig *config,
                            bool circle_grid,
                            size_t ring_count,
                            CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::RadarOptions opts{};
        opts.m_grid_shape =
            circle_grid ? kernel::RadarGridShape::CIRCLE : kernel::RadarGridShape::POLYGON;
        if (ring_count > 0U) {
            opts.m_ring_count = ring_count;
        }
        return wrap_new_chart(CP_CHART_RADAR,
                              std::make_shared<kernel::ChartRadar>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartRadarSetAxes(CpChartHandle chart,
                             const char *const *labels,
                             const double *min_values,
                             const double *max_values,
                             size_t count) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartRadar>(chart, CP_CHART_RADAR);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(labels, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        if (count > 0U && (min_values == nullptr || max_values == nullptr)) {
            return record_error(CP_STATUS_NULL_POINTER,
                                "min_values and max_values must not be NULL when count > 0.");
        }
        const std::span<const char *const> LABEL_SPAN{labels, count};
        const std::span<const double> MIN_SPAN{min_values, count};
        const std::span<const double> MAX_SPAN{max_values, count};
        std::vector<kernel::RadarAxisSpec> axes;
        axes.reserve(count);
        for (std::size_t idx = 0U; idx < count; ++idx) {
            auto label_res = copy_bounded_c_string(LABEL_SPAN[idx]);
            if (!label_res) {
                return label_res.error();
            }
            axes.push_back(kernel::RadarAxisSpec{
                .m_label = std::move(*label_res),
                .m_min_value = MIN_SPAN[idx],
                .m_max_value = MAX_SPAN[idx],
            });
        }
        const auto RES = (*TARGET)->SetAxes(std::span<const kernel::RadarAxisSpec>{axes});
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartRadarAddSeries(CpChartHandle chart,
                               const char *name,
                               const double *values,
                               size_t count,
                               bool fill_area,
                               bool has_custom_color,
                               CpColorRgba custom_color,
                               size_t *out_series_idx) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartRadar>(chart, CP_CHART_RADAR);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(values, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        auto name_res = copy_bounded_c_string(name);
        if (!name_res) {
            return name_res.error();
        }
        kernel::RadarSeriesSpec spec{};
        spec.m_name = std::move(*name_res);
        spec.m_values.assign(values, values + count);
        spec.m_fill_area = fill_area;
        spec.m_custom_color = optional_color(has_custom_color, custom_color);
        const auto RES = (*TARGET)->AddSeries(std::move(spec));
        if (!RES) {
            return map_chart_error(RES.error());
        }
        if (out_series_idx != nullptr) {
            *out_series_idx = *RES;
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartRadarSetSeriesVisible(CpChartHandle chart, size_t series_idx, bool visible) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartRadar>(chart, CP_CHART_RADAR);
        if (!TARGET) {
            return TARGET.error();
        }
        const auto RES = (*TARGET)->SetSeriesVisible(series_idx, visible);
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartGanttCreate(const CpChartConfig *config,
                            bool show_progress_fill,
                            CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::GanttOptions opts{};
        opts.m_show_progress_fill = show_progress_fill;
        return wrap_new_chart(CP_CHART_GANTT,
                              std::make_shared<kernel::ChartGantt>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartGanttAddTask(CpChartHandle chart,
                             const char *label,
                             const char *group,
                             double start_val,
                             double end_val,
                             double progress,
                             bool is_milestone,
                             bool has_custom_color,
                             CpColorRgba custom_color,
                             size_t *out_task_idx) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartGantt>(chart, CP_CHART_GANTT);
        if (!TARGET) {
            return TARGET.error();
        }
        auto label_res = copy_bounded_c_string(label);
        if (!label_res) {
            return label_res.error();
        }
        auto group_res = copy_bounded_c_string(group);
        if (!group_res) {
            return group_res.error();
        }
        kernel::GanttTaskSpec task{};
        task.m_label = std::move(*label_res);
        task.m_group = std::move(*group_res);
        task.m_start = start_val;
        task.m_end = end_val;
        task.m_progress = progress;
        task.m_is_milestone = is_milestone;
        task.m_custom_color = optional_color(has_custom_color, custom_color);
        const auto RES = (*TARGET)->AddTask(std::move(task));
        if (!RES) {
            return map_chart_error(RES.error());
        }
        if (out_task_idx != nullptr) {
            *out_task_idx = *RES;
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartWaterfallCreate(const CpChartConfig *config,
                                bool show_connectors,
                                CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::WaterfallOptions opts{};
        opts.m_show_connectors = show_connectors;
        return wrap_new_chart(CP_CHART_WATERFALL,
                              std::make_shared<kernel::ChartWaterfall>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartWaterfallAddStep(CpChartHandle chart,
                                 const char *label,
                                 double value,
                                 CpWaterfallStepKind kind,
                                 bool has_custom_color,
                                 CpColorRgba custom_color) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartWaterfall>(chart, CP_CHART_WATERFALL);
        if (!TARGET) {
            return TARGET.error();
        }
        auto label_res = copy_bounded_c_string(label);
        if (!label_res) {
            return label_res.error();
        }
        kernel::WaterfallStep step{};
        step.m_label = std::move(*label_res);
        step.m_value = value;
        if (kind == CP_WATERFALL_SUBTOTAL) {
            step.m_kind = kernel::WaterfallStepKind::SUBTOTAL;
        } else if (kind == CP_WATERFALL_TOTAL) {
            step.m_kind = kernel::WaterfallStepKind::TOTAL;
        } else {
            step.m_kind = kernel::WaterfallStepKind::DELTA;
        }
        step.m_custom_color = optional_color(has_custom_color, custom_color);
        const auto RES = (*TARGET)->AddStep(std::move(step));
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartPolarCreate(const CpChartConfig *config,
                            bool use_radians,
                            bool clockwise,
                            CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::PolarOptions opts{};
        opts.m_angle_unit =
            use_radians ? kernel::PolarAngleUnit::RADIANS : kernel::PolarAngleUnit::DEGREES;
        opts.m_direction = clockwise ? kernel::PolarDirection::CLOCKWISE
                                     : kernel::PolarDirection::COUNTER_CLOCKWISE;
        return wrap_new_chart(CP_CHART_POLAR,
                              std::make_shared<kernel::ChartPolar>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartPolarAddSeries(CpChartHandle chart,
                               const char *name,
                               const CpPolarPoint *points,
                               size_t count,
                               bool close_loop,
                               bool fill_area,
                               bool has_custom_color,
                               CpColorRgba custom_color,
                               size_t *out_series_idx) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartPolar>(chart, CP_CHART_POLAR);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(points, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        auto name_res = copy_bounded_c_string(name);
        if (!name_res) {
            return name_res.error();
        }
        std::vector<kernel::PolarPoint> cpp_pts;
        cpp_pts.reserve(count);
        for (const CpPolarPoint &item : std::span<const CpPolarPoint>{points, count}) {
            cpp_pts.push_back(kernel::PolarPoint{
                .m_angle = item.m_angle,
                .m_radius = item.m_radius,
            });
        }
        kernel::PolarSeriesSpec spec{};
        spec.m_name = std::move(*name_res);
        spec.m_close_loop = close_loop;
        spec.m_fill_area = fill_area;
        spec.m_custom_color = optional_color(has_custom_color, custom_color);
        const auto RES =
            (*TARGET)->AddSeries(std::move(spec), std::span<const kernel::PolarPoint>{cpp_pts});
        if (!RES) {
            return map_chart_error(RES.error());
        }
        if (out_series_idx != nullptr) {
            *out_series_idx = *RES;
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartPolarSetSeriesVisible(CpChartHandle chart, size_t series_idx, bool visible) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartPolar>(chart, CP_CHART_POLAR);
        if (!TARGET) {
            return TARGET.error();
        }
        const auto RES = (*TARGET)->SetSeriesVisible(series_idx, visible);
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartSmithCreate(const CpChartConfig *config, CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        return wrap_new_chart(CP_CHART_SMITH,
                              std::make_shared<kernel::ChartSmith>(*CFG),
                              out_chart);
    });
}

CpStatus CpChartSmithAddTrace(CpChartHandle chart,
                              const char *name,
                              int32_t input_mode,
                              const CpSmithPoint *points,
                              size_t count,
                              bool show_markers,
                              bool has_custom_color,
                              CpColorRgba custom_color,
                              size_t *out_trace_idx) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartSmith>(chart, CP_CHART_SMITH);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(points, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        auto name_res = copy_bounded_c_string(name);
        if (!name_res) {
            return name_res.error();
        }
        std::vector<kernel::SmithPoint> cpp_pts;
        cpp_pts.reserve(count);
        for (const CpSmithPoint &item : std::span<const CpSmithPoint>{points, count}) {
            cpp_pts.push_back(kernel::SmithPoint{
                .m_real_part = item.m_real_part,
                .m_imag_part = item.m_imag_part,
                .m_freq_label = {},
            });
        }
        kernel::SmithTraceSpec spec{};
        spec.m_name = std::move(*name_res);
        if (input_mode == 1) {
            spec.m_input_mode = kernel::SmithInputMode::NORMALIZED_ADMITTANCE;
        } else if (input_mode == 2) {
            spec.m_input_mode = kernel::SmithInputMode::REFLECTION_GAMMA;
        } else {
            spec.m_input_mode = kernel::SmithInputMode::NORMALIZED_IMPEDANCE;
        }
        spec.m_show_markers = show_markers;
        spec.m_custom_color = optional_color(has_custom_color, custom_color);
        const auto RES =
            (*TARGET)->AddTrace(std::move(spec), std::span<const kernel::SmithPoint>{cpp_pts});
        if (!RES) {
            return map_chart_error(RES.error());
        }
        if (out_trace_idx != nullptr) {
            *out_trace_idx = *RES;
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartSmithSetTraceVisible(CpChartHandle chart, size_t trace_idx, bool visible) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartSmith>(chart, CP_CHART_SMITH);
        if (!TARGET) {
            return TARGET.error();
        }
        const auto RES = (*TARGET)->SetTraceVisible(trace_idx, visible);
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartFunnelCreate(const CpChartConfig *config, bool stepped, CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::FunnelOptions opts{};
        opts.m_style = stepped ? kernel::FunnelStyle::STEPPED : kernel::FunnelStyle::TAPERED;
        return wrap_new_chart(CP_CHART_FUNNEL,
                              std::make_shared<kernel::ChartFunnel>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartFunnelAddStage(CpChartHandle chart,
                               const char *label,
                               double value,
                               bool has_custom_color,
                               CpColorRgba custom_color) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartFunnel>(chart, CP_CHART_FUNNEL);
        if (!TARGET) {
            return TARGET.error();
        }
        auto label_res = copy_bounded_c_string(label);
        if (!label_res) {
            return label_res.error();
        }
        kernel::FunnelStageSpec stage{};
        stage.m_label = std::move(*label_res);
        stage.m_value = value;
        stage.m_custom_color = optional_color(has_custom_color, custom_color);
        const auto RES = (*TARGET)->AddStage(std::move(stage));
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartFunnelSetStageVisible(CpChartHandle chart, size_t stage_idx, bool visible) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartFunnel>(chart, CP_CHART_FUNNEL);
        if (!TARGET) {
            return TARGET.error();
        }
        const auto RES = (*TARGET)->SetStageVisible(stage_idx, visible);
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

// =============================================================================
// 4. Multi-Layer Composite Overlay Chart
// =============================================================================

CpStatus CpChartCompositeCreate(const CpChartConfig *config, CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        return wrap_new_chart(CP_CHART_COMPOSITE,
                              std::make_shared<kernel::ChartComposite>(*CFG),
                              out_chart);
    });
}

CpStatus CpChartCompositeAddLayer(CpChartHandle composite,
                                  CpChartHandle layer_chart,
                                  CpCompositeYAxis y_axis,
                                  size_t *out_layer_idx) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartComposite>(composite, CP_CHART_COMPOSITE);
        if (!TARGET) {
            return TARGET.error();
        }
        if (layer_chart == nullptr || layer_chart->m_chart == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "layer_chart must not be NULL.");
        }
        if (layer_chart == composite) {
            return record_error(CP_STATUS_INVALID_ARGUMENT,
                                "Cannot add a ChartComposite as a layer of itself.");
        }
        const kernel::CompositeYAxis AXIS = (y_axis == CP_COMPOSITE_Y_SECONDARY)
                                                ? kernel::CompositeYAxis::SECONDARY
                                                : kernel::CompositeYAxis::PRIMARY;
        const auto RES = (*TARGET)->AddLayer(layer_chart->m_chart, AXIS);
        if (!RES) {
            return map_chart_error(RES.error());
        }
        if (out_layer_idx != nullptr) {
            *out_layer_idx = *RES;
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartCompositeSetLayerVisible(CpChartHandle composite, size_t layer_idx, bool visible) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartComposite>(composite, CP_CHART_COMPOSITE);
        if (!TARGET) {
            return TARGET.error();
        }
        const auto RES = (*TARGET)->SetLayerVisible(layer_idx, visible);
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartCompositeClearLayers(CpChartHandle composite) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartComposite>(composite, CP_CHART_COMPOSITE);
        if (!TARGET) {
            return TARGET.error();
        }
        (*TARGET)->ClearLayers();
        return CP_STATUS_OK;
    });
}

// =============================================================================
// 5. Wind Rose & Hierarchical Sunburst Charts
// =============================================================================

CpStatus CpChartWindRoseCreate(const CpChartConfig *config,
                               size_t sector_count,
                               double calm_radius_ratio,
                               CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::WindRoseOptions opts{};
        if (sector_count > 0U) {
            opts.m_sector_count = sector_count;
        }
        if (std::isfinite(calm_radius_ratio) && calm_radius_ratio >= 0.0) {
            opts.m_calm_radius_ratio = calm_radius_ratio;
        }
        return wrap_new_chart(CP_CHART_WIND_ROSE,
                              std::make_shared<kernel::ChartWindRose>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartWindRoseAddBand(CpChartHandle chart,
                                const char *name,
                                const double *sector_values,
                                size_t count,
                                bool has_custom_color,
                                CpColorRgba custom_color,
                                size_t *out_band_idx) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartWindRose>(chart, CP_CHART_WIND_ROSE);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus BUF_STATUS = validate_buffer_args(sector_values, count);
            BUF_STATUS != CP_STATUS_OK) {
            return BUF_STATUS;
        }
        auto name_res = copy_bounded_c_string(name);
        if (!name_res) {
            return name_res.error();
        }
        kernel::WindRoseBandSpec band{};
        band.m_name = std::move(*name_res);
        band.m_sector_values.assign(sector_values, sector_values + count);
        band.m_custom_color = optional_color(has_custom_color, custom_color);
        const auto RES = (*TARGET)->AddBand(std::move(band));
        if (!RES) {
            return map_chart_error(RES.error());
        }
        if (out_band_idx != nullptr) {
            *out_band_idx = *RES;
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartWindRoseSetBandVisible(CpChartHandle chart, size_t band_idx, bool visible) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartWindRose>(chart, CP_CHART_WIND_ROSE);
        if (!TARGET) {
            return TARGET.error();
        }
        const auto RES = (*TARGET)->SetBandVisible(band_idx, visible);
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartSunburstCreate(const CpChartConfig *config,
                               double inner_radius_ratio,
                               bool show_labels,
                               CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::SunburstOptions opts{};
        if (std::isfinite(inner_radius_ratio) && inner_radius_ratio >= 0.0) {
            opts.m_inner_radius_ratio = inner_radius_ratio;
        }
        opts.m_show_labels = show_labels;
        return wrap_new_chart(CP_CHART_SUNBURST,
                              std::make_shared<kernel::ChartSunburst>(*CFG, opts),
                              out_chart);
    });
}

CpStatus CpChartSunburstAddNode(CpChartHandle chart,
                                const char *node_id,
                                const char *parent_id,
                                const char *label,
                                double value,
                                bool has_custom_color,
                                CpColorRgba custom_color,
                                size_t *out_node_idx) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartSunburst>(chart, CP_CHART_SUNBURST);
        if (!TARGET) {
            return TARGET.error();
        }
        auto id_res = copy_bounded_c_string(node_id);
        if (!id_res) {
            return id_res.error();
        }
        auto parent_res = copy_bounded_c_string(parent_id);
        if (!parent_res) {
            return parent_res.error();
        }
        auto label_res = copy_bounded_c_string(label);
        if (!label_res) {
            return label_res.error();
        }
        kernel::SunburstNodeSpec node{};
        node.m_id = std::move(*id_res);
        node.m_parent_id = std::move(*parent_res);
        node.m_label = std::move(*label_res);
        node.m_value = value;
        node.m_custom_color = optional_color(has_custom_color, custom_color);
        const auto RES = (*TARGET)->AddNode(std::move(node));
        if (!RES) {
            return map_chart_error(RES.error());
        }
        if (out_node_idx != nullptr) {
            *out_node_idx = *RES;
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartSunburstSetNodeVisible(CpChartHandle chart, size_t node_idx, bool visible) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartSunburst>(chart, CP_CHART_SUNBURST);
        if (!TARGET) {
            return TARGET.error();
        }
        const auto RES = (*TARGET)->SetNodeVisible(node_idx, visible);
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

// =============================================================================
// 6. Sankey, Treemap & Calendar Heatmap Charts (v0.2.1 Future-Proof ABI)
// =============================================================================

static_assert(std::is_standard_layout_v<CpSankeyOptions> &&
                  std::is_trivially_copyable_v<CpSankeyOptions>,
              "CpSankeyOptions must be standard-layout and trivially copyable");
static_assert(sizeof(CpSankeyOptions) == 48U, "CpSankeyOptions ABI size must remain 48 bytes");
static_assert(std::is_standard_layout_v<CpSankeyNodeSpec> &&
                  std::is_trivially_copyable_v<CpSankeyNodeSpec>,
              "CpSankeyNodeSpec must be standard-layout and trivially copyable");
static_assert(std::is_standard_layout_v<CpSankeyLinkSpec> &&
                  std::is_trivially_copyable_v<CpSankeyLinkSpec>,
              "CpSankeyLinkSpec must be standard-layout and trivially copyable");
static_assert(std::is_standard_layout_v<CpTreemapOptions> &&
                  std::is_trivially_copyable_v<CpTreemapOptions>,
              "CpTreemapOptions must be standard-layout and trivially copyable");
static_assert(sizeof(CpTreemapOptions) == 48U, "CpTreemapOptions ABI size must remain 48 bytes");
static_assert(std::is_standard_layout_v<CpTreemapNodeSpec> &&
                  std::is_trivially_copyable_v<CpTreemapNodeSpec>,
              "CpTreemapNodeSpec must be standard-layout and trivially copyable");
static_assert(std::is_standard_layout_v<CpCalendarHeatmapOptions> &&
                  std::is_trivially_copyable_v<CpCalendarHeatmapOptions>,
              "CpCalendarHeatmapOptions must be standard-layout and trivially copyable");
static_assert(sizeof(CpCalendarHeatmapOptions) == 40U,
              "CpCalendarHeatmapOptions ABI size must remain 40 bytes");
static_assert(std::is_standard_layout_v<CpCalendarDaySample> &&
                  std::is_trivially_copyable_v<CpCalendarDaySample>,
              "CpCalendarDaySample must be standard-layout and trivially copyable");
static_assert(sizeof(CpCalendarDaySample) == 16U,
              "CpCalendarDaySample ABI size must remain 16 bytes");

CpSankeyOptions CpSankeyOptionsDefault(void) {
    return CpSankeyOptions{
        .m_struct_size = static_cast<std::uint32_t>(sizeof(CpSankeyOptions)),
        .m_layout_iterations = 24U,
        .m_node_width_px = 18.0,
        .m_node_padding_px = 12.0,
        .m_link_opacity = 0.44,
        .m_curvature = 0.50,
        .m_color_mode = CP_SANKEY_COLOR_SOURCE,
        .m_show_labels = 1U,
        .m_show_values = 1U,
        .m_reserved = {0U, 0U},
    };
}

CpStatus CpChartSankeyCreate(const CpChartConfig *config,
                             const CpSankeyOptions *options,
                             CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::SankeyOptions cpp_opts{};
        if (options != nullptr) {
            if ((options->m_struct_size != 0U) &&
                (options->m_struct_size != static_cast<std::uint32_t>(sizeof(CpSankeyOptions)))) {
                return record_error(CP_STATUS_INVALID_ARGUMENT,
                                    "CpSankeyOptions::m_struct_size mismatch.");
            }
            if (!std::isfinite(options->m_node_width_px) ||
                !std::isfinite(options->m_node_padding_px) ||
                !std::isfinite(options->m_link_opacity) || !std::isfinite(options->m_curvature)) {
                return record_error(CP_STATUS_NON_FINITE_DATA,
                                    "CpSankeyOptions contains non-finite value.");
            }
            switch (options->m_color_mode) {
                case CP_SANKEY_COLOR_SOURCE:
                    cpp_opts.m_color_mode = kernel::SankeyLinkColorMode::SOURCE;
                    break;
                case CP_SANKEY_COLOR_TARGET:
                    cpp_opts.m_color_mode = kernel::SankeyLinkColorMode::TARGET;
                    break;
                case CP_SANKEY_COLOR_GRADIENT_MIDPOINT:
                    cpp_opts.m_color_mode = kernel::SankeyLinkColorMode::GRADIENT_MIDPOINT;
                    break;
                default:
                    return record_error(CP_STATUS_INVALID_ARGUMENT,
                                        "Invalid CpSankeyLinkColorMode enum value.");
            }
            cpp_opts.m_node_width_px = options->m_node_width_px;
            cpp_opts.m_node_padding_px = options->m_node_padding_px;
            cpp_opts.m_link_opacity = options->m_link_opacity;
            cpp_opts.m_curvature = options->m_curvature;
            cpp_opts.m_layout_iterations = options->m_layout_iterations;
            cpp_opts.m_show_labels = (options->m_show_labels != 0U);
            cpp_opts.m_show_values = (options->m_show_values != 0U);
        }
        return wrap_new_chart(CP_CHART_SANKEY,
                              std::make_shared<kernel::ChartSankey>(*CFG, cpp_opts),
                              out_chart);
    });
}

CpStatus CpChartSankeyAddNode(CpChartHandle chart,
                              const CpSankeyNodeSpec *node,
                              size_t *out_node_idx) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartSankey>(chart, CP_CHART_SANKEY);
        if (!TARGET) {
            return TARGET.error();
        }
        if (node == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "node must not be NULL.");
        }
        auto id_res = copy_bounded_c_string(node->m_id);
        if (!id_res) {
            return id_res.error();
        }
        auto label_res = copy_bounded_c_string(node->m_label);
        if (!label_res) {
            return label_res.error();
        }
        kernel::SankeyNodeSpec spec{};
        spec.m_id = std::move(*id_res);
        spec.m_label = std::move(*label_res);
        if (node->m_has_layer != 0U) {
            spec.m_layer = static_cast<std::size_t>(node->m_layer);
        }
        spec.m_custom_color = optional_color(node->m_has_custom_color != 0U, node->m_custom_color);
        spec.m_visible = (node->m_visible != 0U);
        const auto RES = (*TARGET)->AddNode(std::move(spec));
        if (!RES) {
            return map_chart_error(RES.error());
        }
        if (out_node_idx != nullptr) {
            *out_node_idx = *RES;
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartSankeyAddLink(CpChartHandle chart,
                              const CpSankeyLinkSpec *link,
                              size_t *out_link_idx) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartSankey>(chart, CP_CHART_SANKEY);
        if (!TARGET) {
            return TARGET.error();
        }
        if (link == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "link must not be NULL.");
        }
        if (!std::isfinite(link->m_value)) {
            return record_error(CP_STATUS_NON_FINITE_DATA, "Sankey link value must be finite.");
        }
        auto src_res = copy_bounded_c_string(link->m_source_id);
        if (!src_res) {
            return src_res.error();
        }
        auto dst_res = copy_bounded_c_string(link->m_target_id);
        if (!dst_res) {
            return dst_res.error();
        }
        auto label_res = copy_bounded_c_string(link->m_label);
        if (!label_res) {
            return label_res.error();
        }
        kernel::SankeyLinkSpec spec{};
        spec.m_source_id = std::move(*src_res);
        spec.m_target_id = std::move(*dst_res);
        spec.m_label = std::move(*label_res);
        spec.m_value = link->m_value;
        spec.m_custom_color = optional_color(link->m_has_custom_color != 0U, link->m_custom_color);
        spec.m_visible = (link->m_visible != 0U);
        const auto RES = (*TARGET)->AddLink(std::move(spec));
        if (!RES) {
            return map_chart_error(RES.error());
        }
        if (out_link_idx != nullptr) {
            *out_link_idx = *RES;
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartSankeySetGraph(CpChartHandle chart,
                               const CpSankeyNodeSpec *nodes,
                               size_t node_count,
                               const CpSankeyLinkSpec *links,
                               size_t link_count) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartSankey>(chart, CP_CHART_SANKEY);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus S = validate_buffer_args(nodes, node_count); S != CP_STATUS_OK) {
            return S;
        }
        if (const CpStatus S = validate_buffer_args(links, link_count); S != CP_STATUS_OK) {
            return S;
        }

        std::vector<kernel::SankeyNodeSpec> cpp_nodes;
        cpp_nodes.reserve(node_count);
        const std::span<const CpSankeyNodeSpec> NODE_SPAN{nodes, node_count};
        for (const auto &n : NODE_SPAN) {
            auto id_res = copy_bounded_c_string(n.m_id);
            if (!id_res) {
                return id_res.error();
            }
            auto label_res = copy_bounded_c_string(n.m_label);
            if (!label_res) {
                return label_res.error();
            }
            kernel::SankeyNodeSpec spec{};
            spec.m_id = std::move(*id_res);
            spec.m_label = std::move(*label_res);
            if (n.m_has_layer != 0U) {
                spec.m_layer = static_cast<std::size_t>(n.m_layer);
            }
            spec.m_custom_color = optional_color(n.m_has_custom_color != 0U, n.m_custom_color);
            spec.m_visible = (n.m_visible != 0U);
            cpp_nodes.push_back(std::move(spec));
        }

        std::vector<kernel::SankeyLinkSpec> cpp_links;
        cpp_links.reserve(link_count);
        const std::span<const CpSankeyLinkSpec> LINK_SPAN{links, link_count};
        for (const auto &l : LINK_SPAN) {
            if (!std::isfinite(l.m_value)) {
                return record_error(CP_STATUS_NON_FINITE_DATA,
                                    "Sankey link batch contains non-finite value.");
            }
            auto src_res = copy_bounded_c_string(l.m_source_id);
            if (!src_res) {
                return src_res.error();
            }
            auto dst_res = copy_bounded_c_string(l.m_target_id);
            if (!dst_res) {
                return dst_res.error();
            }
            auto label_res = copy_bounded_c_string(l.m_label);
            if (!label_res) {
                return label_res.error();
            }
            kernel::SankeyLinkSpec spec{};
            spec.m_source_id = std::move(*src_res);
            spec.m_target_id = std::move(*dst_res);
            spec.m_label = std::move(*label_res);
            spec.m_value = l.m_value;
            spec.m_custom_color = optional_color(l.m_has_custom_color != 0U, l.m_custom_color);
            spec.m_visible = (l.m_visible != 0U);
            cpp_links.push_back(std::move(spec));
        }

        const auto RES = (*TARGET)->SetGraph(cpp_nodes, cpp_links);
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartSankeySetNodeVisible(CpChartHandle chart, size_t node_idx, bool visible) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartSankey>(chart, CP_CHART_SANKEY);
        if (!TARGET) {
            return TARGET.error();
        }
        const auto RES = (*TARGET)->SetNodeVisible(node_idx, visible);
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpTreemapOptions CpTreemapOptionsDefault(void) {
    return CpTreemapOptions{
        .m_struct_size = static_cast<std::uint32_t>(sizeof(CpTreemapOptions)),
        .m_reserved_pad = 0U,
        .m_outer_padding_px = 4.0,
        .m_inner_padding_px = 2.0,
        .m_header_height_px = 20.0,
        .m_border_width_px = 1.0,
        .m_show_group_headers = 1U,
        .m_show_labels = 1U,
        .m_show_values = 1U,
        .m_reserved = {0U, 0U, 0U, 0U, 0U},
    };
}

CpStatus CpChartTreemapCreate(const CpChartConfig *config,
                              const CpTreemapOptions *options,
                              CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::TreemapOptions cpp_opts{};
        if (options != nullptr) {
            if ((options->m_struct_size != 0U) &&
                (options->m_struct_size != static_cast<std::uint32_t>(sizeof(CpTreemapOptions)))) {
                return record_error(CP_STATUS_INVALID_ARGUMENT,
                                    "CpTreemapOptions::m_struct_size mismatch.");
            }
            if (!std::isfinite(options->m_outer_padding_px) ||
                !std::isfinite(options->m_inner_padding_px) ||
                !std::isfinite(options->m_header_height_px) ||
                !std::isfinite(options->m_border_width_px)) {
                return record_error(CP_STATUS_NON_FINITE_DATA,
                                    "CpTreemapOptions contains non-finite value.");
            }
            cpp_opts.m_outer_padding_px = options->m_outer_padding_px;
            cpp_opts.m_inner_padding_px = options->m_inner_padding_px;
            cpp_opts.m_header_height_px = options->m_header_height_px;
            cpp_opts.m_border_width_px = options->m_border_width_px;
            cpp_opts.m_show_group_headers = (options->m_show_group_headers != 0U);
            cpp_opts.m_show_labels = (options->m_show_labels != 0U);
            cpp_opts.m_show_values = (options->m_show_values != 0U);
        }
        return wrap_new_chart(CP_CHART_TREEMAP,
                              std::make_shared<kernel::ChartTreemap>(*CFG, cpp_opts),
                              out_chart);
    });
}

CpStatus CpChartTreemapAddNode(CpChartHandle chart,
                               const CpTreemapNodeSpec *node,
                               size_t *out_node_idx) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartTreemap>(chart, CP_CHART_TREEMAP);
        if (!TARGET) {
            return TARGET.error();
        }
        if (node == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "node must not be NULL.");
        }
        if (!std::isfinite(node->m_value)) {
            return record_error(CP_STATUS_NON_FINITE_DATA, "Treemap node value must be finite.");
        }
        auto id_res = copy_bounded_c_string(node->m_id);
        if (!id_res) {
            return id_res.error();
        }
        auto parent_res = copy_bounded_c_string(node->m_parent_id);
        if (!parent_res) {
            return parent_res.error();
        }
        auto label_res = copy_bounded_c_string(node->m_label);
        if (!label_res) {
            return label_res.error();
        }
        kernel::TreemapNodeSpec spec{};
        spec.m_id = std::move(*id_res);
        spec.m_parent_id = std::move(*parent_res);
        spec.m_label = std::move(*label_res);
        spec.m_value = node->m_value;
        spec.m_custom_color = optional_color(node->m_has_custom_color != 0U, node->m_custom_color);
        spec.m_visible = (node->m_visible != 0U);
        const auto RES = (*TARGET)->AddNode(std::move(spec));
        if (!RES) {
            return map_chart_error(RES.error());
        }
        if (out_node_idx != nullptr) {
            *out_node_idx = *RES;
        }
        return CP_STATUS_OK;
    });
}

CpStatus CpChartTreemapSetNodes(CpChartHandle chart, const CpTreemapNodeSpec *nodes, size_t count) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartTreemap>(chart, CP_CHART_TREEMAP);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus S = validate_buffer_args(nodes, count); S != CP_STATUS_OK) {
            return S;
        }
        std::vector<kernel::TreemapNodeSpec> cpp_nodes;
        cpp_nodes.reserve(count);
        const std::span<const CpTreemapNodeSpec> NODE_SPAN{nodes, count};
        for (const auto &n : NODE_SPAN) {
            if (!std::isfinite(n.m_value)) {
                return record_error(CP_STATUS_NON_FINITE_DATA,
                                    "Treemap node batch contains non-finite value.");
            }
            auto id_res = copy_bounded_c_string(n.m_id);
            if (!id_res) {
                return id_res.error();
            }
            auto parent_res = copy_bounded_c_string(n.m_parent_id);
            if (!parent_res) {
                return parent_res.error();
            }
            auto label_res = copy_bounded_c_string(n.m_label);
            if (!label_res) {
                return label_res.error();
            }
            kernel::TreemapNodeSpec spec{};
            spec.m_id = std::move(*id_res);
            spec.m_parent_id = std::move(*parent_res);
            spec.m_label = std::move(*label_res);
            spec.m_value = n.m_value;
            spec.m_custom_color = optional_color(n.m_has_custom_color != 0U, n.m_custom_color);
            spec.m_visible = (n.m_visible != 0U);
            cpp_nodes.push_back(std::move(spec));
        }
        const auto RES = (*TARGET)->SetNodes(cpp_nodes);
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartTreemapSetNodeVisible(CpChartHandle chart, size_t node_idx, bool visible) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET = require_chart<kernel::ChartTreemap>(chart, CP_CHART_TREEMAP);
        if (!TARGET) {
            return TARGET.error();
        }
        const auto RES = (*TARGET)->SetNodeVisible(node_idx, visible);
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpCalendarHeatmapOptions CpCalendarHeatmapOptionsDefault(void) {
    return CpCalendarHeatmapOptions{
        .m_struct_size = static_cast<std::uint32_t>(sizeof(CpCalendarHeatmapOptions)),
        .m_color_ramp = CP_CALENDAR_RAMP_GITHUB_GREEN,
        .m_cell_gap_px = 3.0,
        .m_min_value_override = 0.0,
        .m_max_value_override = 0.0,
        .m_week_starts_monday = 0U,
        .m_show_month_labels = 1U,
        .m_show_weekday_labels = 1U,
        .m_show_empty_days = 1U,
        .m_has_min_override = 0U,
        .m_has_max_override = 0U,
        .m_reserved = {0U, 0U},
    };
}

CpStatus CpChartCalendarHeatmapCreate(const CpChartConfig *config,
                                      const CpCalendarHeatmapOptions *options,
                                      CpChartHandle *out_chart) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto CFG = resolve_config(config);
        if (!CFG) {
            return CFG.error();
        }
        kernel::CalendarHeatmapOptions cpp_opts{};
        if (options != nullptr) {
            if ((options->m_struct_size != 0U) &&
                (options->m_struct_size !=
                 static_cast<std::uint32_t>(sizeof(CpCalendarHeatmapOptions)))) {
                return record_error(CP_STATUS_INVALID_ARGUMENT,
                                    "CpCalendarHeatmapOptions::m_struct_size mismatch.");
            }
            if (!std::isfinite(options->m_cell_gap_px)) {
                return record_error(CP_STATUS_NON_FINITE_DATA,
                                    "CpCalendarHeatmapOptions::m_cell_gap_px must be finite.");
            }
            switch (options->m_color_ramp) {
                case CP_CALENDAR_RAMP_GITHUB_GREEN:
                    cpp_opts.m_color_ramp = kernel::CalendarColorRamp::GITHUB_GREEN;
                    break;
                case CP_CALENDAR_RAMP_VIRIDIS:
                    cpp_opts.m_color_ramp = kernel::CalendarColorRamp::VIRIDIS;
                    break;
                case CP_CALENDAR_RAMP_PLASMA:
                    cpp_opts.m_color_ramp = kernel::CalendarColorRamp::PLASMA;
                    break;
                case CP_CALENDAR_RAMP_THERMAL:
                    cpp_opts.m_color_ramp = kernel::CalendarColorRamp::THERMAL;
                    break;
                case CP_CALENDAR_RAMP_OCEAN_TEAL:
                    cpp_opts.m_color_ramp = kernel::CalendarColorRamp::OCEAN_TEAL;
                    break;
                default:
                    return record_error(CP_STATUS_INVALID_ARGUMENT,
                                        "Invalid CpCalendarColorRamp enum value.");
            }
            cpp_opts.m_cell_gap_px = options->m_cell_gap_px;
            cpp_opts.m_week_starts_monday = (options->m_week_starts_monday != 0U);
            cpp_opts.m_show_month_labels = (options->m_show_month_labels != 0U);
            cpp_opts.m_show_weekday_labels = (options->m_show_weekday_labels != 0U);
            cpp_opts.m_show_empty_days = (options->m_show_empty_days != 0U);
            if (options->m_has_min_override != 0U) {
                if (!std::isfinite(options->m_min_value_override)) {
                    return record_error(CP_STATUS_NON_FINITE_DATA,
                                        "m_min_value_override must be finite.");
                }
                cpp_opts.m_min_value_override = options->m_min_value_override;
            }
            if (options->m_has_max_override != 0U) {
                if (!std::isfinite(options->m_max_value_override)) {
                    return record_error(CP_STATUS_NON_FINITE_DATA,
                                        "m_max_value_override must be finite.");
                }
                cpp_opts.m_max_value_override = options->m_max_value_override;
            }
        }
        return wrap_new_chart(CP_CHART_CALENDAR_HEATMAP,
                              std::make_shared<kernel::ChartCalendarHeatmap>(*CFG, cpp_opts),
                              out_chart);
    });
}

CpStatus CpChartCalendarHeatmapAddSample(CpChartHandle chart, const CpCalendarDaySample *sample) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET =
            require_chart<kernel::ChartCalendarHeatmap>(chart, CP_CHART_CALENDAR_HEATMAP);
        if (!TARGET) {
            return TARGET.error();
        }
        if (sample == nullptr) {
            return record_error(CP_STATUS_NULL_POINTER, "sample must not be NULL.");
        }
        if (!std::isfinite(sample->m_value)) {
            return record_error(CP_STATUS_NON_FINITE_DATA, "Calendar sample value must be finite.");
        }
        const kernel::CalendarDaySample CPP_SAMPLE{
            .m_year = sample->m_year,
            .m_month = sample->m_month,
            .m_day = sample->m_day,
            .m_value = sample->m_value,
        };
        const auto RES = (*TARGET)->AddSample(CPP_SAMPLE);
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

CpStatus CpChartCalendarHeatmapSetSamples(CpChartHandle chart,
                                          const CpCalendarDaySample *samples,
                                          size_t count) {
    return guard_ffi_call([&]() -> CpStatus {
        const auto TARGET =
            require_chart<kernel::ChartCalendarHeatmap>(chart, CP_CHART_CALENDAR_HEATMAP);
        if (!TARGET) {
            return TARGET.error();
        }
        if (const CpStatus S = validate_buffer_args(samples, count); S != CP_STATUS_OK) {
            return S;
        }
        std::vector<kernel::CalendarDaySample> cpp_samples;
        cpp_samples.reserve(count);
        const std::span<const CpCalendarDaySample> SAMPLE_SPAN{samples, count};
        for (const auto &s : SAMPLE_SPAN) {
            if (!std::isfinite(s.m_value)) {
                return record_error(CP_STATUS_NON_FINITE_DATA,
                                    "Calendar sample batch contains non-finite value.");
            }
            cpp_samples.push_back(kernel::CalendarDaySample{
                .m_year = s.m_year,
                .m_month = s.m_month,
                .m_day = s.m_day,
                .m_value = s.m_value,
            });
        }
        const auto RES = (*TARGET)->SetSamples(cpp_samples);
        return RES ? CP_STATUS_OK : map_chart_error(RES.error());
    });
}

}  // extern "C"
