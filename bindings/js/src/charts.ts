// src/charts.ts
// SPDX-License-Identifier: Apache-2.0
import { ChartBase } from "./chart_base.js";
import {
    CpCandleStyle,
    CpCategoricalStackMode,
    CpChartScaleMode,
    CpDecimationAlgorithm,
    CpHeatmapPalette,
    CpHistogramBinRule,
    CpHistogramNormalization,
    CpLineDashStyle,
    CpLineSeriesMode,
} from "./enums.js";
import { resolveSafeViewport } from "./frame_list.js";
import { SpscTelemetryQueue } from "./telemetry.js";
import type {
    BarColumnOptions,
    CandlestickOptions,
    CategoricalSeriesSpec,
    ChartConfig,
    ColorRgba,
    ComboLineSeriesSpec,
    HeatmapOptions,
    HistogramBin,
    HistogramOptions,
    LineHitResult,
    LineSeriesSpec,
    OhlcSample,
    PieChartOptions,
    PieSliceSpec,
    Point2DInput,
    RadialChartConfig,
    ScatterSeriesSpec,
    ScreenPoint,
    Viewport,
} from "./types.js";
import { type ChartplusRuntime, LayoutIdx, type ScratchArena } from "./wasm_loader.js";

function allocHandle(
    runtime: ChartplusRuntime,
    fn: (arena: ScratchArena, outPtr: number) => number,
    context: string,
): number {
    return runtime.withScratch((arena) => {
        const outPtr = arena.alloc(4, 4);
        const status = fn(arena, outPtr);
        runtime.checkStatus(status, context);
        return runtime.exports.HEAPU32[outPtr >> 2]!;
    });
}

function writeLineSeriesSpec(
    arena: ScratchArena,
    rt: ChartplusRuntime,
    spec: LineSeriesSpec,
): number {
    const L = rt.layout;
    const ptr = arena.zero(L[LayoutIdx.SIZE_LINE_SPEC]!, 8);
    const namePtr = spec.name !== undefined ? arena.writeUtf8(spec.name) : 0;

    const u8 = rt.exports.HEAPU8;
    const i32 = rt.exports.HEAP32;
    const u32 = rt.exports.HEAPU32;
    const f64 = rt.exports.HEAPF64;

    u32[ptr >> 2] = namePtr;
    if (spec.color !== undefined) {
        u8[ptr + L[LayoutIdx.OFF_LINE_HAS_COLOR]!] = 1;
        rt.writeRgba(ptr + L[LayoutIdx.OFF_LINE_COLOR]!, spec.color);
    }
    i32[(ptr + L[LayoutIdx.OFF_LINE_MODE]!) >> 2] = spec.mode ?? CpLineSeriesMode.LINE_ONLY;
    i32[(ptr + L[LayoutIdx.OFF_LINE_DASH]!) >> 2] = spec.dashStyle ?? CpLineDashStyle.SOLID;
    f64[(ptr + L[LayoutIdx.OFF_LINE_WIDTH]!) >> 3] = spec.lineWidth ?? 0.0;
    u8[ptr + L[LayoutIdx.OFF_LINE_MARKERS]!] = spec.showMarkers ? 1 : 0;
    u8[ptr + L[LayoutIdx.OFF_LINE_VISIBLE]!] = (spec.visible ?? true) ? 1 : 0;
    i32[(ptr + L[LayoutIdx.OFF_LINE_DECIM]!) >> 2] = spec.decimation ?? CpDecimationAlgorithm.LTTB;
    u32[(ptr + L[LayoutIdx.OFF_LINE_MAX_PTS]!) >> 2] = spec.maxRenderPoints ?? 4000;
    u32[(ptr + L[LayoutIdx.OFF_LINE_MAX_RETAINED]!) >> 2] = spec.maxRetainedSamples ?? 65536;

    return ptr;
}

function writeScatterSeriesSpec(
    arena: ScratchArena,
    rt: ChartplusRuntime,
    spec: ScatterSeriesSpec,
): number {
    const L = rt.layout;
    const ptr = arena.zero(L[LayoutIdx.SIZE_SCATTER_SPEC]!, 8);
    const namePtr = spec.name !== undefined ? arena.writeUtf8(spec.name) : 0;

    const u8 = rt.exports.HEAPU8;
    const i32 = rt.exports.HEAP32;
    const u32 = rt.exports.HEAPU32;
    const f64 = rt.exports.HEAPF64;

    u32[ptr >> 2] = namePtr;
    if (spec.color !== undefined) {
        u8[ptr + L[LayoutIdx.OFF_SCAT_HAS_COLOR]!] = 1;
        rt.writeRgba(ptr + L[LayoutIdx.OFF_SCAT_COLOR]!, spec.color);
    }
    f64[(ptr + L[LayoutIdx.OFF_SCAT_RADIUS]!) >> 3] = spec.pointRadius ?? 4.0;
    u8[ptr + L[LayoutIdx.OFF_SCAT_ALPHA]!] = (spec.fillAlpha ?? 210) & 0xff;
    u8[ptr + L[LayoutIdx.OFF_SCAT_STEMS]!] = (spec.showDropStemsIn3d ?? true) ? 1 : 0;
    u8[ptr + L[LayoutIdx.OFF_SCAT_VISIBLE]!] = (spec.visible ?? true) ? 1 : 0;
    i32[(ptr + L[LayoutIdx.OFF_SCAT_DECIM]!) >> 2] = spec.decimation ?? CpDecimationAlgorithm.NONE;
    u32[(ptr + L[LayoutIdx.OFF_SCAT_MAX_PTS]!) >> 2] = spec.maxRenderPoints ?? 10000;

    return ptr;
}

