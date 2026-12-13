// bindings/js/src/charts_extended.ts
// SPDX-License-Identifier: Apache-2.0
import { ChartBase } from "./chart_base.js";
import {
    CpCalendarColorRamp,
    CpCompositeYAxis,
    CpContourRenderMode,
    CpSankeyLinkColorMode,
    CpSmithInputMode,
    CpWaterfallStepKind,
} from "./enums.js";
import type {
    BubblePoint,
    CalendarDaySample,
    CalendarHeatmapOptions,
    ChartConfig,
    ColorRgba,
    ErrorBarPoint,
    FunnelStageSpec,
    GanttTaskSpec,
    OhlcSample,
    OhlcVolumeSample,
    Point2DInput,
    PolarPoint,
    RadarAxisSpec,
    RadialChartConfig,
    SankeyLinkSpec,
    SankeyNodeSpec,
    SankeyOptions,
    SmithPoint,
    SunburstNodeSpec,
    TreemapNodeSpec,
    TreemapOptions,
    WaterfallStepSpec,
} from "./types.js";
import { type ChartplusRuntime, LayoutIdx, packRgba } from "./wasm_loader.js";

function createExtChartHandle(
    runtime: ChartplusRuntime,
    config: ChartConfig | RadialChartConfig | undefined,
    createFn: (cfgPtr: number, outPtr: number) => number,
    context: string,
): number {
    return runtime.withScratch((arena) => {
        const cfgPtr = config ? runtime.writeChartConfig(arena, config) : 0;
        const outPtr = arena.alloc(4, 4);
        const status = createFn(cfgPtr, outPtr);
        runtime.checkStatus(status, context);
        return runtime.exports.HEAPU32[outPtr >> 2]!;
    });
}

// =============================================================================
// 1. Financial Extended Charts
// =============================================================================

export class HeikinAshiChart extends ChartBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) => runtime.exports._CpChartHeikinAshiCreate(cfgPtr, outPtr),
                "CpChartHeikinAshiCreate",
            ),
        );
    }

    public setSamples(samples: readonly OhlcSample[]): this {
        const L = this.runtime.layout;
        const sampleSize = L[LayoutIdx.SIZE_OHLC_SAMPLE]!;
        const offLabel = L[LayoutIdx.OFF_OHLC_LABEL]!;
        this.runtime.withScratch((arena) => {
            const arrPtr = arena.zero(Math.max(samples.length * sampleSize, 8), 8);
            const labelPtrs: number[] = new Array<number>(samples.length);
            for (let i = 0; i < samples.length; ++i) {
                const label = samples[i]!.label;
                labelPtrs[i] = label !== undefined ? arena.writeUtf8(label) : 0;
            }
            const f64 = this.runtime.exports.HEAPF64;
            const u32 = this.runtime.exports.HEAPU32;
            for (let i = 0; i < samples.length; ++i) {
                const s = samples[i]!;
                const base = arrPtr + i * sampleSize;
                const fIdx = base >> 3;
                f64[fIdx] = s.open;
                f64[fIdx + 1] = s.high;
                f64[fIdx + 2] = s.low;
                f64[fIdx + 3] = s.close;
                u32[(base + offLabel) >> 2] = labelPtrs[i]!;
            }
            const status = this.runtime.exports._CpChartHeikinAshiSetSamples(
                this.rawHandle,
                arrPtr,
                samples.length,
            );
            this.runtime.checkStatus(status, "CpChartHeikinAshiSetSamples");
        });
        return this;
    }
}

export class RenkoChart extends ChartBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig, brickSize = 1.0) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) => runtime.exports._CpChartRenkoCreate(cfgPtr, brickSize, outPtr),
                "CpChartRenkoCreate",
            ),
        );
    }

    public setPrices(prices: readonly number[] | Float64Array): this {
        this.runtime.withScratch((arena) => {
            const buf = arena.writeFloat64Array(prices);
            const status = this.runtime.exports._CpChartRenkoSetPrices(
                this.rawHandle,
                buf.ptr,
                buf.count,
            );
            this.runtime.checkStatus(status, "CpChartRenkoSetPrices");
        });
        return this;
    }
}

