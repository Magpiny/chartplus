// /////////////////////////////////////////////////////////////////////////////
// Name:        tests/ui/wx/wx_renderer_tests.cpp
// Purpose:     GTest suite for WxRenderer and WxFontResolver
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include <chartplus/ui/wx/chartplus_wx.hpp>
#include <gtest/gtest.h>
#include <wx/app.h>
#include <wx/bitmap.h>
#include <wx/dcmemory.h>
#include <wx/graphics.h>
#include <wx/init.h>

#include <array>
#include <memory>
#include <numbers>
#include <span>

namespace chartplus::ui::wx::tests {

namespace {

TEST(WxFontResolverTest, ResolvesDefaultUnicodeFontAndCaches) {
    const auto FONT_A = WxFontResolver::ResolveDefaultUnicodeFont();
    const auto FONT_B = WxFontResolver::ResolveDefaultUnicodeFont();
    EXPECT_EQ(FONT_A.get(), FONT_B.get());
    if (FONT_A != nullptr) {
        EXPECT_GT(FONT_A->Metrics().m_units_per_em, 0U);
    }
}

TEST(WxRendererTest, DefensiveErrorOnNullContext) {
    WxRenderer renderer;
    renderer.AttachContext(nullptr);
    renderer.SetDpiScale(1.0);
    const auto VIEWPORT = geometry::Viewport::Create(640.0, 480.0);
    ASSERT_TRUE(VIEWPORT.has_value());
    const auto BEGIN_RES = renderer.BeginFrame(*VIEWPORT);
    EXPECT_FALSE(BEGIN_RES.has_value());
}

TEST(WxRendererTest, ReplaysAllTenPrimitivesAcrossDpiScales) {
    const auto VIEWPORT = geometry::Viewport::Create(640.0, 480.0);
    ASSERT_TRUE(VIEWPORT.has_value());

    render::FrameList frame(*VIEWPORT);
    frame.PushClear(render::ColorRgba::Rgb(15U, 23U, 42U));
    frame.PushClip(geometry::RectBounds{
        .m_left = 10.0,
        .m_top = 10.0,
        .m_width = 620.0,
        .m_height = 460.0,
    });
    ASSERT_TRUE(frame
                    .PushLine(
                        geometry::ScreenSegment{
                            .m_start =
                                geometry::ScreenPoint{
                                    .m_x_coord = 20.0,
                                    .m_y_coord = 20.0,
                                },
                            .m_end =
                                geometry::ScreenPoint{
                                    .m_x_coord = 300.0,
                                    .m_y_coord = 240.0,
                                },
                        },
                        render::StrokeStyle{
                            .m_color = render::ColorRgba::Rgb(56U, 189U, 248U),
                            .m_width = 2.0,
                            .m_dash = render::LineDashStyle::DASHED,
                        })
                    .has_value());
    ASSERT_TRUE(frame
                    .PushRect(
                        geometry::RectBounds{
                            .m_left = 50.0,
                            .m_top = 50.0,
                            .m_width = 120.0,
                            .m_height = 80.0,
                        },
                        render::FillStyle{
                            .m_color =
                                render::ColorRgba{
                                    .m_red = 34U,
                                    .m_green = 197U,
                                    .m_blue = 94U,
                                    .m_alpha = 180U,
                                },
                            .m_mode = render::FillMode::SOLID,
                        },
                        render::StrokeStyle{
                            .m_color = render::ColorRgba::Rgb(255U, 255U, 255U),
                            .m_width = 1.5,
                            .m_dash = render::LineDashStyle::SOLID,
                        })
                    .has_value());
    ASSERT_TRUE(frame
                    .PushCircle(
                        geometry::ScreenPoint{
                            .m_x_coord = 220.0,
                            .m_y_coord = 180.0,
                        },
                        18.0,
                        render::FillStyle{
                            .m_color = render::ColorRgba::Rgb(250U, 204U, 21U),
                            .m_mode = render::FillMode::SOLID,
                        },
                        render::StrokeStyle{
                            .m_color = render::ColorRgba::Rgb(15U, 23U, 42U),
                            .m_width = 1.0,
                            .m_dash = render::LineDashStyle::SOLID,
                        })
                    .has_value());

    const std::array<geometry::ScreenPoint, 3U> POLY{
        geometry::ScreenPoint{
            .m_x_coord = 320.0,
            .m_y_coord = 100.0,
        },
        geometry::ScreenPoint{
            .m_x_coord = 420.0,
            .m_y_coord = 220.0,
        },
        geometry::ScreenPoint{
            .m_x_coord = 360.0,
            .m_y_coord = 280.0,
        },
    };
    ASSERT_TRUE(frame
                    .PushPolyline(std::span<const geometry::ScreenPoint>{POLY},
                                  render::StrokeStyle{
                                      .m_color = render::ColorRgba::Rgb(244U, 114U, 182U),
                                      .m_width = 2.0,
                                      .m_dash = render::LineDashStyle::DOTTED,
                                  })
                    .has_value());
    ASSERT_TRUE(frame
                    .PushPolygon(std::span<const geometry::ScreenPoint>{POLY},
                                 render::FillStyle{
                                     .m_color =
                                         render::ColorRgba{
                                             .m_red = 129U,
                                             .m_green = 140U,
                                             .m_blue = 248U,
                                             .m_alpha = 140U,
                                         },
                                     .m_mode = render::FillMode::SOLID,
                                 },
                                 render::StrokeStyle{
                                     .m_color = render::ColorRgba::Rgb(255U, 255U, 255U),
                                     .m_width = 1.0,
                                     .m_dash = render::LineDashStyle::SOLID,
                                 })
                    .has_value());
    ASSERT_TRUE(frame
                    .PushArcSector(render::DrawArcSectorCmd{
                        .m_center =
                            geometry::ScreenPoint{
                                .m_x_coord = 480.0,
                                .m_y_coord = 220.0,
                            },
                        .m_inner_radius = 28.0,
                        .m_outer_radius = 64.0,
                        .m_start_angle_rad = 0.0,
                        .m_sweep_angle_rad = std::numbers::pi * 1.25,
                        .m_fill =
                            render::FillStyle{
                                .m_color = render::ColorRgba::Rgb(16U, 185U, 129U),
                                .m_mode = render::FillMode::SOLID,
                            },
                        .m_stroke =
                            render::StrokeStyle{
                                .m_color = render::ColorRgba::Rgb(255U, 255U, 255U),
                                .m_width = 1.2,
                                .m_dash = render::LineDashStyle::SOLID,
                            },
                    })
                    .has_value());
    ASSERT_TRUE(frame
                    .PushArcSector(render::DrawArcSectorCmd{
                        .m_center =
                            geometry::ScreenPoint{
                                .m_x_coord = 480.0,
                                .m_y_coord = 360.0,
                            },
                        .m_inner_radius = 20.0,
                        .m_outer_radius = 45.0,
                        .m_start_angle_rad = 0.0,
                        .m_sweep_angle_rad = std::numbers::pi * 2.0,
                        .m_fill =
                            render::FillStyle{
                                .m_color = render::ColorRgba::Rgb(99U, 102U, 241U),
                                .m_mode = render::FillMode::SOLID,
                            },
                        .m_stroke =
                            render::StrokeStyle{
                                .m_color = render::ColorRgba::Rgb(255U, 255U, 255U),
                                .m_width = 1.0,
                                .m_dash = render::LineDashStyle::SOLID,
                            },
                    })
                    .has_value());
    ASSERT_TRUE(frame
                    .PushText(
                        geometry::ScreenPoint{
                            .m_x_coord = 120.0,
                            .m_y_coord = 340.0,
                        },
                        "λ = 550 nm • ±95% CI",
                        12.0,
                        render::ColorRgba::Rgb(248U, 250U, 252U),
                        render::TextAlign::CENTER,
                        render::TextBaseline::MIDDLE,
                        -35.0)
                    .has_value());
    frame.PushResetClip();

    const std::array<double, 3U> SCALES{
        1.0,
        1.25,
        2.0,
    };
    for (const double SCALE : SCALES) {
        wxBitmap bmp(static_cast<int>(640.0 * SCALE), static_cast<int>(480.0 * SCALE), 32);
        ASSERT_TRUE(bmp.IsOk());
        wxMemoryDC mem_dc(bmp);
        std::unique_ptr<wxGraphicsContext> gfx(wxGraphicsContext::Create(mem_dc));
        ASSERT_NE(gfx, nullptr);

        WxRenderer renderer;
        renderer.AttachContext(gfx.get());
        renderer.SetDpiScale(SCALE);
        EXPECT_TRUE(frame.ReplayTo(renderer).has_value());
        renderer.DetachContext();
    }
}

class HeadlessRendererTestApp final : public wxApp {
public:
    bool OnInit() override { return true; }
};

}  // namespace

}  // namespace chartplus::ui::wx::tests

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    wxApp::SetInstance(
        std::make_unique<chartplus::ui::wx::tests::HeadlessRendererTestApp>().release());
    if (!wxEntryStart(argc, argv)) {
        return 1;
    }
    wxTheApp->CallOnInit();
    const int RESULT = RUN_ALL_TESTS();
    wxTheApp->OnExit();
    wxEntryCleanup();
    return RESULT;
}
