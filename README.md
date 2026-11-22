<div align="center">
  <img src="assets/chartplus.png" alt="Chartplus Logo" width="180" />

  <h1>Chartplus</h1>

  <p>
    <strong>A high-performance, deterministic C++23 charting engine built for real-time telemetry and scientific analytics.</strong>
  </p>

  <p>
    <img src="https://img.shields.io/badge/C%2B%2B-23-00599C?style=flat-square&logo=c%2B%2B" alt="C++23" />
    <img src="https://img.shields.io/badge/CMake-4.2%2B-064F8C?style=flat-square&logo=cmake" alt="CMake 4.2+" />
    <img src="https://img.shields.io/badge/UI-wxWidgets%203.3-2C5AA0?style=flat-square" alt="wxWidgets 3.2+" />
    <img src="https://img.shields.io/badge/License-Apache%202.0-D22128?style=flat-square" alt="Apache 2.0 License" />
    <img src="https://img.shields.io/badge/Status-v0.1.0--dev-orange?style=flat-square" alt="Status" />
  </p>
</div>

---

## Overview---

### Chartplus

***Charts, and more...***

    Chartplus is a charting engine I'm writing in C++23. I wanted one that could handle two very 
    different jobs without being mediocre at either.

    The first job is data that can't wait: an ECG trace on a hospital monitor, a price feed on 
    a trading screen. Samples keep arriving, and the picture has to keep up with no tearing and no 
    lag. The second is the slow, careful kind of chart that ends up in a bank report, a research paper, 
    or the last stage of a data pipeline, where it has to look right on a printed page.

    What makes both possible is how it's split up. The Core is pure math and data, with no windows, 
    no GPU assumptions and no opinions about UI. Adapters connect it to a platform, and UI toolkits sit 
    on top. Underneath everything is a flat C ABI, so the same engine can power a native desktop app, or 
    be called from Rust, Python, Go, Kotlin and WebAssembly without being rewritten.

    The namespace is chartplus, and the name is the whole idea: chart, plus everything you'll want to 
    build around it.

## Architecture: Core · Adapter · UI

Chartplus enforces a strict three-tier boundary so charting math, data structures, and layout logic never depend on a windowing toolkit:

```text
┌───────────────────────────────────────────────────────────────────┐
│                            UI LAYER                               │
│          wxWidgets 3.3 (wxChartCtrl) / Qt / Web Canvas            │
│      Windowing, OS events, input capture, DPI & font metrics      │
├───────────────────────────────────────────────────────────────────┤
│                          ADAPTER LAYER                            │
│              IRenderer (WxRenderer / Skia / Wasm)                 │
│     Translates abstract FrameList draw commands into OS pixels    │
├───────────────────────────────────────────────────────────────────┤
│                        CORE & FFI LAYER                           │
│            libchartplus_core (Pure C++23) + chartplus_c.h         │
│  Lock-free queues, ring buffers, LTTB decimation, axis scaling,   │
│  coordinate transforms, hit-testing, and flat C ABI bindings      │
└───────────────────────────────────────────────────────────────────┘
```

* **Headless Core (`chartplus::ds`, `geometry`, `kernel`, `render`):** Zero UI headers allowed. Transforms raw datasets into an immutable, renderer-agnostic `FrameList` of geometric draw commands (`DrawLine`, `DrawRect`, `DrawPoly`, `DrawText`, `DrawArc`).
* **Pluggable Adapters (`chartplus::adapters`):** Concrete implementations of `IRenderer` that execute draw commands against `wxGraphicsContext`, software buffers, or web canvases.
* **Host UI (`chartplus::wx`):** Native widgets (`wxChartCtrl`) that manage event loops, resize handling, and thread-safe UI repaints via `wxQueueEvent`.
* **Cross-Language FFI (`include/chartplus/ffi/chartplus_c.h`):** Opaque C handles and flat pointer/length buffers enabling zero-overhead wrappers in Rust (`bindgen`), Python (`cffi`/`pybind11`), Go (`cgo`), Kotlin (`JNA`), and JavaScript (`Emscripten`/WASM).

