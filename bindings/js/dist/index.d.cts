declare enum CpStatus {
    OK = 0,
    NULL_POINTER = 1,
    INVALID_ARGUMENT = 2,
    OUT_OF_RANGE = 3,
    NON_FINITE_DATA = 4,
    EMPTY_DATA = 5,
    GEOMETRY_ERROR = 6,
    RENDER_ERROR = 7,
    BUFFER_FULL = 8,
    BUFFER_EMPTY = 9,
    BUFFER_TOO_SMALL = 10,
    UNSUPPORTED_OPERATION = 11,
    OUT_OF_MEMORY = 12,
    INTERNAL_ERROR = 13
}
declare enum CpOverflowPolicy {
    OVERWRITE_OLDEST = 0,
    REJECT_NEW = 1
}
declare enum CpLineDashStyle {
    SOLID = 0,
    DASHED = 1,
    DOTTED = 2
}
declare enum CpFillMode {
    NONE = 0,
    SOLID = 1
}
declare enum CpTextAlign {
    LEFT = 0,
    CENTER = 1,
    RIGHT = 2
}
declare enum CpTextBaseline {
    TOP = 0,
    MIDDLE = 1,
    BOTTOM = 2
}
declare enum CpDrawCommandType {
    CLEAR = 0,
    SET_CLIP = 1,
    RESET_CLIP = 2,
    DRAW_LINE = 3,
    DRAW_RECT = 4,
    DRAW_CIRCLE = 5,
    DRAW_POLYLINE = 6,
    DRAW_POLYGON = 7,
    DRAW_ARC_SECTOR = 8,
    DRAW_TEXT = 9
}
declare enum CpThemePreset {
    MIDNIGHT_PRO = 0,
    CLINICAL_LIGHT = 1,
    NORDIC_SLATE = 2,
    TERMINAL_AMBER = 3
}
declare enum CpRenderDimension {
    DIM_2D = 0,
    DIM_3D = 1
}
declare enum CpScaleType {
    LINEAR = 0,
    LOGARITHMIC = 1
}
declare enum CpChartScaleMode {
    STATIC_FIT = 0,
    LIVE_SLIDING = 1
}
declare enum CpLiveWindowMode {
    SLIDING_DURATION = 0,
    SLIDING_SAMPLE_COUNT = 1
}
declare enum CpChartType {
    LINE = 0,
    SCATTER = 1,
    COLUMN = 2,
    BAR = 3,
    COMBO = 4,
    CANDLESTICK = 5,
    PIE = 6,
    HEATMAP = 7,
    HISTOGRAM = 8
}
declare enum CpDecimationAlgorithm {
    NONE = 0,
    LTTB = 1,
    MIN_MAX = 2
}
declare enum CpLineSeriesMode {
    LINE_ONLY = 0,
    AREA_FILLED = 1
}
declare enum CpCategoricalStackMode {
    GROUPED = 0,
    STACKED = 1
}
declare enum CpCandleStyle {
    CANDLESTICK = 0,
    OHLC_BAR = 1
}
declare enum CpHeatmapPalette {
    VIRIDIS = 0,
    PLASMA = 1,
    THERMAL = 2,
    DIVERGING_COOL_WARM = 3
}
declare enum CpHistogramBinRule {
    STURGES = 0,
    SCOTT = 1,
    FREEDMAN_DIACONIS = 2,
    FIXED_COUNT = 3
}
declare enum CpHistogramNormalization {
    COUNT = 0,
    PROBABILITY = 1,
    DENSITY = 2
}

interface AbiVersion {
    major: number;
    minor: number;
    patch: number;
    structAbi: number;
}
interface ColorRgba {
    r: number;
    g: number;
    b: number;
    a?: number;
}
declare function rgba(r: number, g: number, b: number, a?: number): Required<ColorRgba>;
declare function hexToRgba(hex: string, alpha?: number): Required<ColorRgba>;
interface ScreenPoint {
    x: number;
    y: number;
}
interface RectBounds {
    left: number;
    top: number;
    width: number;
    height: number;
}
interface Margins {
    left: number;
    right: number;
    top: number;
    bottom: number;
}
interface Viewport {
    width: number;
    height: number;
    margins?: Partial<Margins>;
}
interface DataPoint2D {
    x: number;
    y: number;
}
/**
 * Accepts either an array of `{ x, y }` objects or a contiguous interleaved
 * `Float64Array` `[x0, y0, x1, y1, ...]` for zero-marshal bulk transfer.
 */
