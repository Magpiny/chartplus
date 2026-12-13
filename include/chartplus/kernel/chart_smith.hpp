// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chartplus/kernel/chart_smith.hpp
// Purpose:     RF / Microwave Engineering Smith Chart (Impedance / Gamma)
// Author:      Wanjare <samuelwanjare@protonmail.com>
// Created:     2026-12-02
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0

#include "chartplus/geometry/transform.hpp"
#include "chartplus/kernel/chart_base.hpp"
#include "chartplus/render/draw_commands.hpp"
#include "chartplus/render/frame_list.hpp"
#include "chartplus/utilities/rf_math.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace chartplus::kernel {

/// @brief Coordinate representation supplied for each RF sweep sample.
enum class SmithInputMode : std::uint8_t {
    NORMALIZED_IMPEDANCE = 0,   ///< Input (a, b) = normalized z = r + jx.
    NORMALIZED_ADMITTANCE = 1,  ///< Input (a, b) = normalized y = g + jb.
    REFLECTION_GAMMA = 2,       ///< Input (a, b) = complex reflection coefficient Gamma.
};

/// @brief Single frequency-sweep RF data point on @ref ChartSmith.
struct SmithPoint {
    double m_real_part = 1.0;  ///< Resistance r, conductance g, or Gamma_real.
    double m_imag_part = 0.0;  ///< Reactance x, susceptance b, or Gamma_imag.
    std::string m_freq_label;  ///< Optional frequency callout (e.g. "2.4 GHz").

    [[nodiscard]] bool IsValid() const noexcept {
        return std::isfinite(m_real_part) && std::isfinite(m_imag_part);
    }
};

/// @brief Named RF S-parameter or impedance sweep trace.
struct SmithTraceSpec {
    std::string m_name;
    SmithInputMode m_input_mode = SmithInputMode::NORMALIZED_IMPEDANCE;
    std::optional<render::ColorRgba> m_custom_color;
    bool m_show_markers = true;
    bool m_visible = true;
};

/// @brief Grid overlay and VSWR circle configuration for @ref ChartSmith.
struct SmithOptions {
    bool m_show_admittance_grid = false;  ///< Optional rotated constant-g / constant-b overlay.
    bool m_show_grid_labels = true;       ///< Labels resistance r and reactance +-jx ticks.
    std::vector<double>
        m_vswr_circles;  ///< Optional constant-VSWR reference circles (e.g. {1.5, 2.0}).
    double m_trace_width_px = 2.2;
};

/// @brief Dedicated RF / Microwave Smith Chart kernel.
/// @details Draws exact constant-resistance circles, unit-disk-clipped constant-reactance arcs,
///          optional admittance overlays and VSWR circles, and multi-trace complex S-parameter
///          trajectories using @ref utilities::impedance_to_gamma.
class ChartSmith final : public IChartBase {
public:
    explicit ChartSmith(ChartConfig config = ChartConfig{},
                        SmithOptions options = SmithOptions{}) noexcept;
    ~ChartSmith() override = default;

    ChartSmith(const ChartSmith &) = default;
    ChartSmith &operator=(const ChartSmith &) = default;
    ChartSmith(ChartSmith &&) noexcept = default;
    ChartSmith &operator=(ChartSmith &&) noexcept = default;

    void SetConfig(ChartConfig config) noexcept override;

    [[nodiscard]] auto SetOptions(SmithOptions options) -> std::expected<void, ChartError>;
    [[nodiscard]] const SmithOptions &GetOptions() const noexcept { return m_options; }

    /// @brief Adds a validated RF impedance, admittance, or Gamma sweep trace.
    [[nodiscard]] auto AddTrace(SmithTraceSpec spec, std::span<const SmithPoint> points)
        -> std::expected<std::size_t, ChartError>;

    /// @brief Toggles visibility of an RF trace by index.
    [[nodiscard]] auto SetTraceVisible(std::size_t trace_idx, bool visible) noexcept
        -> std::expected<void, ChartError>;

    [[nodiscard]] auto SetLegendItemVisible(std::size_t item_idx, bool visible) noexcept
        -> std::expected<void, ChartError> override {
        return SetTraceVisible(item_idx, visible);
    }

    /// @brief Clears all RF traces.
    void ClearTraces() noexcept;

    [[nodiscard]] std::size_t TraceCount() const noexcept { return m_traces.size(); }

    [[nodiscard]] std::span<const LegendEntry> GetLegendEntries() const noexcept override {
        return std::span<const LegendEntry>{m_legend_entries};
    }

protected:
    [[nodiscard]] auto ComputePrimaryBounds() const
        -> std::expected<geometry::DataBounds, ChartError> override;

    [[nodiscard]] bool ShouldRenderCartesianPlane() const noexcept override { return false; }
    [[nodiscard]] bool ShouldRenderNumericXTicks() const noexcept override { return false; }
    [[nodiscard]] bool ShouldRenderNumericYTicks() const noexcept override { return false; }

    [[nodiscard]] auto RenderPlotContent(const ChartFrameContext &ctx,
                                         render::FrameList &frame) const
        -> std::expected<void, ChartError> override;

private:
    struct TraceStorage {
        SmithTraceSpec m_spec;
        std::vector<utilities::ReflectionGamma> m_gammas;
        std::vector<std::string> m_labels;
    };

    void RebuildLegendEntries();

    SmithOptions m_options;
    std::vector<TraceStorage> m_traces;
    std::vector<LegendEntry> m_legend_entries;
    mutable std::vector<geometry::ScreenPoint> m_arc_scratch;
};

}  // namespace chartplus::kernel
