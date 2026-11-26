// /////////////////////////////////////////////////////////////////////////////
// Name:        examples/wx_showcase/live_api_client.cpp
// Purpose:     Implementation of async wxWebRequest client and JSON parsers
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-11-26
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "live_api_client.hpp"

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>
#include <wx/event.h>
#include <wx/string.h>
#include <wx/webrequest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <ctime>
#include <format>
#include <optional>
#include <ranges>
#include <sstream>
#include <string_view>
#include <utility>

namespace chartplus::showcase {

namespace {

constexpr std::string_view OPEN_METEO_KISUMU_URL =
    "https://api.open-meteo.com/v1/forecast"
    "?latitude=-0.0917&longitude=34.7680"
    "&hourly=temperature_2m,relative_humidity_2m&forecast_days=3";

constexpr std::string_view USGS_ALL_DAY_URL =
    "https://earthquake.usgs.gov/earthquakes/feed/v1.0/summary/all_day.geojson";

constexpr std::string_view WORLD_BANK_EA_GDP_URL =
    "https://api.worldbank.org/v2/country/KEN;UGA;TZA;RWA"
    "/indicator/NY.GDP.MKTP.KD.ZG?format=json&date=2020:2024&per_page=100";

constexpr std::string_view REST_COUNTRIES_AFRICA_URL =
    "https://restcountries.com/v3.1/region/africa?fields=name,population,area";

constexpr std::string_view OPEN_METEO_NAIROBI_DAILY_URL =
    "https://api.open-meteo.com/v1/forecast"
    "?latitude=-1.2921&longitude=36.8219"
    "&daily=precipitation_sum,temperature_2m_max&forecast_days=7&timezone=Africa%2FNairobi";

constexpr std::string_view KRAKEN_BTC_OHLC_URL =
    "https://api.kraken.com/0/public/OHLC?pair=XBTUSD&interval=1440";

constexpr std::string_view COINGECKO_GLOBAL_URL = "https://api.coingecko.com/api/v3/global";

constexpr std::string_view OPEN_METEO_NAIROBI_MATRIX_URL =
    "https://api.open-meteo.com/v1/forecast"
    "?latitude=-1.2921&longitude=36.8219"
    "&hourly=temperature_2m&forecast_days=7&timezone=Africa%2FNairobi";

constexpr int HTTP_OK = 200;
constexpr double SHALLOW_DEPTH_MAX_KM = 70.0;
constexpr double INTERMEDIATE_DEPTH_MAX_KM = 300.0;
constexpr std::size_t GDP_YEAR_COUNT = 5U;
constexpr std::size_t TOP_AFRICA_COUNT = 7U;
constexpr std::size_t MAX_CANDLE_BARS = 24U;
constexpr std::size_t MATRIX_DAYS = 7U;
constexpr std::size_t MATRIX_HOURS = 24U;

using RawJsonCallback = std::function<void(std::expected<std::string, ApiError>)>;

class AsyncRequestRunner final : public wxEvtHandler {
public:
    static void Start(std::string_view url, RawJsonCallback callback) {
        if (!callback) {
            return;
        }
        auto *runner = new AsyncRequestRunner(std::move(callback));
        const wxString WX_URL = wxString::FromUTF8(url.data(), url.size());
        runner->m_request = wxWebSession::GetDefault().CreateRequest(runner, WX_URL, wxID_ANY);

        if (!runner->m_request.IsOk()) {
            RawJsonCallback cb = std::move(runner->m_callback);
            delete runner;
            cb(std::unexpected(ApiError::REQUEST_FAILED));
            return;
        }

        runner->m_request.Start();
    }

private:
    explicit AsyncRequestRunner(RawJsonCallback callback) : m_callback(std::move(callback)) {
        Bind(wxEVT_WEBREQUEST_STATE, &AsyncRequestRunner::OnStateChanged, this);
    }

    void OnStateChanged(wxWebRequestEvent &evt) {
        const wxWebRequest::State STATE = evt.GetState();
        const bool IS_TERMINAL = (STATE == wxWebRequest::State_Completed) ||
                                 (STATE == wxWebRequest::State_Failed) ||
                                 (STATE == wxWebRequest::State_Cancelled);
        if (!IS_TERMINAL) {
            return;
        }

        Unbind(wxEVT_WEBREQUEST_STATE, &AsyncRequestRunner::OnStateChanged, this);

        RawJsonCallback callback = std::move(m_callback);
        std::expected<std::string, ApiError> result = std::unexpected(ApiError::REQUEST_FAILED);

        if (STATE == wxWebRequest::State_Completed) {
            const wxWebResponse &response = evt.GetResponse();
            if (response.IsOk() && (response.GetStatus() == HTTP_OK)) {
                const wxString BODY_WX = response.AsString();
                const wxScopedCharBuffer UTF8_BUF = BODY_WX.ToUTF8();
                if (UTF8_BUF.data() != nullptr) {
                    result = std::string{UTF8_BUF.data(), UTF8_BUF.length()};
                } else {
                    result = std::string{};
                }
            } else {
                result = std::unexpected(ApiError::HTTP_STATUS_ERROR);
            }
        }

        m_request = wxWebRequest{};
        CallAfter([this]() { delete this; });

        if (callback) {
            callback(std::move(result));
        }
    }