export class KagiChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: ChartConfig,
        usePercentage = true,
        reversalValue = 4.0,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartKagiCreate(
                        cfgPtr,
                        usePercentage ? 1 : 0,
                        reversalValue,
                        outPtr,
                    ),
                "CpChartKagiCreate",
            ),
        );
    }

    public setPrices(prices: readonly number[] | Float64Array): this {
        this.runtime.withScratch((arena) => {
            const buf = arena.writeFloat64Array(prices);
            const status = this.runtime.exports._CpChartKagiSetPrices(
                this.rawHandle,
                buf.ptr,
                buf.count,
            );
            this.runtime.checkStatus(status, "CpChartKagiSetPrices");
        });
        return this;
    }
}

export class VolumeProfileChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: ChartConfig,
        rowCount = 24,
        valueAreaRatio = 0.7,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartVolumeProfileCreate(
                        cfgPtr,
                        rowCount,
                        valueAreaRatio,
                        outPtr,
                    ),
                "CpChartVolumeProfileCreate",
            ),
        );
    }

    public setBars(bars: readonly OhlcVolumeSample[]): this {
        const stride = this.runtime.layout[LayoutIdx.SIZE_OHLC_VOLUME_SAMPLE]!;
        this.runtime.withScratch((arena) => {
            const ptr = arena.alloc(Math.max(bars.length * stride, 8), 8);
            const f64 = this.runtime.exports.HEAPF64;
            for (let i = 0; i < bars.length; ++i) {
                const b = bars[i]!;
                const fIdx = (ptr + i * stride) >> 3;
                f64[fIdx] = b.open;
                f64[fIdx + 1] = b.high;
                f64[fIdx + 2] = b.low;
                f64[fIdx + 3] = b.close;
                f64[fIdx + 4] = b.volume;
            }
            const status = this.runtime.exports._CpChartVolumeProfileSetBars(
                this.rawHandle,
                ptr,
                bars.length,
            );
            this.runtime.checkStatus(status, "CpChartVolumeProfileSetBars");
        });
        return this;
    }
}

// =============================================================================
// 2. Statistical & Scientific Charts
// =============================================================================

export class BoxWhiskerChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: ChartConfig,
        notched = false,
        showOutliers = true,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartBoxWhiskerCreate(
                        cfgPtr,
                        notched ? 1 : 0,
                        showOutliers ? 1 : 0,
                        outPtr,
                    ),
                "CpChartBoxWhiskerCreate",
            ),
        );
    }

    public addGroup(
        label: string,
        samples: readonly number[] | Float64Array,
        color?: ColorRgba,
    ): this {
        this.runtime.withScratch((arena) => {
            const labelPtr = arena.writeUtf8(label);
            const buf = arena.writeFloat64Array(samples);
            const status = this.runtime.exports._CpWasmBoxWhiskerAddGroup(
                this.rawHandle,
                labelPtr,
                buf.ptr,
                buf.count,
                color ? 1 : 0,
                packRgba(color),
            );
            this.runtime.checkStatus(status, "CpWasmBoxWhiskerAddGroup");
        });
        return this;
    }
}

export class ViolinChart extends ChartBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig, showInnerBox = true) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartViolinCreate(cfgPtr, showInnerBox ? 1 : 0, outPtr),
                "CpChartViolinCreate",
            ),
        );
    }

    public addGroup(
        label: string,
        samples: readonly number[] | Float64Array,
        color?: ColorRgba,
    ): this {
        this.runtime.withScratch((arena) => {
            const labelPtr = arena.writeUtf8(label);
            const buf = arena.writeFloat64Array(samples);
            const status = this.runtime.exports._CpWasmViolinAddGroup(
                this.rawHandle,
                labelPtr,
                buf.ptr,
                buf.count,
                color ? 1 : 0,
                packRgba(color),
            );
            this.runtime.checkStatus(status, "CpWasmViolinAddGroup");
        });
        return this;
    }
}