function writeBarColumnOptions(
    arena: ScratchArena,
    rt: ChartplusRuntime,
    options?: BarColumnOptions,
): number {
    const L = rt.layout;
    const ptr = arena.zero(L[LayoutIdx.SIZE_BAR_COL_OPTS]!, 8);
    const u8 = rt.exports.HEAPU8;
    const i32 = rt.exports.HEAP32;
    const f64 = rt.exports.HEAPF64;

    i32[(ptr + L[LayoutIdx.OFF_BC_STACK]!) >> 2] =
        options?.stackMode ?? CpCategoricalStackMode.GROUPED;
    f64[(ptr + L[LayoutIdx.OFF_BC_FILL_RATIO]!) >> 3] = options?.categoryFillRatio ?? 0.72;
    f64[(ptr + L[LayoutIdx.OFF_BC_GAP_RATIO]!) >> 3] = options?.groupGapRatio ?? 0.14;
    u8[ptr + L[LayoutIdx.OFF_BC_SHOW_CAT]!] = (options?.showCategoryLabels ?? true) ? 1 : 0;
    u8[ptr + L[LayoutIdx.OFF_BC_SHOW_VAL]!] = options?.showValueLabels ? 1 : 0;

    return ptr;
}

function writeCategoricalSeriesSpec(
    arena: ScratchArena,
    rt: ChartplusRuntime,
    spec: CategoricalSeriesSpec,
): number {
    const L = rt.layout;
    const ptr = arena.zero(L[LayoutIdx.SIZE_CAT_SPEC]!, 8);
    const namePtr = spec.name !== undefined ? arena.writeUtf8(spec.name) : 0;
    const vals = arena.writeFloat64Array(spec.values);

    const u8 = rt.exports.HEAPU8;
    const u32 = rt.exports.HEAPU32;

    u32[ptr >> 2] = namePtr;
    if (spec.color !== undefined) {
        u8[ptr + L[LayoutIdx.OFF_CAT_HAS_COLOR]!] = 1;
        rt.writeRgba(ptr + L[LayoutIdx.OFF_CAT_COLOR]!, spec.color);
    }
    u8[ptr + L[LayoutIdx.OFF_CAT_VISIBLE]!] = (spec.visible ?? true) ? 1 : 0;
    u32[(ptr + L[LayoutIdx.OFF_CAT_VALUES]!) >> 2] = vals.ptr;
    u32[(ptr + L[LayoutIdx.OFF_CAT_COUNT]!) >> 2] = vals.count;

    return ptr;
}

function writeComboLineSeriesSpec(
    arena: ScratchArena,
    rt: ChartplusRuntime,
    spec: ComboLineSeriesSpec,
): number {
    const L = rt.layout;
    const ptr = arena.zero(L[LayoutIdx.SIZE_COMBO_LINE_SPEC]!, 8);
    const namePtr = spec.name !== undefined ? arena.writeUtf8(spec.name) : 0;
    const vals = arena.writeFloat64Array(spec.values);

    const u8 = rt.exports.HEAPU8;
    const i32 = rt.exports.HEAP32;
    const u32 = rt.exports.HEAPU32;
    const f64 = rt.exports.HEAPF64;

    u32[ptr >> 2] = namePtr;
    if (spec.color !== undefined) {
        u8[ptr + L[LayoutIdx.OFF_COMBO_HAS_COLOR]!] = 1;
        rt.writeRgba(ptr + L[LayoutIdx.OFF_COMBO_COLOR]!, spec.color);
    }
    i32[(ptr + L[LayoutIdx.OFF_COMBO_MODE]!) >> 2] = spec.mode ?? CpLineSeriesMode.LINE_ONLY;
    i32[(ptr + L[LayoutIdx.OFF_COMBO_DASH]!) >> 2] = spec.dashStyle ?? CpLineDashStyle.SOLID;
    f64[(ptr + L[LayoutIdx.OFF_COMBO_WIDTH]!) >> 3] = spec.lineWidth ?? 0.0;
    u8[ptr + L[LayoutIdx.OFF_COMBO_MARKERS]!] = spec.showMarkers ? 1 : 0;
    u8[ptr + L[LayoutIdx.OFF_COMBO_SEC_Y]!] = spec.useSecondaryYAxis ? 1 : 0;
    u8[ptr + L[LayoutIdx.OFF_COMBO_VISIBLE]!] = (spec.visible ?? true) ? 1 : 0;
    u32[(ptr + L[LayoutIdx.OFF_COMBO_VALUES]!) >> 2] = vals.ptr;
    u32[(ptr + L[LayoutIdx.OFF_COMBO_COUNT]!) >> 2] = vals.count;

    return ptr;
}

