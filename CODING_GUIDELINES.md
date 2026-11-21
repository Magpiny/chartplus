# Magpiny C++23 Coding Guidelines

> **Version:** 1.0 · **Date:** 2026-05-28 · **Author:** Wanjare (Magpiny), Kenya  
> **Licence:** Apache-2.0 · **Standard:** C++23  
> **Projects:** sysinfoviewer · chatplus · Dobar · Uyawa · Sanya  
> **Synthesised from:** Google C++ Style Guide · LLVM Coding Standards · ISO C++ Core Guidelines · wxWidgets header convention

---

## Table of Contents

1. [Philosophy & Guiding Principles](#1-philosophy--guiding-principles)
2. [File Structure & Header Convention](#2-file-structure--header-convention)
3. [Naming Conventions](#3-naming-conventions)
4. [Code Formatting](#4-code-formatting)
5. [C++23 Feature Usage](#5-c23-feature-usage)
6. [Memory Safety, Zero-CVE Hardening & Resource Management](#6-memory-safety-zero-cve-hardening--resource-management)
7. [Error Handling](#7-error-handling)
8. [Concurrency & Threading](#8-concurrency--threading)
9. [Documentation & Comments](#9-documentation--comments)
10. [Class & API Design](#10-class--api-design)
11. [Third-Party Libraries & FFI Isolation](#11-third-party-libraries--ffi-isolation)
12. [Build System & Tooling](#12-build-system--tooling)
13. [Quick Reference Card](#13-quick-reference-card)

---

## 1. Philosophy & Guiding Principles

> These rules exist to prevent bugs and CVEs — not to impose aesthetics.

| Principle | Statement |
|---|---|
| **Correctness First** | Code that works correctly is more valuable than clever code. |
| **Memory Safety By Default** | Every allocation is owned. Every access is bounds-checked. Raw pointers appear only at C ABI boundaries — never as owners. |
| **Zero-Allocation Hot Paths** | Pre-allocate buffers at initialization. Rendering loops and live telemetry ingestion must never trigger dynamic heap allocations. |
| **Readable Over Clever** | Write for the person reading this in 6 months (probably you). Tricks that require a comment to explain are not clever. |
| **Modern C++23 — No Apologies** | `std::expected`, `std::generator`, `std::jthread`, concepts, coroutines — use them freely. This codebase will not regress to C++11 for any reason. |
| **Tools Enforce Style** | `clang-format` handles formatting. `clang-tidy` handles quality and security checks. Humans review logic. Nobody argues about brace placement. |
| **Apache 2.0 Always** | Every project file carries the Apache 2.0 licence header. The patent grant protects users in medical and financial deployments. |

---

## 2. File Structure & Header Convention

### 2.1 Standard File Header — Required On Every File

Borrowed directly from the wxWidgets convention, adapted for Apache 2.0.  
Every `.hpp` and `.cpp` file begins with this exact block:

```cpp
// /////////////////////////////////////////////////////////////////////////////
// Name:        include/chatplus/ds/ring_buffer.hpp
// Purpose:     Thread-safe fixed-size ring buffer
// Author:      Wanjare <wanjare@magpiny.dev>
// Created:     2026-05-28
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0
```

**Rules:**
- `Name` — relative path from project root
- `Created` — ISO format `YYYY-MM-DD`, never localised
- `Licence` — always `Apache-2.0`, never omit
- No blank lines before the header block
- No file is committed without this header

### 2.2 File Extensions

| Extension | Use For |
|---|---|
| `.hpp` | All C++ headers |
| `.cpp` | All C++ source files |
| `.h` | C ABI / FFI headers only |

Never use `.cxx`, `.cc`, `.hxx`, or `.h++`.

### 2.3 Include Guards

```cpp
// All .hpp files — always #pragma once
#pragma once

// C ABI .h files only — for C compiler compatibility
#ifndef CHARTPLUS_C_H
#define CHARTPLUS_C_H
// ...
#endif // CHARTPLUS_C_H
```

Never use `#ifndef _FOO_HPP_` style guards in C++ headers — identifiers with leading underscores are reserved.

### 2.4 Include Order — 4 Groups

Separated by blank lines. Alphabetical within each group.  
`clang-format` with `IncludeBlocks: Regroup` enforces this automatically.

```cpp
// 1. Paired header (in .cpp files only)
#include "chatplus/ds/ring_buffer.hpp"

// 2. Project headers (alphabetical)
#include "chatplus/render/frame_list.hpp"
#include "chatplus/render/i_renderer.hpp"

// 3. Third-party libraries (alphabetical)
#include <boost/lockfree/spsc_queue.hpp>

// 4. Standard library (alphabetical)
#include <array>
#include <expected>
#include <optional>
#include <span>
```

### 2.5 Filename Convention

All filenames use `snake_case`, lowercase only.  
Avoids conflicts between Linux (case-sensitive) and Windows/macOS (case-insensitive) filesystems.

```text
✅  ring_buffer.hpp
✅  i_renderer.hpp
✅  line_chart.hpp

❌  RingBuffer.hpp        — PascalCase filename
❌  ring-buffer.hpp       — hyphen
❌  IRenderer.HPP         — uppercase extension
```

---

## 3. Naming Conventions

> Names are the primary documentation of code. A good name explains intent without a comment.

### 3.1 Naming Table

| Identifier Type | Convention | Example | Source |
|---|---|---|---|
| Classes & Structs | `PascalCase` | `RingBuffer`, `DrawLine` | Google + LLVM |
| Interfaces (pure abstract) | `IPascalCase` | `IRenderer`, `ILayer` | Magpiny |
| Methods | `PascalCase()` | `TryPush()`, `RenderFrame()` | Google + LLVM |
| Free functions | `snake_case()` | `parse_args()`, `setup_log()` | C++ Core Guidelines |
| Local variables | `snake_case` | `track_path`, `frame_count` | Google + Core |
| **Member variables** | **`m_snake_case`** | **`m_capacity`, `m_head`, `m_count`** | **wxWidgets + Microsoft** |
| Static members | `s_snake_case` | `s_instance_count` | Consistent with `m_` |
| Constants & enum values | `ALL_CAPS` | `MAX_SIZE`, `Policy::FULL` | Universal |
| Template parameters | `PascalCase` | `typename T`, `size_t Cap` | Universal |
| Concepts | `PascalCase` | `Bufferable`, `Renderable` | C++20 |
| Namespaces | `lowercase` | `chatplus::ds`, `chatplus::kernel` | Universal |
| Files | `snake_case.hpp` | `ring_buffer.hpp` | Universal |


    -- enum and initializer lists should have trailing commas, 
    -- no thread unsafe functions, 
    -- variable names to be three characters and above, no pointer arithmetic

### 3.2 Member Variable Prefix — `m_`

All non-static member variables are prefixed with `m_snake_case`.  
This immediately distinguishes members from locals and parameters, eliminates shadowing bugs, and makes member access trivially greppable.

```cpp
// ✅ CORRECT
class RingBuffer {
    std::size_t m_capacity;     // member — m_ prefix
    std::size_t m_head  {0};
    std::size_t m_tail  {0};
    std::size_t m_count {0};

    void Push(std::size_t capacity) {  // parameter — no prefix
        std::size_t local = 0;         // local     — no prefix
        m_capacity = capacity;         // unambiguous at a glance
    }
};

// ❌ WRONG
class RingBuffer {
    std::size_t capacity;       // member or local? Ambiguous.
    std::size_t capacity_;      // trailing _ — not our style

    void Push(std::size_t capacity) {
        capacity = capacity;    // BUG: self-assignment, shadowed
    }
};
```

**Rationale:** `m_capacity` is instantly recognisable as a member. `capacity` alone could be a parameter or local — ambiguity breeds bugs.

### 3.3 Interface Prefix — `I`

Pure abstract classes (interfaces) are prefixed with `I`.  
Concrete implementations have no special prefix.

```cpp
// Interface — I prefix
class IRenderer {
public:
    virtual ~IRenderer() = default;
    virtual void DrawLine(float x0, float y0, float x1, float y1) = 0;
    virtual void BeginFrame(Sizef viewport) = 0;
    virtual void EndFrame() = 0;
};

// Concrete implementation — no prefix
class WxRenderer : public IRenderer {
public:
    void DrawLine(float x0, float y0, float x1, float y1) override;
    void BeginFrame(Sizef viewport) override;
    void EndFrame() override;
};
```

### 3.4 Namespace Convention

```cpp
// Project namespaces — lowercase, nested
namespace chatplus::ds        { }   // chatplus data structures (ring_buffer, spsc_queue)
namespace chatplus::geometry  { }   // Coordinate transforms, viewports, hit-testing
namespace chatplus::kernel    { }   // Chart logic, axis scaling, decimation, layout
namespace chatplus::render    { }   // IRenderer, FrameList, draw commands
namespace chatplus::utilities { }   // Logger, diagnostics, compile-time helpers
namespace chatplus::wx        { }   // wxWidgets adapter and wxChartCtrl UI shell
namespace dobar::core        { }   // Dobar player kernel
namespace dobar::ui          { }   // Dobar wx shell
namespace sanya::core        { }   // Sanya compression kernel
namespace uyawa::editor      { }   // Uyawa editor kernel
```

---

## 4. Code Formatting

> `clang-format` enforces all of this. Humans do not argue about formatting.

### 4.1 Indentation — 4 Spaces, No Tabs

4 spaces per indentation level. Never TAB characters.  
Google and LLVM use 2 spaces — we use 4 because C++23 with namespaces, concepts, and long type names needs the visual breathing room.

### 4.2 Line Length — 100 Characters

Maximum 100 characters per line.

- 80 is too restrictive for modern C++23 type names
- 120+ makes side-by-side diffs painful
- 100 is the pragmatic sweet spot

> `std::expected<SomeReturnType, SomeDetailedError>` alone is 48 characters.

### 4.3 Brace Style — K&R (Same Line)

Opening braces stay on the same line (`BreakBeforeBraces: Attach`).

```cpp
// ✅ CORRECT — K&R
if (condition) {
    do_thing();
} else {
    other_thing();
}

class MyClass {
public:
    void DoWork() {
        // ...
    }
};

// ❌ WRONG — Allman (wxWidgets tree only)
if (condition)
{
    do_thing();
}
```

### 4.4 Pointer & Reference Alignment — Right (Variable Side)

The `*` and `&` bind to the variable name, not the type (`int *ptr`, `const std::string &s`).

```cpp
// ✅ CORRECT
int *ptr;
const std::string &s;
void Process(std::span<T> &data);

// Multiple declarations — right alignment makes this unambiguous
int *x, *y;    // both pointers — obvious
// int* x, y;  // wrong reading: y looks like int not int*

// ❌ WRONG — our style
int* ptr;       // left alignment
int * ptr;      // centre — nobody's style
```

### 4.5 The `.clang-format` File

Place in every project root. Run before every commit. CI rejects code that fails the format check.

```yaml
# .clang-format — Magpiny C++23 style
BasedOnStyle:                          Google
IndentWidth:                           4
ColumnLimit:                           100
Standard:                              c++23
BreakBeforeBraces:                     Attach
PointerAlignment:                      Right
ReferenceAlignment:                    Right
SortIncludes:                          CaseInsensitive
IncludeBlocks:                         Regroup
AllowShortFunctionsOnASingleLine:      Inline
AllowShortIfStatementsOnASingleLine:   Never
SpaceAfterTemplateKeyword:             false
```

---

## 5. C++23 Feature Usage

> Modern features are the baseline — not optional extras.

### 5.1 `std::expected` — Primary Error Handling

`std::expected<T, E>` is the primary tool for all fallible functions.  
Error paths are explicit at the call site without exceptions or raw bools.

```cpp
// ✅ CORRECT — error is visible and [[nodiscard]] prevents ignoring it
[[nodiscard]] auto TryPush(T value) noexcept
    -> std::expected<void, BufferError> {
    if (IsFull()) {
        return std::unexpected(BufferError::FULL);
    }
    m_buffer[m_tail] = std::move(value);
    m_tail = (m_tail + 1) % m_capacity;
    m_count++;
    return {};  // success
}

// Call site — error is impossible to silently ignore
if (auto result = buf.TryPush(data); !result) {
    HandleError(result.error());
}

// ❌ WRONG — why did it fail? No way to know.
bool Push(T value) {
    if (m_count == m_capacity) return false;
    return true;
}
buf.Push(data);   // compiles — error silently discarded
```

### 5.2 Concepts — Constrain All Templates

Use C++20/23 concepts to constrain template parameters.  
Never use SFINAE or `std::enable_if` in new code.

```cpp
// ✅ CORRECT — readable constraint, clear error messages
template<typename T>
concept Bufferable = std::movable<T> && std::copyable<T>;

template<typename T>
concept Renderable = requires(T t) {
    { t.Render()    } -> std::same_as<void>;
    { t.GetBounds() } -> std::convertible_to<Rectf>;
};

template<Bufferable Capacity T, std::size_t>
class RingBuffer { /* ... */ };

// ❌ WRONG — cryptic, C++11 era, never again
template<typename T,
    typename = std::enable_if_t<std::is_move_constructible_v<T>>>
class RingBuffer { /* ... */ };
```

### 5.3 `std::jthread` — All Background Threads

Always use `std::jthread`. Never `std::thread`.  
Always use `std::stop_token` for cooperative cancellation.

```cpp
// ✅ CORRECT
void DataIngestor::Start(const StreamConfig &config) {
    m_worker = std::jthread([this, config](std::stop_token stop) {
        while (!stop.stop_requested()) {
            // Ingest sample...
        }
    });
}

void DataIngestor::Stop() {
    m_worker.request_stop();
    // jthread destructor joins automatically — no manual join needed
}

// ❌ WRONG — missing auto-join, no cancellation
std::thread t(ingest_function);
// ... exception thrown before join():
t.join();  // never reached — program terminates
```

### 5.4 `std::generator` — Lazy Sequences

Use `std::generator<T>` for lazy iteration over sequences.  
Produces values on demand — no upfront allocation of the entire sequence.

```cpp
// ✅ CORRECT — scans on demand, early break wastes no work
std::generator<fs::path> find_data_files(const fs::path &root) {
    for (const auto &entry : fs::recursive_directory_iterator(root)) {
        if (entry.is_regular_file() && entry.path().extension() == ".csv") {
            co_yield entry.path();
        }
    }
}
```

### 5.5 `[[nodiscard]]` — Required On Fallible Functions

Mark every function whose return value must not be ignored.

```cpp
// ✅ CORRECT — compiler warns if return value ignored
[[nodiscard]] auto TryPush(T value) noexcept
    -> std::expected<void, BufferError>;

[[nodiscard]] bool        IsEmpty()  const noexcept;
[[nodiscard]] std::size_t Size()     const noexcept;
[[nodiscard]] std::size_t Capacity() const noexcept;

[[nodiscard]] std::unique_ptr<IRenderer>
    create_wx_renderer(const RendererConfig &config);
```

### 5.6 Other C++23 Features — Use Freely

| Feature | Use For |
|---|---|
| `std::expected<T, E>` | All recoverable fallible operations |
| `std::generator<T>` | Lazy sequences and streaming adapters |
| `std::jthread` + `std::stop_token` | All background threads and cooperative cancellation |
| `std::mdspan` | Multi-dimensional data (heatmaps, 2D grids) |
| `std::flat_map` | Cache-friendly associative containers |
| `std::print` / `std::println` | Diagnostics and `Logger` output (never `std::endl`) |
| `std::stacktrace` | Diagnostic utilities |
| `std::span<T>` | Non-owning contiguous array views |
| `std::string_view` | Zero-copy read-only string parameters |
| Concepts + `requires` | All template constraints |
| Coroutines | Async adapters, lazy generators |
| Ranges | Sequence transformations |
| `[[likely]]` / `[[unlikely]]` | Hot-path branch prediction hints |

---

## 6. Memory Safety, Zero-CVE Hardening & Resource Management

> No raw owning pointers. No unchecked buffer indexing. No integer overflows.

### 6.1 Smart Pointers — Ownership Is Always Explicit

```cpp
// ✅ CORRECT
// Exclusive ownership — 99% of cases
auto chart = std::make_unique<LineChart>(config);

// Shared ownership — only when genuinely shared
auto theme = std::make_shared<Theme>(ThemeId::DARK);
m_main_window->SetTheme(theme);
m_sidebar->SetTheme(theme);

// Non-owning reference — raw pointer or reference is fine here
void Render(IRenderer &renderer);   // non-null guaranteed by reference
void Render(IRenderer *renderer);   // nullable non-owning observer

// ❌ WRONG — raw owning pointers are banned
IChart *chart = new LineChart(config);
// ... exception thrown before delete:
delete chart;   // may never run — memory leaked
```

### 6.2 `std::span` and `std::string_view`

Never pass `T *` + `std::size_t` pairs inside C++ code. Use `std::span<T>` for non-owning array views. Use `std::string_view` for read-only string parameters. Convert raw pointers + lengths from the C ABI (`chartra_c.h`) immediately into `std::span` at the FFI boundary.

```cpp
// ✅ CORRECT
void ProcessSamples(std::span<const float> samples) {
    for (const auto &s : samples) { /* safe — bounds known */ }
}
void SetTitle(std::string_view title);   // zero-copy

std::vector<float> telemetry(1024);
ProcessSamples(telemetry);   // implicit span conversion

// ❌ WRONG
void ProcessSamples(const float *data, std::size_t len);  // no bounds
void SetTitle(std::string title);                         // unnecessary copy
```

### 6.3 Bounds Checking & Integer Overflow Prevention (CVE Mitigation)

- **Always bounds-check public indices:** Public accessors (`At()`) must guard bounds explicitly.
- **Overflow-safe arithmetic:** Validate capacity and size multiplications against `std::numeric_limits<std::size_t>::max()` before allocating or indexing. Use `boost::safe_numerics` where arbitrary external numeric inputs are scaled or multiplied.
- **NaN / Inf sanitization at ingestion:** Financial and medical data feeds (`float` / `double`) must reject or sanitize `std::isnan()` / `std::isinf()` values before coordinate projection so invalid floats cannot trigger out-of-bounds pixel coordinates or undefined casts.
- **No C-style casts:** Always use `static_cast`, `std::bit_cast`, or `reinterpret_cast` (strictly restricted to FFI boundaries).

```cpp
// ✅ CORRECT — explicit bounds guard
[[nodiscard]] auto At(std::size_t index) const
    -> std::expected<T, BufferError> {
    if (index >= m_count) [[unlikely]] {
        return std::unexpected(BufferError::OUT_OF_RANGE);
    }
    return m_buffer[(m_head + index) % m_capacity];
}

// ❌ WRONG — silent buffer overflow
T &At(std::size_t index) {
    return m_buffer[m_head + index];  // undefined behaviour if OOB
}
```

### 6.4 RAII — Every Resource Tied To Object Lifetime

```cpp
// ✅ CORRECT — mutex released on scope exit, always
{
    std::lock_guard lock(m_mutex);   // CTAD — no <std::mutex> needed
    m_buffer[m_tail] = value;
    m_tail = (m_tail + 1) % m_capacity;
    m_count++;
}  // unlocks here — even if exception thrown

// ❌ WRONG — unlock may never run
m_mutex.lock();
m_buffer[m_tail] = value;   // exception here?
m_mutex.unlock();            // not reached — deadlock
```

---

## 7. Error Handling

### 7.1 Layered Strategy

```text
Layer 1 — std::expected<T, E>  Recoverable failures (buffer full, invalid sample, file missing)
Layer 2 — throw                Programming errors, unrecoverable construction state
Layer 3 — [[nodiscard]]        Ensures caller cannot ignore either
```

```cpp
// Typed error enum — never plain int or bool
enum class BufferError { FULL, EMPTY, INVALID_CAPACITY, OUT_OF_RANGE };
enum class ChartError  { INVALID_DATA, EMPTY_SERIES, VIEWPORT_ZERO };

// Recoverable — std::expected
[[nodiscard]] auto TryPop() noexcept
    -> std::expected<T, BufferError>;

// Programming error — throw in constructor
explicit RingBuffer(std::size_t capacity) {
    if (capacity == 0) {
        throw std::invalid_argument("RingBuffer: capacity cannot be zero");
    }
    if (capacity > std::numeric_limits<std::size_t>::max() / 2) {
        throw std::invalid_argument("RingBuffer: capacity overflow risk");
    }
    m_buffer.resize(capacity);
}
```

### 7.2 No Silent Failures

```cpp
// ✅ CORRECT — failure is visible, [[nodiscard]] enforces handling
[[nodiscard]] auto LoadDataset(const fs::path &path)
    -> std::expected<Dataset, IoError>;

auto data = LoadDataset(path);
if (!data) {
    Logger::Log(LogLevel::ERROR, "Cannot open dataset: {}", path.string());
    return std::unexpected(data.error());
}

// ❌ WRONG — bool tells you nothing, caller can silently discard
bool LoadDataset(const std::string &path);
LoadDataset(path);   // compiles — error lost forever
```

---

## 8. Concurrency & Threading

> The UI thread never blocks. All background work uses `std::jthread` + `std::stop_token`.

### 8.1 Threading Model

| Thread | Role | Rules |
|---|---|---|
| **UI / Main** | wxWidgets event loop | Never blocks. Never does I/O or heavy decimation. |
| **Data Ingest** (`std::jthread`) | Live sensor/network feeds | Lock-free SPSC queue (`boost::lockfree::spsc_queue`) or mutex-guarded `RingBuffer`. |
| **Compute / Layout** (`std::jthread`) | Downsampling & `FrameList` generation | Produces immutable/swappable `FrameList` snapshots off the UI thread. |

### 8.2 UI Updates — `wxQueueEvent` Only

Background threads must **never** call wxWidgets functions directly.  
All UI updates go through `wxQueueEvent` or `wxCallAfter`.

```cpp
// ✅ CORRECT
void TelemetryWorker(std::stop_token stop) {
    while (!stop.stop_requested()) {
        // Process batch...
        auto *evt = new FrameReadyEvent();
        wxQueueEvent(m_chart_ctrl, evt);  // thread-safe
    }
}

// ❌ WRONG — undefined behaviour on all platforms
void TelemetryWorker() {
    m_chart_ctrl->Refresh();               // CRASH
    m_status_bar->SetLabel("Streaming");   // CRASH
}
```

### 8.3 Shared State — Lock-Free, `std::atomic`, or `std::mutex`

```cpp
// ✅ CORRECT — atomic for single primitives
std::atomic<std::size_t> m_samples_ingested{0};
std::atomic<bool>        m_stream_active{false};

// ✅ CORRECT — mutex for multi-field structs
struct SeriesSnapshot {
    std::vector<float> m_values;
    mutable std::mutex m_mutex;

    void Append(float v) {
        std::lock_guard lock(m_mutex);
        m_values.push_back(v);
    }

    [[nodiscard]] std::size_t Size() const {
        std::lock_guard lock(m_mutex);
        return m_values.size();
    }
};

// ❌ WRONG — data race — undefined behaviour
int m_count = 0;
// Thread 1 and Thread 2 both call:
m_count++;   // read-modify-write is NOT atomic
```

---

## 9. Documentation & Comments

> Document **WHY**. The code says **WHAT**. You say **WHY**.

### 9.1 Doxygen On All Public APIs (`include/chartra/`)

Every public class, struct, concept, enum, and method in `include/chartra/` must carry Doxygen comments (`///`) documenting:
- `@brief`, `@tparam`, `@param`, `@return`
- **Complexity & Allocation Contract:** e.g., `$O(1)$ time, zero heap allocations.`
- **Thread-Safety Guarantee:** e.g., `Thread-safe: guarded by m_mutex.`
- **Class Invariants:** e.g., `Invariant: m_count <= m_capacity.`

```cpp
/// @brief Thread-safe fixed-size ring buffer.
///
/// Supports overflow policies via scoped enum parameter.
/// For live data streams (ECG, BP, stock feed) use OverflowPolicy::OVERWRITE_OLDEST.
///
/// @tparam T  Element type. Must satisfy Bufferable concept.
///
/// Thread-safety: All public methods are thread-safe. Guarded by m_mutex.
/// Invariant:     m_count <= m_capacity at all times.
/// Invariant:     m_head < m_capacity && m_tail < m_capacity.
template<Bufferable T>
class RingBuffer {
public:
    /// @brief  Push an item into the buffer.
    /// @param  value  Item to push. Moved if rvalue passed.
    /// @return void on success, BufferError::FULL if full and policy is REJECT_NEW.
    [[nodiscard]] auto TryPush(T value) noexcept
        -> std::expected<void, BufferError>;
};
```

### 9.2 Inline Comments — WHY Not WHAT

```cpp
// ✅ CORRECT — explains reasoning
// Modulo wrap — (tail + 1) % N brings index back to 0 after last slot
m_tail = (m_tail + 1) % m_capacity;

// OverwriteOldest: advance head to sacrifice oldest data.
// This keeps the buffer live — producer thread is never blocked.
m_head = (m_head + 1) % m_capacity;

// Thread-safe: return copy under lock.
// Caller reads the copy after mutex release — no data race possible.
std::lock_guard lock(m_mutex);
return m_snapshot;   // copy is intentional here

// ❌ WRONG — restates the code
// Increment tail
m_tail++;
// Check if empty
if (m_count == 0) return;
// Lock the mutex
std::lock_guard lock(m_mutex);
```

---

## 10. Class & API Design

### 10.1 Class Declaration Order

Always: `public` -> `protected` -> `private`.  
Rule of Five always explicitly stated.

```cpp
class RingBuffer {
public:
    // 1. Constructors & destructor
    explicit RingBuffer(std::size_t capacity);
    ~RingBuffer() = default;

    // 2. Rule of Five — always explicit, never implicit
    RingBuffer(const RingBuffer &)            = delete;   // non-copyable
    RingBuffer &operator=(const RingBuffer &) = delete;
    RingBuffer(RingBuffer &&) noexcept            = default;
    RingBuffer &operator=(RingBuffer &&) noexcept = default;

    // 3. Public API — [[nodiscard]] on everything that matters
    [[nodiscard]] auto TryPush(T value) noexcept
        -> std::expected<void, BufferError>;

    [[nodiscard]] auto TryPop() noexcept
        -> std::expected<T, BufferError>;

    [[nodiscard]] bool        IsEmpty()  const noexcept;
    [[nodiscard]] bool        IsFull()   const noexcept;
    [[nodiscard]] std::size_t Size()     const noexcept;
    [[nodiscard]] std::size_t Capacity() const noexcept;

    void Clear() noexcept;

protected:
    // 4. Protected — subclass hooks only

private:
    // 5. Private implementation
    std::vector<T>     m_buffer;
    std::size_t        m_capacity {0};
    std::size_t        m_head     {0};
    std::size_t        m_tail     {0};
    std::size_t        m_count    {0};
    mutable std::mutex m_mutex;
};
```

### 10.2 No Boolean Function Parameters

Replace `bool` parameters with scoped enum flags. Call sites become self-documenting.

```cpp
// ✅ CORRECT — call site is readable
enum class OverflowPolicy { OVERWRITE_OLDEST, REJECT_NEW };
enum class ScaleType      { LINEAR, LOGARITHMIC };

void ConfigureSeries(OverflowPolicy policy = OverflowPolicy::OVERWRITE_OLDEST,
                     ScaleType      scale  = ScaleType::LINEAR);

// Self-documenting
series.ConfigureSeries(OverflowPolicy::OVERWRITE_OLDEST, ScaleType::LINEAR);

// ❌ WRONG — what do these mean at the call site?
void ConfigureSeries(bool overwrite, bool logarithmic);
series.ConfigureSeries(true, false);  // ??
```

### 10.3 Explicit Single-Argument Constructors

```cpp
// ✅ CORRECT
explicit RingBuffer(std::size_t capacity);
explicit WxRenderer(RendererConfig config);
explicit Theme(ThemeId id);

// ❌ WRONG — allows dangerous implicit conversion
RingBuffer(std::size_t capacity);
// Someone writes: RingBuffer buf = 42;  — compiles! Bug.
```

### 10.4 No Default In Enum Switch

When switching on an enum, list **all** values explicitly.  
Omit `default`. The compiler warns when a new enum value is added but not handled.

```cpp
// ✅ CORRECT — compiler warns if new ChartType added unhandled
switch (chart_type) {
    case ChartType::LINE:        RenderLine();    break;
    case ChartType::BAR:         RenderBar();     break;
    case ChartType::AREA:        RenderArea();    break;
    case ChartType::SCATTER:     RenderScatter(); break;
    case ChartType::PIE:         RenderPie();     break;
    case ChartType::CANDLESTICK: RenderCandle();  break;
    // no default — intentional
}

// ❌ WRONG — new ChartType silently falls into default, bug hidden
switch (chart_type) {
    case ChartType::LINE: RenderLine(); break;
    default: break;   // hides unhandled cases
}
```

---

## 11. Third-Party Libraries & FFI Isolation

### 11.1 Leveraging Boost Without Boundary Leakage

- Use audited Boost libraries (`boost::lockfree::spsc_queue`, `boost::accumulators`, `boost::geometry`, `boost::safe_numerics`) inside `src/` implementations instead of reinventing low-level primitives.
- **Strict Isolation Rule:** Boost and wxWidgets headers must **never** be included in `include/chartra/ffi/chartra_c.h` and should be kept out of public `include/chartra/` interfaces whenever standard C++23 types suffice, keeping the core portable to Rust, Python, Go, and WebAssembly.

### 11.2 Flat C ABI Boundary (`include/chartra/ffi/chartra_c.h`)

- Expose opaque handles (`typedef struct ChartraChart_T *ChartraChartHandle;`).
- Pass arrays strictly as `(const float *data, size_t count)` with explicit status return codes (`ChartraStatus`).
- Catch all C++ exceptions inside `src/ffi/*.cpp` before crossing back into C; an exception crossing an `extern "C"` boundary is undefined behavior.

---

## 12. Build System & Tooling

### 12.1 Modern CMake — Per-Target Settings

CMake 4.2+ is the minimum. Generate `compile_commands.json` for Neovim (`clangd`) and `clang-tidy`.

```cmake
cmake_minimum_required(VERSION 4.2)
project(chartra CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(chartra_kernel STATIC
    src/ds/ring_buffer.cpp
    src/kernel/line_chart.cpp
    src/render/frame_list.cpp
)

# Per-target — never global settings
target_compile_features(chartra_kernel PUBLIC cxx_std_23)

target_include_directories(chartra_kernel
    PUBLIC  \${CMAKE_SOURCE_DIR}/include
    PRIVATE \${CMAKE_SOURCE_DIR}/src
)

target_compile_options(chartra_kernel PRIVATE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
    -Wnull-dereference -Wformat=2 -Werror
    -fstack-protector-strong -D_FORTIFY_SOURCE=3
    -march=native    # Zen 4 — Ryzen 7 Pro 7840U
)
```

### 12.2 Zero Warnings & Runtime Hardening

- Compile with **Clang 22** during development (`-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE`) and verify releases with **GCC 16** (`-D_GLIBCXX_ASSERTIONS`).
- Run test suites under AddressSanitizer + UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`) and ThreadSanitizer (`-fsanitize=thread`).
- All targets compile with `-Werror`. A warning is a bug waiting to happen.

### 12.3 FetchContent For Dependencies

```cmake
# Header-only / fast-compiling — FetchContent with pinned tag
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY [https://github.com/gabime/spdlog.git](https://github.com/gabime/spdlog.git)
    GIT_TAG        v1.14.1    # always pin to a tag — never main
    GIT_SHALLOW    TRUE
    SOURCE_DIR     \${CMAKE_SOURCE_DIR}/libs/spdlog
)
FetchContent_MakeAvailable(spdlog)

# Heavy deps — system package manager
find_package(Boost REQUIRED COMPONENTS geometry)
find_package(wxWidgets REQUIRED COMPONENTS core base graphics)
```

**Pinning rule:** Always pin to a tag. Never to `main` or `master`.

### 12.4 `.clang-tidy` Configuration

Place in every project root alongside `.clang-format`.

```yaml
# .clang-tidy
Checks: >
  -*,
  clang-diagnostic-*,
  clang-analyzer-*,
  clang-analyzer-security.*,
  bugprone-*,
  cert-*,
  concurrency-*,
  cppcoreguidelines-*,
  modernize-*,
  performance-*,
  readability-*,
  -modernize-use-trailing-return-type

WarningsAsErrors: '*'
HeaderFilterRegex: '^(include|src|ui|tests)/.*'
```

---

## 13. Quick Reference Card

### Naming At A Glance

| Type | Convention | Example |
|---|---|---|
| Class / Struct / Concept | `PascalCase` | `RingBuffer`, `Bufferable` |
| Interface (pure abstract) | `IPascalCase` | `IRenderer`, `ILayer` |
| Method | `PascalCase()` | `TryPush()`, `RenderFrame()` |
| Free function | `snake_case()` | `parse_args()`, `setup_log()` |
| Local / Parameter variable | `snake_case` | `track_path`, `frame_count` |
| **Member variable** | **`m_snake_case`** | **`m_capacity`, `m_head`** |
| Static member | `s_snake_case` | `s_instance_count` |
| Constant / Enum value | `ALL_CAPS` | `MAX_SIZE`, `BufferError::FULL` |
| Template parameter | `PascalCase` | `typename T`, `std::size_t Cap` |
| Concept | `PascalCase` | `Bufferable`, `Renderable` |
| Namespace | `lowercase` | `chartra::ds`, `chartra::kernel` |
| File | `snake_case.hpp` | `ring_buffer.hpp` |

### Feature & Security Checklist

| | Feature | When |
|---|---|---|
| ✅ | `std::expected<T, E>` | All fallible operations |
| ✅ | `std::jthread` + `stop_token` | All background threads |
| ✅ | `std::generator<T>` | Lazy sequences, file scanning |
| ✅ | `std::unique_ptr` | Exclusive ownership — always |
| ✅ | `std::span<T>` | Non-owning array views |
| ✅ | `[[nodiscard]]` | All fallible / factory / status functions |
| ✅ | Concepts + `requires` | All template constraints |
| ✅ | RAII | Every resource — mutex, file, buffer |
| ✅ | `wxQueueEvent` | All UI updates from threads |
| ✅ | `#pragma once` | All `.hpp` headers |
| ✅ | `m_` prefix | All non-static member variables |
| ✅ | File header block | Every `.hpp` and `.cpp` |
| ❌ | `raw new / delete` | Use smart pointers |
| ❌ | `std::thread` | Use `std::jthread` |
| ❌ | C-style cast `(int)x` | Use `static_cast<int>()` |
| ❌ | `bool` function params | Use scoped enum flags |
| ❌ | `T *` + `size_t` pairs | Use `std::span<T>` |
| ❌ | Unprotected shared state | Use `atomic<>` or `mutex` |
| ❌ | Direct wx calls from thread | Use `wxQueueEvent` |
| ❌ | Raw owning pointers | Banned — smart pointers only |
| ❌ | SFINAE / `enable_if` | Use concepts |
| ❌ | `default` in enum `switch` | List all values explicitly |
| ❌ | Boost / wx in `chartra_c.h` | Keep C ABI completely isolated |

### File Header Template (Copy-Paste)

```cpp
// /////////////////////////////////////////////////////////////////////////////
// Name:        <relative/path/from/project/root.hpp>
// Purpose:     <one line description>
// Author:      Wanjare <wanjare@magpiny.dev>
// Created:     YYYY-MM-DD
// Copyright:   (c) 2026 Magpiny. All rights reserved.
// Licence:     Apache-2.0
// /////////////////////////////////////////////////////////////////////////////

#pragma once

// SPDX-License-Identifier: Apache-2.0
```

### Project Namespace Map

```cpp
namespace chartra::ds        { }   // ring_buffer, spsc_queue, snapshot
namespace chartra::geometry  { }   // coordinate transforms, viewports, hit-testing
namespace chartra::kernel    { }   // chart geometry, axis, layout, decimation
namespace chartra::render    { }   // IRenderer, FrameList, draw commands
namespace chartra::utilities { }   // Logger, diagnostics, compile-time helpers
namespace chartra::wx        { }   // wxWidgets adapter and wxChartCtrl UI shell
namespace dobar::core        { }   // IPlayer, MediaQueue, PlayerState
namespace dobar::ui          { }   // wx panels, widgets, theme
namespace sanya::core        { }   // ArchiveReader, ArchiveWriter, FormatDetector
namespace uyawa::editor      { }   // Rope, LSPClient, TreeSitter, CursorModel
```

---

*Magpiny (Wanjare) · Kenya · 2026 · Apache-2.0*  
*Chartra · Dobar · Uyawa · Sanya · sysinfoviewer*