---

## Key Engineering Pillars

* **Zero-Allocation Hot Paths:** Live data ingestion uses pre-allocated fixed-size ring buffers and wait-free single-producer single-consumer queues (`boost::lockfree::spsc_queue`), eliminating heap allocation latency spikes during 1000Hz+ telemetry streams.
* **Modern C++23 First:** Built natively around `std::expected<T, E>` for explicit monadic error handling, `std::jthread` + `std::stop_token` for cooperative background cancellation, `std::generator` for lazy streaming, `std::span` / `std::mdspan` for bounds-safe memory views, and C++20/23 concepts.
* **Security & Zero-CVE Hardening:** Strict bounds checking on public accessors, overflow-safe arithmetic (`boost::safe_numerics`), `NaN`/`Inf` sanitization on external data feeds, zero raw owning pointers, and `-Wall -Wextra -Wpedantic -Werror` compilation verified under ASan, UBSan, and TSan.
* **Audited Math & Geometry:** Powered internally by header-only Boost modules (`boost::geometry`, `boost::accumulators`, `boost::lockfree`, `boost::safe_numerics`) isolated behind clean C++23 interfaces.
* **Contributor-Ready SDK:** Every public interface in `include/chartplus/` is documented with Doxygen contracts (`ChartBase`, `ILayer`, `IDecimator`), allowing contributors to plug in custom chart types, overlays, and downsampling filters without modifying core internals.

---

## Project Structure

```text
chartplus/
├── .clang-format               # Magpiny C++23 formatting rules
├── .clang-tidy                 # Static analysis, security & naming checks
├── .gitignore
├── CMakeLists.txt              # Modern CMake 4.2+ build configuration
├── CODING_GUIDELINES.md        # Architecture, safety & C++23 style standard
├── LICENSE                     # Apache-2.0 License
├── README.md
├── assets/                     # Project logos, demo screenshots & telemetry GIFs
│   └── logo.svg
├── bindings/                   # Multi-language FFI wrappers
│   ├── go/
│   ├── kotlin/
│   ├── python/
│   ├── rust/
│   └── wasm/
├── examples/                   # Live telemetry & static report sample apps
├── include/
│   └── chartplus/              # Public SDK headers (Doxygen documented)
│       ├── adapters/
│       ├── ds/                 # RingBuffer, SPSC queues, data series
│       ├── ffi/                # Flat C ABI (chartplus_c.h)
│       ├── geometry/           # Coordinate transforms, viewports, hit-testing
│       ├── kernel/             # ChartBase, axis scalers, decimators, chart types
│       ├── render/             # IRenderer, ILayer, FrameList, draw commands
│       └── utilities/          # C++23 std::println Logger & diagnostics
├── src/                        # Core & FFI implementation files (.cpp)
│   ├── adapters/
│   ├── ds/
│   ├── ffi/
│   ├── geometry/
│   ├── kernel/
│   └── render/
├── tests/                      # Unit tests, sanitizer suites & benchmarks
└── ui/                         # Toolkit-specific UI widgets
    ├── qt/
    └── wx/                     # wxWidgets 3.3 wxChartCtrl & WxRenderer
```

---

## Chart Catalog & Roadmap

### Milestone 1: Foundation & First 6 Core Charts (`v0.1.0`)
- [x] Architecture blueprint, security hardening rules, and `CODING_GUIDELINES.md`
- [ ] **Phase 1:** CMake 4.2+ build system, C++23 `Logger`, and thread-safe `RingBuffer` / SPSC queues
- [ ] **Phase 2:** Headless coordinate geometry, viewport transforms, and `IRenderer` / `FrameList` pipeline
- [ ] **Phase 3:** First 6 foundational chart kernels:
  1. **Line Chart** — High-frequency live medical telemetry & time-series trends
  2. **Bar Chart** — Discrete categorical comparisons for financial & academic reports
  3. **Area Chart** — Cumulative volume and continuous signal envelopes
  4. **Scatter Plot** — Scientific distribution and correlation analysis
  5. **Pie / Doughnut Chart** — Proportional breakdowns for executive summaries
  6. **Candlestick Chart** — Real-time OHLC financial market & trading visualization
