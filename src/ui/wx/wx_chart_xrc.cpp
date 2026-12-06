// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ui/wx/wx_chart_xrc.cpp
// Purpose:     Implementation of wxChartPlusXmlHandler for XRC UI layouts
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ui/wx/wx_chart_xrc.hpp"

#include "chartplus/ui/wx/wx_chart_ctrl.hpp"

#include <memory>

namespace chartplus::ui::wx {

wxIMPLEMENT_DYNAMIC_CLASS(wxChartPlusXmlHandler, wxXmlResourceHandler);

wxChartPlusXmlHandler::wxChartPlusXmlHandler() {
    XRC_ADD_STYLE(wxCP_NONE);
    XRC_ADD_STYLE(wxCP_CROSSHAIR);
    XRC_ADD_STYLE(wxCP_DRAG_ZOOM);
    XRC_ADD_STYLE(wxCP_WHEEL_ZOOM);
    XRC_ADD_STYLE(wxCP_PAN);
    XRC_ADD_STYLE(wxCP_LEGEND_TOGGLE);
    XRC_ADD_STYLE(wxCP_CONTEXT_MENU);
    XRC_ADD_STYLE(wxCP_KEYBOARD_SHORTCUTS);
    XRC_ADD_STYLE(wxCP_AUTO_SYSTEM_THEME);
    XRC_ADD_STYLE(wxCP_DEFAULT_STYLE);
    AddWindowStyles();
}

wxObject *wxChartPlusXmlHandler::DoCreateResource() {
    auto *ctrl = m_instance != nullptr ? wxDynamicCast(m_instance, wxChartPlusCtrl) : nullptr;
    const long STYLE = GetStyle(wxS("style"), static_cast<long>(wxCP_DEFAULT_STYLE));

    if (ctrl == nullptr) {
        auto owned = std::make_unique<wxChartPlusCtrl>();
        owned->Create(m_parentAsWindow,
                      GetID(),
                      GetPosition(),
                      GetSize(),
                      STYLE,
                      wxDefaultValidator,
                      GetName());
        SetupWindow(owned.get());
        return owned.release();
    }

    ctrl->Create(
        m_parentAsWindow, GetID(), GetPosition(), GetSize(), STYLE, wxDefaultValidator, GetName());
    SetupWindow(ctrl);
    return ctrl;
}

bool wxChartPlusXmlHandler::CanHandle(wxXmlNode *node) {
    return IsOfClass(node, wxS("wxChartPlusCtrl")) || IsOfClass(node, wxS("WxChartCtrl"));
}

}  // namespace chartplus::ui::wx