export class BubbleChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: ChartConfig,
        minRadiusPx = 4.5,
        maxRadiusPx = 30.0,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartBubbleCreate(cfgPtr, minRadiusPx, maxRadiusPx, outPtr),
                "CpChartBubbleCreate",
            ),
        );
    }

    public addSeries(name: string, points: readonly BubblePoint[], color?: ColorRgba): number {
        const stride = this.runtime.layout[LayoutIdx.SIZE_BUBBLE_POINT]!;
        return this.runtime.withScratch((arena) => {
            const namePtr = arena.writeUtf8(name);
            const ptsPtr = arena.alloc(Math.max(points.length * stride, 8), 8);
            const outIdxPtr = arena.alloc(4, 4);
            const f64 = this.runtime.exports.HEAPF64;
            for (let i = 0; i < points.length; ++i) {
                const pt = points[i]!;
                const fIdx = (ptsPtr + i * stride) >> 3;
                f64[fIdx] = pt.x;
                f64[fIdx + 1] = pt.y;
                f64[fIdx + 2] = pt.size;
            }
            const status = this.runtime.exports._CpWasmBubbleAddSeries(
                this.rawHandle,
                namePtr,
                ptsPtr,
                points.length,
                color ? 1 : 0,
                packRgba(color),
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpWasmBubbleAddSeries");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }
}

export class ContourChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: ChartConfig,
        levelCount = 10,
        renderMode: CpContourRenderMode = CpContourRenderMode.FILLED_AND_LINES,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartContourCreate(cfgPtr, levelCount, renderMode, outPtr),
                "CpChartContourCreate",
            ),
        );
    }

    public setUniformGrid(
        rows: number,
        cols: number,
        xMin: number,
        xMax: number,
        yMin: number,
        yMax: number,
        rowMajorValues: readonly number[] | Float64Array,
    ): this {
        this.runtime.withScratch((arena) => {
            const buf = arena.writeFloat64Array(rowMajorValues);
            const status = this.runtime.exports._CpChartContourSetUniformGrid(
                this.rawHandle,
                rows,
                cols,
                xMin,
                xMax,
                yMin,
                yMax,
                buf.ptr,
                buf.count,
            );
            this.runtime.checkStatus(status, "CpChartContourSetUniformGrid");
        });
        return this;
    }
}