function writeCandlestickOptions(
    arena: ScratchArena,
    rt: ChartplusRuntime,
    options?: CandlestickOptions,
): number {
    const L = rt.layout;
    const ptr = arena.zero(L[LayoutIdx.SIZE_CANDLE_OPTS]!, 8);
    const u8 = rt.exports.HEAPU8;
    const i32 = rt.exports.HEAP32;
    const f64 = rt.exports.HEAPF64;

    i32[(ptr + L[LayoutIdx.OFF_CND_STYLE]!) >> 2] =
        options?.style ?? CpCandleStyle.CANDLESTICK;
    f64[(ptr + L[LayoutIdx.OFF_CND_BODY_RATIO]!) >> 3] = options?.bodyWidthRatio ?? 0.64;
    f64[(ptr + L[LayoutIdx.OFF_CND_WICK_PX]!) >> 3] = options?.wickWidthPx ?? 1.5;
    u8[ptr + L[LayoutIdx.OFF_CND_HOLLOW]!] = options?.hollowBullish ? 1 : 0;
    u8[ptr + L[LayoutIdx.OFF_CND_SHOW_CAT]!] = (options?.showCategoryLabels ?? true) ? 1 : 0;

    if (options?.bullishColor !== undefined) {
        u8[ptr + L[LayoutIdx.OFF_CND_HAS_BULL]!] = 1;
        rt.writeRgba(ptr + L[LayoutIdx.OFF_CND_BULL_COLOR]!, options.bullishColor);
    }
    if (options?.bearishColor !== undefined) {
        u8[ptr + L[LayoutIdx.OFF_CND_HAS_BEAR]!] = 1;
        rt.writeRgba(ptr + L[LayoutIdx.OFF_CND_BEAR_COLOR]!, options.bearishColor);
    }

    return ptr;
}

function writeOhlcSampleAt(
    arena: ScratchArena,
    rt: ChartplusRuntime,
    ptr: number,
    sample: OhlcSample,
): void {
    const L = rt.layout;
    const labelPtr = sample.label !== undefined ? arena.writeUtf8(sample.label) : 0;
    const f64 = rt.exports.HEAPF64;
    const u32 = rt.exports.HEAPU32;
    const base = ptr >> 3;

    f64[base] = sample.open;
    f64[base + 1] = sample.high;
    f64[base + 2] = sample.low;
    f64[base + 3] = sample.close;
    u32[(ptr + L[LayoutIdx.OFF_OHLC_LABEL]!) >> 2] = labelPtr;
}

function writePieChartOptions(
    arena: ScratchArena,
    rt: ChartplusRuntime,
    options?: PieChartOptions,
): number {
    const L = rt.layout;
    const ptr = arena.zero(L[LayoutIdx.SIZE_PIE_OPTS]!, 8);
    const u8 = rt.exports.HEAPU8;
    const f64 = rt.exports.HEAPF64;

    f64[(ptr + L[LayoutIdx.OFF_PIE_INNER_RATIO]!) >> 3] = options?.innerRadiusRatio ?? 0.0;
    f64[(ptr + L[LayoutIdx.OFF_PIE_START_DEG]!) >> 3] = options?.startAngleDeg ?? -90.0;
    f64[(ptr + L[LayoutIdx.OFF_PIE_EXPLODE_PX]!) >> 3] = options?.explodeOffsetPx ?? 12.0;
    f64[(ptr + L[LayoutIdx.OFF_PIE_EXTRUDE_PX]!) >> 3] = options?.extrudeDepthPx ?? 18.0;
    u8[ptr + L[LayoutIdx.OFF_PIE_SHOW_LABELS]!] = (options?.showSliceLabels ?? true) ? 1 : 0;
    u8[ptr + L[LayoutIdx.OFF_PIE_SHOW_PCT]!] = (options?.showPercentages ?? true) ? 1 : 0;

    return ptr;
}

function writePieSliceAt(
    arena: ScratchArena,
    rt: ChartplusRuntime,
    ptr: number,
    slice: PieSliceSpec,
): void {
    const L = rt.layout;
    const labelPtr = slice.label !== undefined ? arena.writeUtf8(slice.label) : 0;
    const u8 = rt.exports.HEAPU8;
    const u32 = rt.exports.HEAPU32;
    const f64 = rt.exports.HEAPF64;

    u32[ptr >> 2] = labelPtr;
    f64[(ptr + L[LayoutIdx.OFF_PIE_VALUE]!) >> 3] = slice.value;
    if (slice.color !== undefined) {
        u8[ptr + L[LayoutIdx.OFF_PIE_HAS_COLOR]!] = 1;
        rt.writeRgba(ptr + L[LayoutIdx.OFF_PIE_COLOR]!, slice.color);
    }
    u8[ptr + L[LayoutIdx.OFF_PIE_EXPLODED]!] = slice.exploded ? 1 : 0;
    u8[ptr + L[LayoutIdx.OFF_PIE_VISIBLE]!] = (slice.visible ?? true) ? 1 : 0;
}

function writeHeatmapOptions(
    arena: ScratchArena,
    rt: ChartplusRuntime,
    options?: HeatmapOptions,
): number {
    const L = rt.layout;
    const ptr = arena.zero(L[LayoutIdx.SIZE_HEATMAP_OPTS]!, 8);
    const u8 = rt.exports.HEAPU8;
    const i32 = rt.exports.HEAP32;
    const f64 = rt.exports.HEAPF64;

    i32[(ptr + L[LayoutIdx.OFF_HM_PALETTE]!) >> 2] =
        options?.palette ?? CpHeatmapPalette.VIRIDIS;
    if (options?.minValue !== undefined) {
        u8[ptr + L[LayoutIdx.OFF_HM_HAS_MIN]!] = 1;
        f64[(ptr + L[LayoutIdx.OFF_HM_MIN_VAL]!) >> 3] = options.minValue;
    }
    if (options?.maxValue !== undefined) {
        u8[ptr + L[LayoutIdx.OFF_HM_HAS_MAX]!] = 1;
        f64[(ptr + L[LayoutIdx.OFF_HM_MAX_VAL]!) >> 3] = options.maxValue;
    }
    f64[(ptr + L[LayoutIdx.OFF_HM_GAP_PX]!) >> 3] = options?.cellGapPx ?? 1.0;
    u8[ptr + L[LayoutIdx.OFF_HM_SHOW_AXIS]!] = (options?.showAxisLabels ?? true) ? 1 : 0;
    u8[ptr + L[LayoutIdx.OFF_HM_SHOW_CELL]!] = options?.showCellValues ? 1 : 0;
    u8[ptr + L[LayoutIdx.OFF_HM_PRECISION]!] = (options?.valuePrecision ?? 2) & 0xff;

    return ptr;
}