type Point2DInput = readonly DataPoint2D[] | Float64Array;
interface OhlcSample {
    open: number;
    high: number;
    low: number;
    close: number;
    label?: string;
}
interface Extrusion3DConfig {
    dimension?: CpRenderDimension;
    depthPixels?: number;
    angleDeg?: number;
    topLightFactor?: number;
    sideShadeFactor?: number;
}
interface AxisScaleConfig {
    scaleType?: CpScaleType;
    targetTickCount?: number;
    snapBoundsToTicks?: boolean;
    anchorZero?: boolean;
}
interface LiveStreamConfig {
    windowMode?: CpLiveWindowMode;
    windowDuration?: number;
    windowSampleCount?: number;
    yHeadroomRatio?: number;
    includeZeroOrigin?: boolean;
    adaptiveGridDensity?: boolean;
    minLabelFontPt?: number;
}
interface ChartConfig {
    title?: string;
    subtitle?: string;
    xAxisTitle?: string;
    yAxisTitle?: string;
    secondaryYAxisTitle?: string;
    hasSecondaryYAxis?: boolean;
    showGrid?: boolean;
    showLegend?: boolean;
    highlightZeroOrigin?: boolean;
    scaleMode?: CpChartScaleMode;
    liveStreamConfig?: LiveStreamConfig;
    themePreset?: CpThemePreset;
    projection3d?: Extrusion3DConfig;
    xAxisConfig?: AxisScaleConfig;
    yAxisConfig?: AxisScaleConfig;
    secondaryYAxisConfig?: AxisScaleConfig;
}
interface HoverOverlay {
    active: boolean;
    cursorPos: ScreenPoint;
    readoutText?: string;
}
interface LegendItemInfo {
    seriesIdx: number;
    swatchRect: RectBounds;
    hitRect: RectBounds;
    color: Required<ColorRgba>;
    visible: boolean;
}
interface SeriesSummaryStats {
    count: number;
    minY: number;
    maxY: number;
    meanY: number;
    varianceY: number;
    stdDevY: number;
}
interface LineSeriesSpec {
    name?: string;
    color?: ColorRgba;
    mode?: CpLineSeriesMode;
    dashStyle?: CpLineDashStyle;
    lineWidth?: number;
    showMarkers?: boolean;
    visible?: boolean;
    decimation?: CpDecimationAlgorithm;
    maxRenderPoints?: number;
    maxRetainedSamples?: number;
}
interface LineHitResult {
    seriesIdx: number;
    sampleIdx: number;
    dataPoint: DataPoint2D;
    screenPoint: ScreenPoint;
    distanceSq: number;
}
interface ResolvedViewport {
    width: number;
    height: number;
    left: number;
    right: number;
    top: number;
    bottom: number;
}
interface ScatterSeriesSpec {
    name?: string;
    color?: ColorRgba;
    pointRadius?: number;
    fillAlpha?: number;
    showDropStemsIn3d?: boolean;
    visible?: boolean;
    decimation?: CpDecimationAlgorithm;
    maxRenderPoints?: number;
}
interface CategoricalSeriesSpec {
    name?: string;
    color?: ColorRgba;
    visible?: boolean;
    values: readonly number[] | Float64Array;
}
interface BarColumnOptions {
    stackMode?: CpCategoricalStackMode;
    categoryFillRatio?: number;
    groupGapRatio?: number;
    showCategoryLabels?: boolean;
    showValueLabels?: boolean;
}
interface ComboLineSeriesSpec {
    name?: string;
    color?: ColorRgba;
    mode?: CpLineSeriesMode;
    dashStyle?: CpLineDashStyle;
    lineWidth?: number;
    showMarkers?: boolean;
    useSecondaryYAxis?: boolean;
    visible?: boolean;
    values: readonly number[] | Float64Array;
}
interface CandlestickOptions {
    style?: CpCandleStyle;
    bodyWidthRatio?: number;
    wickWidthPx?: number;
    hollowBullish?: boolean;
    showCategoryLabels?: boolean;
    bullishColor?: ColorRgba;
    bearishColor?: ColorRgba;
}
interface PieSliceSpec {
    label?: string;
    value: number;
    color?: ColorRgba;
    exploded?: boolean;
    visible?: boolean;
}
interface PieChartOptions {
    innerRadiusRatio?: number;
    startAngleDeg?: number;
    explodeOffsetPx?: number;
    extrudeDepthPx?: number;
    showSliceLabels?: boolean;
    showPercentages?: boolean;
}
interface HeatmapOptions {
    palette?: CpHeatmapPalette;
    minValue?: number;
    maxValue?: number;
    cellGapPx?: number;
    showAxisLabels?: boolean;
    showCellValues?: boolean;
    valuePrecision?: number;
}
interface HistogramBin {
    lower: number;
    upper: number;
    count: number;
    normalizedValue: number;
}
interface HistogramOptions {
    seriesName?: string;
    binRule?: CpHistogramBinRule;
    normalization?: CpHistogramNormalization;
    fixedBinCount?: number;
    maxBinCount?: number;
    binGapPx?: number;
    color?: ColorRgba;
    showBinLabels?: boolean;
}