export class ErrorBarChart extends ChartBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) => runtime.exports._CpChartErrorBarCreate(cfgPtr, outPtr),
                "CpChartErrorBarCreate",
            ),
        );
    }

    public addSeries(
        name: string,
        points: readonly ErrorBarPoint[],
        options?: {
            readonly connectLine?: boolean;
            readonly showConfidenceBand?: boolean;
            readonly color?: ColorRgba;
        },
    ): number {
        const stride = this.runtime.layout[LayoutIdx.SIZE_ERROR_BAR_POINT]!;
        return this.runtime.withScratch((arena) => {
            const namePtr = arena.writeUtf8(name);
            const ptsPtr = arena.alloc(Math.max(points.length * stride, 8), 8);
            const outIdxPtr = arena.alloc(4, 4);
            const f64 = this.runtime.exports.HEAPF64;
            for (let i = 0; i < points.length; ++i) {
                const pt = points[i]!;
                const fIdx = (ptsPtr + i * stride) >> 3;
                f64[fIdx] = pt.x;
                f64[fIdx + 1] = pt.y;
                f64[fIdx + 2] = pt.yErrLow;
                f64[fIdx + 3] = pt.yErrHigh;
                f64[fIdx + 4] = pt.xErrLow ?? 0;
                f64[fIdx + 5] = pt.xErrHigh ?? 0;
            }
            const status = this.runtime.exports._CpWasmErrorBarAddSeries(
                this.rawHandle,
                namePtr,
                ptsPtr,
                points.length,
                options?.connectLine === false ? 0 : 1,
                options?.showConfidenceBand ? 1 : 0,
                options?.color ? 1 : 0,
                packRgba(options?.color),
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpWasmErrorBarAddSeries");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }
}

export class HorizonChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: ChartConfig,
        bandCount = 3,
        baseline = 0.0,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartHorizonCreate(cfgPtr, bandCount, baseline, outPtr),
                "CpChartHorizonCreate",
            ),
        );
    }

    public addSeries(name: string, points: Point2DInput): number {
        return this.runtime.withScratch((arena) => {
            const namePtr = arena.writeUtf8(name);
            const pts = arena.writePoints2D(points);
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpChartHorizonAddSeries(
                this.rawHandle,
                namePtr,
                pts.ptr,
                pts.count,
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpChartHorizonAddSeries");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }
}

// =============================================================================
// 3. Engineering, Radial, Planning & Financial Bridge Charts
// =============================================================================

export class RadarChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: RadialChartConfig,
        circleGrid = false,
        ringCount = 5,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartRadarCreate(
                        cfgPtr,
                        circleGrid ? 1 : 0,
                        ringCount,
                        outPtr,
                    ),
                "CpChartRadarCreate",
            ),
        );
    }

    public setAxes(axes: readonly RadarAxisSpec[]): this {
        this.runtime.withScratch((arena) => {
            const labelsPtr = arena.writeStringArray(axes.map((a) => a.label));
            const mins = arena.writeFloat64Array(axes.map((a) => a.minValue ?? 0));
            const maxs = arena.writeFloat64Array(axes.map((a) => a.maxValue ?? 100));
            const status = this.runtime.exports._CpChartRadarSetAxes(
                this.rawHandle,
                labelsPtr,
                mins.ptr,
                maxs.ptr,
                axes.length,
            );
            this.runtime.checkStatus(status, "CpChartRadarSetAxes");
        });
        return this;
    }

    public addSeries(
        name: string,
        values: readonly number[] | Float64Array,
        options?: { readonly fillArea?: boolean; readonly color?: ColorRgba },
    ): number {
        return this.runtime.withScratch((arena) => {
            const namePtr = arena.writeUtf8(name);
            const vals = arena.writeFloat64Array(values);
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpWasmRadarAddSeries(
                this.rawHandle,
                namePtr,
                vals.ptr,
                vals.count,
                options?.fillArea === false ? 0 : 1,
                options?.color ? 1 : 0,
                packRgba(options?.color),
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpWasmRadarAddSeries");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public setSeriesVisible(seriesIdx: number, visible: boolean): this {
        return this.setLegendItemVisible(seriesIdx, visible);
    }
}

export class GanttChart extends ChartBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig, showProgressFill = true) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartGanttCreate(cfgPtr, showProgressFill ? 1 : 0, outPtr),
                "CpChartGanttCreate",
            ),
        );
    }

    public addTask(task: GanttTaskSpec): number {
        return this.runtime.withScratch((arena) => {
            const labelPtr = arena.writeUtf8(task.label);
            const groupPtr = arena.writeUtf8(task.group ?? "");
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpWasmGanttAddTask(
                this.rawHandle,
                labelPtr,
                groupPtr,
                task.start,
                task.end,
                task.progress ?? 0,
                task.isMilestone ? 1 : 0,
                task.color ? 1 : 0,
                packRgba(task.color),
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpWasmGanttAddTask");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }
}

export class WaterfallChart extends ChartBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig, showConnectors = true) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartWaterfallCreate(cfgPtr, showConnectors ? 1 : 0, outPtr),
                "CpChartWaterfallCreate",
            ),
        );
    }

    public addStep(step: WaterfallStepSpec): this {
        this.runtime.withScratch((arena) => {
            const labelPtr = arena.writeUtf8(step.label);
            const status = this.runtime.exports._CpWasmWaterfallAddStep(
                this.rawHandle,
                labelPtr,
                step.value,
                step.kind ?? CpWaterfallStepKind.DELTA,
                step.color ? 1 : 0,
                packRgba(step.color),
            );
            this.runtime.checkStatus(status, "CpWasmWaterfallAddStep");
        });
        return this;
    }
}