- [ ] **Phase 4:** wxWidgets 3.3 `wxChartCtrl` widget & `WxRenderer` adapter
- [ ] **Phase 5:** Flat C ABI (`chartplus_c.h`) initial release

### Milestone 2: Hardening & Ecosystem Expansion (`v0.2.0` – `v1.0.0`)
- [ ] **v0.2.0 (Performance Hardening):** Largest-Triangle-Three-Buckets (LTTB) and Min-Max Level-of-Detail downsampling for 1M+ point streams; zero-allocation frame reuse.
- [ ] **v0.3.0 (Multi-Language Bindings):** Official `chartplus-sys` / `chartplus` Rust crate, Python NumPy-compatible bindings, Go `cgo` wrapper, Kotlin `JNA` wrapper, and Emscripten WebAssembly build.
- [ ] **v0.4.0 (Interactive Layout Engine):** Multi-pane synchronized charts (e.g., price + volume), interactive crosshairs, alert thresholds, and spatial hit-testing.
- [ ] **v0.5.0 (20+ Chart Types):** OHLC, Heikin-Ashi, Renko, Volume Profile, 2D Heatmaps (`std::mdspan`), Histograms, Box & Whisker, Bubble, Radar/Spider, Gantt, Error Bar/Horizon, Waterfall, Polar/Smith, and Funnel charts.
- [ ] **v1.0.0 (Production LTS):** 72-hour continuous telemetry soak verification (ASan/TSan clean), frozen C ABI stability guarantee, and full Doxygen HTML documentation site.

---

## Quick Example

```cpp
#include "chartplus/ds/ring_buffer.hpp"
#include "chartplus/utilities/logger.hpp"

#include <print>

int main() {
    using namespace chartplus::ds;
    using namespace chartplus::utilities;

    // Pre-allocate a fixed-size telemetry buffer (zero runtime heap allocations)
    RingBuffer<float> bp_stream(1024, OverflowPolicy::OVERWRITE_OLDEST);

    if (auto status = bp_stream.TryPush(118.5F); !status) {
        Logger::Log(LogLevel::ERROR, "Failed to ingest telemetry sample");
        return 1;
    }

    std::println("Buffered samples: {}", bp_stream.Size());
    return 0;
}
```

---

## Building from Source

### Prerequisites
* **Compiler:** Clang 22+ (recommended for development & `clangd`) or GCC 16+ (release verification) with full C++23 support
* **Build System:** CMake 4.2+ & Ninja
* **Dependencies:** Boost 1.92+ (headers) and wxWidgets 3.2+

### Build Instructions

```bash
# Configure with Clang 22 and export compile_commands.json for Neovim/clangd
cmake -B build -G Ninja \
    -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo

# Compile all targets
cmake --build build -j$(nproc)

# Run test suite
ctest --test-dir build --output-on-failure
```

---

## Contributing

Contributions are welcome! Before submitting a pull request:
1. Read [`CODING_GUIDELINES.md`](CODING_GUIDELINES.md) for naming conventions (`PascalCase` types/methods, `m_` member prefixes, right-aligned pointers/references), C++23 idioms, and security requirements.
2. Format all code with `clang-format` and verify zero diagnostics under `clang-tidy`.
3. Document all public headers in `include/chartplus/` using Doxygen comments (`@brief`, complexity guarantees, thread-safety contracts, and class invariants).

---

## License

Copyright © 2026 **Magpiny** (Wanjare).  
Licensed under the **Apache License, Version 2.0**. See [`LICENSE`](LICENSE) for the full text.