declare class ChartplusError extends Error {
    readonly status: CpStatus;
    readonly statusName: string;
    readonly nativeDetail: string;
    constructor(status: CpStatus, statusName: string, nativeDetail: string, context?: string);
}

interface ChartplusWasmExports {
    HEAP8: Int8Array;
    HEAPU8: Uint8Array;
    HEAP16: Int16Array;
    HEAPU16: Uint16Array;
    HEAP32: Int32Array;
    HEAPU32: Uint32Array;
    HEAPF64: Float64Array;
    UTF8ToString(ptr: number, maxBytesToRead?: number): string;
    stringToUTF8(str: string, outPtr: number, maxBytesToWrite: number): void;
    lengthBytesUTF8(str: string): number;
    _malloc(size: number): number;
    _free(ptr: number): void;
    _CpStatusToString(status: number): number;
    _CpGetLastErrorMessage(): number;
    _CpClearLastError(): void;
    _CpSpscQueueCreate(capacity: number, outQueuePtr: number): number;
    _CpSpscQueueDestroy(queue: number): void;
    _CpSpscQueueTryPush(queue: number, pointPtr: number): number;
    _CpSpscQueueTryPop(queue: number, outPointPtr: number): number;
    _CpSpscQueueDrainTo(queue: number, outBufPtr: number, maxCount: number, outDrainedPtr: number): number;
    _CpSpscQueueReadAvailable(queue: number): number;
    _CpSpscQueueWriteAvailable(queue: number): number;
    _CpSpscQueueReset(queue: number): void;
    _CpRingBufferCreate(capacity: number, policy: number, outBufPtr: number): number;
    _CpRingBufferDestroy(buf: number): void;
    _CpRingBufferTryPush(buf: number, pointPtr: number): number;
    _CpRingBufferCopySnapshotTo(buf: number, outDestPtr: number, destCap: number, outWrittenPtr: number): number;
    _CpRingBufferSize(buf: number): number;
    _CpRingBufferCapacity(buf: number): number;
    _CpRingBufferClear(buf: number): void;
    _CpFrameListCreate(viewportPtr: number, outFrameListPtr: number): number;
    _CpFrameListDestroy(frameList: number): void;
    _CpFrameListReserve(frameList: number, cmdCap: number, ptCap: number, txtCap: number): number;
    _CpFrameListReset(frameList: number, viewportPtr: number): number;
    _CpFrameListGetCommands(frameList: number, outCmdsPtr: number, outCountPtr: number): number;
    _CpFrameListGetPointArena(frameList: number, outPtsPtr: number, outCountPtr: number): number;
    _CpFrameListGetTextArena(frameList: number, outBytesPtr: number, outLenPtr: number): number;
    _CpFrameListGetFrameIndex(frameList: number): bigint | number;
    _CpChartDestroy(chart: number): void;
    _CpChartGetType(chart: number, outTypePtr: number): number;
    _CpChartSetConfig(chart: number, configPtr: number): number;
    _CpChartSetHoverOverlay(chart: number, overlayPtr: number): number;
    _CpChartClearHoverOverlay(chart: number): number;
    _CpChartBuildFrame(chart: number, viewportPtr: number, outFrameList: number): number;
    _CpChartComputeLegendItems(chart: number, viewportPtr: number, outItemsPtr: number, itemCap: number, outCountPtr: number): number;
    _CpDecimateLttb(srcPtr: number, srcCount: number, dstPtr: number, dstCap: number, targetCount: number, outWrittenPtr: number): number;
    _CpDecimateMinMax(srcPtr: number, srcCount: number, dstPtr: number, dstCap: number, bucketCount: number, outWrittenPtr: number): number;
    _CpComputeSeriesStats(srcPtr: number, srcCount: number, outStatsPtr: number): number;
    _CpChartLineCreate(configPtr: number, outChartPtr: number): number;
    _CpChartLineAddSeries(chart: number, specPtr: number, ptsPtr: number, ptCount: number, outSeriesIdxPtr: number): number;
    _CpChartLineUpdateSeriesData(chart: number, seriesIdx: number, ptsPtr: number, ptCount: number): number;
    _CpChartLinePushLiveSample(chart: number, seriesIdx: number, pointPtr: number): number;
    _CpChartLinePushLiveSamples(chart: number, seriesIdx: number, ptsPtr: number, ptCount: number): number;
    _CpChartLineResetLiveSessionYBounds(chart: number): number;
    _CpChartLineSetSeriesVisible(chart: number, seriesIdx: number, visible: number): number;
    _CpChartLineClearSeries(chart: number): number;
    _CpChartLineFindNearestPoint(chart: number, viewportPtr: number, cursorPtr: number, maxRadiusPx: number, outFoundPtr: number, outHitPtr: number): number;
    _CpChartScatterCreate(configPtr: number, outChartPtr: number): number;
    _CpChartScatterAddSeries(chart: number, specPtr: number, ptsPtr: number, ptCount: number, outSeriesIdxPtr: number): number;
    _CpChartScatterUpdateSeriesData(chart: number, seriesIdx: number, ptsPtr: number, ptCount: number): number;
    _CpChartScatterSetSeriesVisible(chart: number, seriesIdx: number, visible: number): number;
    _CpChartScatterClearSeries(chart: number): number;
    _CpChartColumnCreate(configPtr: number, optionsPtr: number, outChartPtr: number): number;
    _CpChartBarCreate(configPtr: number, optionsPtr: number, outChartPtr: number): number;
    _CpChartBarColumnSetOptions(chart: number, optionsPtr: number): number;
    _CpChartCategoricalSetCategories(chart: number, catsPtr: number, count: number): number;
    _CpChartBarColumnAddSeries(chart: number, specPtr: number, outSeriesIdxPtr: number): number;
    _CpChartBarColumnUpdateSeriesValues(chart: number, seriesIdx: number, valsPtr: number, count: number): number;
    _CpChartBarColumnSetSeriesVisible(chart: number, seriesIdx: number, visible: number): number;
    _CpChartComboCreate(configPtr: number, stackMode: number, outChartPtr: number): number;
    _CpChartComboAddColumnSeries(chart: number, specPtr: number, outSeriesIdxPtr: number): number;
    _CpChartComboAddLineSeries(chart: number, specPtr: number, outSeriesIdxPtr: number): number;
    _CpChartCandlestickCreate(configPtr: number, optionsPtr: number, outChartPtr: number): number;
    _CpChartCandlestickSetOptions(chart: number, optionsPtr: number): number;
    _CpChartCandlestickSetSamples(chart: number, samplesPtr: number, count: number): number;
    _CpChartCandlestickAppendSample(chart: number, samplePtr: number): number;
    _CpChartCandlestickUpdateLastSample(chart: number, samplePtr: number): number;
    _CpChartPieCreate(configPtr: number, optionsPtr: number, outChartPtr: number): number;
    _CpChartPieSetOptions(chart: number, optionsPtr: number): number;
    _CpChartPieAddSlice(chart: number, slicePtr: number, outSliceIdxPtr: number): number;
    _CpChartPieSetSlices(chart: number, slicesPtr: number, count: number): number;
    _CpChartPieSetSliceVisible(chart: number, sliceIdx: number, visible: number): number;
    _CpChartHeatmapCreate(configPtr: number, optionsPtr: number, outChartPtr: number): number;
    _CpChartHeatmapSetOptions(chart: number, optionsPtr: number): number;
    _CpChartHeatmapSetMatrix(chart: number, rows: number, cols: number, valuesPtr: number, valueCount: number): number;
    _CpChartHeatmapSetCellValue(chart: number, row: number, col: number, value: number): number;
    _CpChartHeatmapSetColumnLabels(chart: number, labelsPtr: number, count: number): number;
    _CpChartHeatmapSetRowLabels(chart: number, labelsPtr: number, count: number): number;
    _CpChartHistogramCreate(configPtr: number, optionsPtr: number, outChartPtr: number): number;
    _CpChartHistogramSetOptions(chart: number, optionsPtr: number): number;
    _CpChartHistogramSetSamples(chart: number, samplesPtr: number, count: number): number;
    _CpChartHistogramAppendSample(chart: number, sample: number): number;
    _CpChartHistogramAppendSamples(chart: number, samplesPtr: number, count: number): number;
    _CpChartHistogramGetBins(chart: number, outBinsPtr: number, binCap: number, outCountPtr: number): number;
    _CpChartClearData(chart: number): number;
    _CpWasmGetAbiVersion(outVersionPtr: number): void;
    _CpWasmDefaultMargins(outMarginsPtr: number): void;
    _CpWasmMakeViewport(w: number, h: number, outViewportPtr: number): void;
    _CpWasmDefaultChartConfig(outConfigPtr: number): void;
    _CpWasmHeatmapSamplePalette(palette: number, normalizedT: number, outColorPtr: number): void;
    _CpWasmGetLayoutTableLength(): number;
    _CpWasmGetLayoutTable(outEntriesPtr: number, entryCap: number): number;
}
declare class ChartplusRuntime {
    readonly exports: ChartplusWasmExports;
    readonly layout: Uint32Array;
    private scratchPtr;
    private scratchCap;
    private scratchOffset;
    private retiredScratchPtrs;
    constructor(exports: ChartplusWasmExports);
    destroy(): void;
    withScratch<T>(fn: (arena: ScratchArena) => T): T;
    allocScratch(bytes: number, align?: number): number;
    checkStatus(status: number, context?: string): void;
    getAbiVersion(): AbiVersion;
    resolveViewport(vp: Viewport): {
        width: number;
        height: number;
        left: number;
        right: number;
        top: number;
        bottom: number;
    };
    writeRgba(ptr: number, color: ColorRgba): void;
    writeChartConfig(arena: ScratchArena, config?: ChartConfig): number;
}
declare class ScratchArena {
    private readonly rt;
    constructor(rt: ChartplusRuntime);
    alloc(bytes: number, align?: number): number;
    zero(bytes: number, align?: number): number;
    writeUtf8(str: string): number;
    writeStringArray(strings: readonly string[]): number;
    writeFloat64Array(values: readonly number[] | Float64Array): {
        ptr: number;
        count: number;
    };
    writePoints2D(points: Point2DInput): {
        ptr: number;
        count: number;
    };
    writePoint2D(x: number, y: number): number;
    writeViewport(vp: {
        width: number;
        height: number;
        left: number;
        right: number;
        top: number;
        bottom: number;
    }): number;
}
type WasmModuleFactory = (moduleOverrides?: Record<string, unknown>) => Promise<ChartplusWasmExports>;
declare function initChartplus(options?: WasmModuleFactory | Record<string, unknown>): Promise<ChartplusRuntime>;