    wxWebRequest m_request;
    RawJsonCallback m_callback;
};

void DispatchJsonGetRequest(std::string_view url, RawJsonCallback callback) {
    AsyncRequestRunner::Start(url, std::move(callback));
}

struct CountryMetricRow {
    std::string m_name;
    double m_population_m = 0.0;
    double m_area_100k = 0.0;
};

[[nodiscard]] auto ParseOpenMeteoJson(const std::string &json_payload)
    -> std::expected<WeatherForecastDataset, ApiError> {
    try {
        std::istringstream stream{json_payload};
        boost::property_tree::ptree root;
        boost::property_tree::read_json(stream, root);

        const auto TEMP_NODE = root.get_child_optional("hourly.temperature_2m");
        const auto HUMID_NODE = root.get_child_optional("hourly.relative_humidity_2m");
        if (!TEMP_NODE.has_value() || !HUMID_NODE.has_value()) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }

        WeatherForecastDataset dataset;
        dataset.m_is_live = true;

        std::size_t temp_idx = 0U;
        for (const auto &[KEY_STR, VAL_TREE] : *TEMP_NODE) {
            static_cast<void>(KEY_STR);
            const auto VAL_OPT = VAL_TREE.get_value_optional<double>();
            if (VAL_OPT.has_value() && std::isfinite(*VAL_OPT)) {
                dataset.m_temperature_c.push_back(ds::DataPoint2D{
                    .m_x = static_cast<double>(temp_idx),
                    .m_y = *VAL_OPT,
                });
            }
            ++temp_idx;
        }

        std::size_t humid_idx = 0U;
        for (const auto &[KEY_STR, VAL_TREE] : *HUMID_NODE) {
            static_cast<void>(KEY_STR);
            const auto VAL_OPT = VAL_TREE.get_value_optional<double>();
            if (VAL_OPT.has_value() && std::isfinite(*VAL_OPT)) {
                dataset.m_humidity_pct.push_back(ds::DataPoint2D{
                    .m_x = static_cast<double>(humid_idx),
                    .m_y = *VAL_OPT,
                });
            }
            ++humid_idx;
        }

        if (dataset.m_temperature_c.empty() || dataset.m_humidity_pct.empty()) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }
        return dataset;
    } catch (...) {
        return std::unexpected(ApiError::JSON_PARSE_FAILED);
    }
}

void ClassifyQuakeSample(double depth_km, double magnitude, SeismicClusterDataset &dataset) {
    if (!std::isfinite(depth_km) || !std::isfinite(magnitude)) {
        return;
    }
    const double CLAMPED_DEPTH = (depth_km < 0.0) ? 0.0 : depth_km;
    const ds::DataPoint2D SAMPLE{.m_x = CLAMPED_DEPTH, .m_y = magnitude};

    if (CLAMPED_DEPTH <= SHALLOW_DEPTH_MAX_KM) {
        dataset.m_shallow_crustal.push_back(SAMPLE);
    } else if (CLAMPED_DEPTH <= INTERMEDIATE_DEPTH_MAX_KM) {
        dataset.m_intermediate_mantle.push_back(SAMPLE);
    } else {
        dataset.m_deep_subduction.push_back(SAMPLE);
    }
}

[[nodiscard]] auto ParseUsgsGeoJson(const std::string &json_payload)
    -> std::expected<SeismicClusterDataset, ApiError> {
    try {
        std::istringstream stream{json_payload};
        boost::property_tree::ptree root;
        boost::property_tree::read_json(stream, root);

        const auto FEATURES_OPT = root.get_child_optional("features");
        if (!FEATURES_OPT.has_value()) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }

        SeismicClusterDataset dataset;
        dataset.m_is_live = true;

        for (const auto &[KEY_STR, FEATURE_NODE] : *FEATURES_OPT) {
            static_cast<void>(KEY_STR);
            const auto MAG_OPT = FEATURE_NODE.get_optional<double>("properties.mag");
            const auto COORDS_OPT = FEATURE_NODE.get_child_optional("geometry.coordinates");
            if (!MAG_OPT.has_value() || !COORDS_OPT.has_value()) {
                continue;
            }

            std::size_t coord_idx = 0U;
            double depth_km = 0.0;
            bool has_depth = false;
            for (const auto &[COORD_KEY, COORD_VAL] : *COORDS_OPT) {
                static_cast<void>(COORD_KEY);
                if (coord_idx == 2U) {
                    const auto DEPTH_OPT = COORD_VAL.get_value_optional<double>();
                    if (DEPTH_OPT.has_value()) {
                        depth_km = *DEPTH_OPT;
                        has_depth = true;
                    }
                    break;
                }
                ++coord_idx;
            }

            if (has_depth) {
                ClassifyQuakeSample(depth_km, *MAG_OPT, dataset);
            }
        }

        const std::size_t TOTAL_COUNT = dataset.m_shallow_crustal.size() +
                                        dataset.m_intermediate_mantle.size() +
                                        dataset.m_deep_subduction.size();
        if (TOTAL_COUNT == 0U) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }
        return dataset;
    } catch (...) {
        return std::unexpected(ApiError::JSON_PARSE_FAILED);
    }
}

[[nodiscard]] std::optional<std::size_t> YearSlotFromLabel(std::string_view year_str) noexcept {
    if (year_str == "2020") {
        return 0U;
    }
    if (year_str == "2021") {
        return 1U;
    }
    if (year_str == "2022") {
        return 2U;
    }
    if (year_str == "2023") {
        return 3U;
    }
    if (year_str == "2024") {
        return 4U;
    }
    return std::nullopt;
}

void AssignCountryYearValue(std::string_view iso3,
                            std::size_t year_idx,
                            double growth_pct,
                            EastAfricaGdpDataset &dataset) {
    if (!std::isfinite(growth_pct) || year_idx >= GDP_YEAR_COUNT) {
        return;
    }
    if (iso3 == "KEN") {
        dataset.m_kenya_pct.at(year_idx) = growth_pct;
    } else if (iso3 == "UGA") {
        dataset.m_uganda_pct.at(year_idx) = growth_pct;
    } else if (iso3 == "TZA") {
        dataset.m_tanzania_pct.at(year_idx) = growth_pct;
    } else if (iso3 == "RWA") {
        dataset.m_rwanda_pct.at(year_idx) = growth_pct;
    }
}

