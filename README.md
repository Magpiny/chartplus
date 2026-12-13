<div align="center">
  <img src="assets/chartplus.png" alt="ChartPlus Logo" width="168" />

  <h1>ChartPlus</h1>

  <p>
    <strong><em>Charts, and more&hellip;</em></strong><br />
    Fast, crisp, dependency-free charting for real-time telemetry, scientific analysis, and publication-ready reports.
  </p>

  <p>
    <a href="https://github.com/Magpiny/chartplus/actions/workflows/ci.yml">
      <img src="https://github.com/Magpiny/chartplus/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI" />
    </a>
    <a href="https://github.com/Magpiny/chartplus/actions/workflows/release.yml">
      <img src="https://github.com/Magpiny/chartplus/actions/workflows/release.yml/badge.svg" alt="Native Releases" />
    </a>
    <a href="https://github.com/Magpiny/chartplus/actions/workflows/release-wasm.yml">
      <img src="https://github.com/Magpiny/chartplus/actions/workflows/release-wasm.yml/badge.svg?branch=main" alt="WebAssembly Build" />
    </a>
    <a href="https://github.com/Magpiny/chartplus/actions/workflows/ci.yml">
      <img src="https://img.shields.io/endpoint?url=https://gist.githubusercontent.com/Magpiny/b397e1911c50135d25d450254814baa6/raw/chartplus-coverage.json" alt="Code Coverage" />
    </a>
    <a href="https://magpiny.github.io/chartplus">
      <img src="https://img.shields.io/badge/Docs-magpiny.github.io%2Fchartplus-0284c7?style=flat&logo=readthedocs&logoColor=white" alt="Documentation" />
    </a>
    <a href="https://github.com/Magpiny/chartplus/releases">
      <img src="https://img.shields.io/badge/Version-0.2.3-0b1f3a?style=flat" alt="Version 0.2.3" />
    </a>
    <a href="LICENSE">
      <img src="https://img.shields.io/badge/License-Apache%202.0-38bdf8?style=flat" alt="Apache 2.0 License" />
    </a>
  </p>

  <p>
    <a href="https://magpiny.github.io/chartplus"><strong>Documentation Hub</strong></a> &middot;
    <a href="https://magpiny.github.io/chartplus/ui/wx/user-doc/chart-catalog.html"><strong>30-Chart Gallery</strong></a> &middot;
    <a href="https://magpiny.github.io/chartplus/core/user-doc/ui-integrations.html"><strong>UI Integrations</strong></a> &middot;
    <a href="https://magpiny.github.io/chartplus/api/html/index.html"><strong>API Reference</strong></a>
  </p>
</div>

---

## Why ChartPlus?

Most charting libraries force you into an uncomfortable trade-off.

If you pick a fast real-time plotter, it can keep up with a live hospital monitor or a high-frequency market feed — until you try to print it for a research paper or export a crisp vector PDF for a client report, and it looks like a screenshot from 1998. Pick a pretty publication library instead, and it chokes the moment you feed it a million sensor readings or try to embed it inside a native desktop app without dragging in a web browser, a JavaScript runtime, or fifty transitive dependencies.

**ChartPlus was built so you don't have to choose.**

The idea is simple: **keep the charting brain completely separate from the window on your screen.** All the hard work — axis ticks, logarithmic scales, statistical binning, LTTB decimation, multi-layer overlays, 2D/3D projection, and layout — lives in a tiny, deterministic core with **zero runtime dependencies**. It doesn't care whether you draw onto a native window with wxWidgets, Direct2D, SDL3, Apple Cocoa, Raylib, or Qt, or whether you export directly to SVG, PDF, or PNG on a headless server with no display at all.

And because the whole engine is also exposed through a clean C ABI (`libchartplus.so`, `libchartplus.dylib`, `chartplus.dll`), the exact same charts can power Python, Rust, Go, C#, and WebAssembly apps without rewriting a single algorithm.

---

## What ChartPlus Gives You Over Other Libraries