function writeHistogramOptions(
    arena: ScratchArena,
    rt: ChartplusRuntime,
    options?: HistogramOptions,
): number {
    const L = rt.layout;
    const ptr = arena.zero(L[LayoutIdx.SIZE_HIST_OPTS]!, 8);
    const namePtr = options?.seriesName !== undefined ? arena.writeUtf8(options.seriesName) : 0;

    const u8 = rt.exports.HEAPU8;
    const i32 = rt.exports.HEAP32;
    const u32 = rt.exports.HEAPU32;
    const f64 = rt.exports.HEAPF64;

    if (options?.seriesName !== undefined) {
        u32[(ptr + L[LayoutIdx.OFF_HIST_NAME]!) >> 2] = namePtr;
    }
    i32[(ptr + L[LayoutIdx.OFF_HIST_RULE]!) >> 2] =
        options?.binRule ?? CpHistogramBinRule.FREEDMAN_DIACONIS;
    i32[(ptr + L[LayoutIdx.OFF_HIST_NORM]!) >> 2] =
        options?.normalization ?? CpHistogramNormalization.COUNT;
    u32[(ptr + L[LayoutIdx.OFF_HIST_FIXED_CNT]!) >> 2] = options?.fixedBinCount ?? 10;
    u32[(ptr + L[LayoutIdx.OFF_HIST_MAX_CNT]!) >> 2] = options?.maxBinCount ?? 128;
    f64[(ptr + L[LayoutIdx.OFF_HIST_GAP_PX]!) >> 3] = options?.binGapPx ?? 1.5;
    if (options?.color !== undefined) {
        u8[ptr + L[LayoutIdx.OFF_HIST_HAS_COLOR]!] = 1;
        rt.writeRgba(ptr + L[LayoutIdx.OFF_HIST_COLOR]!, options.color);
    }
    u8[ptr + L[LayoutIdx.OFF_HIST_SHOW_LABELS]!] = options?.showBinLabels ? 1 : 0;

    return ptr;
}

// ============================================================================
// 1. Line & Area Chart
// ============================================================================

export class LineChart extends ChartBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig) {
        const handle = allocHandle(
            runtime,
            (arena, outPtr) => {
                const cfgPtr = runtime.writeChartConfig(arena, config);
                return runtime.exports._CpChartLineCreate(cfgPtr, outPtr);
            },
            "CpChartLineCreate",
        );
        super(runtime, handle);
    }

    public addSeries(spec: LineSeriesSpec, points: Point2DInput): number {
        const h = this.rawHandle;
        return this.runtime.withScratch((arena) => {
            const specPtr = writeLineSeriesSpec(arena, this.runtime, spec);
            const pts = arena.writePoints2D(points);
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpChartLineAddSeries(
                h,
                specPtr,
                pts.ptr,
                pts.count,
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpChartLineAddSeries");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public updateSeriesData(seriesIdx: number, points: Point2DInput): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const pts = arena.writePoints2D(points);
            const status = this.runtime.exports._CpChartLineUpdateSeriesData(
                h,
                seriesIdx,
                pts.ptr,
                pts.count,
            );
            this.runtime.checkStatus(status, "CpChartLineUpdateSeriesData");
        });
        return this;
    }

    public pushLiveSample(seriesIdx: number, x: number, y: number): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const ptPtr = arena.writePoint2D(x, y);
            const status = this.runtime.exports._CpChartLinePushLiveSample(h, seriesIdx, ptPtr);
            this.runtime.checkStatus(status, "CpChartLinePushLiveSample");
        });
        return this;
    }

    public pushLiveSamples(seriesIdx: number, points: Point2DInput): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const pts = arena.writePoints2D(points);
            if (pts.count === 0) return;
            const status = this.runtime.exports._CpChartLinePushLiveSamples(
                h,
                seriesIdx,
                pts.ptr,
                pts.count,
            );
            this.runtime.checkStatus(status, "CpChartLinePushLiveSamples");
        });
        return this;
    }

    public resetLiveSessionYBounds(): this {
        const status = this.runtime.exports._CpChartLineResetLiveSessionYBounds(this.rawHandle);
        this.runtime.checkStatus(status, "CpChartLineResetLiveSessionYBounds");
        return this;
    }

    public setSeriesVisible(seriesIdx: number, visible: boolean): this {
        const status = this.runtime.exports._CpChartLineSetSeriesVisible(
            this.rawHandle,
            seriesIdx,
            visible ? 1 : 0,
        );
        this.runtime.checkStatus(status, "CpChartLineSetSeriesVisible");
        return this;
    }

    public clearSeries(): this {
        const status = this.runtime.exports._CpChartLineClearSeries(this.rawHandle);
        this.runtime.checkStatus(status, "CpChartLineClearSeries");
        return this;
    }

    public findNearestPoint(
        viewport: Viewport,
        cursorPos: ScreenPoint,
        maxRadiusPx = 16.0,
    ): LineHitResult | null {
        const h = this.rawHandle;
        const vp = resolveSafeViewport(this.runtime, viewport);
        const L = this.runtime.layout;

        return this.runtime.withScratch((arena) => {
            const vpPtr = arena.writeViewport(vp);
            const cursorPtr = arena.writePoint2D(cursorPos.x, cursorPos.y);
            const foundPtr = arena.zero(4, 4);
            const hitPtr = arena.zero(L[LayoutIdx.SIZE_LINE_HIT]!, 8);
            const status = this.runtime.exports._CpChartLineFindNearestPoint(
                h,
                vpPtr,
                cursorPtr,
                maxRadiusPx,
                foundPtr,
                hitPtr,
            );
            this.runtime.checkStatus(status, "CpChartLineFindNearestPoint");

            if (this.runtime.exports.HEAPU8[foundPtr]! === 0) {
                return null;
            }

            const u32 = this.runtime.exports.HEAPU32;
            const f64 = this.runtime.exports.HEAPF64;
            const uIdx = hitPtr >> 2;
            const fIdx = hitPtr >> 3;

            return {
                seriesIdx: u32[uIdx]!,
                sampleIdx: u32[uIdx + 1]!,
                dataPoint: {
                    x: f64[fIdx + 1]!,
                    y: f64[fIdx + 2]!,
                },
                screenPoint: {
                    x: f64[fIdx + 3]!,
                    y: f64[fIdx + 4]!,
                },
                distanceSq: f64[fIdx + 5]!,
            };
        });
    }

    protected toggleLegendItem(seriesIdx: number, visible: boolean): void {
        this.setSeriesVisible(seriesIdx, visible);
    }
}

