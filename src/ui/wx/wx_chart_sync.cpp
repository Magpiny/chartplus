// /////////////////////////////////////////////////////////////////////////////
// Name:        src/ui/wx/wx_chart_sync.cpp
// Purpose:     Implementation of WxChartSyncGroup multi-pane chart linking
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-06
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/ui/wx/wx_chart_sync.hpp"

#include "chartplus/ui/wx/wx_chart_ctrl.hpp"

#include <algorithm>
#include <vector>

namespace chartplus::ui::wx {

namespace {

class BroadcastGuard {
public:
    explicit BroadcastGuard(bool &flag) noexcept : m_flag(&flag) { *m_flag = true; }
    ~BroadcastGuard() noexcept { *m_flag = false; }

    BroadcastGuard(const BroadcastGuard &) = delete;
    BroadcastGuard &operator=(const BroadcastGuard &) = delete;
    BroadcastGuard(BroadcastGuard &&) = delete;
    BroadcastGuard &operator=(BroadcastGuard &&) = delete;

private:
    bool *m_flag{
        nullptr,
    };
};

}  // namespace

WxChartSyncGroup::~WxChartSyncGroup() {
    const std::vector<wxChartPlusCtrl *> SNAPSHOT = m_members;
    m_members.clear();
    for (wxChartPlusCtrl *ctrl : SNAPSHOT) {
        if (ctrl != nullptr) {
            ctrl->ClearSyncGroupPointer(this);
        }
    }
}

void WxChartSyncGroup::Attach(wxChartPlusCtrl *ctrl) {
    if (ctrl == nullptr) {
        return;
    }
    if (std::ranges::find(m_members, ctrl) == m_members.end()) {
        m_members.push_back(ctrl);
        ctrl->AssignSyncGroupPointer(this);
    }
}

void WxChartSyncGroup::Detach(wxChartPlusCtrl *ctrl) {
    if (ctrl == nullptr) {
        return;
    }
    std::erase(m_members, ctrl);
    ctrl->ClearSyncGroupPointer(this);
}

void WxChartSyncGroup::BroadcastHoverX(const wxChartPlusCtrl *source,
                                       double norm_x,
                                       double data_x) {
    if (!m_sync_crosshair || m_is_broadcasting) {
        return;
    }
    const BroadcastGuard GUARD(m_is_broadcasting);
    for (wxChartPlusCtrl *member : m_members) {
        if ((member != nullptr) && (member != source)) {
            member->ApplySyncedHoverX(norm_x, data_x);
        }
    }
}

void WxChartSyncGroup::BroadcastHoverClear(const wxChartPlusCtrl *source) {
    if (!m_sync_crosshair || m_is_broadcasting) {
        return;
    }
    const BroadcastGuard GUARD(m_is_broadcasting);
    for (wxChartPlusCtrl *member : m_members) {
        if ((member != nullptr) && (member != source)) {
            member->ClearSyncedHover();
        }
    }
}

void WxChartSyncGroup::BroadcastZoomX(const wxChartPlusCtrl *source, double min_x, double max_x) {
    if (!m_sync_zoom_x || m_is_broadcasting) {
        return;
    }
    const BroadcastGuard GUARD(m_is_broadcasting);
    for (wxChartPlusCtrl *member : m_members) {
        if ((member != nullptr) && (member != source)) {
            member->ApplySyncedZoomX(min_x, max_x);
        }
    }
}

void WxChartSyncGroup::BroadcastResetZoom(const wxChartPlusCtrl *source) {
    if (!m_sync_zoom_x || m_is_broadcasting) {
        return;
    }
    const BroadcastGuard GUARD(m_is_broadcasting);
    for (wxChartPlusCtrl *member : m_members) {
        if ((member != nullptr) && (member != source)) {
            member->ApplySyncedResetZoom();
        }
    }
}

}  // namespace chartplus::ui::wx