export class PolarChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: RadialChartConfig,
        useRadians = false,
        clockwise = false,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartPolarCreate(
                        cfgPtr,
                        useRadians ? 1 : 0,
                        clockwise ? 1 : 0,
                        outPtr,
                    ),
                "CpChartPolarCreate",
            ),
        );
    }

    public addSeries(
        name: string,
        points: readonly PolarPoint[],
        options?: {
            readonly closeLoop?: boolean;
            readonly fillArea?: boolean;
            readonly color?: ColorRgba;
        },
    ): number {
        const stride = this.runtime.layout[LayoutIdx.SIZE_POLAR_POINT]!;
        return this.runtime.withScratch((arena) => {
            const namePtr = arena.writeUtf8(name);
            const ptsPtr = arena.alloc(Math.max(points.length * stride, 8), 8);
            const outIdxPtr = arena.alloc(4, 4);
            const f64 = this.runtime.exports.HEAPF64;
            for (let i = 0; i < points.length; ++i) {
                const pt = points[i]!;
                const fIdx = (ptsPtr + i * stride) >> 3;
                f64[fIdx] = pt.angle;
                f64[fIdx + 1] = pt.radius;
            }
            const status = this.runtime.exports._CpWasmPolarAddSeries(
                this.rawHandle,
                namePtr,
                ptsPtr,
                points.length,
                options?.closeLoop ? 1 : 0,
                options?.fillArea ? 1 : 0,
                options?.color ? 1 : 0,
                packRgba(options?.color),
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpWasmPolarAddSeries");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public setSeriesVisible(seriesIdx: number, visible: boolean): this {
        return this.setLegendItemVisible(seriesIdx, visible);
    }
}

export class SmithChart extends ChartBase {
    public constructor(runtime: ChartplusRuntime, config?: RadialChartConfig) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) => runtime.exports._CpChartSmithCreate(cfgPtr, outPtr),
                "CpChartSmithCreate",
            ),
        );
    }

    public addTrace(
        name: string,
        points: readonly SmithPoint[],
        options?: {
            readonly inputMode?: CpSmithInputMode;
            readonly showMarkers?: boolean;
            readonly color?: ColorRgba;
        },
    ): number {
        const stride = this.runtime.layout[LayoutIdx.SIZE_SMITH_POINT]!;
        return this.runtime.withScratch((arena) => {
            const namePtr = arena.writeUtf8(name);
            const ptsPtr = arena.alloc(Math.max(points.length * stride, 8), 8);
            const outIdxPtr = arena.alloc(4, 4);
            const f64 = this.runtime.exports.HEAPF64;
            for (let i = 0; i < points.length; ++i) {
                const pt = points[i]!;
                const fIdx = (ptsPtr + i * stride) >> 3;
                f64[fIdx] = pt.realPart;
                f64[fIdx + 1] = pt.imagPart;
            }
            const status = this.runtime.exports._CpWasmSmithAddTrace(
                this.rawHandle,
                namePtr,
                options?.inputMode ?? CpSmithInputMode.NORMALIZED_IMPEDANCE,
                ptsPtr,
                points.length,
                options?.showMarkers === false ? 0 : 1,
                options?.color ? 1 : 0,
                packRgba(options?.color),
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpWasmSmithAddTrace");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public setTraceVisible(traceIdx: number, visible: boolean): this {
        return this.setLegendItemVisible(traceIdx, visible);
    }
}

export class FunnelChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: RadialChartConfig,
        stepped = false,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartFunnelCreate(cfgPtr, stepped ? 1 : 0, outPtr),
                "CpChartFunnelCreate",
            ),
        );
    }

    public addStage(stage: FunnelStageSpec): this {
        this.runtime.withScratch((arena) => {
            const labelPtr = arena.writeUtf8(stage.label);
            const status = this.runtime.exports._CpWasmFunnelAddStage(
                this.rawHandle,
                labelPtr,
                stage.value,
                stage.color ? 1 : 0,
                packRgba(stage.color),
            );
            this.runtime.checkStatus(status, "CpWasmFunnelAddStage");
        });
        return this;
    }

    public setStageVisible(stageIdx: number, visible: boolean): this {
        return this.setLegendItemVisible(stageIdx, visible);
    }
}