| What Usually Hurts | How ChartPlus Handles It |
| :--- | :--- |
| **Bloated dependency trees** (Chromium, Cairo, Qt, Node, FreeType) | **Zero runtime dependencies** in `chartplus_core`. Built-in SVG, PDF (with TrueType font subsetting), and PNG (with internal Deflate) exporters. |
| **Freezing on large datasets** | Renders **1,000,000+ samples in milliseconds** using zero-allocation LTTB decimation and flat arena draw buffers. |
| **Locked to one GUI toolkit** | Pure UI-agnostic core (`IRenderer` has just 10 drawing primitives) **plus** a flagship native **`libwxchartplus`** (`wxChartPlusCtrl`) ready to drop into wxWidgets apps. |
| **Jittery live streams** | Lock-free SPSC telemetry ingestion with smooth sliding windows and ICU-style **paged sweep** (`LiveWindowMode::PAGED_SWEEP`). |
| **Single-chart limitations** | **`ChartComposite`** lets you stack multiple chart types (e.g., OHLC + Volume + Moving Averages + Trend Bands) in one synchronized viewport. |
| **Blurry exports & broken HiDPI** | Two-layer HiDPI retained + hover overlay compositing on screen, and publication-grade vector SVG / PDF / crisp PNG exports with one method call. |

---

## All 33 Charts — Fresh Out of the Box

Every chart below is rendered directly by ChartPlus and ships with its own **standalone 3-file example** in [`examples/`](examples/) that you can build and run in seconds.

### Core & Categorical Charts

<table align="center">
  <tr>
    <td align="center" width="50%">
      <a href="examples/line/"><img src="docs/assets/screenshots/line.png" alt="Line & Area Chart" width="100%" /></a><br />
      <strong>1. Line &amp; Area</strong> &middot; <a href="examples/line/"><code>examples/line</code></a><br />
      <sub>Multi-series curves, translucent area fills, dashed overlays &amp; LTTB decimation</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/scatter/"><img src="docs/assets/screenshots/scatter.png" alt="Scatter Plot" width="100%" /></a><br />
      <strong>2. Scatter Plot</strong> &middot; <a href="examples/scatter/"><code>examples/scatter</code></a><br />
      <sub>High-density scientific point clouds with spatial hit-testing</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="examples/column_graph/"><img src="docs/assets/screenshots/column_graph.png" alt="Column Graph" width="100%" /></a><br />
      <strong>3. Column Graph</strong> &middot; <a href="examples/column_graph/"><code>examples/column_graph</code></a><br />
      <sub>Grouped &amp; stacked vertical bars in crisp 2D or shaded 3D</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/bar_graph/"><img src="docs/assets/screenshots/bar_graph.png" alt="Bar Graph" width="100%" /></a><br />
      <strong>4. Horizontal Bar Graph</strong> &middot; <a href="examples/bar_graph/"><code>examples/bar_graph</code></a><br />
      <sub>Top-down rankings and categorical comparisons</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="examples/combo/"><img src="docs/assets/screenshots/combo.png" alt="Combo Chart" width="100%" /></a><br />
      <strong>5. Dual-Axis Combo</strong> &middot; <a href="examples/combo/"><code>examples/combo</code></a><br />
      <sub>Columns on the primary axis paired with line curves on a secondary Y-axis</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/pie/"><img src="docs/assets/screenshots/pie.png" alt="Pie Chart" width="100%" /></a><br />
      <strong>6. Pie Chart</strong> &middot; <a href="examples/pie/"><code>examples/pie</code></a><br />
      <sub>Proportional slices with exploded callouts &amp; interactive legend toggling</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="examples/doughnut/"><img src="docs/assets/screenshots/doughnut.png" alt="Doughnut Chart" width="100%" /></a><br />
      <strong>7. Doughnut Chart</strong> &middot; <a href="examples/doughnut/"><code>examples/doughnut</code></a><br />
      <sub>Clean annular breakdown with configurable inner radius &amp; slice labels</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/funnel/"><img src="docs/assets/screenshots/funnel.png" alt="Funnel Chart" width="100%" /></a><br />
      <strong>8. Funnel Chart</strong> &middot; <a href="examples/funnel/"><code>examples/funnel</code></a><br />
      <sub>Stage-by-stage conversion flow and drop-off analysis</sub>
    </td>
  </tr>