interface FrameBufferView {
    commandsPtr: number;
    commandCount: number;
    pointArenaPtr: number;
    pointCount: number;
    textArenaPtr: number;
    textByteLength: number;
    frameIndex: number;
}
declare class FrameList {
    readonly runtime: ChartplusRuntime;
    private handle;
    constructor(runtime: ChartplusRuntime, initialViewport?: Viewport);
    get rawHandle(): number;
    reserve(commandCapacity: number, pointCapacity: number, textCapacity: number): this;
    reset(viewport: Viewport): this;
    getBufferView(): FrameBufferView;
    get commandStrideBytes(): number;
    destroy(): void;
}

declare class Canvas2DRenderer {
    readonly runtime: ChartplusRuntime;
    private readonly textDecoder;
    constructor(runtime: ChartplusRuntime);
    syncCanvasSize(canvas: HTMLCanvasElement): {
        width: number;
        height: number;
    };
    renderFrameList(canvas: HTMLCanvasElement, frameList: FrameList, cssWidth?: number, cssHeight?: number): void;
    private traceVertices;
    private applyFill;
    private applyStroke;
    private readRgba;
    private mapTextAlign;
    private mapTextBaseline;
}

interface InteractiveCanvasOptions {
    enableHover?: boolean;
    enableLegendToggle?: boolean;
    formatHoverReadout?: (cursor: ScreenPoint) => string | undefined;
    onLegendClick?: (seriesIdx: number, nextVisible: boolean) => void;
    onAfterRender?: () => void;
}
interface InteractiveCanvasHandle {
    rerender(): void;
    dispose(): void;
}
declare abstract class ChartBase {
    readonly runtime: ChartplusRuntime;
    protected handle: number;
    private ownedFrameList;
    private ownedRenderer;
    protected constructor(runtime: ChartplusRuntime, handle: number);
    get rawHandle(): number;
    getType(): CpChartType;
    setConfig(config: ChartConfig): this;
    setHoverOverlay(overlay: HoverOverlay): this;
    clearHoverOverlay(): this;
    clearData(): this;
    protected ensureOwnedFrameList(viewport: Viewport): FrameList;
    protected ensureOwnedRenderer(): Canvas2DRenderer;
    buildFrame(viewport: Viewport, targetFrameList?: FrameList): FrameList;
    computeLegendItems(viewport: Viewport): LegendItemInfo[];
    attachInteractiveCanvas(canvas: HTMLCanvasElement, options?: InteractiveCanvasOptions): InteractiveCanvasHandle;
    destroy(): void;
}