// =============================================================================
// 4. Multi-Layer Composite Overlay Chart
// =============================================================================

export class CompositeChart extends ChartBase {
    public constructor(runtime: ChartplusRuntime, config?: ChartConfig) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) => runtime.exports._CpChartCompositeCreate(cfgPtr, outPtr),
                "CpChartCompositeCreate",
            ),
        );
    }

    public addLayer(
        layerChart: ChartBase,
        yAxis: CpCompositeYAxis = CpCompositeYAxis.PRIMARY,
    ): number {
        return this.runtime.withScratch((arena) => {
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpChartCompositeAddLayer(
                this.rawHandle,
                layerChart.rawHandle,
                yAxis,
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpChartCompositeAddLayer");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public setLayerVisible(layerIdx: number, visible: boolean): this {
        const status = this.runtime.exports._CpChartCompositeSetLayerVisible(
            this.rawHandle,
            layerIdx,
            visible ? 1 : 0,
        );
        this.runtime.checkStatus(status, "CpChartCompositeSetLayerVisible");
        return this;
    }

    public clearLayers(): this {
        const status = this.runtime.exports._CpChartCompositeClearLayers(this.rawHandle);
        this.runtime.checkStatus(status, "CpChartCompositeClearLayers");
        return this;
    }
}

// =============================================================================
// 5. Wind Rose & Hierarchical Sunburst Charts
// =============================================================================

export class WindRoseChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: RadialChartConfig,
        sectorCount = 16,
        calmRadiusRatio = 0.08,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartWindRoseCreate(
                        cfgPtr,
                        sectorCount,
                        calmRadiusRatio,
                        outPtr,
                    ),
                "CpChartWindRoseCreate",
            ),
        );
    }

    public addBand(
        name: string,
        sectorValues: readonly number[] | Float64Array,
        color?: ColorRgba,
    ): number {
        return this.runtime.withScratch((arena) => {
            const namePtr = arena.writeUtf8(name);
            const vals = arena.writeFloat64Array(sectorValues);
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpWasmWindRoseAddBand(
                this.rawHandle,
                namePtr,
                vals.ptr,
                vals.count,
                color ? 1 : 0,
                packRgba(color),
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpWasmWindRoseAddBand");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public setBandVisible(bandIdx: number, visible: boolean): this {
        return this.setLegendItemVisible(bandIdx, visible);
    }
}

export class SunburstChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: RadialChartConfig,
        innerRadiusRatio = 0.22,
        showLabels = true,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpChartSunburstCreate(
                        cfgPtr,
                        innerRadiusRatio,
                        showLabels ? 1 : 0,
                        outPtr,
                    ),
                "CpChartSunburstCreate",
            ),
        );
    }

    public addNode(node: SunburstNodeSpec): number {
        return this.runtime.withScratch((arena) => {
            const idPtr = arena.writeUtf8(node.id);
            const parentPtr = arena.writeUtf8(node.parentId ?? "");
            const labelPtr = arena.writeUtf8(node.label ?? node.id);
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpWasmSunburstAddNode(
                this.rawHandle,
                idPtr,
                parentPtr,
                labelPtr,
                node.value ?? 0,
                node.color ? 1 : 0,
                packRgba(node.color),
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpWasmSunburstAddNode");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public setNodeVisible(nodeIdx: number, visible: boolean): this {
        const status = this.runtime.exports._CpChartSunburstSetNodeVisible(
            this.rawHandle,
            nodeIdx,
            visible ? 1 : 0,
        );
        this.runtime.checkStatus(status, "CpChartSunburstSetNodeVisible");
        return this;
    }

    public setBranchVisible(branchIdx: number, visible: boolean): this {
        return this.setLegendItemVisible(branchIdx, visible);
    }
}

export class SankeyChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: RadialChartConfig,
        options?: SankeyOptions,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpWasmSankeyCreate(
                        cfgPtr,
                        options?.nodeWidthPx ?? 18.0,
                        options?.nodePaddingPx ?? 12.0,
                        options?.linkOpacity ?? 0.44,
                        options?.curvature ?? 0.5,
                        options?.layoutIterations ?? 24,
                        options?.colorMode ?? CpSankeyLinkColorMode.SOURCE,
                        (options?.showLabels ?? true) ? 1 : 0,
                        (options?.showValues ?? true) ? 1 : 0,
                        outPtr,
                    ),
                "CpWasmSankeyCreate",
            ),
        );
    }

    public addNode(node: SankeyNodeSpec): number {
        return this.runtime.withScratch((arena) => {
            const idPtr = arena.writeUtf8(node.id);
            const labelPtr = arena.writeUtf8(node.label ?? node.id);
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpWasmSankeyAddNode(
                this.rawHandle,
                idPtr,
                labelPtr,
                node.layer !== undefined ? 1 : 0,
                node.layer ?? 0,
                node.color ? 1 : 0,
                packRgba(node.color),
                (node.visible ?? true) ? 1 : 0,
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpWasmSankeyAddNode");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public addLink(link: SankeyLinkSpec): number {
        return this.runtime.withScratch((arena) => {
            const srcPtr = arena.writeUtf8(link.sourceId);
            const dstPtr = arena.writeUtf8(link.targetId);
            const labelPtr = link.label !== undefined ? arena.writeUtf8(link.label) : 0;
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpWasmSankeyAddLink(
                this.rawHandle,
                srcPtr,
                dstPtr,
                labelPtr,
                link.value,
                link.color ? 1 : 0,
                packRgba(link.color),
                (link.visible ?? true) ? 1 : 0,
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpWasmSankeyAddLink");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public setGraph(
        nodes: readonly SankeyNodeSpec[],
        links: readonly SankeyLinkSpec[],
    ): this {
        this.clearData();
        for (const node of nodes) {
            this.addNode(node);
        }
        for (const link of links) {
            this.addLink(link);
        }
        return this;
    }

    public setNodeVisible(nodeIdx: number, visible: boolean): this {
        const status = this.runtime.exports._CpChartSankeySetNodeVisible(
            this.rawHandle,
            nodeIdx,
            visible ? 1 : 0,
        );
        this.runtime.checkStatus(status, "CpChartSankeySetNodeVisible");
        return this;
    }
}

export class TreemapChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: RadialChartConfig,
        options?: TreemapOptions,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpWasmTreemapCreate(
                        cfgPtr,
                        options?.outerPaddingPx ?? 4.0,
                        options?.innerPaddingPx ?? 2.0,
                        options?.headerHeightPx ?? 20.0,
                        options?.borderWidthPx ?? 1.0,
                        (options?.showGroupHeaders ?? true) ? 1 : 0,
                        (options?.showLabels ?? true) ? 1 : 0,
                        (options?.showValues ?? true) ? 1 : 0,
                        outPtr,
                    ),
                "CpWasmTreemapCreate",
            ),
        );
    }

    public addNode(node: TreemapNodeSpec): number {
        return this.runtime.withScratch((arena) => {
            const idPtr = arena.writeUtf8(node.id);
            const parentPtr = arena.writeUtf8(node.parentId ?? "");
            const labelPtr = arena.writeUtf8(node.label ?? node.id);
            const outIdxPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpWasmTreemapAddNode(
                this.rawHandle,
                idPtr,
                parentPtr,
                labelPtr,
                node.value ?? 0,
                node.color ? 1 : 0,
                packRgba(node.color),
                (node.visible ?? true) ? 1 : 0,
                outIdxPtr,
            );
            this.runtime.checkStatus(status, "CpWasmTreemapAddNode");
            return this.runtime.exports.HEAPU32[outIdxPtr >> 2]!;
        });
    }

    public setNodes(nodes: readonly TreemapNodeSpec[]): this {
        this.clearData();
        for (const node of nodes) {
            this.addNode(node);
        }
        return this;
    }

    public setNodeVisible(nodeIdx: number, visible: boolean): this {
        const status = this.runtime.exports._CpChartTreemapSetNodeVisible(
            this.rawHandle,
            nodeIdx,
            visible ? 1 : 0,
        );
        this.runtime.checkStatus(status, "CpChartTreemapSetNodeVisible");
        return this;
    }

    public setBranchVisible(branchIdx: number, visible: boolean): this {
        return this.setLegendItemVisible(branchIdx, visible);
    }
}

export class CalendarHeatmapChart extends ChartBase {
    public constructor(
        runtime: ChartplusRuntime,
        config?: RadialChartConfig,
        options?: CalendarHeatmapOptions,
    ) {
        super(
            runtime,
            createExtChartHandle(
                runtime,
                config,
                (cfgPtr, outPtr) =>
                    runtime.exports._CpWasmCalendarHeatmapCreate(
                        cfgPtr,
                        options?.colorRamp ?? CpCalendarColorRamp.GITHUB_GREEN,
                        options?.cellGapPx ?? 3.0,
                        (options?.weekStartsMonday ?? false) ? 1 : 0,
                        (options?.showMonthLabels ?? true) ? 1 : 0,
                        (options?.showWeekdayLabels ?? true) ? 1 : 0,
                        (options?.showEmptyDays ?? true) ? 1 : 0,
                        options?.minValueOverride !== undefined ? 1 : 0,
                        options?.minValueOverride ?? 0.0,
                        options?.maxValueOverride !== undefined ? 1 : 0,
                        options?.maxValueOverride ?? 0.0,
                        outPtr,
                    ),
                "CpWasmCalendarHeatmapCreate",
            ),
        );
    }

    public addSample(sample: CalendarDaySample): this {
        const status = this.runtime.exports._CpWasmCalendarHeatmapAddSample(
            this.rawHandle,
            sample.year | 0,
            sample.month >>> 0,
            sample.day >>> 0,
            sample.value,
        );
        this.runtime.checkStatus(status, "CpWasmCalendarHeatmapAddSample");
        return this;
    }

    public setSamples(samples: readonly CalendarDaySample[]): this {
        return this.runtime.withScratch((arena) => {
            const count = samples.length;
            const ymdPtr = arena.alloc(count * 12, 4);
            const valPtr = arena.alloc(count * 8, 8);
            const i32 = this.runtime.exports.HEAP32;
            const f64 = this.runtime.exports.HEAPF64;
            const ymdBase = ymdPtr >> 2;
            const valBase = valPtr >> 3;
            for (let i = 0; i < count; ++i) {
                const s = samples[i]!;
                i32[ymdBase + i * 3] = s.year | 0;
                i32[ymdBase + i * 3 + 1] = s.month | 0;
                i32[ymdBase + i * 3 + 2] = s.day | 0;
                f64[valBase + i] = s.value;
            }
            const status = this.runtime.exports._CpWasmCalendarHeatmapSetSamples(
                this.rawHandle,
                ymdPtr,
                valPtr,
                count,
            );
            this.runtime.checkStatus(status, "CpWasmCalendarHeatmapSetSamples");
            return this;
        });
    }
}