</table>

### Financial & Technical Analysis

<table align="center">
  <tr>
    <td align="center" width="50%">
      <a href="examples/candlestick/"><img src="docs/assets/screenshots/candlestick.png" alt="Candlestick Chart" width="100%" /></a><br />
      <strong>9. Candlestick (OHLC)</strong> &middot; <a href="examples/candlestick/"><code>examples/candlestick</code></a><br />
      <sub>Bullish/bearish bodies, high-low wicks, and clean price-action framing</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/heikin_ashi/"><img src="docs/assets/screenshots/heikin_ashi.png" alt="Heikin-Ashi Chart" width="100%" /></a><br />
      <strong>10. Heikin-Ashi</strong> &middot; <a href="examples/heikin_ashi/"><code>examples/heikin_ashi</code></a><br />
      <sub>Smoothed trend-filtering candles computed directly from OHLC feeds</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="examples/renko/"><img src="docs/assets/screenshots/renko.png" alt="Renko Bricks" width="100%" /></a><br />
      <strong>11. Renko</strong> &middot; <a href="examples/renko/"><code>examples/renko</code></a><br />
      <sub>Noise-filtered fixed-size price bricks for pure momentum visibility</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/kagi/"><img src="docs/assets/screenshots/kagi.png" alt="Kagi Chart" width="100%" /></a><br />
      <strong>12. Kagi</strong> &middot; <a href="examples/kagi/"><code>examples/kagi</code></a><br />
      <sub>Dynamic yang/yin thickness transitions on supply-and-demand reversals</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="examples/volume_profile/"><img src="docs/assets/screenshots/volume_profile.png" alt="Volume Profile" width="100%" /></a><br />
      <strong>13. Volume Profile</strong> &middot; <a href="examples/volume_profile/"><code>examples/volume_profile</code></a><br />
      <sub>Price-level liquidity distribution with Point of Control (POC) &amp; Value Area</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/waterfall/"><img src="docs/assets/screenshots/waterfall.png" alt="Waterfall Chart" width="100%" /></a><br />
      <strong>14. Waterfall</strong> &middot; <a href="examples/waterfall/"><code>examples/waterfall</code></a><br />
      <sub>Cumulative bridge charts for P&amp;L, cash-flow, and variance attribution</sub>
    </td>
  </tr>
</table>

### Statistical & Scientific Charts

<table align="center">
  <tr>
    <td align="center" width="50%">
      <a href="examples/histogram/"><img src="docs/assets/screenshots/histogram.png" alt="Histogram" width="100%" /></a><br />
      <strong>15. Histogram</strong> &middot; <a href="examples/histogram/"><code>examples/histogram</code></a><br />
      <sub>Automatic Freedman&ndash;Diaconis / Scott / Sturges frequency binning</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/box_whisker/"><img src="docs/assets/screenshots/box_whisker.png" alt="Box & Whisker" width="100%" /></a><br />
      <strong>16. Box &amp; Whisker</strong> &middot; <a href="examples/box_whisker/"><code>examples/box_whisker</code></a><br />
      <sub>Tukey quartiles, median lines, 1.5&times;IQR fences &amp; outlier markers</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="examples/violin/"><img src="docs/assets/screenshots/violin.png" alt="Violin Plot" width="100%" /></a><br />
      <strong>17. Violin Plot</strong> &middot; <a href="examples/violin/"><code>examples/violin</code></a><br />
      <sub>Silverman kernel density estimation (KDE) with embedded quartile markers</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/error_bar/"><img src="docs/assets/screenshots/error_bar.png" alt="Error Bar Chart" width="100%" /></a><br />
      <strong>18. Error Bar</strong> &middot; <a href="examples/error_bar/"><code>examples/error_bar</code></a><br />
      <sub>Symmetric and asymmetric confidence intervals for experimental data</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="examples/bubble/"><img src="docs/assets/screenshots/bubble.png" alt="Bubble Chart" width="100%" /></a><br />
      <strong>19. Bubble Chart</strong> &middot; <a href="examples/bubble/"><code>examples/bubble</code></a><br />
      <sub>Area-proportional third-variable encoding across multi-cluster datasets</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/heatmap/"><img src="docs/assets/screenshots/heatmap.png" alt="Heatmap" width="100%" /></a><br />
      <strong>20. Heatmap</strong> &middot; <a href="examples/heatmap/"><code>examples/heatmap</code></a><br />
      <sub>Perceptually uniform color ramps (Viridis, Plasma, Inferno) in 2D or 3D</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="examples/contour/"><img src="docs/assets/screenshots/contour.png" alt="Contour Plot" width="100%" /></a><br />
      <strong>21. Contour Plot</strong> &middot; <a href="examples/contour/"><code>examples/contour</code></a><br />
      <sub>Scalar field isolines computed via Marching Squares</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/horizon/"><img src="docs/assets/screenshots/horizon.png" alt="Horizon Chart" width="100%" /></a><br />
      <strong>22. Horizon Chart</strong> &middot; <a href="examples/horizon/"><code>examples/horizon</code></a><br />
      <sub>Compact multi-band folded time-series for dense telemetry dashboards</sub>
    </td>
  </tr>
