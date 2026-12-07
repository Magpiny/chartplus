# ChartPlus TypeScript & JavaScript Coding Guidelines

> **Scope:** Applies to `bindings/js/` and downstream `chartplusjs` packages.
> **Baseline:** [Microsoft TypeScript Coding Guidelines](https://github.com/microsoft/TypeScript/wiki/Coding-guidelines) adapted for high-performance, low-memory WebAssembly & cross-browser libraries.

---

## 1. Naming Conventions

| Construct | Convention | Example |
| :--- | :--- | :--- |
| Types, Interfaces, Classes, Enums | `PascalCase` — **never** prefix interfaces with `I` | `ChartConfig`, `Canvas2DRenderer`, `FrameList` |
| Functions, Methods, Parameters, Locals | `camelCase` | `exportFrameToSvg`, `resolveSafeViewport` |
| Private / Internal Fields | `camelCase` with `private` / `protected` modifier (no `_` prefix) | `private handle: number` |
| Module-Level True Constants | `UPPER_SNAKE_CASE` | `DEFAULT_SCRATCH_BYTES`, `MAX_COLOR_CACHE_SIZE` |
| File Names | `snake_case.ts` (consistent with `bindings/js/src/`) | `canvas_renderer.ts`, `browser_io.ts` |
| Enum Members | `UPPER_SNAKE_CASE` mirroring C FFI names | `CpLiveWindowMode.PAGED_SWEEP` |

---

## 2. Type System & Strictness

1. **Zero `any`:** Never use `any`. Use `unknown` with explicit type guards/narrowing.
2. **No `const enum`:** Never use `const enum` (breaks `isolatedModules`, `esbuild`, and `tsup` consumers). Use standard `enum` or `as const` objects.
3. **Explicit Public Contracts:** All public methods, exported functions, and class properties must have explicit parameter and return types.
4. **Immutability by Default:** Mark interface properties and array parameters `readonly` whenever mutation is not required.
5. **Exact Optional Properties:** `tsconfig.json` enforces `strict`, `noUncheckedIndexedAccess`, `noImplicitOverride`, `noImplicitReturns`, `noFallthroughCasesInSwitch`, `verbatimModuleSyntax`, and `exactOptionalPropertyTypes`.
6. **Type-Only Imports:** Always use `import type { ... }` for type-only imports (`verbatimModuleSyntax`).

---

## 3. WebAssembly & Memory Discipline (Low-Memory Guarantee)

1. **Never Cache `HEAP*` Views Across Allocations:** Under `-sALLOW_MEMORY_GROWTH=1`, any call to `_malloc`, `arena.alloc()`, or `arena.writeUtf8()` may grow and detach `HEAPU8`/`HEAPU32`/`HEAPF64`. Always read `runtime.exports.HEAP*` *after* all allocations in a scope complete.
2. **Auto-Shrinking Scratch Arena:** Transient large uploads (e.g., 1M-sample `Float64Array`) must shrink the scratch buffer back to the baseline cap (`64 KiB`) once the outermost `withScratch()` unwinds.
3. **Deterministic Native Cleanup:** Every class holding a native WASM handle must:
   - Implement `destroy(): void` (idempotent, zeroes handle immediately).
   - Implement `[Symbol.dispose](): void` for TypeScript `using` blocks.
   - Register with `FinalizationRegistry` as a leak-prevention safety net (unregistered in `destroy()`).
4. **Bounded JS Caches:** Any renderer cache (e.g., RGBA CSS strings) must have a hard maximum entry count so long-running dashboards never leak JS heap.
5. **Zero Per-Frame Garbage:** Avoid allocating temporary arrays (`setLineDash`), `DataView` instances, or formatted CSS strings inside hot draw loops.

---

## 4. Cross-Browser & Runtime Portability

1. **Worker & Node Safe:** Never assume `window` or `document` exists at module load time or inside `Canvas2DRenderer`. Use `globalThis.devicePixelRatio ?? 1` and support both `HTMLCanvasElement` and `OffscreenCanvas`.
2. **Safari Clipboard Compliance:** Pass a `Promise<Blob>` synchronously to `new ClipboardItem({ "image/png": blobPromise })` inside user-gesture handlers; never `await` before calling `navigator.clipboard.write(...)`.
3. **Normalized Input Events:** Normalize `WheelEvent.deltaMode` across Firefox (`DOM_DELTA_LINE`), Chrome, Safari, and Edge, and coalesce high-frequency `pointermove` / `wheel` / `ResizeObserver` events with `requestAnimationFrame`.
4. **Fill Rule & Clip Safety:** Use `"evenodd"` for polygon/arc fills (matching `WxRenderer` / SVG / PDF) and track `clipDepth` to guarantee balanced `ctx.save()` / `ctx.restore()`.

---

## 5. Formatting & Verification

- 4-space indentation, double quotes, semicolons, trailing commas in multiline structures, 100-column soft limit.
- Every change must pass:
  - `npm run lint` (0 errors, 0 warnings)
  - `npm run typecheck` (`tsc --noEmit`, 0 errors)
  - `npm test` (Vitest 100% pass)
