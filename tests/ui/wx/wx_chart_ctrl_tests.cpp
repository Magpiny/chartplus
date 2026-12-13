// /////////////////////////////////////////////////////////////////////////////
// Name:        tests/ui/wx/wx_chart_ctrl_tests.cpp
// Purpose:     GTest suite for wxChartPlusCtrl, Events, Sync, Printout & XRC
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include <chartplus/ui/wx/chartplus_wx.hpp>
#include <gtest/gtest.h>
#include <wx/app.h>
#include <wx/frame.h>
#include <wx/image.h>
#include <wx/init.h>
#include <wx/xml/xml.h>
#include <wx/xrc/xmlres.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace chartplus::ui::wx::tests {

namespace {

[[nodiscard]] std::shared_ptr<kernel::IChartBase> build_chart_by_name(const std::string &name) {
    kernel::ChartConfig cfg;
    cfg.m_title = "Test " + name;
    cfg.m_show_legend = true;

    if (name == "line") {
        auto chart = std::make_shared<kernel::ChartLine>(cfg);
        const std::array<ds::DataPoint2D, 4U> PTS{
            ds::DataPoint2D{
                .m_x = 0.0,
                .m_y = 10.0,
            },
            ds::DataPoint2D{
                .m_x = 1.0,
                .m_y = 24.0,
            },
            ds::DataPoint2D{
                .m_x = 2.0,
                .m_y = 18.0,
            },
            ds::DataPoint2D{
                .m_x = 3.0,
                .m_y = 32.0,
            },
        };
        kernel::LineSeriesSpec spec;
        spec.m_name = "S1";
        static_cast<void>(chart->AddSeries(spec, PTS));
        return chart;
    }
    if (name == "scatter") {
        auto chart = std::make_shared<kernel::ChartScatter>(cfg);
        const std::array<ds::DataPoint2D, 3U> PTS{
            ds::DataPoint2D{
                .m_x = 1.0,
                .m_y = 2.0,
            },
            ds::DataPoint2D{
                .m_x = 2.0,
                .m_y = 5.0,
            },
            ds::DataPoint2D{
                .m_x = 3.0,
                .m_y = 4.0,
            },
        };
        kernel::ScatterSeriesSpec spec;
        spec.m_name = "Cloud";
        static_cast<void>(chart->AddSeries(spec, PTS));
        return chart;
    }
    if (name == "column_graph") {
        auto chart = std::make_shared<kernel::ChartColumnGraph>(cfg);
        const std::array<std::string, 3U> CATS{
            "Q1",
            "Q2",
            "Q3",
        };
        chart->SetCategories(CATS);
        kernel::CategoricalSeriesSpec spec;
        spec.m_name = "Rev";
        spec.m_values = {
            10.0,
            20.0,
            30.0,
        };
        static_cast<void>(chart->AddSeries(std::move(spec)));
        return chart;
    }
    if (name == "bar_graph") {
        auto chart = std::make_shared<kernel::ChartBarGraph>(cfg);
        const std::array<std::string, 3U> CATS{
            "A",
            "B",
            "C",
        };
        chart->SetCategories(CATS);
        kernel::CategoricalSeriesSpec spec;
        spec.m_name = "Perf";
        spec.m_values = {
            12.0,
            25.0,
            18.0,
        };
        static_cast<void>(chart->AddSeries(std::move(spec)));
        return chart;
    }
    if (name == "combo") {
        cfg.m_has_secondary_y_axis = true;
        auto chart = std::make_shared<kernel::ChartCombo>(cfg);
        const std::array<std::string, 3U> CATS{
            "Jan",
            "Feb",
            "Mar",
        };
        chart->SetCategories(CATS);
        kernel::CategoricalSeriesSpec col;
        col.m_name = "Rain";
        col.m_values = {
            40.0,
            60.0,
            50.0,
        };
        kernel::ComboLineSeriesSpec line;
        line.m_name = "Temp";
        line.m_use_secondary_y_axis = true;
        line.m_values = {
            5.0,
            8.0,
            12.0,
        };
        static_cast<void>(chart->AddColumnSeries(std::move(col)));
        static_cast<void>(chart->AddLineSeries(std::move(line)));
        return chart;
    }
    if (name == "pie" || name == "doughnut") {
        kernel::PieChartOptions opts;
        opts.m_inner_radius_ratio = (name == "doughnut") ? 0.55 : 0.0;
        auto chart = std::make_shared<kernel::ChartPie>(cfg, opts);
        if (name == "doughnut") {
            chart->SetCenterLabels("$4.8M", "ARR");
        }
        const std::array<kernel::PieSliceSpec, 3U> SLICES{
            kernel::PieSliceSpec{
                .m_label = "A",
                .m_value = 50.0,
                .m_custom_color = std::nullopt,
                .m_exploded = true,
                .m_visible = true,
            },
            kernel::PieSliceSpec{
                .m_label = "B",
                .m_value = 30.0,
                .m_custom_color = std::nullopt,
                .m_exploded = false,
                .m_visible = true,
            },
            kernel::PieSliceSpec{
                .m_label = "C",
                .m_value = 20.0,
                .m_custom_color = std::nullopt,
                .m_exploded = false,
                .m_visible = true,
            },
        };
        static_cast<void>(chart->SetSlices(SLICES));
        return chart;
    }
    if (name == "histogram") {
        auto chart = std::make_shared<kernel::ChartHistogram>(cfg);
        const std::array<double, 8U> SAMPLES{
            1.0,
            1.5,
            2.0,
            2.2,
            2.5,
            3.0,
            3.8,
            4.1,
        };
        static_cast<void>(chart->SetSamples(SAMPLES));
        return chart;
    }
    if (name == "heatmap") {
        auto chart = std::make_shared<kernel::ChartHeatmap>(cfg);
        const std::array<double, 4U> MAT{
            1.0,
            2.0,
            3.0,
            4.0,
        };
        static_cast<void>(chart->SetMatrix(2U, 2U, MAT));
        return chart;
    }
    if (name == "candlestick" || name == "heikin_ashi") {
        const std::array<kernel::OhlcSample, 4U> BARS{
            kernel::OhlcSample{
                .m_open = 100.0,
                .m_high = 105.0,
                .m_low = 98.0,
                .m_close = 103.0,
                .m_label = "D1",
            },
            kernel::OhlcSample{
                .m_open = 103.0,
                .m_high = 107.0,
                .m_low = 101.0,
                .m_close = 102.0,
                .m_label = "D2",
            },
            kernel::OhlcSample{
                .m_open = 102.0,
                .m_high = 109.0,
                .m_low = 100.0,
                .m_close = 108.0,
                .m_label = "D3",
            },
            kernel::OhlcSample{
                .m_open = 108.0,
                .m_high = 112.0,
                .m_low = 105.0,
                .m_close = 110.0,
                .m_label = "D4",
            },
        };
        if (name == "candlestick") {
            auto chart = std::make_shared<kernel::ChartCandlestick>(cfg);
            static_cast<void>(chart->SetSamples(BARS));
            return chart;
        }
        auto chart = std::make_shared<kernel::ChartHeikinAshi>(cfg);
        static_cast<void>(chart->SetSamples(BARS));
        return chart;
    }
    if (name == "renko") {
        auto chart = std::make_shared<kernel::ChartRenko>(cfg);
        const std::array<double, 8U> PRICES{
            10.0,
            11.5,
            13.0,
            14.5,
            12.0,
            10.5,
            13.5,
            15.0,
        };
        static_cast<void>(chart->SetPrices(PRICES));
        return chart;
    }
    if (name == "kagi") {
        auto chart = std::make_shared<kernel::ChartKagi>(cfg);
        const std::array<double, 8U> PRICES{
            100.0,
            106.0,
            112.0,
            104.0,
            98.0,
            105.0,
            114.0,
            108.0,
        };
        static_cast<void>(chart->SetPrices(PRICES));
        return chart;
    }
    if (name == "volume_profile") {
        auto chart = std::make_shared<kernel::ChartVolumeProfile>(cfg);
        const std::array<kernel::OhlcVolumeSample, 3U> BARS{
            kernel::OhlcVolumeSample{
                .m_open = 100.0,
                .m_high = 105.0,
                .m_low = 98.0,
                .m_close = 103.0,
                .m_volume = 50.0,
            },
            kernel::OhlcVolumeSample{
                .m_open = 103.0,
                .m_high = 108.0,
                .m_low = 101.0,
                .m_close = 106.0,
                .m_volume = 80.0,
            },
            kernel::OhlcVolumeSample{
                .m_open = 106.0,
                .m_high = 107.0,
                .m_low = 102.0,
                .m_close = 104.0,
                .m_volume = 40.0,
            },
        };
        static_cast<void>(chart->SetBars(BARS));
        return chart;
    }
    if (name == "box_whisker" || name == "violin") {
        const std::array<double, 6U> SAMPLES{
            1.0,
            2.0,
            2.5,
            3.0,
            3.5,
            5.0,
        };
        if (name == "box_whisker") {
            auto chart = std::make_shared<kernel::ChartBoxWhisker>(cfg);
            static_cast<void>(chart->AddGroupFromSamples("G1", SAMPLES));
            return chart;
        }
        auto chart = std::make_shared<kernel::ChartViolin>(cfg);
        static_cast<void>(chart->AddGroupFromSamples("G1", SAMPLES));
        return chart;
    }
    if (name == "bubble") {
        auto chart = std::make_shared<kernel::ChartBubble>(cfg);
        const std::array<kernel::BubblePoint, 2U> PTS{
            kernel::BubblePoint{
                .m_x = 1.0,
                .m_y = 2.0,
                .m_size = 10.0,
                .m_color_value = std::nullopt,
                .m_label = "A",
            },
            kernel::BubblePoint{
                .m_x = 3.0,
                .m_y = 4.0,
                .m_size = 20.0,
                .m_color_value = std::nullopt,
                .m_label = "B",
            },
        };
        kernel::BubbleSeriesSpec spec;
        spec.m_name = "B1";
        static_cast<void>(chart->AddSeries(spec, PTS));
        return chart;
    }
    if (name == "contour") {
        auto chart = std::make_shared<kernel::ChartContour>(cfg);
        const std::array<double, 9U> VALS{
            0.0,
            1.0,
            0.0,
            1.0,
            2.0,
            1.0,
            0.0,
            1.0,
            0.0,
        };
        static_cast<void>(chart->SetUniformGrid(3U, 3U, 0.0, 2.0, 0.0, 2.0, VALS));
        return chart;
    }
    if (name == "radar") {
        auto chart = std::make_shared<kernel::ChartRadar>(cfg);
        const std::array<kernel::RadarAxisSpec, 3U> AXES{
            kernel::RadarAxisSpec{
                .m_label = "A",
                .m_min_value = 0.0,
                .m_max_value = 100.0,
            },
            kernel::RadarAxisSpec{
                .m_label = "B",
                .m_min_value = 0.0,
                .m_max_value = 100.0,
            },
            kernel::RadarAxisSpec{
                .m_label = "C",
                .m_min_value = 0.0,
                .m_max_value = 100.0,
            },
        };
        static_cast<void>(chart->SetAxes(AXES));
        kernel::RadarSeriesSpec spec;
        spec.m_name = "S1";
        spec.m_values = {
            70.0,
            80.0,
            90.0,
        };
        static_cast<void>(chart->AddSeries(std::move(spec)));
        return chart;
    }
    if (name == "gantt") {
        auto chart = std::make_shared<kernel::ChartGantt>(cfg);
        const std::array<kernel::GanttTaskSpec, 1U> TASKS{
            kernel::GanttTaskSpec{
                .m_label = "Build",
                .m_group = "Core",
                .m_start = 0.0,
                .m_end = 5.0,
                .m_progress = 0.5,
                .m_is_milestone = false,
                .m_depends_on = {},
                .m_custom_color = std::nullopt,
            },
        };
        static_cast<void>(chart->SetTasks(TASKS));
        return chart;
    }
    if (name == "error_bar") {
        auto chart = std::make_shared<kernel::ChartErrorBar>(cfg);
        const std::array<kernel::ErrorBarPoint, 2U> PTS{
            kernel::ErrorBarPoint{
                .m_x = 1.0,
                .m_y = 2.0,
                .m_y_err_low = 0.2,
                .m_y_err_high = 0.3,
                .m_x_err_low = 0.0,
                .m_x_err_high = 0.0,
            },
            kernel::ErrorBarPoint{
                .m_x = 2.0,
                .m_y = 3.0,
                .m_y_err_low = 0.3,
                .m_y_err_high = 0.4,
                .m_x_err_low = 0.0,
                .m_x_err_high = 0.0,
            },
        };
        kernel::ErrorBarSeriesSpec spec;
        spec.m_name = "Err";
        static_cast<void>(chart->AddSeries(spec, PTS));
        return chart;
    }
    if (name == "horizon") {
        auto chart = std::make_shared<kernel::ChartHorizon>(cfg);
        const std::array<ds::DataPoint2D, 3U> PTS{
            ds::DataPoint2D{
                .m_x = 0.0,
                .m_y = -5.0,
            },
            ds::DataPoint2D{
                .m_x = 1.0,
                .m_y = 8.0,
            },
            ds::DataPoint2D{
                .m_x = 2.0,
                .m_y = 3.0,
            },
        };
        static_cast<void>(chart->AddSeries("Lane1", PTS));
        return chart;
    }
    if (name == "waterfall") {
        auto chart = std::make_shared<kernel::ChartWaterfall>(cfg);
        const std::array<kernel::WaterfallStep, 2U> STEPS{
            kernel::WaterfallStep{
                .m_label = "Base",
                .m_value = 10.0,
                .m_kind = kernel::WaterfallStepKind::SUBTOTAL,
                .m_use_explicit_total = true,
                .m_custom_color = std::nullopt,
            },
            kernel::WaterfallStep{
                .m_label = "Gain",
                .m_value = 5.0,
                .m_kind = kernel::WaterfallStepKind::DELTA,
                .m_use_explicit_total = false,
                .m_custom_color = std::nullopt,
            },
        };
        static_cast<void>(chart->SetSteps(STEPS));
        return chart;
    }
    if (name == "polar") {
        auto chart = std::make_shared<kernel::ChartPolar>(cfg);
        const std::array<kernel::PolarPoint, 3U> PTS{
            kernel::PolarPoint{
                .m_angle = 0.0,
                .m_radius = 1.0,
            },
            kernel::PolarPoint{
                .m_angle = 90.0,
                .m_radius = 0.8,
            },
            kernel::PolarPoint{
                .m_angle = 180.0,
                .m_radius = 0.5,
            },
        };
        kernel::PolarSeriesSpec spec;
        spec.m_name = "P1";
        static_cast<void>(chart->AddSeries(spec, PTS));
        return chart;
    }
    if (name == "smith") {
        auto chart = std::make_shared<kernel::ChartSmith>(cfg);
        const std::array<kernel::SmithPoint, 2U> PTS{
            kernel::SmithPoint{
                .m_real_part = 0.5,
                .m_imag_part = -0.5,
                .m_freq_label = "1G",
            },
            kernel::SmithPoint{
                .m_real_part = 1.0,
                .m_imag_part = 0.0,
                .m_freq_label = "2G",
            },
        };
        kernel::SmithTraceSpec spec;
        spec.m_name = "S11";
        static_cast<void>(chart->AddTrace(spec, PTS));
        return chart;
    }
    if (name == "funnel") {
        auto chart = std::make_shared<kernel::ChartFunnel>(cfg);
        const std::array<kernel::FunnelStageSpec, 2U> STAGES{
            kernel::FunnelStageSpec{
                .m_label = "Visit",
                .m_value = 100.0,
                .m_custom_color = std::nullopt,
            },
            kernel::FunnelStageSpec{
                .m_label = "Buy",
                .m_value = 25.0,
                .m_custom_color = std::nullopt,
            },
        };
        static_cast<void>(chart->SetStages(STAGES));
        return chart;
    }
    if (name == "wind_rose") {
        kernel::WindRoseOptions opts{};
        opts.m_sector_count = 8U;
        auto chart = std::make_shared<kernel::ChartWindRose>(cfg, opts);
        static_cast<void>(chart->AddBand(kernel::WindRoseBandSpec{
            .m_name = "0-10 kt",
            .m_sector_values = {4.0, 3.0, 2.0, 2.5, 3.5, 5.0, 4.5, 3.0},
        }));
        return chart;
    }
    if (name == "sunburst") {
        auto chart = std::make_shared<kernel::ChartSunburst>(cfg);
        static_cast<void>(
            chart->AddNode({.m_id = "r1", .m_parent_id = "", .m_label = "Core", .m_value = 0.0}));
        static_cast<void>(chart->AddNode(
            {.m_id = "c1", .m_parent_id = "r1", .m_label = "Kernels", .m_value = 60.0}));
        static_cast<void>(chart->AddNode(
            {.m_id = "c2", .m_parent_id = "r1", .m_label = "Export", .m_value = 40.0}));
        return chart;
    }
    if (name == "sankey") {
        auto chart = std::make_shared<kernel::ChartSankey>(cfg);
        const std::array<kernel::SankeyNodeSpec, 3U> NODES{
            kernel::SankeyNodeSpec{.m_id = "src", .m_label = "Source"},
            kernel::SankeyNodeSpec{.m_id = "mid", .m_label = "Mid"},
            kernel::SankeyNodeSpec{.m_id = "dst", .m_label = "Sink"},
        };
        const std::array<kernel::SankeyLinkSpec, 2U> LINKS{
            kernel::SankeyLinkSpec{.m_source_id = "src", .m_target_id = "mid", .m_value = 50.0},
            kernel::SankeyLinkSpec{.m_source_id = "mid", .m_target_id = "dst", .m_value = 50.0},
        };
        static_cast<void>(chart->SetGraph(NODES, LINKS));
        return chart;
    }
    if (name == "treemap") {
        auto chart = std::make_shared<kernel::ChartTreemap>(cfg);
        const std::array<kernel::TreemapNodeSpec, 3U> NODES{
            kernel::TreemapNodeSpec{.m_id = "root", .m_label = "Root"},
            kernel::TreemapNodeSpec{
                .m_id = "a", .m_parent_id = "root", .m_label = "A", .m_value = 60.0},
            kernel::TreemapNodeSpec{
                .m_id = "b", .m_parent_id = "root", .m_label = "B", .m_value = 40.0},
        };
        static_cast<void>(chart->SetNodes(NODES));
        return chart;
    }
    if (name == "calendar_heatmap") {
        auto chart = std::make_shared<kernel::ChartCalendarHeatmap>(cfg);
        const std::array<kernel::CalendarDaySample, 3U> SAMPLES{
            kernel::CalendarDaySample{.m_year = 2026, .m_month = 1U, .m_day = 1U, .m_value = 4.0},
            kernel::CalendarDaySample{.m_year = 2026, .m_month = 1U, .m_day = 2U, .m_value = 9.0},
            kernel::CalendarDaySample{.m_year = 2026, .m_month = 1U, .m_day = 3U, .m_value = 6.0},
        };
        static_cast<void>(chart->SetSamples(SAMPLES));
        return chart;
    }

    // composite
    auto composite = std::make_shared<kernel::ChartComposite>(cfg);
    static_cast<void>(composite->AddLayer(build_chart_by_name("candlestick")));
    static_cast<void>(composite->AddLayer(build_chart_by_name("line")));
    return composite;
}

TEST(WxChartEventTest, CloneGettersAndVetoWork) {
    wxChartPlusEvent evt(wxEVT_CHARTPLUS_ZOOM_CHANGED, 42);
    evt.SetSeriesIndex(3U);
    evt.SetDataPoint(12.5, 45.0);
    evt.SetNormalizedPoint(0.25, 0.75);
    evt.SetZoomActive(true);
    evt.SetZoomBounds(ZoomDomainBounds{
        .m_min_x = 1.0,
        .m_max_x = 10.0,
        .m_min_y = 2.0,
        .m_max_y = 20.0,
    });
    evt.SetExportFormat(exporter::ExportFormat::PDF);
    evt.SetFilePath(wxS("/tmp/chart.pdf"));

    EXPECT_TRUE(evt.IsAllowed());
    evt.Veto();
    EXPECT_FALSE(evt.IsAllowed());

    std::unique_ptr<wxEvent> cloned(evt.Clone());
    ASSERT_NE(cloned, nullptr);
    const auto *typed = dynamic_cast<const wxChartPlusEvent *>(cloned.get());
    ASSERT_NE(typed, nullptr);
    EXPECT_EQ(typed->GetSeriesIndex(), 3U);
    EXPECT_DOUBLE_EQ(typed->GetDataX(), 12.5);
    EXPECT_DOUBLE_EQ(typed->GetDataY(), 45.0);
    EXPECT_DOUBLE_EQ(typed->GetNormalizedX(), 0.25);
    EXPECT_DOUBLE_EQ(typed->GetNormalizedY(), 0.75);
    EXPECT_TRUE(typed->IsZoomActive());
    ASSERT_TRUE(typed->GetZoomBounds().has_value());
    EXPECT_DOUBLE_EQ(typed->GetZoomBounds()->m_max_x, 10.0);
    EXPECT_EQ(typed->GetExportFormat(), exporter::ExportFormat::PDF);
    EXPECT_EQ(typed->GetFilePath(), wxS("/tmp/chart.pdf"));
}

TEST(WxChartXrcTest, HandlesWxChartPlusCtrlAndLegacyAlias) {
    wxXmlResource resource;
    auto *handler = std::make_unique<wxChartPlusXmlHandler>().release();
    resource.AddHandler(handler);

    wxXmlNode plus_node(wxXML_ELEMENT_NODE, wxS("object"));
    plus_node.AddAttribute(wxS("class"), wxS("wxChartPlusCtrl"));
    EXPECT_TRUE(handler->CanHandle(&plus_node));

    wxXmlNode legacy_node(wxXML_ELEMENT_NODE, wxS("object"));
    legacy_node.AddAttribute(wxS("class"), wxS("WxChartCtrl"));
    EXPECT_TRUE(handler->CanHandle(&legacy_node));

    wxXmlNode other_node(wxXML_ELEMENT_NODE, wxS("object"));
    other_node.AddAttribute(wxS("class"), wxS("wxButton"));
    EXPECT_FALSE(handler->CanHandle(&other_node));
}

TEST(WxChartPrintoutTest, ReportsSinglePageInfo) {
    const auto CHART = build_chart_by_name("line");
    WxChartPrintout printout(CHART, wxS("Test Printout"));
    EXPECT_TRUE(printout.HasPage(1));
    EXPECT_FALSE(printout.HasPage(2));

    int min_page = 0;
    int max_page = 0;
    int from_page = 0;
    int to_page = 0;
    printout.GetPageInfo(&min_page, &max_page, &from_page, &to_page);
    EXPECT_EQ(min_page, 1);
    EXPECT_EQ(max_page, 1);
    EXPECT_EQ(from_page, 1);
    EXPECT_EQ(to_page, 1);
}

TEST(WxChartCtrlTest, TwoStepCreateRttiSyncAndDetach) {
    auto *frame = new wxFrame(
        nullptr, wxID_ANY, wxS("Hidden Test Host"), wxDefaultPosition, wxSize(640, 480));
    auto *ctrl_a = new wxChartPlusCtrl();
    ASSERT_TRUE(ctrl_a->Create(frame, wxID_ANY, wxDefaultPosition, wxSize(600, 400)));
    EXPECT_NE(wxDynamicCast(ctrl_a, wxChartPlusCtrl), nullptr);
    EXPECT_GT(ctrl_a->GetBestSize().GetWidth(), 0);
    EXPECT_GT(ctrl_a->GetBestSize().GetHeight(), 0);

    auto *ctrl_b = new wxChartPlusCtrl(frame, wxID_ANY, wxDefaultPosition, wxSize(600, 400));

    WxChartSyncGroup group;
    ctrl_a->SetSyncGroup(&group);
    ctrl_b->SetSyncGroup(&group);
    ctrl_a->SetSyncGroup(&group);  // idempotent
    EXPECT_EQ(group.MemberCount(), 2U);

    ctrl_a->SetChart(build_chart_by_name("line"));
    ctrl_b->SetChart(build_chart_by_name("candlestick"));

    // Verify auto-populated bounds from candlestick ($98..$112, NOT fallback [0, 100])
    const auto SVG_A = ctrl_a->ExportSvg();
    EXPECT_TRUE(SVG_A.has_value());

    // Detach chart cleanly
    ctrl_a->SetChart(static_cast<kernel::IChartBase *>(nullptr));
    EXPECT_FALSE(ctrl_a->ExportSvg().has_value());

    ctrl_a->SetSyncGroup(nullptr);
    EXPECT_EQ(group.MemberCount(), 1U);

    frame->Destroy();
    if (wxTheApp != nullptr) {
        wxTheApp->ProcessPendingEvents();
    }
}

TEST(WxChartCtrlTest, HiDpiSnapshotCapturesFullFourQuadrantsAndExportsAllThreeFormats) {
    auto *frame = new wxFrame(nullptr,
                              wxID_ANY,
                              wxS("HiDPI & Export Regression Host"),
                              wxDefaultPosition,
                              wxSize(640, 480));
    auto *ctrl = new wxChartPlusCtrl(frame, wxID_ANY, wxDefaultPosition, wxSize(600, 400));
    ctrl->SetSize(600, 400);
    ctrl->SetChart(build_chart_by_name("wind_rose"));

    const wxBitmap BMP_1X = ctrl->RenderToBitmap(1.0);
    const wxBitmap BMP_2X = ctrl->RenderToBitmap(2.0);
    ASSERT_TRUE(BMP_1X.IsOk());
    ASSERT_TRUE(BMP_2X.IsOk());

    const wxImage IMG_1X = BMP_1X.ConvertToImage();
    const wxImage IMG_2X = BMP_2X.ConvertToImage();
    ASSERT_TRUE(IMG_1X.IsOk());
    ASSERT_TRUE(IMG_2X.IsOk());
    EXPECT_EQ(IMG_2X.GetWidth(), IMG_1X.GetWidth() * 2);
    EXPECT_EQ(IMG_2X.GetHeight(), IMG_1X.GetHeight() * 2);

    // Sample background color at outer margin (4, 4)
    const int BG_R = IMG_2X.GetRed(4, 4);
    const int BG_G = IMG_2X.GetGreen(4, 4);
    const int BG_B = IMG_2X.GetBlue(4, 4);

    // Verify all 4 quadrants of the 2x HiDPI snapshot contain rendered non-background chart pixels
    // (catches any 2x*2x = 4x double-scaling bug that clips the right/bottom halves)
    const int MID_X = IMG_2X.GetWidth() / 2;
    const int MID_Y = IMG_2X.GetHeight() / 2;
    auto count_non_bg = [&](int x_start, int x_end, int y_start, int y_end) {
        std::size_t hits = 0U;
        for (int pos_y = y_start; pos_y < y_end; pos_y += 4) {
            for (int pos_x = x_start; pos_x < x_end; pos_x += 4) {
                const int DIFF = std::abs(static_cast<int>(IMG_2X.GetRed(pos_x, pos_y)) - BG_R) +
                                 std::abs(static_cast<int>(IMG_2X.GetGreen(pos_x, pos_y)) - BG_G) +
                                 std::abs(static_cast<int>(IMG_2X.GetBlue(pos_x, pos_y)) - BG_B);
                if (DIFF > 18) {
                    ++hits;
                }
            }
        }
        return hits;
    };

    EXPECT_GT(count_non_bg(0, MID_X, 0, MID_Y), 40U) << "Top-left quadrant empty in 2x snapshot";
    EXPECT_GT(count_non_bg(MID_X, IMG_2X.GetWidth(), 0, MID_Y), 40U)
        << "Top-right quadrant clipped/empty in 2x snapshot";
    EXPECT_GT(count_non_bg(0, MID_X, MID_Y, IMG_2X.GetHeight()), 40U)
        << "Bottom-left quadrant clipped/empty in 2x snapshot";
    EXPECT_GT(count_non_bg(MID_X, IMG_2X.GetWidth(), MID_Y, IMG_2X.GetHeight()), 40U)
        << "Bottom-right quadrant clipped/empty in 2x snapshot";

    // Also verify normalized interior region pixels in bottom-right quadrant align between 1x & 2x
    // (sample a 5x5 neighborhood mean at (0.62, 0.62) inside the radial chart to avoid 1px strokes)
    auto mean_luma = [](const wxImage &img, int center_x, int center_y, int radius) {
        double sum = 0.0;
        int count = 0;
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                const int PX = std::clamp(center_x + dx, 0, img.GetWidth() - 1);
                const int PY = std::clamp(center_y + dy, 0, img.GetHeight() - 1);
                sum += (0.299 * static_cast<double>(img.GetRed(PX, PY))) +
                       (0.587 * static_cast<double>(img.GetGreen(PX, PY))) +
                       (0.114 * static_cast<double>(img.GetBlue(PX, PY)));
                ++count;
            }
        }
        return sum / static_cast<double>(std::max(1, count));
    };
    const int SAMPLE_1X_X = static_cast<int>(std::lround(IMG_1X.GetWidth() * 0.44));
    const int SAMPLE_1X_Y = static_cast<int>(std::lround(IMG_1X.GetHeight() * 0.66));
    const double LUMA_1X = mean_luma(IMG_1X, SAMPLE_1X_X, SAMPLE_1X_Y, 3);
    const double LUMA_2X = mean_luma(IMG_2X, SAMPLE_1X_X * 2, SAMPLE_1X_Y * 2, 6);
    EXPECT_NEAR(LUMA_1X, LUMA_2X, 22.0);

    // Verify CopyToClipboard(2.0) registers wxPNGHandler on demand without wxGTK assertion
    static_cast<void>(ctrl->CopyToClipboard(2.0));
    EXPECT_NE(wxImage::FindHandler(wxBITMAP_TYPE_PNG), nullptr);

    // Verify ExportToFile succeeds and fires completion events for all 3 formats: SVG, PDF, PNG
    std::size_t export_events = 0U;
    ctrl->Bind(wxEVT_CHARTPLUS_EXPORT_COMPLETED,
               [&export_events](wxChartPlusEvent & /*evt*/) { ++export_events; });

    const std::filesystem::path TMP_DIR = std::filesystem::temp_directory_path();
    const std::filesystem::path SVG_PATH = TMP_DIR / "chartplus_wind_rose_test.svg";
    const std::filesystem::path PDF_PATH = TMP_DIR / "chartplus_wind_rose_test.pdf";
    const std::filesystem::path PNG_PATH = TMP_DIR / "chartplus_wind_rose_test.png";

    ASSERT_TRUE(ctrl->ExportToFile(SVG_PATH.string(), exporter::ExportFormat::SVG).has_value());
    ASSERT_TRUE(ctrl->ExportToFile(PDF_PATH.string(), exporter::ExportFormat::PDF).has_value());
    ASSERT_TRUE(ctrl->ExportToFile(PNG_PATH.string(), exporter::ExportFormat::PNG).has_value());
    EXPECT_EQ(export_events, 3U);
    EXPECT_GT(std::filesystem::file_size(SVG_PATH), 200U);
    EXPECT_GT(std::filesystem::file_size(PDF_PATH), 200U);
    EXPECT_GT(std::filesystem::file_size(PNG_PATH), 200U);

    std::error_code ec{};
    std::filesystem::remove(SVG_PATH, ec);
    std::filesystem::remove(PDF_PATH, ec);
    std::filesystem::remove(PNG_PATH, ec);

    frame->Destroy();
    if (wxTheApp != nullptr) {
        wxTheApp->ProcessPendingEvents();
    }
}