</table>

### Engineering, Radial, Planning & Live Telemetry

<table align="center">
  <tr>
    <td align="center" width="50%">
      <a href="examples/radar/"><img src="docs/assets/screenshots/radar.png" alt="Radar Chart" width="100%" /></a><br />
      <strong>23. Radar / Spider</strong> &middot; <a href="examples/radar/"><code>examples/radar</code></a><br />
      <sub>Multi-axis capability profiles with overlapping translucent polygons</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/polar/"><img src="docs/assets/screenshots/polar.png" alt="Polar Plot" width="100%" /></a><br />
      <strong>24. Polar Plot</strong> &middot; <a href="examples/polar/"><code>examples/polar</code></a><br />
      <sub>Angular-radial plots for antenna patterns, acoustics, and wind roses</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="examples/smith/"><img src="docs/assets/screenshots/smith.png" alt="Smith Chart" width="100%" /></a><br />
      <strong>25. RF Smith Chart</strong> &middot; <a href="examples/smith/"><code>examples/smith</code></a><br />
      <sub>Constant resistance &amp; reactance circles with S-parameter impedance sweeps</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/gantt/"><img src="docs/assets/screenshots/gantt.png" alt="Gantt Schedule" width="100%" /></a><br />
      <strong>26. Gantt Schedule</strong> &middot; <a href="examples/gantt/"><code>examples/gantt</code></a><br />
      <sub>Task timelines, completion progress bars, milestones &amp; dependency links</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="examples/live_telemetry/"><img src="docs/assets/screenshots/live_telemetry.png" alt="Live Telemetry" width="100%" /></a><br />
      <strong>27. Live Telemetry Stream</strong> &middot; <a href="examples/live_telemetry/"><code>examples/live_telemetry</code></a><br />
      <sub>Lock-free SPSC ingestion with ICU-style paged sweep &amp; pause-on-inspect</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/composite/"><img src="docs/assets/screenshots/composite.png" alt="Composite Overlay" width="100%" /></a><br />
      <strong>28. Multi-Layer Composite</strong> &middot; <a href="examples/composite/"><code>examples/composite</code></a><br />
      <sub>Stack multiple chart types in a single synchronized viewport via <code>ChartComposite</code></sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="examples/wind_rose/"><img src="docs/assets/screenshots/wind_rose.png" alt="Wind Rose Chart" width="100%" /></a><br />
      <strong>29. Wind Rose</strong> &middot; <a href="examples/wind_rose/"><code>examples/wind_rose</code></a><br />
      <sub>16-sector directional stacked compass petals for meteorology &amp; environmental analytics</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/sunburst/"><img src="docs/assets/screenshots/sunburst.png" alt="Sunburst Chart" width="100%" /></a><br />
      <strong>30. Hierarchical Sunburst</strong> &middot; <a href="examples/sunburst/"><code>examples/sunburst</code></a><br />
      <sub>Multi-ring concentric hierarchy partition with automatic subtree rollups &amp; branch shading</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="examples/sankey/"><img src="docs/assets/screenshots/sankey.png" alt="Sankey Flow Diagram" width="100%" /></a><br />
      <strong>31. Directed Flow Sankey</strong> &middot; <a href="examples/sankey/"><code>examples/sankey</code></a><br />
      <sub>Multi-stage flow conservation diagram with barycenter crossing minimization &amp; Bézier ribbons</sub>
    </td>
    <td align="center" width="50%">
      <a href="examples/treemap/"><img src="docs/assets/screenshots/treemap.png" alt="Squarified Treemap" width="100%" /></a><br />
      <strong>32. Squarified Treemap</strong> &middot; <a href="examples/treemap/"><code>examples/treemap</code></a><br />
      <sub>Space-filling hierarchical partition using Bruls–Huizing–van Wijk squarified layout &amp; headers</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="examples/calendar_heatmap/"><img src="docs/assets/screenshots/calendar_heatmap.png" alt="Calendar Contribution Heatmap" width="100%" /></a><br />
      <strong>33. Calendar Contribution Heatmap</strong> &middot; <a href="examples/calendar_heatmap/"><code>examples/calendar_heatmap</code></a><br />
      <sub>Full-year Gregorian activity grid with leap-year validation, month headers &amp; intensity scale</sub>
    </td>
    <td align="center" width="50%"></td>
  </tr>