[[nodiscard]] auto ParseWorldBankGdpJson(const std::string &json_payload)
    -> std::expected<EastAfricaGdpDataset, ApiError> {
    try {
        std::istringstream stream{json_payload};
        boost::property_tree::ptree root;
        boost::property_tree::read_json(stream, root);

        if (root.size() < 2U) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }

        auto root_iter = root.begin();
        ++root_iter;
        const boost::property_tree::ptree &records_node = root_iter->second;

        EastAfricaGdpDataset dataset = LiveApiClient::BuildFallbackEastAfricaGdpDataset();
        dataset.m_is_live = true;
        std::size_t parsed_records = 0U;

        for (const auto &[KEY_STR, RECORD_NODE] : records_node) {
            static_cast<void>(KEY_STR);
            const auto ISO_OPT = RECORD_NODE.get_optional<std::string>("countryiso3code");
            const auto DATE_OPT = RECORD_NODE.get_optional<std::string>("date");
            const auto VAL_OPT = RECORD_NODE.get_optional<double>("value");
            if (!ISO_OPT.has_value() || !DATE_OPT.has_value() || !VAL_OPT.has_value()) {
                continue;
            }
            const auto YEAR_IDX = YearSlotFromLabel(*DATE_OPT);
            if (!YEAR_IDX.has_value()) {
                continue;
            }
            AssignCountryYearValue(*ISO_OPT, *YEAR_IDX, *VAL_OPT, dataset);
            ++parsed_records;
        }

        if (parsed_records == 0U) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }
        return dataset;
    } catch (...) {
        return std::unexpected(ApiError::JSON_PARSE_FAILED);
    }
}

[[nodiscard]] auto ParseRestCountriesJson(const std::string &json_payload)
    -> std::expected<AfricaDemographicsDataset, ApiError> {
    try {
        std::istringstream stream{json_payload};
        boost::property_tree::ptree root;
        boost::property_tree::read_json(stream, root);

        std::vector<CountryMetricRow> rows;
        rows.reserve(root.size());

        for (const auto &[KEY_STR, COUNTRY_NODE] : root) {
            static_cast<void>(KEY_STR);
            const auto NAME_OPT = COUNTRY_NODE.get_optional<std::string>("name.common");
            const auto POP_OPT = COUNTRY_NODE.get_optional<double>("population");
            const auto AREA_OPT = COUNTRY_NODE.get_optional<double>("area");
            if (!NAME_OPT.has_value() || !POP_OPT.has_value() || !AREA_OPT.has_value()) {
                continue;
            }
            if (!std::isfinite(*POP_OPT) || !std::isfinite(*AREA_OPT) || *POP_OPT <= 0.0) {
                continue;
            }
            rows.push_back(CountryMetricRow{
                .m_name = *NAME_OPT,
                .m_population_m = *POP_OPT / 1'000'000.0,
                .m_area_100k = *AREA_OPT / 10'000.0,
            });
        }

        if (rows.size() < TOP_AFRICA_COUNT) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }

        std::ranges::sort(rows,
                          [](const CountryMetricRow &lhs, const CountryMetricRow &rhs) noexcept {
                              return lhs.m_population_m > rhs.m_population_m;
                          });

        AfricaDemographicsDataset dataset;
        dataset.m_is_live = true;
        dataset.m_countries.reserve(TOP_AFRICA_COUNT);
        dataset.m_population_millions.reserve(TOP_AFRICA_COUNT);
        dataset.m_area_100k_sq_km.reserve(TOP_AFRICA_COUNT);

        for (std::size_t rev = 0U; rev < TOP_AFRICA_COUNT; ++rev) {
            const std::size_t IDX = (TOP_AFRICA_COUNT - 1U) - rev;
            const CountryMetricRow &row = rows.at(IDX);
            dataset.m_countries.push_back(row.m_name);
            dataset.m_population_millions.push_back(row.m_population_m);
            dataset.m_area_100k_sq_km.push_back(row.m_area_100k);
        }
        return dataset;
    } catch (...) {
        return std::unexpected(ApiError::JSON_PARSE_FAILED);
    }
}

[[nodiscard]] std::string FormatIsoDateShort(std::string_view iso_date) {
    if (iso_date.size() >= 10U) {
        return std::string{iso_date.substr(5U, 5U)};
    }
    return std::string{iso_date};
}

[[nodiscard]] auto ParseOpenMeteoDailyComboJson(const std::string &json_payload)
    -> std::expected<NairobiHydroComboDataset, ApiError> {
    try {
        std::istringstream stream{json_payload};
        boost::property_tree::ptree root;
        boost::property_tree::read_json(stream, root);

        const auto TIME_NODE = root.get_child_optional("daily.time");
        const auto PRECIP_NODE = root.get_child_optional("daily.precipitation_sum");
        const auto TMAX_NODE = root.get_child_optional("daily.temperature_2m_max");
        if (!TIME_NODE.has_value() || !PRECIP_NODE.has_value() || !TMAX_NODE.has_value()) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }

        NairobiHydroComboDataset dataset;
        dataset.m_is_live = true;

        for (const auto &[KEY_STR, VAL_TREE] : *TIME_NODE) {
            static_cast<void>(KEY_STR);
            const auto DATE_OPT = VAL_TREE.get_value_optional<std::string>();
            if (DATE_OPT.has_value()) {
                dataset.m_dates.push_back(FormatIsoDateShort(*DATE_OPT));
            }
        }

        for (const auto &[KEY_STR, VAL_TREE] : *PRECIP_NODE) {
            static_cast<void>(KEY_STR);
            const auto VAL_OPT = VAL_TREE.get_value_optional<double>();
            dataset.m_precipitation_mm.push_back(
                (VAL_OPT.has_value() && std::isfinite(*VAL_OPT)) ? *VAL_OPT : 0.0);
        }

        for (const auto &[KEY_STR, VAL_TREE] : *TMAX_NODE) {
            static_cast<void>(KEY_STR);
            const auto VAL_OPT = VAL_TREE.get_value_optional<double>();
            if (VAL_OPT.has_value() && std::isfinite(*VAL_OPT)) {
                dataset.m_max_temp_c.push_back(*VAL_OPT);
            }
        }

        const std::size_t VALID_COUNT = std::min({
            dataset.m_dates.size(),
            dataset.m_precipitation_mm.size(),
            dataset.m_max_temp_c.size(),
        });
        if (VALID_COUNT == 0U) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }

        dataset.m_dates.resize(VALID_COUNT);
        dataset.m_precipitation_mm.resize(VALID_COUNT);
        dataset.m_max_temp_c.resize(VALID_COUNT);
        return dataset;
    } catch (...) {
        return std::unexpected(ApiError::JSON_PARSE_FAILED);
    }
}