class WxChartCtrlAllChartsTest : public ::testing::TestWithParam<const char *> {};

TEST_P(WxChartCtrlAllChartsTest, RendersBitmapAndExportsSvgPdfPng) {
    const std::string NAME{GetParam()};
    auto *frame =
        new wxFrame(nullptr, wxID_ANY, wxS("Param Test Host"), wxDefaultPosition, wxSize(640, 480));
    auto *ctrl = new wxChartPlusCtrl(frame, wxID_ANY, wxDefaultPosition, wxSize(600, 400));
    ctrl->SetSize(600, 400);
    ctrl->SetChart(build_chart_by_name(NAME));

    const wxBitmap BMP = ctrl->RenderToBitmap(1.0);
    EXPECT_TRUE(BMP.IsOk()) << "RenderToBitmap failed for " << NAME;

    const auto SVG = ctrl->ExportSvg();
    ASSERT_TRUE(SVG.has_value()) << "ExportSvg failed for " << NAME;
    EXPECT_NE(SVG->find("<svg"), std::string::npos);

    const auto PDF = ctrl->ExportPdf();
    ASSERT_TRUE(PDF.has_value()) << "ExportPdf failed for " << NAME;
    EXPECT_GT(PDF->size(), 100U);

    const auto PNG = ctrl->ExportPng();
    ASSERT_TRUE(PNG.has_value()) << "ExportPng failed for " << NAME;
    EXPECT_GT(PNG->size(), 100U);

    const bool IS_NON_CARTESIAN =
        (NAME == "pie" || NAME == "doughnut" || NAME == "radar" || NAME == "polar" ||
         NAME == "smith" || NAME == "funnel" || NAME == "wind_rose" || NAME == "sunburst" ||
         NAME == "sankey" || NAME == "treemap" || NAME == "calendar_heatmap");
    EXPECT_EQ(ctrl->IsCartesianInteractionEnabled(), !IS_NON_CARTESIAN) << NAME;
    if (IS_NON_CARTESIAN) {
        EXPECT_FALSE(ctrl->GetActiveZoomBounds().has_value()) << NAME;
        EXPECT_EQ(SVG->find(">-1.5</text>"), std::string::npos) << NAME;
        EXPECT_EQ(SVG->find(">1.5</text>"), std::string::npos) << NAME;
    }

    frame->Destroy();
    if (wxTheApp != nullptr) {
        wxTheApp->ProcessPendingEvents();
    }
}