// ============================================================================
// 2. Scatter Plot Chart
// ============================================================================

export class ScatterChart extends ChartBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig) {
        const handle = allocHandle(
            runtime,
            (arena, outPtr) => {
                const cfgPtr = runtime.writeChartConfig(arena, config);
                return runtime.exports._CpChartScatterCreate(cfgPtr, outPtr);
            },
            "CpChartScatterCreate",
        );
        super(runtime, handle);
    }

    public addSeries(spec: ScatterSeriesSpec, points: Point2DInput): number {
        const h = this.rawHandle;
        return this.runtime.withScratch((arena) => {
            const specPtr = writeScatterSeriesSpec(arena, this.runtime, spec);
            const pts = arena.writePoints2D(points);
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpChartScatterAddSeries(
                h,
                specPtr,
                pts.ptr,
                pts.count,
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpChartScatterAddSeries");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public updateSeriesData(seriesIdx: number, points: Point2DInput): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const pts = arena.writePoints2D(points);
            const status = this.runtime.exports._CpChartScatterUpdateSeriesData(
                h,
                seriesIdx,
                pts.ptr,
                pts.count,
            );
            this.runtime.checkStatus(status, "CpChartScatterUpdateSeriesData");
        });
        return this;
    }

    public setSeriesVisible(seriesIdx: number, visible: boolean): this {
        const status = this.runtime.exports._CpChartScatterSetSeriesVisible(
            this.rawHandle,
            seriesIdx,
            visible ? 1 : 0,
        );
        this.runtime.checkStatus(status, "CpChartScatterSetSeriesVisible");
        return this;
    }

    public clearSeries(): this {
        const status = this.runtime.exports._CpChartScatterClearSeries(this.rawHandle);
        this.runtime.checkStatus(status, "CpChartScatterClearSeries");
        return this;
    }

    protected toggleLegendItem(seriesIdx: number, visible: boolean): void {
        this.setSeriesVisible(seriesIdx, visible);
    }
}

// ============================================================================
// 3 & 4. Vertical Column & Horizontal Bar Charts
// ============================================================================

abstract class CategoricalBarColumnBase extends ChartBase {
    public setOptions(options: BarColumnOptions): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const optsPtr = writeBarColumnOptions(arena, this.runtime, options);
            const status = this.runtime.exports._CpChartBarColumnSetOptions(h, optsPtr);
            this.runtime.checkStatus(status, "CpChartBarColumnSetOptions");
        });
        return this;
    }

    public setCategories(categories: readonly string[]): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const catsPtr = arena.writeStringArray(categories);
            const status = this.runtime.exports._CpChartCategoricalSetCategories(
                h,
                catsPtr,
                categories.length,
            );
            this.runtime.checkStatus(status, "CpChartCategoricalSetCategories");
        });
        return this;
    }

    public addSeries(spec: CategoricalSeriesSpec): number {
        const h = this.rawHandle;
        return this.runtime.withScratch((arena) => {
            const specPtr = writeCategoricalSeriesSpec(arena, this.runtime, spec);
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpChartBarColumnAddSeries(h, specPtr, outIdxPtr);
            this.runtime.checkStatus(status, "CpChartBarColumnAddSeries");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public updateSeriesValues(seriesIdx: number, values: readonly number[] | Float64Array): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const vals = arena.writeFloat64Array(values);
            const status = this.runtime.exports._CpChartBarColumnUpdateSeriesValues(
                h,
                seriesIdx,
                vals.ptr,
                vals.count,
            );
            this.runtime.checkStatus(status, "CpChartBarColumnUpdateSeriesValues");
        });
        return this;
    }

    public setSeriesVisible(seriesIdx: number, visible: boolean): this {
        const status = this.runtime.exports._CpChartBarColumnSetSeriesVisible(
            this.rawHandle,
            seriesIdx,
            visible ? 1 : 0,
        );
        this.runtime.checkStatus(status, "CpChartBarColumnSetSeriesVisible");
        return this;
    }

    protected toggleLegendItem(seriesIdx: number, visible: boolean): void {
        this.setSeriesVisible(seriesIdx, visible);
    }
}

