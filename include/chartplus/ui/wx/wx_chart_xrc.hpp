// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/ui/wx/wx_chart_xrc.hpp
// Purpose:     XRC XML resource handler for <object class="wxChartPlusCtrl"/>
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

/// @file wx_chart_xrc.hpp
/// @ingroup ui_wx
/// @brief wxWidgets XRC resource handler (`wxChartPlusXmlHandler`) for declarative UI layouts.
///
/// @details
/// Register `new wxChartPlusXmlHandler()` with `wxXmlResource::Get()->AddHandler(...)` at
/// application startup to instantiate `wxChartPlusCtrl` directly from `.xrc` files,
/// wxFormBuilder, or wxUiEditor.
///
/// @par Supported XRC XML Properties
/// @code{.xml}
/// <object class="wxChartPlusCtrl" name="ID_SALES_CHART">
///     <size>640,400</size>
///     <style>wxCP_DEFAULT_STYLE</style>
/// </object>
/// @endcode

#include <wx/xrc/xmlres.h>

namespace chartplus::ui::wx {

/// @ingroup ui_wx
/// @brief `wxXmlResourceHandler` enabling `<object class="wxChartPlusCtrl"/>` in XRC resources.
class wxChartPlusXmlHandler final : public wxXmlResourceHandler {
public:
    wxChartPlusXmlHandler();
    ~wxChartPlusXmlHandler() override = default;

    wxChartPlusXmlHandler(const wxChartPlusXmlHandler &) = delete;
    wxChartPlusXmlHandler &operator=(const wxChartPlusXmlHandler &) = delete;
    wxChartPlusXmlHandler(wxChartPlusXmlHandler &&) = delete;
    wxChartPlusXmlHandler &operator=(wxChartPlusXmlHandler &&) = delete;

    /// @brief Creates and configures a `wxChartPlusCtrl` instance from the active XML node.
    wxObject *DoCreateResource() override;

    /// @brief Returns `true` for XML nodes of class `"wxChartPlusCtrl"` or `"WxChartCtrl"`.
    bool CanHandle(wxXmlNode *node) override;

private:
    wxDECLARE_DYNAMIC_CLASS(wxChartPlusXmlHandler);
};

}  // namespace chartplus::ui::wx