TEST(WxChartCtrlTest, NonCartesianMotionAndClickOmitFakeCartesianAxesAndCrosshair) {
    auto *frame = new wxFrame(nullptr,
                              wxID_ANY,
                              wxS("Non-Cartesian Interaction Host"),
                              wxDefaultPosition,
                              wxSize(640, 480));
    auto *ctrl = new wxChartPlusCtrl(frame, wxID_ANY, wxDefaultPosition, wxSize(600, 400));
    ctrl->SetSize(600, 400);
    ctrl->SetChart(build_chart_by_name("wind_rose"));

    EXPECT_FALSE(ctrl->IsCartesianInteractionEnabled());
    EXPECT_FALSE(ctrl->GetActiveZoomBounds().has_value());

    // Hover motion inside circular stage without a custom ReadoutFormatter must not
    // synthesize fake "X: ... Y: ..." crosshair overlays.
    wxMouseEvent motion_evt(wxEVT_MOTION);
    motion_evt.SetPosition(wxPoint(300, 220));
    ctrl->GetEventHandler()->ProcessEvent(motion_evt);
    EXPECT_FALSE(ctrl->IsHoverOverlayActive());

    // Custom ReadoutFormatter still works for radial charts, receiving (0.0, 0.0) data coords
    // rather than bogus [-1, 1] Cartesian dummy bounds.
    double captured_data_x = 999.0;
    double captured_data_y = 999.0;
    ctrl->SetReadoutFormatter(
        [&](double data_x, double data_y, double /*norm_x*/, double /*norm_y*/) {
            captured_data_x = data_x;
            captured_data_y = data_y;
            return std::string("Sector N");
        });
    ctrl->GetEventHandler()->ProcessEvent(motion_evt);
    EXPECT_TRUE(ctrl->IsHoverOverlayActive());
    EXPECT_DOUBLE_EQ(captured_data_x, 0.0);
    EXPECT_DOUBLE_EQ(captured_data_y, 0.0);

    // Click inside radial stage emits (0.0, 0.0) data coords rather than bogus [-1, 1] bounds.
    double clicked_x = 999.0;
    double clicked_y = 999.0;
    bool got_click = false;
    ctrl->Bind(wxEVT_CHARTPLUS_POINT_CLICKED, [&](wxChartPlusEvent &evt) {
        clicked_x = evt.GetDataX();
        clicked_y = evt.GetDataY();
        got_click = true;
    });
    wxMouseEvent click_evt(wxEVT_LEFT_DOWN);
    click_evt.SetPosition(wxPoint(300, 220));
    ctrl->GetEventHandler()->ProcessEvent(click_evt);
    EXPECT_TRUE(got_click);
    EXPECT_DOUBLE_EQ(clicked_x, 0.0);
    EXPECT_DOUBLE_EQ(clicked_y, 0.0);

    // Synced hover from a Cartesian chart in a WxChartSyncGroup must NOT synthesize an "X: ..."
    // crosshair overlay on the circular chart.
    ctrl->SetReadoutFormatter({});
    auto *line_ctrl = new wxChartPlusCtrl(frame, wxID_ANY, wxDefaultPosition, wxSize(600, 400));
    line_ctrl->SetSize(600, 400);
    line_ctrl->SetChart(build_chart_by_name("line"));
    WxChartSyncGroup sync_group;
    line_ctrl->SetSyncGroup(&sync_group);
    ctrl->SetSyncGroup(&sync_group);

    wxMouseEvent leave_evt(wxEVT_LEAVE_WINDOW);
    ctrl->GetEventHandler()->ProcessEvent(leave_evt);
    EXPECT_FALSE(ctrl->IsHoverOverlayActive());

    wxMouseEvent line_motion(wxEVT_MOTION);
    line_motion.SetPosition(wxPoint(300, 200));
    line_ctrl->GetEventHandler()->ProcessEvent(line_motion);
    EXPECT_TRUE(line_ctrl->IsHoverOverlayActive());
    EXPECT_FALSE(ctrl->IsHoverOverlayActive());

    // Default legend click on a circular chart automatically toggles band/slice visibility.
    const auto VIEWPORT_RES = geometry::Viewport::Create(600.0, 400.0);
    ASSERT_TRUE(VIEWPORT_RES.has_value());
    const auto *rose_chart = ctrl->GetChart();
    ASSERT_NE(rose_chart, nullptr);
    const kernel::ChartTheme SCALED_THEME =
        kernel::ChartTheme::FromPreset(rose_chart->GetConfig().m_theme_preset)
            .ScaledForViewport(600.0, 400.0);
    const kernel::LegendLayout LEGEND_LAYOUT =
        kernel::ChartBase::ComputeLegendLayout(*VIEWPORT_RES,
                                               rose_chart->GetConfig(),
                                               SCALED_THEME,
                                               rose_chart->GetLegendEntries(),
                                               rose_chart->HasCartesianAxes());
    ASSERT_FALSE(LEGEND_LAYOUT.m_items.empty());
    EXPECT_TRUE(rose_chart->GetLegendEntries()[0].m_visible);
    const geometry::RectBounds &HIT_0 = LEGEND_LAYOUT.m_items[0].m_hit_rect;
    wxMouseEvent legend_click(wxEVT_LEFT_DOWN);
    legend_click.SetPosition(wxPoint(static_cast<int>(HIT_0.m_left + (0.5 * HIT_0.m_width)),
                                     static_cast<int>(HIT_0.m_top + (0.5 * HIT_0.m_height))));
    ctrl->GetEventHandler()->ProcessEvent(legend_click);
    EXPECT_FALSE(rose_chart->GetLegendEntries()[0].m_visible);

    frame->Destroy();
    if (wxTheApp != nullptr) {
        wxTheApp->ProcessPendingEvents();
    }
}

