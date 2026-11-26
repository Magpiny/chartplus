// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/live_api_client.hpp
// Purpose:     Asynchronous REST API client and dataset models for wx_showcase
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ds/data_point.hpp"
#include "chartplus/kernel/chart_candlestick.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <string>
#include <vector>

namespace chartplus::showcase {

enum class ApiError : std::uint8_t {
    REQUEST_FAILED = 0,
    HTTP_STATUS_ERROR = 1,
    JSON_PARSE_FAILED = 2,
};

struct WeatherForecastDataset {
    bool m_is_live = false;
    std::vector<ds::DataPoint2D> m_temperature_c;
    std::vector<ds::DataPoint2D> m_humidity_pct;
};

struct SeismicClusterDataset {
    bool m_is_live = false;
    std::vector<ds::DataPoint2D> m_shallow_crustal;
    std::vector<ds::DataPoint2D> m_intermediate_mantle;
    std::vector<ds::DataPoint2D> m_deep_subduction;
};

struct EastAfricaGdpDataset {
    bool m_is_live = false;
    std::vector<std::string> m_years;
    std::vector<double> m_kenya_pct;
    std::vector<double> m_uganda_pct;
    std::vector<double> m_tanzania_pct;
    std::vector<double> m_rwanda_pct;
};

struct AfricaDemographicsDataset {
    bool m_is_live = false;
    std::vector<std::string> m_countries;
    std::vector<double> m_population_millions;
    std::vector<double> m_area_100k_sq_km;
};

struct NairobiHydroComboDataset {
    bool m_is_live = false;
    std::vector<std::string> m_dates;
    std::vector<double> m_precipitation_mm;
    std::vector<double> m_max_temp_c;
};

struct BitcoinOhlcDataset {
    bool m_is_live = false;
    std::vector<kernel::OhlcSample> m_candles;
};

struct MarketShareSliceRow {
    std::string m_asset_label;
    double m_dominance_pct = 0.0;
    bool m_exploded = false;
};

struct CryptoDominanceDataset {
    bool m_is_live = false;
    std::vector<MarketShareSliceRow> m_slices;
};

struct SeismicMagnitudeHistogramDataset {
    bool m_is_live = false;
    std::vector<double> m_magnitudes_mw;
};

struct NairobiThermalMatrixDataset {
    bool m_is_live = false;
    std::size_t m_rows = 7U;
    std::size_t m_cols = 24U;
    std::vector<std::string> m_day_labels;
    std::vector<std::string> m_hour_labels;
    std::vector<double> m_temperatures_c;
};

class LiveApiClient {
public:
    LiveApiClient() = default;

    void FetchKisumuWeather(std::function<void(WeatherForecastDataset)> on_ready);
    void FetchUsgsEarthquakes(std::function<void(SeismicClusterDataset)> on_ready);
    void FetchEastAfricaGdp(std::function<void(EastAfricaGdpDataset)> on_ready);
    void FetchAfricaDemographics(std::function<void(AfricaDemographicsDataset)> on_ready);
    void FetchNairobiHydroCombo(std::function<void(NairobiHydroComboDataset)> on_ready);
    void FetchBitcoinOhlc(std::function<void(BitcoinOhlcDataset)> on_ready);
    void FetchCryptoDominance(std::function<void(CryptoDominanceDataset)> on_ready);
    void FetchSeismicMagnitudeHistogram(
        std::function<void(SeismicMagnitudeHistogramDataset)> on_ready);
    void FetchNairobiThermalMatrix(std::function<void(NairobiThermalMatrixDataset)> on_ready);

    [[nodiscard]] static WeatherForecastDataset BuildFallbackWeatherDataset();
    [[nodiscard]] static SeismicClusterDataset BuildFallbackSeismicDataset();
    [[nodiscard]] static EastAfricaGdpDataset BuildFallbackEastAfricaGdpDataset();
    [[nodiscard]] static AfricaDemographicsDataset BuildFallbackAfricaDemographicsDataset();
    [[nodiscard]] static NairobiHydroComboDataset BuildFallbackNairobiHydroComboDataset();
    [[nodiscard]] static BitcoinOhlcDataset BuildFallbackBitcoinOhlcDataset();
    [[nodiscard]] static CryptoDominanceDataset BuildFallbackCryptoDominanceDataset();
    [[nodiscard]] static SeismicMagnitudeHistogramDataset BuildFallbackSeismicHistogramDataset();
    [[nodiscard]] static NairobiThermalMatrixDataset BuildFallbackNairobiThermalMatrixDataset();
};

}  // namespace chartplus::showcase