declare class LineChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig);
    addSeries(spec: LineSeriesSpec, points: Point2DInput): number;
    updateSeriesData(seriesIdx: number, points: Point2DInput): this;
    pushLiveSample(seriesIdx: number, x: number, y: number): this;
    pushLiveSamples(seriesIdx: number, points: Point2DInput): this;
    resetLiveSessionYBounds(): this;
    setSeriesVisible(seriesIdx: number, visible: boolean): this;
    clearSeries(): this;
    findNearestPoint(viewport: Viewport, cursorPos: ScreenPoint, maxRadiusPx?: number): LineHitResult | null;
    protected toggleLegendItem(seriesIdx: number, visible: boolean): void;
}
declare class ScatterChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig);
    addSeries(spec: ScatterSeriesSpec, points: Point2DInput): number;
    updateSeriesData(seriesIdx: number, points: Point2DInput): this;
    setSeriesVisible(seriesIdx: number, visible: boolean): this;
    clearSeries(): this;
    protected toggleLegendItem(seriesIdx: number, visible: boolean): void;
}
declare abstract class CategoricalBarColumnBase extends ChartBase {
    setOptions(options: BarColumnOptions): this;
    setCategories(categories: readonly string[]): this;
    addSeries(spec: CategoricalSeriesSpec): number;
    updateSeriesValues(seriesIdx: number, values: readonly number[] | Float64Array): this;
    setSeriesVisible(seriesIdx: number, visible: boolean): this;
    protected toggleLegendItem(seriesIdx: number, visible: boolean): void;
}
declare class ColumnChart extends CategoricalBarColumnBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, options?: BarColumnOptions);
}
declare class BarChart extends CategoricalBarColumnBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, options?: BarColumnOptions);
}
declare class ComboChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, columnStackMode?: CpCategoricalStackMode);
    setCategories(categories: readonly string[]): this;
    addColumnSeries(spec: CategoricalSeriesSpec): number;
    addLineSeries(spec: ComboLineSeriesSpec): number;
}
declare class CandlestickChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, options?: CandlestickOptions);
    setOptions(options: CandlestickOptions): this;
    setSamples(samples: readonly OhlcSample[]): this;
    appendSample(sample: OhlcSample): this;
    updateLastSample(sample: OhlcSample): this;
}
declare class PieChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, options?: PieChartOptions);
    setOptions(options: PieChartOptions): this;
    addSlice(slice: PieSliceSpec): number;
    setSlices(slices: readonly PieSliceSpec[]): this;
    setSliceVisible(sliceIdx: number, visible: boolean): this;
    protected toggleLegendItem(seriesIdx: number, visible: boolean): void;
}
declare class HeatmapChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, options?: HeatmapOptions);
    static samplePalette(runtime: ChartplusRuntime, palette: CpHeatmapPalette, normalizedT: number): Required<ColorRgba>;
    setOptions(options: HeatmapOptions): this;
    setMatrix(rows: number, cols: number, rowMajorValues: readonly number[] | Float64Array): this;
    setCellValue(row: number, col: number, value: number): this;
    setColumnLabels(labels: readonly string[]): this;
    setRowLabels(labels: readonly string[]): this;
}
declare class HistogramChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, options?: HistogramOptions);
    setOptions(options: HistogramOptions): this;
    setSamples(samples: readonly number[] | Float64Array): this;
    appendSample(sample: number): this;
    appendSamples(samples: readonly number[] | Float64Array): this;
    getBins(maxBins?: number): HistogramBin[];
}
declare class LiveTelemetryChart extends LineChart {
    private readonly queue;
    private readonly seriesIdx;
    private drainScratch;
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, seriesSpec?: LineSeriesSpec, queueCapacity?: number);
    get telemetryQueue(): SpscTelemetryQueue;
    get streamSeriesIndex(): number;
    pushSample(x: number, y: number): boolean;
    flushQueue(maxBatch?: number): number;
    destroy(): void;
}