[[nodiscard]] std::string FormatUnixTimestampUtcShort(long long unix_sec) {
    const auto RAW_TIME = static_cast<std::time_t>(unix_sec);
    std::tm utc_tm{};
#if defined(_WIN32)
    gmtime_s(&utc_tm, &RAW_TIME);
#else
    gmtime_r(&RAW_TIME, &utc_tm);
#endif
    return std::format("{:02d}-{:02d}", utc_tm.tm_mon + 1, utc_tm.tm_mday);
}

[[nodiscard]] std::optional<kernel::OhlcSample> ParseSingleKrakenCandle(
    const boost::property_tree::ptree &candle_array) {
    long long timestamp_sec = 0LL;
    double open_px = 0.0;
    double high_px = 0.0;
    double low_px = 0.0;
    double close_px = 0.0;
    std::size_t elem_idx = 0U;

    for (const auto &[ELEM_KEY, ELEM_VAL] : candle_array) {
        static_cast<void>(ELEM_KEY);
        if (elem_idx == 0U) {
            const auto TS_OPT = ELEM_VAL.get_value_optional<long long>();
            if (!TS_OPT.has_value()) {
                return std::nullopt;
            }
            timestamp_sec = *TS_OPT;
        } else if (elem_idx == 1U) {
            const auto VAL_OPT = ELEM_VAL.get_value_optional<double>();
            if (!VAL_OPT.has_value()) {
                return std::nullopt;
            }
            open_px = *VAL_OPT;
        } else if (elem_idx == 2U) {
            const auto VAL_OPT = ELEM_VAL.get_value_optional<double>();
            if (!VAL_OPT.has_value()) {
                return std::nullopt;
            }
            high_px = *VAL_OPT;
        } else if (elem_idx == 3U) {
            const auto VAL_OPT = ELEM_VAL.get_value_optional<double>();
            if (!VAL_OPT.has_value()) {
                return std::nullopt;
            }
            low_px = *VAL_OPT;
        } else if (elem_idx == 4U) {
            const auto VAL_OPT = ELEM_VAL.get_value_optional<double>();
            if (!VAL_OPT.has_value()) {
                return std::nullopt;
            }
            close_px = *VAL_OPT;
            break;
        }
        ++elem_idx;
    }

    if (elem_idx < 4U) {
        return std::nullopt;
    }

    kernel::OhlcSample sample;
    sample.m_open = open_px;
    sample.m_high = high_px;
    sample.m_low = low_px;
    sample.m_close = close_px;
    sample.m_label = FormatUnixTimestampUtcShort(timestamp_sec);
    if (!sample.IsValid()) {
        return std::nullopt;
    }
    return sample;
}

[[nodiscard]] auto ParseKrakenOhlcJson(const std::string &json_payload)
    -> std::expected<BitcoinOhlcDataset, ApiError> {
    try {
        std::istringstream stream{json_payload};
        boost::property_tree::ptree root;
        boost::property_tree::read_json(stream, root);

        const auto RESULT_NODE = root.get_child_optional("result");
        if (!RESULT_NODE.has_value()) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }

        const boost::property_tree::ptree *candles_node = nullptr;
        for (const auto &[PAIR_KEY, PAIR_TREE] : *RESULT_NODE) {
            if (PAIR_KEY != "last" && !PAIR_TREE.empty()) {
                candles_node = &PAIR_TREE;
                break;
            }
        }
        if (candles_node == nullptr) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }

        std::vector<kernel::OhlcSample> all_candles;
        all_candles.reserve(candles_node->size());
        for (const auto &[ROW_KEY, ROW_TREE] : *candles_node) {
            static_cast<void>(ROW_KEY);
            const auto PARSED_BAR = ParseSingleKrakenCandle(ROW_TREE);
            if (PARSED_BAR.has_value()) {
                all_candles.push_back(*PARSED_BAR);
            }
        }

        if (all_candles.empty()) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }

        const std::size_t START_OFFSET =
            (all_candles.size() > MAX_CANDLE_BARS) ? (all_candles.size() - MAX_CANDLE_BARS) : 0U;
        BitcoinOhlcDataset dataset;
        dataset.m_is_live = true;
        dataset.m_candles.assign(all_candles.begin() + static_cast<std::ptrdiff_t>(START_OFFSET),
                                 all_candles.end());
        return dataset;
    } catch (...) {
        return std::unexpected(ApiError::JSON_PARSE_FAILED);
    }
}

[[nodiscard]] auto ParseCoinGeckoDominanceJson(const std::string &json_payload)
    -> std::expected<CryptoDominanceDataset, ApiError> {
    try {
        std::istringstream stream{json_payload};
        boost::property_tree::ptree root;
        boost::property_tree::read_json(stream, root);

        const auto CAP_PCT_NODE = root.get_child_optional("data.market_cap_percentage");
        if (!CAP_PCT_NODE.has_value()) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }

        const std::array<std::pair<std::string_view, std::string_view>, 5> TRACKED_ASSETS{{
            {"btc", "Bitcoin (BTC)"},
            {"eth", "Ethereum (ETH)"},
            {"usdt", "Tether (USDT)"},
            {"sol", "Solana (SOL)"},
            {"bnb", "BNB Chain (BNB)"},
        }};

        CryptoDominanceDataset dataset;
        dataset.m_is_live = true;
        double tracked_sum = 0.0;

        for (std::size_t idx = 0U; idx < TRACKED_ASSETS.size(); ++idx) {
            const auto &[KEY_STR, DISPLAY_NAME] = TRACKED_ASSETS.at(idx);
            const double PCT_VAL = CAP_PCT_NODE->get<double>(std::string{KEY_STR}, 0.0);
            if (std::isfinite(PCT_VAL) && (PCT_VAL > 0.1)) {
                dataset.m_slices.push_back(MarketShareSliceRow{
                    .m_asset_label = std::string{DISPLAY_NAME},
                    .m_dominance_pct = PCT_VAL,
                    .m_exploded = (idx == 0U),
                });
                tracked_sum += PCT_VAL;
            }
        }

        const double OTHERS_PCT = std::max(0.0, 100.0 - tracked_sum);
        if (OTHERS_PCT > 0.1) {
            dataset.m_slices.push_back(MarketShareSliceRow{
                .m_asset_label = "Other Altcoins",
                .m_dominance_pct = OTHERS_PCT,
                .m_exploded = false,
            });
        }

        if (dataset.m_slices.size() < 3U) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }
        return dataset;
    } catch (...) {
        return std::unexpected(ApiError::JSON_PARSE_FAILED);
    }
}