</table>

---

## Quick Start

### Drop a Chart Into a wxWidgets App

```cpp
#include <chartplus/ui/wx/chartplus_wx.hpp>

auto chart = std::make_shared<chartplus::kernel::ChartLine>();
chartplus::kernel::ChartConfig config{};
config.m_title        = "Sensor Telemetry";
config.m_x_axis_title = "Time (s)";
config.m_y_axis_title = "Voltage (mV)";
config.m_theme_preset = chartplus::kernel::ThemePreset::CLINICAL_LIGHT;
chart->SetConfig(config);

chart->AddSeries({
    .m_name = "Channel A",
    .m_points = {{0.0, 12.4}, {1.0, 18.2}, {2.0, 15.9}, {3.0, 22.1}},
});

auto *ctrl = new chartplus::ui::wx::wxChartPlusCtrl(parent, wxID_ANY);
ctrl->SetChart(chart);
```

Right out of the box, `wxChartPlusCtrl` gives your users smooth wheel zoom (`Ctrl`/`Alt` for axis-selective zoom), drag pan, hover crosshairs, clickable legend toggling, synchronized multi-chart groups (`WxChartSyncGroup`), native printing (`WxChartPrintout`), XRC support (`wxChartPlusXmlHandler`), and one-click export to **SVG**, **PDF**, and **PNG**.

### Run Any of the 33 Examples

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/examples/composite/chartplus_example_composite
```

Or build any single example on its own after installing ChartPlus:

```bash
cmake --install build --prefix /usr/local
cmake -S examples/line -B build-line -G Ninja
cmake --build build-line
./build-line/chartplus_example_line
```

---

## Downloading Prebuilt Binaries from GitHub Releases

You don't have to compile ChartPlus from source just to try it or ship it in your app. Every tagged release on **[GitHub Releases](https://github.com/Magpiny/chartplus/releases)** is built, tested, and verified with `SHA256SUMS.txt` for **Linux**, **macOS**, and **Windows**:

| Platform | Standalone Shared Library (C ABI / Bindings) | Full SDK Archive (Headers + Core + `libwxchartplus` + CMake) |
| :--- | :--- | :--- |
| **Linux (x86_64)** | `libchartplus-v0.2.3-linux-x86_64.so` | `chartplus-v0.2.3-linux-x86_64.tar.gz` |
| **macOS (arm64)** | `libchartplus-v0.2.3-macos-arm64.dylib` | `chartplus-v0.2.3-macos-arm64.tar.gz` |
| **Windows (x64)** | `chartplus-v0.2.3-windows-x64.dll` (+ `.lib`) | `chartplus-v0.2.3-windows-x64.zip` |

- **Calling from Python, Rust, Go, or C#?** Grab the standalone `.so`, `.dylib`, or `.dll` directly and load it through your language's FFI.
- **Building a native C++ or wxWidgets app?** Unpack the full SDK archive and point CMake straight at it — no Boost or source build required:

```bash
# Unpack the SDK and verify its checksum
sha256sum -c SHA256SUMS.txt --ignore-missing
tar -xzf chartplus-v0.2.3-linux-x86_64.tar.gz -C ./chartplus-sdk

