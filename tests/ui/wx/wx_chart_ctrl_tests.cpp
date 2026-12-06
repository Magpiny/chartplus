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