[[nodiscard]] auto ParseUsgsHistogramJson(const std::string &json_payload)
    -> std::expected<SeismicMagnitudeHistogramDataset, ApiError> {
    try {
        std::istringstream stream{json_payload};
        boost::property_tree::ptree root;
        boost::property_tree::read_json(stream, root);

        const auto FEATURES_NODE = root.get_child_optional("features");
        if (!FEATURES_NODE.has_value()) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }

        SeismicMagnitudeHistogramDataset dataset;
        dataset.m_is_live = true;

        for (const auto &[KEY_STR, FEATURE_TREE] : *FEATURES_NODE) {
            static_cast<void>(KEY_STR);
            const auto MAG_OPT = FEATURE_TREE.get_optional<double>("properties.mag");
            if (MAG_OPT.has_value() && std::isfinite(*MAG_OPT) && (*MAG_OPT >= -1.0)) {
                dataset.m_magnitudes_mw.push_back(*MAG_OPT);
            }
        }

        if (dataset.m_magnitudes_mw.size() < 12U) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }
        return dataset;
    } catch (...) {
        return std::unexpected(ApiError::JSON_PARSE_FAILED);
    }
}

[[nodiscard]] std::vector<std::string> BuildStandardHourLabels() {
    std::vector<std::string> labels;
    labels.reserve(MATRIX_HOURS);
    for (const std::size_t HOUR_IDX : std::views::iota(0UZ, MATRIX_HOURS)) {
        labels.push_back(std::format("{:02d}h", HOUR_IDX));
    }
    return labels;
}

[[nodiscard]] auto ParseOpenMeteoThermalMatrixJson(const std::string &json_payload)
    -> std::expected<NairobiThermalMatrixDataset, ApiError> {
    try {
        std::istringstream stream{json_payload};
        boost::property_tree::ptree root;
        boost::property_tree::read_json(stream, root);

        const auto TIME_NODE = root.get_child_optional("hourly.time");
        const auto TEMP_NODE = root.get_child_optional("hourly.temperature_2m");
        if (!TIME_NODE.has_value() || !TEMP_NODE.has_value()) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }

        std::vector<std::string> timestamps;
        timestamps.reserve(MATRIX_DAYS * MATRIX_HOURS);
        for (const auto &[KEY_STR, VAL_TREE] : *TIME_NODE) {
            static_cast<void>(KEY_STR);
            const auto TS_OPT = VAL_TREE.get_value_optional<std::string>();
            if (TS_OPT.has_value()) {
                timestamps.push_back(*TS_OPT);
            }
        }

        std::vector<double> temps;
        temps.reserve(MATRIX_DAYS * MATRIX_HOURS);
        for (const auto &[KEY_STR, VAL_TREE] : *TEMP_NODE) {
            static_cast<void>(KEY_STR);
            const auto VAL_OPT = VAL_TREE.get_value_optional<double>();
            if (VAL_OPT.has_value() && std::isfinite(*VAL_OPT)) {
                temps.push_back(*VAL_OPT);
            }
        }

        constexpr std::size_t EXPECTED_CELLS = MATRIX_DAYS * MATRIX_HOURS;
        if ((temps.size() < EXPECTED_CELLS) || (timestamps.size() < EXPECTED_CELLS)) {
            return std::unexpected(ApiError::JSON_PARSE_FAILED);
        }
        temps.resize(EXPECTED_CELLS);

        NairobiThermalMatrixDataset dataset;
        dataset.m_is_live = true;
        dataset.m_rows = MATRIX_DAYS;
        dataset.m_cols = MATRIX_HOURS;
        dataset.m_hour_labels = BuildStandardHourLabels();
        dataset.m_temperatures_c = std::move(temps);
        dataset.m_day_labels.reserve(MATRIX_DAYS);

        for (const std::size_t DAY_IDX : std::views::iota(0UZ, MATRIX_DAYS)) {
            const std::size_t SLOT_IDX = DAY_IDX * MATRIX_HOURS;
            dataset.m_day_labels.push_back(FormatIsoDateShort(timestamps.at(SLOT_IDX)));
        }
        return dataset;
    } catch (...) {
        return std::unexpected(ApiError::JSON_PARSE_FAILED);
    }
}

}  // namespace

void LiveApiClient::FetchKisumuWeather(std::function<void(WeatherForecastDataset)> on_ready) {
    if (!on_ready) {
        return;
    }
    DispatchJsonGetRequest(OPEN_METEO_KISUMU_URL,
                           [callback =
                                std::move(on_ready)](std::expected<std::string, ApiError> payload) {
                               if (payload.has_value()) {
                                   auto parsed = ParseOpenMeteoJson(*payload);
                                   if (parsed.has_value()) {
                                       callback(std::move(*parsed));
                                       return;
                                   }
                               }
                               callback(BuildFallbackWeatherDataset());
                           });
}

void LiveApiClient::FetchUsgsEarthquakes(std::function<void(SeismicClusterDataset)> on_ready) {
    if (!on_ready) {
        return;
    }
    DispatchJsonGetRequest(USGS_ALL_DAY_URL,
                           [callback =
                                std::move(on_ready)](std::expected<std::string, ApiError> payload) {
                               if (payload.has_value()) {
                                   auto parsed = ParseUsgsGeoJson(*payload);
                                   if (parsed.has_value()) {
                                       callback(std::move(*parsed));
                                       return;
                                   }
                               }
                               callback(BuildFallbackSeismicDataset());
                           });
}

void LiveApiClient::FetchEastAfricaGdp(std::function<void(EastAfricaGdpDataset)> on_ready) {
    if (!on_ready) {
        return;
    }
    DispatchJsonGetRequest(WORLD_BANK_EA_GDP_URL,
                           [callback =
                                std::move(on_ready)](std::expected<std::string, ApiError> payload) {
                               if (payload.has_value()) {
                                   auto parsed = ParseWorldBankGdpJson(*payload);
                                   if (parsed.has_value()) {
                                       callback(std::move(*parsed));
                                       return;
                                   }
                               }
                               callback(BuildFallbackEastAfricaGdpDataset());
                           });
}