# Build your app against the prebuilt SDK
cmake -S . -B build -DCMAKE_PREFIX_PATH="$PWD/chartplus-sdk"
cmake --build build
```

---

## Works Everywhere You Build

- **Native wxWidgets Desktop:** Link `chartplus::wx` (`libwxchartplus`) for a full interactive control on Linux (GTK3), macOS (Cocoa), and Windows (Win32).
- **Bring Your Own Renderer:** Implement the 10-method `IRenderer` interface to draw natively with **Direct2D**, **SDL3**, **Apple Cocoa (`CGContext`)**, **Raylib**, or **Qt 6** — see the [UI Integrations Guide](https://magpiny.github.io/chartplus/core/user-doc/ui-integrations.html).
- **Headless Servers & Pipelines:** Link `chartplus::core` with `-DCHARTPLUS_BUILD_WX=OFF` and render directly to SVG, PDF, or PNG with zero GUI libraries installed.
- **Other Languages:** Download the prebuilt `libchartplus.so`, `libchartplus.dylib`, or `chartplus.dll` from [GitHub Releases](https://github.com/Magpiny/chartplus/releases) and call the flat C ABI from **Python, Rust, Go, C#**, or use the **WebAssembly** bundle in browsers and edge workers — see [Language Bindings](https://magpiny.github.io/chartplus/core/user-doc/language-bindings.html).

---

## Documentation

Full user guides, backend walkthroughs, option references, and Doxygen technical docs are published at **[magpiny.github.io/chartplus](https://magpiny.github.io/chartplus)**:

- **User Guide — Core Library:** [Why ChartPlus, Installation, Exporting & Bindings](https://magpiny.github.io/chartplus/core/user-doc/index.html)
- **User Guide — `libwxchartplus`:** [Quickstart, 28-Chart Gallery, Events, Sync & Printing](https://magpiny.github.io/chartplus/ui/wx/user-doc/index.html)
- **Technical API Reference (Doxygen):** [Class Hierarchy, Architecture Diagrams & Header Docs](https://magpiny.github.io/chartplus/api/html/index.html)

---

## Technical Notes & Build Requirements

Under the hood, ChartPlus is engineered in strict **C++23** with compiler hardening (`-Werror`, bounds-checked STL assertions, zero-initialized locals, and CFI/FORTIFY where supported), Boost headers isolated strictly inside `src/` (never leaked into public `include/` headers), and continuous verification under **ASan**, **UBSan**, **TSan**, `clang-tidy`, and cross-platform CI across Linux, macOS, and Windows.

- **Build system:** CMake 4.2+ & Ninja
- **Build-time header dependency:** Boost 1.92+ (header-only, private to `src/`)
- **Optional UI toolkit:** wxWidgets 3.2+ / 3.3+ (`-DCHARTPLUS_BUILD_WX=ON`)
- **Tests:** GoogleTest (fetched/configured automatically via CTest — run `ctest --test-dir build --output-on-failure`)

---

## License

ChartPlus is open-source software licensed under the [Apache License 2.0](LICENSE).

---

<div align="center">
  <sub>Built by <a href="https://github.com/Magpiny"><strong>Magpiny</strong></a></sub>
</div>