export class ColumnChart extends CategoricalBarColumnBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig, options?: BarColumnOptions) {
        const handle = allocHandle(
            runtime,
            (arena, outPtr) => {
                const cfgPtr = runtime.writeChartConfig(arena, config);
                const optsPtr = writeBarColumnOptions(arena, runtime, options);
                return runtime.exports._CpChartColumnCreate(cfgPtr, optsPtr, outPtr);
            },
            "CpChartColumnCreate",
        );
        super(runtime, handle);
    }
}

export class BarChart extends CategoricalBarColumnBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig, options?: BarColumnOptions) {
        const handle = allocHandle(
            runtime,
            (arena, outPtr) => {
                const cfgPtr = runtime.writeChartConfig(arena, config);
                const optsPtr = writeBarColumnOptions(arena, runtime, options);
                return runtime.exports._CpChartBarCreate(cfgPtr, optsPtr, outPtr);
            },
            "CpChartBarCreate",
        );
        super(runtime, handle);
    }
}

// ============================================================================
// 5. Dual-Axis Column + Line Combo Chart
// ============================================================================

export class ComboChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: ChartConfig,
        columnStackMode: CpCategoricalStackMode = CpCategoricalStackMode.GROUPED,
    ) {
        const handle = allocHandle(
            runtime,
            (arena, outPtr) => {
                const cfgPtr = runtime.writeChartConfig(arena, config);
                return runtime.exports._CpChartComboCreate(cfgPtr, columnStackMode, outPtr);
            },
            "CpChartComboCreate",
        );
        super(runtime, handle);
    }

    public setCategories(categories: readonly string[]): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const catsPtr = arena.writeStringArray(categories);
            const status = this.runtime.exports._CpChartCategoricalSetCategories(
                h,
                catsPtr,
                categories.length,
            );
            this.runtime.checkStatus(status, "CpChartCategoricalSetCategories");
        });
        return this;
    }

    public addColumnSeries(spec: CategoricalSeriesSpec): number {
        const h = this.rawHandle;
        return this.runtime.withScratch((arena) => {
            const specPtr = writeCategoricalSeriesSpec(arena, this.runtime, spec);
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpChartComboAddColumnSeries(h, specPtr, outIdxPtr);
            this.runtime.checkStatus(status, "CpChartComboAddColumnSeries");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public addLineSeries(spec: ComboLineSeriesSpec): number {
        const h = this.rawHandle;
        return this.runtime.withScratch((arena) => {
            const specPtr = writeComboLineSeriesSpec(arena, this.runtime, spec);
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpChartComboAddLineSeries(h, specPtr, outIdxPtr);
            this.runtime.checkStatus(status, "CpChartComboAddLineSeries");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }
}

// ============================================================================
// 6. Financial Candlestick & OHLC Chart
// ============================================================================

export class CandlestickChart extends ChartBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig, options?: CandlestickOptions) {
        const handle = allocHandle(
            runtime,
            (arena, outPtr) => {
                const cfgPtr = runtime.writeChartConfig(arena, config);
                const optsPtr = writeCandlestickOptions(arena, runtime, options);
                return runtime.exports._CpChartCandlestickCreate(cfgPtr, optsPtr, outPtr);
            },
            "CpChartCandlestickCreate",
        );
        super(runtime, handle);
    }

    public setOptions(options: CandlestickOptions): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const optsPtr = writeCandlestickOptions(arena, this.runtime, options);
            const status = this.runtime.exports._CpChartCandlestickSetOptions(h, optsPtr);
            this.runtime.checkStatus(status, "CpChartCandlestickSetOptions");
        });
        return this;
    }

    public setSamples(samples: readonly OhlcSample[]): this {
        const h = this.rawHandle;
        const sampleSize = this.runtime.layout[LayoutIdx.SIZE_OHLC_SAMPLE]!;
        this.runtime.withScratch((arena) => {
            const count = samples.length;
            const bufPtr = count > 0 ? arena.zero(count * sampleSize, 8) : 0;
            for (let i = 0; i < count; ++i) {
                writeOhlcSampleAt(arena, this.runtime, bufPtr + i * sampleSize, samples[i]!);
            }
            const status = this.runtime.exports._CpChartCandlestickSetSamples(h, bufPtr, count);
            this.runtime.checkStatus(status, "CpChartCandlestickSetSamples");
        });
        return this;
    }

    public appendSample(sample: OhlcSample): this {
        const h = this.rawHandle;
        const sampleSize = this.runtime.layout[LayoutIdx.SIZE_OHLC_SAMPLE]!;
        this.runtime.withScratch((arena) => {
            const samplePtr = arena.zero(sampleSize, 8);
            writeOhlcSampleAt(arena, this.runtime, samplePtr, sample);
            const status = this.runtime.exports._CpChartCandlestickAppendSample(h, samplePtr);
            this.runtime.checkStatus(status, "CpChartCandlestickAppendSample");
        });
        return this;
    }

    public updateLastSample(sample: OhlcSample): this {
        const h = this.rawHandle;
        const sampleSize = this.runtime.layout[LayoutIdx.SIZE_OHLC_SAMPLE]!;
        this.runtime.withScratch((arena) => {
            const samplePtr = arena.zero(sampleSize, 8);
            writeOhlcSampleAt(arena, this.runtime, samplePtr, sample);
            const status = this.runtime.exports._CpChartCandlestickUpdateLastSample(h, samplePtr);
            this.runtime.checkStatus(status, "CpChartCandlestickUpdateLastSample");
        });
        return this;
    }
}