void LiveApiClient::FetchAfricaDemographics(
    std::function<void(AfricaDemographicsDataset)> on_ready) {
    if (!on_ready) {
        return;
    }
    DispatchJsonGetRequest(REST_COUNTRIES_AFRICA_URL,
                           [callback =
                                std::move(on_ready)](std::expected<std::string, ApiError> payload) {
                               if (payload.has_value()) {
                                   auto parsed = ParseRestCountriesJson(*payload);
                                   if (parsed.has_value()) {
                                       callback(std::move(*parsed));
                                       return;
                                   }
                               }
                               callback(BuildFallbackAfricaDemographicsDataset());
                           });
}

void LiveApiClient::FetchNairobiHydroCombo(std::function<void(NairobiHydroComboDataset)> on_ready) {
    if (!on_ready) {
        return;
    }
    DispatchJsonGetRequest(OPEN_METEO_NAIROBI_DAILY_URL,
                           [callback =
                                std::move(on_ready)](std::expected<std::string, ApiError> payload) {
                               if (payload.has_value()) {
                                   auto parsed = ParseOpenMeteoDailyComboJson(*payload);
                                   if (parsed.has_value()) {
                                       callback(std::move(*parsed));
                                       return;
                                   }
                               }
                               callback(BuildFallbackNairobiHydroComboDataset());
                           });
}

void LiveApiClient::FetchBitcoinOhlc(std::function<void(BitcoinOhlcDataset)> on_ready) {
    if (!on_ready) {
        return;
    }
    DispatchJsonGetRequest(KRAKEN_BTC_OHLC_URL,
                           [callback =
                                std::move(on_ready)](std::expected<std::string, ApiError> payload) {
                               if (payload.has_value()) {
                                   auto parsed = ParseKrakenOhlcJson(*payload);
                                   if (parsed.has_value()) {
                                       callback(std::move(*parsed));
                                       return;
                                   }
                               }
                               callback(BuildFallbackBitcoinOhlcDataset());
                           });
}

void LiveApiClient::FetchCryptoDominance(std::function<void(CryptoDominanceDataset)> on_ready) {
    if (!on_ready) {
        return;
    }
    DispatchJsonGetRequest(COINGECKO_GLOBAL_URL,
                           [callback =
                                std::move(on_ready)](std::expected<std::string, ApiError> payload) {
                               if (payload.has_value()) {
                                   auto parsed = ParseCoinGeckoDominanceJson(*payload);
                                   if (parsed.has_value()) {
                                       callback(std::move(*parsed));
                                       return;
                                   }
                               }
                               callback(BuildFallbackCryptoDominanceDataset());
                           });
}

void LiveApiClient::FetchSeismicMagnitudeHistogram(
    std::function<void(SeismicMagnitudeHistogramDataset)> on_ready) {
    if (!on_ready) {
        return;
    }
    DispatchJsonGetRequest(USGS_ALL_DAY_URL,
                           [callback =
                                std::move(on_ready)](std::expected<std::string, ApiError> payload) {
                               if (payload.has_value()) {
                                   auto parsed = ParseUsgsHistogramJson(*payload);
                                   if (parsed.has_value()) {
                                       callback(std::move(*parsed));
                                       return;
                                   }
                               }
                               callback(BuildFallbackSeismicHistogramDataset());
                           });
}

void LiveApiClient::FetchNairobiThermalMatrix(
    std::function<void(NairobiThermalMatrixDataset)> on_ready) {
    if (!on_ready) {
        return;
    }
    DispatchJsonGetRequest(OPEN_METEO_NAIROBI_MATRIX_URL,
                           [callback =
                                std::move(on_ready)](std::expected<std::string, ApiError> payload) {
                               if (payload.has_value()) {
                                   auto parsed = ParseOpenMeteoThermalMatrixJson(*payload);
                                   if (parsed.has_value()) {
                                       callback(std::move(*parsed));
                                       return;
                                   }
                               }
                               callback(BuildFallbackNairobiThermalMatrixDataset());
                           });
}

WeatherForecastDataset LiveApiClient::BuildFallbackWeatherDataset() {
    constexpr std::size_t SAMPLE_HOURS = 72U;
    constexpr double TWO_PI = 6.283185307179586;

    WeatherForecastDataset dataset;
    dataset.m_is_live = false;
    dataset.m_temperature_c.reserve(SAMPLE_HOURS);
    dataset.m_humidity_pct.reserve(SAMPLE_HOURS);

    for (const std::size_t HOUR_IDX : std::views::iota(0UZ, SAMPLE_HOURS)) {
        const auto HOUR_F = static_cast<double>(HOUR_IDX);
        const double PHASE = (HOUR_F / 24.0) * TWO_PI;
        const double TEMP_VAL =
            25.4 + (4.3 * std::sin(PHASE - 1.4)) + (0.6 * std::cos(PHASE * 2.0));
        const double HUMID_VAL = 64.0 - (14.5 * std::sin(PHASE - 1.4));

        dataset.m_temperature_c.push_back(ds::DataPoint2D{
            .m_x = HOUR_F,
            .m_y = TEMP_VAL,
        });
        dataset.m_humidity_pct.push_back(ds::DataPoint2D{
            .m_x = HOUR_F,
            .m_y = HUMID_VAL,
        });
    }
    return dataset;
}

