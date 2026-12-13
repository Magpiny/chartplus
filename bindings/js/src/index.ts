// bindings/js/src/index.ts
// SPDX-License-Identifier: Apache-2.0

export * from "./enums.js";
export * from "./types.js";
export * from "./errors.js";
export {
    ChartplusRuntime,
    ScratchArena,
    LayoutIdx,
    initChartplus,
    packRgba,
    type ChartplusWasmExports,
    type WasmModuleFactory,
} from "./wasm_loader.js";
export { FrameList, resolveSafeViewport, type FrameBufferView, type SafeViewport } from "./frame_list.js";
export {
    Canvas2DRenderer,
    type RenderableCanvas,
    type Canvas2DContext,
} from "./canvas_renderer.js";
export {
    SpscTelemetryQueue,
    RingBuffer,
    TelemetryRingBuffer,
    LiveTelemetryChart,
} from "./telemetry.js";
export { decimateLttb, decimateMinMax, computeSeriesStats } from "./decimation.js";
export {
    FontFace,
    PdfDocument,
    exportFrameToSvg,
    exportFrameToPdf,
    exportFrameToPng,
} from "./exporter.js";
export {
    downloadSvg,
    downloadPdf,
    downloadPng,
    copyChartToClipboard,
} from "./browser_io.js";
export {
    ChartBase,
    type InteractiveCanvasHandle,
    type InteractiveCanvasOptions,
} from "./chart_base.js";
export {
    LineChart,
    ScatterChart,
    ColumnChart,
    BarChart,
    ComboChart,
    CandlestickChart,
    PieChart,
    HeatmapChart,
    HistogramChart,
} from "./charts.js";
export {
    HeikinAshiChart,
    RenkoChart,
    KagiChart,
    VolumeProfileChart,
    BoxWhiskerChart,
    ViolinChart,
    BubbleChart,
    ContourChart,
    ErrorBarChart,
    HorizonChart,
    RadarChart,
    GanttChart,
    WaterfallChart,
    PolarChart,
    SmithChart,
    FunnelChart,
    CompositeChart,
    WindRoseChart,
    SunburstChart,
    SankeyChart,
    TreemapChart,
    CalendarHeatmapChart,
} from "./charts_extended.js";