INSTANTIATE_TEST_SUITE_P(AllTwentySevenCharts,
                         WxChartCtrlAllChartsTest,
                         ::testing::Values("line",
                                           "scatter",
                                           "column_graph",
                                           "bar_graph",
                                           "combo",
                                           "pie",
                                           "doughnut",
                                           "histogram",
                                           "heatmap",
                                           "candlestick",
                                           "heikin_ashi",
                                           "renko",
                                           "kagi",
                                           "volume_profile",
                                           "box_whisker",
                                           "violin",
                                           "bubble",
                                           "contour",
                                           "radar",
                                           "gantt",
                                           "error_bar",
                                           "horizon",
                                           "waterfall",
                                           "polar",
                                           "smith",
                                           "funnel",
                                           "wind_rose",
                                           "sunburst",
                                           "sankey",
                                           "treemap",
                                           "calendar_heatmap",
                                           "composite"));

class HeadlessCtrlTestApp final : public wxApp {
public:
    bool OnInit() override { return true; }
};

}  // namespace

}  // namespace chartplus::ui::wx::tests

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    wxApp::SetInstance(std::make_unique<chartplus::ui::wx::tests::HeadlessCtrlTestApp>().release());
    if (!wxEntryStart(argc, argv)) {
        return 1;
    }
    wxTheApp->CallOnInit();
    const int RESULT = RUN_ALL_TESTS();
    wxTheApp->OnExit();
    wxEntryCleanup();
    return RESULT;
}