SeismicClusterDataset LiveApiClient::BuildFallbackSeismicDataset() {
    constexpr std::array<ds::DataPoint2D, 18> FALLBACK_POINTS{
        ds::DataPoint2D{.m_x = 8.4, .m_y = 2.1},
        ds::DataPoint2D{.m_x = 12.0, .m_y = 3.4},
        ds::DataPoint2D{.m_x = 18.5, .m_y = 4.2},
        ds::DataPoint2D{.m_x = 27.3, .m_y = 2.9},
        ds::DataPoint2D{.m_x = 35.0, .m_y = 5.1},
        ds::DataPoint2D{.m_x = 48.2, .m_y = 3.8},
        ds::DataPoint2D{.m_x = 62.7, .m_y = 4.6},
        ds::DataPoint2D{.m_x = 88.0, .m_y = 4.1},
        ds::DataPoint2D{.m_x = 115.4, .m_y = 4.7},
        ds::DataPoint2D{.m_x = 148.2, .m_y = 3.9},
        ds::DataPoint2D{.m_x = 192.6, .m_y = 5.3},
        ds::DataPoint2D{.m_x = 240.0, .m_y = 4.4},
        ds::DataPoint2D{.m_x = 285.5, .m_y = 4.9},
        ds::DataPoint2D{.m_x = 340.2, .m_y = 4.5},
        ds::DataPoint2D{.m_x = 415.0, .m_y = 5.2},
        ds::DataPoint2D{.m_x = 490.8, .m_y = 4.8},
        ds::DataPoint2D{.m_x = 562.4, .m_y = 5.6},
        ds::DataPoint2D{.m_x = 610.0, .m_y = 5.0},
    };

    SeismicClusterDataset dataset;
    dataset.m_is_live = false;
    for (const ds::DataPoint2D &point : FALLBACK_POINTS) {
        ClassifyQuakeSample(point.m_x, point.m_y, dataset);
    }
    return dataset;
}

EastAfricaGdpDataset LiveApiClient::BuildFallbackEastAfricaGdpDataset() {
    EastAfricaGdpDataset dataset;
    dataset.m_years = {"2020", "2021", "2022", "2023", "2024"};
    dataset.m_kenya_pct = {-0.27, 7.59, 4.86, 5.56, 4.65};
    dataset.m_uganda_pct = {2.95, 3.54, 4.65, 5.34, 6.02};
    dataset.m_tanzania_pct = {1.99, 4.28, 4.56, 5.08, 5.45};
    dataset.m_rwanda_pct = {-3.36, 10.88, 8.16, 8.24, 8.90};
    dataset.m_is_live = false;
    return dataset;
}

AfricaDemographicsDataset LiveApiClient::BuildFallbackAfricaDemographicsDataset() {
    AfricaDemographicsDataset dataset;
    dataset.m_countries = {
        "Kenya",
        "South Africa",
        "Tanzania",
        "DR Congo",
        "Egypt",
        "Ethiopia",
        "Nigeria",
    };
    dataset.m_population_millions = {55.1, 60.4, 67.4, 102.3, 112.7, 126.5, 223.8};
    dataset.m_area_100k_sq_km = {58.0, 122.1, 94.5, 234.5, 100.2, 110.4, 92.4};
    dataset.m_is_live = false;
    return dataset;
}

NairobiHydroComboDataset LiveApiClient::BuildFallbackNairobiHydroComboDataset() {
    NairobiHydroComboDataset dataset;
    dataset.m_dates = {"11-26", "11-27", "11-28", "11-29", "11-30", "12-01", "12-02"};
    dataset.m_precipitation_mm = {6.4, 14.2, 21.8, 9.5, 2.1, 4.8, 11.6};
    dataset.m_max_temp_c = {24.8, 23.1, 21.6, 23.9, 26.2, 25.7, 24.0};
    dataset.m_is_live = false;
    return dataset;
}

BitcoinOhlcDataset LiveApiClient::BuildFallbackBitcoinOhlcDataset() {
    const std::array<kernel::OhlcSample, 24> FALLBACK_CANDLES{
        kernel::OhlcSample{.m_open = 88200.0,
                           .m_high = 89950.0,
                           .m_low = 87600.0,
                           .m_close = 89450.0,
                           .m_label = "11-03"},
        kernel::OhlcSample{.m_open = 89450.0,
                           .m_high = 91100.0,
                           .m_low = 88900.0,
                           .m_close = 90620.0,
                           .m_label = "11-04"},
        kernel::OhlcSample{.m_open = 90620.0,
                           .m_high = 91200.0,
                           .m_low = 89100.0,
                           .m_close = 89480.0,
                           .m_label = "11-05"},
        kernel::OhlcSample{.m_open = 89480.0,
                           .m_high = 90300.0,
                           .m_low = 88150.0,
                           .m_close = 88510.0,
                           .m_label = "11-06"},
        kernel::OhlcSample{.m_open = 88510.0,
                           .m_high = 91800.0,
                           .m_low = 88300.0,
                           .m_close = 91420.0,
                           .m_label = "11-07"},
        kernel::OhlcSample{.m_open = 91420.0,
                           .m_high = 93400.0,
                           .m_low = 90950.0,
                           .m_close = 92890.0,
                           .m_label = "11-08"},
        kernel::OhlcSample{.m_open = 92890.0,
                           .m_high = 94150.0,
                           .m_low = 92100.0,
                           .m_close = 93740.0,
                           .m_label = "11-09"},
        kernel::OhlcSample{.m_open = 93740.0,
                           .m_high = 94300.0,
                           .m_low = 91600.0,
                           .m_close = 92110.0,
                           .m_label = "11-10"},
        kernel::OhlcSample{.m_open = 92110.0,
                           .m_high = 92950.0,
                           .m_low = 90400.0,
                           .m_close = 90880.0,
                           .m_label = "11-11"},
        kernel::OhlcSample{.m_open = 90880.0,
                           .m_high = 93600.0,
                           .m_low = 90500.0,
                           .m_close = 93120.0,
                           .m_label = "11-12"},
        kernel::OhlcSample{.m_open = 93120.0,
                           .m_high = 95400.0,
                           .m_low = 92800.0,
                           .m_close = 94950.0,
                           .m_label = "11-13"},
        kernel::OhlcSample{.m_open = 94950.0,
                           .m_high = 96800.0,
                           .m_low = 94200.0,
                           .m_close = 96180.0,
                           .m_label = "11-14"},
        kernel::OhlcSample{.m_open = 96180.0,
                           .m_high = 96500.0,
                           .m_low = 93900.0,
                           .m_close = 94340.0,
                           .m_label = "11-15"},
        kernel::OhlcSample{.m_open = 94340.0,
                           .m_high = 95200.0,
                           .m_low = 92750.0,
                           .m_close = 93210.0,
                           .m_label = "11-16"},
        kernel::OhlcSample{.m_open = 93210.0,
                           .m_high = 95900.0,
                           .m_low = 93000.0,
                           .m_close = 95480.0,
                           .m_label = "11-17"},
        kernel::OhlcSample{.m_open = 95480.0,
                           .m_high = 97850.0,
                           .m_low = 95100.0,
                           .m_close = 97320.0,
                           .m_label = "11-18"},
        kernel::OhlcSample{.m_open = 97320.0,
                           .m_high = 98900.0,
                           .m_low = 96700.0,
                           .m_close = 98410.0,
                           .m_label = "11-19"},
        kernel::OhlcSample{.m_open = 98410.0,
                           .m_high = 99200.0,
                           .m_low = 96200.0,
                           .m_close = 96890.0,
                           .m_label = "11-20"},
        kernel::OhlcSample{.m_open = 96890.0,
                           .m_high = 97400.0,
                           .m_low = 94800.0,
                           .m_close = 95320.0,
                           .m_label = "11-21"},
        kernel::OhlcSample{.m_open = 95320.0,
                           .m_high = 97650.0,
                           .m_low = 95050.0,
                           .m_close = 97190.0,
                           .m_label = "11-22"},
        kernel::OhlcSample{.m_open = 97190.0,
                           .m_high = 99600.0,
                           .m_low = 96900.0,
                           .m_close = 99120.0,
                           .m_label = "11-23"},
        kernel::OhlcSample{.m_open = 99120.0,
                           .m_high = 101400.0,
                           .m_low = 98800.0,
                           .m_close = 100850.0,
                           .m_label = "11-24"},
        kernel::OhlcSample{.m_open = 100850.0,
                           .m_high = 101950.0,
                           .m_low = 99100.0,
                           .m_close = 99640.0,
                           .m_label = "11-25"},
        kernel::OhlcSample{.m_open = 99640.0,
                           .m_high = 102300.0,
                           .m_low = 99400.0,
                           .m_close = 101780.0,
                           .m_label = "11-26"},
    };

    BitcoinOhlcDataset dataset;
    dataset.m_is_live = false;
    dataset.m_candles.assign(FALLBACK_CANDLES.begin(), FALLBACK_CANDLES.end());
    return dataset;
}