// ============================================================================
// 7. Pie & Annular Doughnut Chart
// ============================================================================

export class PieChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: RadialChartConfig,
        options?: PieChartOptions,
    ) {
        const handle = allocHandle(
            runtime,
            (arena, outPtr) => {
                const cfgPtr = runtime.writeChartConfig(arena, config);
                const optsPtr = writePieChartOptions(arena, runtime, options);
                return runtime.exports._CpChartPieCreate(cfgPtr, optsPtr, outPtr);
            },
            "CpChartPieCreate",
        );
        super(runtime, handle);
    }

    public setOptions(options: PieChartOptions): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const optsPtr = writePieChartOptions(arena, this.runtime, options);
            const status = this.runtime.exports._CpChartPieSetOptions(h, optsPtr);
            this.runtime.checkStatus(status, "CpChartPieSetOptions");
        });
        return this;
    }

    public addSlice(slice: PieSliceSpec): number {
        const h = this.rawHandle;
        const sliceSize = this.runtime.layout[LayoutIdx.SIZE_PIE_SLICE_SPEC]!;
        return this.runtime.withScratch((arena) => {
            const slicePtr = arena.zero(sliceSize, 8);
            writePieSliceAt(arena, this.runtime, slicePtr, slice);
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpChartPieAddSlice(h, slicePtr, outIdxPtr);
            this.runtime.checkStatus(status, "CpChartPieAddSlice");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public setSlices(slices: readonly PieSliceSpec[]): this {
        const h = this.rawHandle;
        const sliceSize = this.runtime.layout[LayoutIdx.SIZE_PIE_SLICE_SPEC]!;
        this.runtime.withScratch((arena) => {
            const count = slices.length;
            const bufPtr = count > 0 ? arena.zero(count * sliceSize, 8) : 0;
            for (let i = 0; i < count; ++i) {
                writePieSliceAt(arena, this.runtime, bufPtr + i * sliceSize, slices[i]!);
            }
            const status = this.runtime.exports._CpChartPieSetSlices(h, bufPtr, count);
            this.runtime.checkStatus(status, "CpChartPieSetSlices");
        });
        return this;
    }

    public setSliceVisible(sliceIdx: number, visible: boolean): this {
        const status = this.runtime.exports._CpChartPieSetSliceVisible(
            this.rawHandle,
            sliceIdx,
            visible ? 1 : 0,
        );
        this.runtime.checkStatus(status, "CpChartPieSetSliceVisible");
        return this;
    }

    protected toggleLegendItem(seriesIdx: number, visible: boolean): void {
        this.setSliceVisible(seriesIdx, visible);
    }
}

// ============================================================================
// 8. Matrix Heatmap Chart
// ============================================================================

export class HeatmapChart extends ChartBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig, options?: HeatmapOptions) {
        const handle = allocHandle(
            runtime,
            (arena, outPtr) => {
                const cfgPtr = runtime.writeChartConfig(arena, config);
                const optsPtr = writeHeatmapOptions(arena, runtime, options);
                return runtime.exports._CpChartHeatmapCreate(cfgPtr, optsPtr, outPtr);
            },
            "CpChartHeatmapCreate",
        );
        super(runtime, handle);
    }

    public static samplePalette(
        runtime: ChartplusRuntime,
        palette: CpHeatmapPalette,
        normalizedT: number,
    ): Required<ColorRgba> {
        return runtime.withScratch((arena) => {
            const colorPtr = arena.alloc(runtime.layout[LayoutIdx.SIZE_COLOR_RGBA]!, 4);
            runtime.exports._CpWasmHeatmapSamplePalette(palette, normalizedT, colorPtr);
            const u8 = runtime.exports.HEAPU8;
            return {
                r: u8[colorPtr]!,
                g: u8[colorPtr + 1]!,
                b: u8[colorPtr + 2]!,
                a: u8[colorPtr + 3]!,
            };
        });
    }

    public setOptions(options: HeatmapOptions): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const optsPtr = writeHeatmapOptions(arena, this.runtime, options);
            const status = this.runtime.exports._CpChartHeatmapSetOptions(h, optsPtr);
            this.runtime.checkStatus(status, "CpChartHeatmapSetOptions");
        });
        return this;
    }

    public setMatrix(
        rows: number,
        cols: number,
        rowMajorValues: readonly number[] | Float64Array,
    ): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const vals = arena.writeFloat64Array(rowMajorValues);
            const status = this.runtime.exports._CpChartHeatmapSetMatrix(
                h,
                rows,
                cols,
                vals.ptr,
                vals.count,
            );
            this.runtime.checkStatus(status, "CpChartHeatmapSetMatrix");
        });
        return this;
    }

    public setCellValue(row: number, col: number, value: number): this {
        const status = this.runtime.exports._CpChartHeatmapSetCellValue(
            this.rawHandle,
            row,
            col,
            value,
        );
        this.runtime.checkStatus(status, "CpChartHeatmapSetCellValue");
        return this;
    }

    public setColumnLabels(labels: readonly string[]): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const ptr = arena.writeStringArray(labels);
            const status = this.runtime.exports._CpChartHeatmapSetColumnLabels(
                h,
                ptr,
                labels.length,
            );
            this.runtime.checkStatus(status, "CpChartHeatmapSetColumnLabels");
        });
        return this;
    }

    public setRowLabels(labels: readonly string[]): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const ptr = arena.writeStringArray(labels);
            const status = this.runtime.exports._CpChartHeatmapSetRowLabels(
                h,
                ptr,
                labels.length,
            );
            this.runtime.checkStatus(status, "CpChartHeatmapSetRowLabels");
        });
        return this;
    }
}