declare class SpscTelemetryQueue {
    readonly runtime: ChartplusRuntime;
    private handle;
    constructor(runtime: ChartplusRuntime, capacity: number);
    get rawHandle(): number;
    tryPush(x: number, y: number): boolean;
    tryPop(): DataPoint2D | null;
    drainInto(target: Float64Array, maxCount?: number): number;
    get readAvailable(): number;
    get writeAvailable(): number;
    reset(): void;
    destroy(): void;
}
declare class RingBuffer {
    readonly runtime: ChartplusRuntime;
    private handle;
    constructor(runtime: ChartplusRuntime, capacity: number, policy?: CpOverflowPolicy);
    get rawHandle(): number;
    tryPush(x: number, y: number): boolean;
    copySnapshot(): Float64Array;
    get size(): number;
    get capacity(): number;
    clear(): void;
    destroy(): void;
}

declare function decimateLttb(runtime: ChartplusRuntime, points: Point2DInput, targetCount: number): Float64Array;
declare function decimateMinMax(runtime: ChartplusRuntime, points: Point2DInput, bucketCount: number): Float64Array;
declare function computeSeriesStats(runtime: ChartplusRuntime, points: Point2DInput): SeriesSummaryStats;

export { type AbiVersion, type AxisScaleConfig, BarChart, type BarColumnOptions, CandlestickChart, type CandlestickOptions, Canvas2DRenderer, type CategoricalSeriesSpec, ChartBase, type ChartConfig, ChartplusError, ChartplusRuntime, type ChartplusWasmExports, type ColorRgba, ColumnChart, ComboChart, type ComboLineSeriesSpec, CpCandleStyle, CpCategoricalStackMode, CpChartScaleMode, CpChartType, CpDecimationAlgorithm, CpDrawCommandType, CpFillMode, CpHeatmapPalette, CpHistogramBinRule, CpHistogramNormalization, CpLineDashStyle, CpLineSeriesMode, CpLiveWindowMode, CpOverflowPolicy, CpRenderDimension, CpScaleType, CpStatus, CpTextAlign, CpTextBaseline, CpThemePreset, type DataPoint2D, type Extrusion3DConfig, type FrameBufferView, FrameList, HeatmapChart, type HeatmapOptions, type HistogramBin, HistogramChart, type HistogramOptions, type HoverOverlay, type InteractiveCanvasHandle, type InteractiveCanvasOptions, type LegendItemInfo, LineChart, type LineHitResult, type LineSeriesSpec, type LiveStreamConfig, LiveTelemetryChart, type Margins, type OhlcSample, PieChart, type PieChartOptions, type PieSliceSpec, type Point2DInput, type RectBounds, type ResolvedViewport, RingBuffer, ScatterChart, type ScatterSeriesSpec, ScratchArena, type ScreenPoint, type SeriesSummaryStats, SpscTelemetryQueue, RingBuffer as TelemetryRingBuffer, type Viewport, type WasmModuleFactory, computeSeriesStats, decimateLttb, decimateMinMax, hexToRgba, initChartplus, rgba };