CryptoDominanceDataset LiveApiClient::BuildFallbackCryptoDominanceDataset() {
    CryptoDominanceDataset dataset;
    dataset.m_is_live = false;
    dataset.m_slices = {
        MarketShareSliceRow{.m_asset_label = "Bitcoin (BTC)",
                            .m_dominance_pct = 54.8,
                            .m_exploded = true},
        MarketShareSliceRow{.m_asset_label = "Ethereum (ETH)",
                            .m_dominance_pct = 13.4,
                            .m_exploded = false},
        MarketShareSliceRow{.m_asset_label = "Tether (USDT)",
                            .m_dominance_pct = 6.2,
                            .m_exploded = false},
        MarketShareSliceRow{.m_asset_label = "Solana (SOL)",
                            .m_dominance_pct = 4.5,
                            .m_exploded = false},
        MarketShareSliceRow{.m_asset_label = "BNB Chain (BNB)",
                            .m_dominance_pct = 3.6,
                            .m_exploded = false},
        MarketShareSliceRow{.m_asset_label = "Other Altcoins",
                            .m_dominance_pct = 17.5,
                            .m_exploded = false},
    };
    return dataset;
}

SeismicMagnitudeHistogramDataset LiveApiClient::BuildFallbackSeismicHistogramDataset() {
    SeismicMagnitudeHistogramDataset dataset;
    dataset.m_is_live = false;
    dataset.m_magnitudes_mw = {
        0.6, 0.8, 0.9, 1.0, 1.1, 1.1, 1.2, 1.2, 1.3, 1.3, 1.4, 1.4, 1.4, 1.5, 1.5,
        1.5, 1.6, 1.6, 1.6, 1.7, 1.7, 1.7, 1.8, 1.8, 1.8, 1.9, 1.9, 1.9, 2.0, 2.0,
        2.0, 2.1, 2.1, 2.1, 2.2, 2.2, 2.3, 2.3, 2.4, 2.4, 2.5, 2.5, 2.6, 2.6, 2.7,
        2.8, 2.8, 2.9, 3.0, 3.1, 3.2, 3.3, 3.4, 3.5, 3.7, 3.9, 4.1, 4.3, 4.6, 5.1,
    };
    return dataset;
}

NairobiThermalMatrixDataset LiveApiClient::BuildFallbackNairobiThermalMatrixDataset() {
    constexpr double TWO_PI = 6.283185307179586;

    NairobiThermalMatrixDataset dataset;
    dataset.m_is_live = false;
    dataset.m_rows = MATRIX_DAYS;
    dataset.m_cols = MATRIX_HOURS;
    dataset.m_day_labels = {"11-26", "11-27", "11-28", "11-29", "11-30", "12-01", "12-02"};
    dataset.m_hour_labels = BuildStandardHourLabels();
    dataset.m_temperatures_c.reserve(MATRIX_DAYS * MATRIX_HOURS);

    for (const std::size_t DAY_IDX : std::views::iota(0UZ, MATRIX_DAYS)) {
        const auto DAY_F = static_cast<double>(DAY_IDX);
        const double SYNOPTIC_OFFSET = 1.35 * std::sin((DAY_F / 7.0) * TWO_PI + 0.4);
        for (const std::size_t HOUR_IDX : std::views::iota(0UZ, MATRIX_HOURS)) {
            const auto HOUR_F = static_cast<double>(HOUR_IDX);
            // Nairobi equatorial highlands: cool ~13 C dawn (05h), warm ~25 C afternoon (14h)
            const double DIURNAL =
                18.8 - (5.6 * std::cos(((HOUR_F - 5.0) / 24.0) * TWO_PI)) + SYNOPTIC_OFFSET;
            dataset.m_temperatures_c.push_back(DIURNAL);
        }
    }
    return dataset;
}

}  // namespace chartplus::showcase