// ============================================================================
// 9. Statistical Histogram Chart
// ============================================================================

export class HistogramChart extends ChartBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig, options?: HistogramOptions) {
        const handle = allocHandle(
            runtime,
            (arena, outPtr) => {
                const cfgPtr = runtime.writeChartConfig(arena, config);
                const optsPtr = writeHistogramOptions(arena, runtime, options);
                return runtime.exports._CpChartHistogramCreate(cfgPtr, optsPtr, outPtr);
            },
            "CpChartHistogramCreate",
        );
        super(runtime, handle);
    }

    public setOptions(options: HistogramOptions): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const optsPtr = writeHistogramOptions(arena, this.runtime, options);
            const status = this.runtime.exports._CpChartHistogramSetOptions(h, optsPtr);
            this.runtime.checkStatus(status, "CpChartHistogramSetOptions");
        });
        return this;
    }

    public setSamples(samples: readonly number[] | Float64Array): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const vals = arena.writeFloat64Array(samples);
            const status = this.runtime.exports._CpChartHistogramSetSamples(
                h,
                vals.ptr,
                vals.count,
            );
            this.runtime.checkStatus(status, "CpChartHistogramSetSamples");
        });
        return this;
    }

    public appendSample(sample: number): this {
        const status = this.runtime.exports._CpChartHistogramAppendSample(this.rawHandle, sample);
        this.runtime.checkStatus(status, "CpChartHistogramAppendSample");
        return this;
    }

    public appendSamples(samples: readonly number[] | Float64Array): this {
        const h = this.rawHandle;
        this.runtime.withScratch((arena) => {
            const vals = arena.writeFloat64Array(samples);
            if (vals.count === 0) return;
            const status = this.runtime.exports._CpChartHistogramAppendSamples(
                h,
                vals.ptr,
                vals.count,
            );
            this.runtime.checkStatus(status, "CpChartHistogramAppendSamples");
        });
        return this;
    }

    public getBins(maxBins = 512): HistogramBin[] {
        const h = this.rawHandle;
        const L = this.runtime.layout;
        const binSize = L[LayoutIdx.SIZE_HIST_BIN]!;

        return this.runtime.withScratch((arena) => {
            const binsPtr = arena.alloc(maxBins * binSize, 8);
            const countPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpChartHistogramGetBins(
                h,
                binsPtr,
                maxBins,
                countPtr,
            );
            this.runtime.checkStatus(status, "CpChartHistogramGetBins");

            const count = Math.min(maxBins, this.runtime.exports.HEAPU32[countPtr >> 2]!);
            const u32 = this.runtime.exports.HEAPU32;
            const f64 = this.runtime.exports.HEAPF64;
            const result: HistogramBin[] = [];

            for (let i = 0; i < count; ++i) {
                const ptr = binsPtr + i * binSize;
                result.push({
                    lower: f64[ptr >> 3]!,
                    upper: f64[(ptr + L[LayoutIdx.OFF_BIN_UPPER]!) >> 3]!,
                    count: u32[(ptr + L[LayoutIdx.OFF_BIN_COUNT]!) >> 2]!,
                    normalizedValue: f64[(ptr + L[LayoutIdx.OFF_BIN_NORM_VAL]!) >> 3]!,
                });
            }
            return result;
        });
    }
}

// ============================================================================
// 10. Live SPSC Telemetry Stream Chart
// ============================================================================

export class LiveTelemetryChart extends LineChart {
    private readonly queue: SpscTelemetryQueue;
    private readonly seriesIdx: number;
    private drainScratch: Float64Array;

    public constructor(
        runtime: ChartplusRuntime,
        config: ChartConfig = {},
        seriesSpec: LineSeriesSpec = {},
        queueCapacity = 16384,
    ) {
        super(runtime, {
            ...config,
            scaleMode: config.scaleMode ?? CpChartScaleMode.LIVE_SLIDING,
        });
        this.queue = new SpscTelemetryQueue(runtime, queueCapacity);
        this.drainScratch = new Float64Array(4096 * 2);
        this.seriesIdx = this.addSeries(
            {
                name: seriesSpec.name ?? "Live Stream",
                mode: seriesSpec.mode ?? CpLineSeriesMode.LINE_ONLY,
                decimation: seriesSpec.decimation ?? CpDecimationAlgorithm.LTTB,
                maxRenderPoints: seriesSpec.maxRenderPoints ?? 2000,
                maxRetainedSamples: seriesSpec.maxRetainedSamples ?? 65536,
                ...seriesSpec,
            },
            new Float64Array(0),
        );
    }

    public get telemetryQueue(): SpscTelemetryQueue {
        return this.queue;
    }

    public get streamSeriesIndex(): number {
        return this.seriesIdx;
    }

    public pushSample(x: number, y: number): boolean {
        return this.queue.tryPush(x, y);
    }

    public flushQueue(maxBatch = 4096): number {
        if (this.drainScratch.length < maxBatch * 2) {
            this.drainScratch = new Float64Array(maxBatch * 2);
        }
        const drained = this.queue.drainInto(this.drainScratch, maxBatch);
        if (drained > 0) {
            this.pushLiveSamples(this.seriesIdx, this.drainScratch.subarray(0, drained * 2));
        }
        return drained;
    }

    public override destroy(): void {
        this.queue.destroy();
        super.destroy();
    }
}
