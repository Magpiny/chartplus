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
    SLIDING_SAMPLE_COUNT = 1,
    PAGED_SWEEP = 2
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
    HISTOGRAM = 8,
    HEIKIN_ASHI = 9,
    RENKO = 10,
    KAGI = 11,
    VOLUME_PROFILE = 12,
    BOX_WHISKER = 13,
    VIOLIN = 14,
    BUBBLE = 15,
    CONTOUR = 16,
    RADAR = 17,
    GANTT = 18,
    ERROR_BAR = 19,
    HORIZON = 20,
    WATERFALL = 21,
    POLAR = 22,
    SMITH = 23,
    FUNNEL = 24,
    COMPOSITE = 25,
    WIND_ROSE = 26,
    SUNBURST = 27,
    SANKEY = 28,
    TREEMAP = 29,
    CALENDAR_HEATMAP = 30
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
declare enum CpExportFormat {
    SVG = 0,
    PDF = 1,
    PNG = 2
}
declare enum CpSvgTextMode {
    NATIVE = 0,
    EMBED_FONT = 1,
    OUTLINE_PATHS = 2
}
declare enum CpPdfPageSize {
    VIEWPORT = 0,
    A4 = 1,
    LETTER = 2,
    CUSTOM_MM = 3
}
declare enum CpPdfOrientation {
    AUTO = 0,
    PORTRAIT = 1,
    LANDSCAPE = 2
}
declare enum CpDeflateLevel {
    STORE_ONLY = 0,
    FAST = 1,
    BALANCED = 2
}
declare enum CpContourRenderMode {
    FILLED_AND_LINES = 0,
    FILLED_ONLY = 1,
    LINES_ONLY = 2
}
declare enum CpWaterfallStepKind {
    DELTA = 0,
    SUBTOTAL = 1,
    TOTAL = 2
}
declare enum CpSmithInputMode {
    NORMALIZED_IMPEDANCE = 0,
    NORMALIZED_ADMITTANCE = 1,
    REFLECTION_GAMMA = 2
}
declare enum CpCompositeYAxis {
    PRIMARY = 0,
    SECONDARY = 1
}
declare enum CpSankeyLinkColorMode {
    SOURCE = 0,
    TARGET = 1,
    GRADIENT_MIDPOINT = 2
}
declare enum CpCalendarColorRamp {
    GITHUB_GREEN = 0,
    VIRIDIS = 1,
    PLASMA = 2,
    THERMAL = 3,
    OCEAN_TEAL = 4
}
declare enum CpAbiFeatureFlag {
    SVG_EXPORT = 1,
    PDF_EXPORT = 2,
    PNG_EXPORT = 4,
    TELEMETRY_SPSC = 8,
    LEGEND_TOGGLE = 16
}

interface AbiVersion {
    readonly major: number;
    readonly minor: number;
    readonly patch: number;
    readonly structAbi: number;
}
interface ColorRgba {
    readonly r: number;
    readonly g: number;
    readonly b: number;
    readonly a?: number;
}
declare function rgba(r: number, g: number, b: number, a?: number): Required<ColorRgba>;
declare function hexToRgba(hex: string, alpha?: number): Required<ColorRgba>;
interface ScreenPoint {
    readonly x: number;
    readonly y: number;
}
interface RectBounds {
    readonly left: number;
    readonly top: number;
    readonly width: number;
    readonly height: number;
}
interface DataBounds {
    readonly minX: number;
    readonly maxX: number;
    readonly minY: number;
    readonly maxY: number;
}
interface Margins {
    readonly left: number;
    readonly right: number;
    readonly top: number;
    readonly bottom: number;
}
interface Viewport {
    readonly width: number;
    readonly height: number;
    readonly margins?: Partial<Margins>;
}
interface DataPoint2D {
    readonly x: number;
    readonly y: number;
}
/**
 * Accepts either an array of `{ x, y }` objects or a contiguous interleaved
 * `Float64Array` `[x0, y0, x1, y1, ...]` for zero-marshal bulk transfer.
 */
type Point2DInput = readonly DataPoint2D[] | Float64Array;
interface OhlcSample {
    readonly open: number;
    readonly high: number;
    readonly low: number;
    readonly close: number;
    readonly label?: string;
}
interface OhlcVolumeSample {
    readonly open: number;
    readonly high: number;
    readonly low: number;
    readonly close: number;
    readonly volume: number;
}
interface BubblePoint {
    readonly x: number;
    readonly y: number;
    readonly size: number;
}
interface ErrorBarPoint {
    readonly x: number;
    readonly y: number;
    readonly yErrLow: number;
    readonly yErrHigh: number;
    readonly xErrLow?: number;
    readonly xErrHigh?: number;
}
interface PolarPoint {
    readonly angle: number;
    readonly radius: number;
}
interface SmithPoint {
    readonly realPart: number;
    readonly imagPart: number;
}
interface RadarAxisSpec {
    readonly label: string;
    readonly minValue?: number;
    readonly maxValue?: number;
}
interface GanttTaskSpec {
    readonly label: string;
    readonly group?: string;
    readonly start: number;
    readonly end: number;
    readonly progress?: number;
    readonly isMilestone?: boolean;
    readonly color?: ColorRgba;
}
interface WaterfallStepSpec {
    readonly label: string;
    readonly value: number;
    readonly kind?: CpWaterfallStepKind;
    readonly color?: ColorRgba;
}
interface FunnelStageSpec {
    readonly label: string;
    readonly value: number;
    readonly color?: ColorRgba;
}
interface SunburstNodeSpec {
    readonly id: string;
    readonly parentId?: string;
    readonly label?: string;
    readonly value?: number;
    readonly color?: ColorRgba;
}
interface Extrusion3DConfig {
    readonly dimension?: CpRenderDimension;
    readonly depthPixels?: number;
    readonly angleDeg?: number;
    readonly topLightFactor?: number;
    readonly sideShadeFactor?: number;
}
interface AxisScaleConfig {
    readonly scaleType?: CpScaleType;
    readonly targetTickCount?: number;
    readonly snapBoundsToTicks?: boolean;
    readonly anchorZero?: boolean;
}
interface LiveStreamConfig {
    readonly windowMode?: CpLiveWindowMode;
    readonly windowDuration?: number;
    readonly windowSampleCount?: number;
    readonly yHeadroomRatio?: number;
    readonly includeZeroOrigin?: boolean;
    readonly adaptiveGridDensity?: boolean;
    readonly minLabelFontPt?: number;
    readonly pageAdvanceRatio?: number;
}
interface RadialChartConfig {
    readonly title?: string;
    readonly subtitle?: string;
    readonly showGrid?: boolean;
    readonly showLegend?: boolean;
    readonly themePreset?: CpThemePreset;
    readonly projection3d?: Extrusion3DConfig;
}
interface ChartConfig extends RadialChartConfig {
    readonly xAxisTitle?: string;
    readonly yAxisTitle?: string;
    readonly secondaryYAxisTitle?: string;
    readonly hasSecondaryYAxis?: boolean;
    readonly highlightZeroOrigin?: boolean;
    readonly scaleMode?: CpChartScaleMode;
    readonly liveStreamConfig?: LiveStreamConfig;
    readonly xAxisConfig?: AxisScaleConfig;
    readonly yAxisConfig?: AxisScaleConfig;
    readonly secondaryYAxisConfig?: AxisScaleConfig;
}
interface ExportOptions {
    readonly scale?: number;
    readonly dpi?: number;
    readonly transparentBackground?: boolean;
    readonly deterministic?: boolean;
    readonly compressPdf?: boolean;
    readonly svgResponsive?: boolean;
    readonly linearAlphaBlend?: boolean;
    readonly floatPrecision?: number;
    readonly compression?: CpDeflateLevel;
    readonly svgTextMode?: CpSvgTextMode;
    readonly pdfPageSize?: CpPdfPageSize;
    readonly pdfOrientation?: CpPdfOrientation;
    readonly pdfMarginMm?: number;
    readonly pdfCustomWidthMm?: number;
    readonly pdfCustomHeightMm?: number;
    readonly maxPixelDim?: number;
    readonly maxOutputBytes?: number;
    readonly fontHandle?: number;
    readonly fontFamily?: string;
    readonly title?: string;
    readonly description?: string;
    readonly author?: string;
}
interface HoverOverlay {
    readonly active: boolean;
    readonly cursorPos: ScreenPoint;
    readonly readoutText?: string;
}
interface LegendItemInfo {
    readonly seriesIdx: number;
    readonly swatchRect: RectBounds;
    readonly hitRect: RectBounds;
    readonly color: Required<ColorRgba>;
    readonly visible: boolean;
}
interface SeriesSummaryStats {
    readonly count: number;
    readonly minY: number;
    readonly maxY: number;
    readonly meanY: number;
    readonly varianceY: number;
    readonly stdDevY: number;
}
interface LineSeriesSpec {
    readonly name?: string;
    readonly color?: ColorRgba;
    readonly mode?: CpLineSeriesMode;
    readonly dashStyle?: CpLineDashStyle;
    readonly lineWidth?: number;
    readonly showMarkers?: boolean;
    readonly visible?: boolean;
    readonly decimation?: CpDecimationAlgorithm;
    readonly maxRenderPoints?: number;
    readonly maxRetainedSamples?: number;
}
interface LineHitResult {
    readonly seriesIdx: number;
    readonly sampleIdx: number;
    readonly dataPoint: DataPoint2D;
    readonly screenPoint: ScreenPoint;
    readonly distanceSq: number;
}
interface ScatterSeriesSpec {
    readonly name?: string;
    readonly color?: ColorRgba;
    readonly pointRadius?: number;
    readonly fillAlpha?: number;
    readonly showDropStemsIn3d?: boolean;
    readonly visible?: boolean;
    readonly decimation?: CpDecimationAlgorithm;
    readonly maxRenderPoints?: number;
}
interface CategoricalSeriesSpec {
    readonly name?: string;
    readonly color?: ColorRgba;
    readonly visible?: boolean;
    readonly values: readonly number[] | Float64Array;
}
interface BarColumnOptions {
    readonly stackMode?: CpCategoricalStackMode;
    readonly categoryFillRatio?: number;
    readonly groupGapRatio?: number;
    readonly showCategoryLabels?: boolean;
    readonly showValueLabels?: boolean;
}
interface ComboLineSeriesSpec {
    readonly name?: string;
    readonly color?: ColorRgba;
    readonly mode?: CpLineSeriesMode;
    readonly dashStyle?: CpLineDashStyle;
    readonly lineWidth?: number;
    readonly showMarkers?: boolean;
    readonly useSecondaryYAxis?: boolean;
    readonly visible?: boolean;
    readonly values: readonly number[] | Float64Array;
}
interface CandlestickOptions {
    readonly style?: CpCandleStyle;
    readonly bodyWidthRatio?: number;
    readonly wickWidthPx?: number;
    readonly hollowBullish?: boolean;
    readonly showCategoryLabels?: boolean;
    readonly bullishColor?: ColorRgba;
    readonly bearishColor?: ColorRgba;
}
interface PieSliceSpec {
    readonly label?: string;
    readonly value: number;
    readonly color?: ColorRgba;
    readonly exploded?: boolean;
    readonly visible?: boolean;
}
interface PieChartOptions {
    readonly innerRadiusRatio?: number;
    readonly startAngleDeg?: number;
    readonly explodeOffsetPx?: number;
    readonly extrudeDepthPx?: number;
    readonly showSliceLabels?: boolean;
    readonly showPercentages?: boolean;
}
interface HeatmapOptions {
    readonly palette?: CpHeatmapPalette;
    readonly minValue?: number;
    readonly maxValue?: number;
    readonly cellGapPx?: number;
    readonly showAxisLabels?: boolean;
    readonly showCellValues?: boolean;
    readonly valuePrecision?: number;
}
interface HistogramBin {
    readonly lower: number;
    readonly upper: number;
    readonly count: number;
    readonly normalizedValue: number;
}
interface HistogramOptions {
    readonly seriesName?: string;
    readonly binRule?: CpHistogramBinRule;
    readonly normalization?: CpHistogramNormalization;
    readonly fixedBinCount?: number;
    readonly maxBinCount?: number;
    readonly binGapPx?: number;
    readonly color?: ColorRgba;
    readonly showBinLabels?: boolean;
}
interface AbiCapabilities {
    readonly structSize: number;
    readonly chartTypeCount: number;
    readonly pointerWidthBytes: number;
    readonly featureFlags: number;
    readonly maxStringBytes: number;
    readonly maxElementCount: number;
}
interface SankeyOptions {
    readonly nodeWidthPx?: number;
    readonly nodePaddingPx?: number;
    readonly linkOpacity?: number;
    readonly curvature?: number;
    readonly layoutIterations?: number;
    readonly colorMode?: CpSankeyLinkColorMode;
    readonly showLabels?: boolean;
    readonly showValues?: boolean;
}
interface SankeyNodeSpec {
    readonly id: string;
    readonly label?: string;
    readonly layer?: number;
    readonly color?: ColorRgba;
    readonly visible?: boolean;
}
interface SankeyLinkSpec {
    readonly sourceId: string;
    readonly targetId: string;
    readonly value: number;
    readonly label?: string;
    readonly color?: ColorRgba;
    readonly visible?: boolean;
}
interface TreemapOptions {
    readonly outerPaddingPx?: number;
    readonly innerPaddingPx?: number;
    readonly headerHeightPx?: number;
    readonly borderWidthPx?: number;
    readonly showGroupHeaders?: boolean;
    readonly showLabels?: boolean;
    readonly showValues?: boolean;
}
interface TreemapNodeSpec {
    readonly id: string;
    readonly parentId?: string;
    readonly label?: string;
    readonly value?: number;
    readonly color?: ColorRgba;
    readonly visible?: boolean;
}
interface CalendarHeatmapOptions {
    readonly colorRamp?: CpCalendarColorRamp;
    readonly cellGapPx?: number;
    readonly weekStartsMonday?: boolean;
    readonly showMonthLabels?: boolean;
    readonly showWeekdayLabels?: boolean;
    readonly showEmptyDays?: boolean;
    readonly minValueOverride?: number;
    readonly maxValueOverride?: number;
}
interface CalendarDaySample {
    readonly year: number;
    readonly month: number;
    readonly day: number;
    readonly value: number;
}

declare class ChartplusError extends Error {
    readonly status: CpStatus;
    readonly statusName: string;
    readonly nativeDetail: string;
    constructor(status: CpStatus, statusName: string, nativeDetail: string, context?: string);
}

interface ChartplusWasmExports {
    readonly HEAP8: Int8Array;
    readonly HEAPU8: Uint8Array;
    readonly HEAP16: Int16Array;
    readonly HEAPU16: Uint16Array;
    readonly HEAP32: Int32Array;
    readonly HEAPU32: Uint32Array;
    readonly HEAPF64: Float64Array;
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
    _CpChartHasCartesianAxes(chart: number, outHasAxesPtr: number): number;
    _CpChartSetLegendItemVisible(chart: number, itemIdx: number, visible: number): number;
    _CpChartSetConfig(chart: number, configPtr: number): number;
    _CpChartSetHoverOverlay(chart: number, overlayPtr: number): number;
    _CpChartClearHoverOverlay(chart: number): number;
    _CpChartGetPrimaryDataBounds(chart: number, outHasBoundsPtr: number, outBoundsPtr: number): number;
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
    _CpFontFaceCreateFromMemory(ttfBytesPtr: number, byteLen: number, outFontPtr: number): number;
    _CpFontFaceDestroy(font: number): void;
    _CpExportBufferGetData(buffer: number): number;
    _CpExportBufferGetSize(buffer: number): number;
    _CpExportBufferDestroy(buffer: number): void;
    _CpExportFrameToSvg(frame: number, optionsPtr: number, outBufferPtr: number): number;
    _CpExportFrameToPdf(frame: number, optionsPtr: number, outBufferPtr: number): number;
    _CpExportFrameToPng(frame: number, optionsPtr: number, outBufferPtr: number): number;
    _CpPdfDocumentCreate(optionsPtr: number, outDocPtr: number): number;
    _CpPdfDocumentAddFrame(doc: number, frame: number): number;
    _CpPdfDocumentFinalize(doc: number, outBufferPtr: number): number;
    _CpPdfDocumentDestroy(doc: number): void;
    _CpChartHeikinAshiCreate(configPtr: number, outChartPtr: number): number;
    _CpChartHeikinAshiSetSamples(chart: number, samplesPtr: number, count: number): number;
    _CpChartRenkoCreate(configPtr: number, brickSize: number, outChartPtr: number): number;
    _CpChartRenkoSetPrices(chart: number, pricesPtr: number, count: number): number;
    _CpChartKagiCreate(configPtr: number, usePercentage: number, reversalValue: number, outChartPtr: number): number;
    _CpChartKagiSetPrices(chart: number, pricesPtr: number, count: number): number;
    _CpChartVolumeProfileCreate(configPtr: number, rowCount: number, valueAreaRatio: number, outChartPtr: number): number;
    _CpChartVolumeProfileSetBars(chart: number, barsPtr: number, count: number): number;
    _CpChartBoxWhiskerCreate(configPtr: number, notched: number, showOutliers: number, outChartPtr: number): number;
    _CpWasmBoxWhiskerAddGroup(chart: number, labelPtr: number, samplesPtr: number, count: number, hasColor: number, packedRgba: number): number;
    _CpChartViolinCreate(configPtr: number, showInnerBox: number, outChartPtr: number): number;
    _CpWasmViolinAddGroup(chart: number, labelPtr: number, samplesPtr: number, count: number, hasColor: number, packedRgba: number): number;
    _CpChartBubbleCreate(configPtr: number, minRadiusPx: number, maxRadiusPx: number, outChartPtr: number): number;
    _CpWasmBubbleAddSeries(chart: number, namePtr: number, pointsPtr: number, count: number, hasColor: number, packedRgba: number, outSeriesIdxPtr: number): number;
    _CpChartContourCreate(configPtr: number, levelCount: number, renderMode: number, outChartPtr: number): number;
    _CpChartContourSetUniformGrid(chart: number, rows: number, cols: number, xMin: number, xMax: number, yMin: number, yMax: number, valuesPtr: number, valueCount: number): number;
    _CpChartErrorBarCreate(configPtr: number, outChartPtr: number): number;
    _CpWasmErrorBarAddSeries(chart: number, namePtr: number, pointsPtr: number, count: number, connectLine: number, showConfidenceBand: number, hasColor: number, packedRgba: number, outSeriesIdxPtr: number): number;
    _CpChartHorizonCreate(configPtr: number, bandCount: number, baseline: number, outChartPtr: number): number;
    _CpChartHorizonAddSeries(chart: number, namePtr: number, pointsPtr: number, count: number, outLaneIdxPtr: number): number;
    _CpChartRadarCreate(configPtr: number, circleGrid: number, ringCount: number, outChartPtr: number): number;
    _CpChartRadarSetAxes(chart: number, labelsPtr: number, minValsPtr: number, maxValsPtr: number, count: number): number;
    _CpWasmRadarAddSeries(chart: number, namePtr: number, valuesPtr: number, count: number, fillArea: number, hasColor: number, packedRgba: number, outSeriesIdxPtr: number): number;
    _CpChartGanttCreate(configPtr: number, showProgressFill: number, outChartPtr: number): number;
    _CpWasmGanttAddTask(chart: number, labelPtr: number, groupPtr: number, startVal: number, endVal: number, progress: number, isMilestone: number, hasColor: number, packedRgba: number, outTaskIdxPtr: number): number;
    _CpChartWaterfallCreate(configPtr: number, showConnectors: number, outChartPtr: number): number;
    _CpWasmWaterfallAddStep(chart: number, labelPtr: number, value: number, kind: number, hasColor: number, packedRgba: number): number;
    _CpChartPolarCreate(configPtr: number, useRadians: number, clockwise: number, outChartPtr: number): number;
    _CpWasmPolarAddSeries(chart: number, namePtr: number, pointsPtr: number, count: number, closeLoop: number, fillArea: number, hasColor: number, packedRgba: number, outSeriesIdxPtr: number): number;
    _CpChartSmithCreate(configPtr: number, outChartPtr: number): number;
    _CpWasmSmithAddTrace(chart: number, namePtr: number, inputMode: number, pointsPtr: number, count: number, showMarkers: number, hasColor: number, packedRgba: number, outTraceIdxPtr: number): number;
    _CpChartFunnelCreate(configPtr: number, stepped: number, outChartPtr: number): number;
    _CpWasmFunnelAddStage(chart: number, labelPtr: number, value: number, hasColor: number, packedRgba: number): number;
    _CpChartCompositeCreate(configPtr: number, outChartPtr: number): number;
    _CpChartCompositeAddLayer(composite: number, layerChart: number, yAxis: number, outLayerIdxPtr: number): number;
    _CpChartCompositeSetLayerVisible(composite: number, layerIdx: number, visible: number): number;
    _CpChartCompositeClearLayers(composite: number): number;
    _CpChartWindRoseCreate(configPtr: number, sectorCount: number, calmRadiusRatio: number, outChartPtr: number): number;
    _CpWasmWindRoseAddBand(chart: number, namePtr: number, sectorValuesPtr: number, count: number, hasColor: number, packedRgba: number, outBandIdxPtr: number): number;
    _CpChartSunburstCreate(configPtr: number, innerRadiusRatio: number, showLabels: number, outChartPtr: number): number;
    _CpWasmSunburstAddNode(chart: number, nodeIdPtr: number, parentIdPtr: number, labelPtr: number, value: number, hasColor: number, packedRgba: number, outNodeIdxPtr: number): number;
    _CpChartSunburstSetNodeVisible(chart: number, nodeIdx: number, visible: number): number;
    _CpCheckAbiCompatibility(expectedMajor: number, expectedMinor: number, expectedStructAbi: number): number;
    _CpGetAbiCapabilities(outCapsPtr: number): number;
    _CpWasmSankeyCreate(configPtr: number, nodeWidthPx: number, nodePaddingPx: number, linkOpacity: number, curvature: number, layoutIterations: number, colorMode: number, showLabels: number, showValues: number, outChartPtr: number): number;
    _CpWasmSankeyAddNode(chart: number, idPtr: number, labelPtr: number, hasLayer: number, layer: number, hasColor: number, packedRgba: number, visible: number, outNodeIdxPtr: number): number;
    _CpWasmSankeyAddLink(chart: number, srcIdPtr: number, dstIdPtr: number, labelPtr: number, value: number, hasColor: number, packedRgba: number, visible: number, outLinkIdxPtr: number): number;
    _CpChartSankeySetNodeVisible(chart: number, nodeIdx: number, visible: number): number;
    _CpWasmTreemapCreate(configPtr: number, outerPaddingPx: number, innerPaddingPx: number, headerHeightPx: number, borderWidthPx: number, showGroupHeaders: number, showLabels: number, showValues: number, outChartPtr: number): number;
    _CpWasmTreemapAddNode(chart: number, idPtr: number, parentIdPtr: number, labelPtr: number, value: number, hasColor: number, packedRgba: number, visible: number, outNodeIdxPtr: number): number;
    _CpChartTreemapSetNodeVisible(chart: number, nodeIdx: number, visible: number): number;
    _CpWasmCalendarHeatmapCreate(configPtr: number, colorRamp: number, cellGapPx: number, weekStartsMonday: number, showMonthLabels: number, showWeekdayLabels: number, showEmptyDays: number, hasMinOverride: number, minOverride: number, hasMaxOverride: number, maxOverride: number, outChartPtr: number): number;
    _CpWasmCalendarHeatmapAddSample(chart: number, year: number, month: number, day: number, value: number): number;
    _CpWasmCalendarHeatmapSetSamples(chart: number, ymdTriplesPtr: number, valuesPtr: number, count: number): number;
    _CpWasmGetAbiVersion(outVersionPtr: number): void;
    _CpWasmDefaultMargins(outMarginsPtr: number): void;
    _CpWasmMakeViewport(w: number, h: number, outViewportPtr: number): void;
    _CpWasmDefaultChartConfig(outConfigPtr: number): void;
    _CpWasmDefaultExportOptions(outOptionsPtr: number): void;
    _CpWasmHeatmapSamplePalette(palette: number, normalizedT: number, outColorPtr: number): void;
    _CpWasmGetLayoutTableLength(): number;
    _CpWasmGetLayoutTable(outEntriesPtr: number, entryCap: number): number;
}
declare const LayoutIdx: {
    readonly SIZE_PTR: 0;
    readonly SIZE_SIZE_T: 1;
    readonly SIZE_ABI_VERSION: 2;
    readonly SIZE_COLOR_RGBA: 3;
    readonly SIZE_SCREEN_POINT: 4;
    readonly SIZE_SCREEN_SEGMENT: 5;
    readonly SIZE_RECT_BOUNDS: 6;
    readonly SIZE_MARGINS: 7;
    readonly SIZE_VIEWPORT: 8;
    readonly SIZE_DATA_POINT_2D: 9;
    readonly SIZE_OHLC_SAMPLE: 10;
    readonly OFF_VP_WIDTH: 11;
    readonly OFF_VP_HEIGHT: 12;
    readonly OFF_VP_MARGINS: 13;
    readonly OFF_OHLC_LABEL: 14;
    readonly SIZE_DRAW_COMMAND: 15;
    readonly OFF_CMD_TYPE: 16;
    readonly OFF_CMD_PAYLOAD: 17;
    readonly OFF_LINE_SEGMENT: 18;
    readonly OFF_LINE_STROKE: 19;
    readonly OFF_RECT_BOUNDS: 20;
    readonly OFF_RECT_FILL: 21;
    readonly OFF_RECT_STROKE: 22;
    readonly OFF_CIRCLE_CENTER: 23;
    readonly OFF_CIRCLE_RADIUS: 24;
    readonly OFF_CIRCLE_FILL: 25;
    readonly OFF_CIRCLE_STROKE: 26;
    readonly OFF_POLYLINE_OFFSET: 27;
    readonly OFF_POLYLINE_COUNT: 28;
    readonly OFF_POLYLINE_STROKE: 29;
    readonly OFF_POLYGON_OFFSET: 30;
    readonly OFF_POLYGON_COUNT: 31;
    readonly OFF_POLYGON_FILL: 32;
    readonly OFF_POLYGON_STROKE: 33;
    readonly OFF_ARC_CENTER: 34;
    readonly OFF_ARC_INNER_R: 35;
    readonly OFF_ARC_OUTER_R: 36;
    readonly OFF_ARC_START_RAD: 37;
    readonly OFF_ARC_SWEEP_RAD: 38;
    readonly OFF_ARC_FILL: 39;
    readonly OFF_ARC_STROKE: 40;
    readonly OFF_TEXT_ANCHOR: 41;
    readonly OFF_TEXT_OFFSET: 42;
    readonly OFF_TEXT_LENGTH: 43;
    readonly OFF_TEXT_FONT_PT: 44;
    readonly OFF_TEXT_COLOR: 45;
    readonly OFF_TEXT_ALIGN: 46;
    readonly OFF_TEXT_BASELINE: 47;
    readonly OFF_TEXT_ROTATION: 48;
    readonly OFF_STROKE_COLOR: 49;
    readonly OFF_STROKE_WIDTH: 50;
    readonly OFF_STROKE_DASH: 51;
    readonly SIZE_CHART_CONFIG: 52;
    readonly OFF_CFG_TITLE: 53;
    readonly OFF_CFG_SUBTITLE: 54;
    readonly OFF_CFG_X_TITLE: 55;
    readonly OFF_CFG_Y_TITLE: 56;
    readonly OFF_CFG_SEC_Y_TITLE: 57;
    readonly OFF_CFG_HAS_SEC_Y: 58;
    readonly OFF_CFG_SHOW_GRID: 59;
    readonly OFF_CFG_SHOW_LEGEND: 60;
    readonly OFF_CFG_HIGHLIGHT_ZERO: 61;
    readonly OFF_CFG_SCALE_MODE: 62;
    readonly OFF_CFG_LIVE_STREAM: 63;
    readonly OFF_CFG_THEME: 64;
    readonly OFF_CFG_PROJ_3D: 65;
    readonly OFF_CFG_X_AXIS: 66;
    readonly OFF_CFG_Y_AXIS: 67;
    readonly OFF_CFG_SEC_Y_AXIS: 68;
    readonly SIZE_LIVE_STREAM_CFG: 69;
    readonly SIZE_EXTRUSION_3D_CFG: 70;
    readonly SIZE_AXIS_SCALE_CFG: 71;
    readonly OFF_LIVE_MODE: 72;
    readonly OFF_LIVE_DURATION: 73;
    readonly OFF_LIVE_SAMPLES: 74;
    readonly OFF_LIVE_HEADROOM: 75;
    readonly OFF_LIVE_ZERO: 76;
    readonly OFF_LIVE_ADAPTIVE: 77;
    readonly OFF_LIVE_MIN_FONT: 78;
    readonly OFF_3D_DIM: 79;
    readonly OFF_3D_DEPTH: 80;
    readonly OFF_3D_ANGLE: 81;
    readonly OFF_3D_TOP_LIGHT: 82;
    readonly OFF_3D_SIDE_SHADE: 83;
    readonly OFF_AXIS_TYPE: 84;
    readonly OFF_AXIS_TICKS: 85;
    readonly OFF_AXIS_SNAP: 86;
    readonly OFF_AXIS_ANCHOR_ZERO: 87;
    readonly SIZE_HOVER_OVERLAY: 88;
    readonly OFF_HOVER_ACTIVE: 89;
    readonly OFF_HOVER_CURSOR: 90;
    readonly OFF_HOVER_TEXT: 91;
    readonly SIZE_LEGEND_ITEM: 92;
    readonly OFF_LEGEND_IDX: 93;
    readonly OFF_LEGEND_SWATCH: 94;
    readonly OFF_LEGEND_HIT: 95;
    readonly OFF_LEGEND_COLOR: 96;
    readonly OFF_LEGEND_VISIBLE: 97;
    readonly SIZE_SUMMARY_STATS: 98;
    readonly SIZE_LINE_SPEC: 99;
    readonly SIZE_LINE_HIT: 100;
    readonly SIZE_SCATTER_SPEC: 101;
    readonly SIZE_CAT_SPEC: 102;
    readonly SIZE_BAR_COL_OPTS: 103;
    readonly SIZE_COMBO_LINE_SPEC: 104;
    readonly SIZE_CANDLE_OPTS: 105;
    readonly SIZE_PIE_SLICE_SPEC: 106;
    readonly SIZE_PIE_OPTS: 107;
    readonly SIZE_HEATMAP_OPTS: 108;
    readonly SIZE_HIST_BIN: 109;
    readonly SIZE_HIST_OPTS: 110;
    readonly OFF_LINE_MAX_RETAINED: 111;
    readonly OFF_LINE_HAS_COLOR: 112;
    readonly OFF_LINE_COLOR: 113;
    readonly OFF_LINE_MODE: 114;
    readonly OFF_LINE_DASH: 115;
    readonly OFF_LINE_WIDTH: 116;
    readonly OFF_LINE_MARKERS: 117;
    readonly OFF_LINE_VISIBLE: 118;
    readonly OFF_LINE_DECIM: 119;
    readonly OFF_LINE_MAX_PTS: 120;
    readonly OFF_SCAT_HAS_COLOR: 121;
    readonly OFF_SCAT_COLOR: 122;
    readonly OFF_SCAT_RADIUS: 123;
    readonly OFF_SCAT_ALPHA: 124;
    readonly OFF_SCAT_STEMS: 125;
    readonly OFF_SCAT_VISIBLE: 126;
    readonly OFF_SCAT_DECIM: 127;
    readonly OFF_SCAT_MAX_PTS: 128;
    readonly OFF_CAT_HAS_COLOR: 129;
    readonly OFF_CAT_COLOR: 130;
    readonly OFF_CAT_VISIBLE: 131;
    readonly OFF_CAT_VALUES: 132;
    readonly OFF_CAT_COUNT: 133;
    readonly OFF_BC_STACK: 134;
    readonly OFF_BC_FILL_RATIO: 135;
    readonly OFF_BC_GAP_RATIO: 136;
    readonly OFF_BC_SHOW_CAT: 137;
    readonly OFF_BC_SHOW_VAL: 138;
    readonly OFF_COMBO_HAS_COLOR: 139;
    readonly OFF_COMBO_COLOR: 140;
    readonly OFF_COMBO_MODE: 141;
    readonly OFF_COMBO_DASH: 142;
    readonly OFF_COMBO_WIDTH: 143;
    readonly OFF_COMBO_MARKERS: 144;
    readonly OFF_COMBO_SEC_Y: 145;
    readonly OFF_COMBO_VISIBLE: 146;
    readonly OFF_COMBO_VALUES: 147;
    readonly OFF_COMBO_COUNT: 148;
    readonly OFF_CND_STYLE: 149;
    readonly OFF_CND_BODY_RATIO: 150;
    readonly OFF_CND_WICK_PX: 151;
    readonly OFF_CND_HOLLOW: 152;
    readonly OFF_CND_SHOW_CAT: 153;
    readonly OFF_CND_HAS_BULL: 154;
    readonly OFF_CND_BULL_COLOR: 155;
    readonly OFF_CND_HAS_BEAR: 156;
    readonly OFF_CND_BEAR_COLOR: 157;
    readonly OFF_PIE_VALUE: 158;
    readonly OFF_PIE_HAS_COLOR: 159;
    readonly OFF_PIE_COLOR: 160;
    readonly OFF_PIE_EXPLODED: 161;
    readonly OFF_PIE_VISIBLE: 162;
    readonly OFF_PIE_INNER_RATIO: 163;
    readonly OFF_PIE_START_DEG: 164;
    readonly OFF_PIE_EXPLODE_PX: 165;
    readonly OFF_PIE_EXTRUDE_PX: 166;
    readonly OFF_PIE_SHOW_LABELS: 167;
    readonly OFF_PIE_SHOW_PCT: 168;
    readonly OFF_HM_PALETTE: 169;
    readonly OFF_HM_HAS_MIN: 170;
    readonly OFF_HM_MIN_VAL: 171;
    readonly OFF_HM_HAS_MAX: 172;
    readonly OFF_HM_MAX_VAL: 173;
    readonly OFF_HM_GAP_PX: 174;
    readonly OFF_HM_SHOW_AXIS: 175;
    readonly OFF_HM_SHOW_CELL: 176;
    readonly OFF_HM_PRECISION: 177;
    readonly OFF_HIST_NAME: 178;
    readonly OFF_HIST_RULE: 179;
    readonly OFF_HIST_NORM: 180;
    readonly OFF_HIST_FIXED_CNT: 181;
    readonly OFF_HIST_MAX_CNT: 182;
    readonly OFF_HIST_GAP_PX: 183;
    readonly OFF_HIST_HAS_COLOR: 184;
    readonly OFF_HIST_COLOR: 185;
    readonly OFF_HIST_SHOW_LABELS: 186;
    readonly OFF_BIN_UPPER: 187;
    readonly OFF_BIN_COUNT: 188;
    readonly OFF_BIN_NORM_VAL: 189;
    readonly OFF_LIVE_PAGE_ADVANCE: 190;
    readonly SIZE_DATA_BOUNDS: 191;
    readonly SIZE_EXPORT_OPTIONS: 192;
    readonly OFF_EXP_SCALE: 193;
    readonly OFF_EXP_DPI: 194;
    readonly OFF_EXP_TRANSPARENT: 195;
    readonly OFF_EXP_DETERMINISTIC: 196;
    readonly OFF_EXP_COMPRESS_PDF: 197;
    readonly OFF_EXP_SVG_RESPONSIVE: 198;
    readonly OFF_EXP_LINEAR_ALPHA: 199;
    readonly OFF_EXP_PRECISION: 200;
    readonly OFF_EXP_COMPRESSION: 201;
    readonly OFF_EXP_SVG_TEXT_MODE: 202;
    readonly OFF_EXP_PDF_PAGE_SIZE: 203;
    readonly OFF_EXP_PDF_ORIENT: 204;
    readonly OFF_EXP_PDF_MARGIN_MM: 205;
    readonly OFF_EXP_PDF_CUSTOM_W: 206;
    readonly OFF_EXP_PDF_CUSTOM_H: 207;
    readonly OFF_EXP_MAX_PIXEL_DIM: 208;
    readonly OFF_EXP_MAX_OUTPUT_BYTES: 209;
    readonly OFF_EXP_FONT: 210;
    readonly OFF_EXP_FONT_FAMILY: 211;
    readonly OFF_EXP_TITLE: 212;
    readonly OFF_EXP_DESCRIPTION: 213;
    readonly OFF_EXP_AUTHOR: 214;
    readonly SIZE_OHLC_VOLUME_SAMPLE: 215;
    readonly SIZE_BUBBLE_POINT: 216;
    readonly SIZE_ERROR_BAR_POINT: 217;
    readonly SIZE_POLAR_POINT: 218;
    readonly SIZE_SMITH_POINT: 219;
};
declare function packRgba(color?: ColorRgba): number;
declare class ChartplusRuntime {
    readonly exports: ChartplusWasmExports;
    readonly layout: Uint32Array;
    private scratchPtr;
    private scratchCap;
    private scratchOffset;
    private readonly retiredScratchPtrs;
    constructor(exports: ChartplusWasmExports);
    private cachedDefaultMargins;
    destroy(): void;
    [Symbol.dispose](): void;
    withScratch<T>(fn: (arena: ScratchArena) => T): T;
    allocScratch(bytes: number, align?: number): number;
    checkStatus(status: number, context?: string): void;
    getAbiVersion(): AbiVersion;
    checkAbiCompatibility(expectedMajor: number, expectedMinor: number, expectedStructAbi?: number): boolean;
    getAbiCapabilities(): AbiCapabilities;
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
    writeExportOptions(arena: ScratchArena, options?: ExportOptions): number;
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
    readonly commandsPtr: number;
    readonly commandCount: number;
    readonly pointArenaPtr: number;
    readonly pointCount: number;
    readonly textArenaPtr: number;
    readonly textByteLength: number;
    readonly frameIndex: number;
}
interface SafeViewport {
    readonly width: number;
    readonly height: number;
    readonly left: number;
    readonly right: number;
    readonly top: number;
    readonly bottom: number;
}
declare function resolveSafeViewport(runtime: ChartplusRuntime, viewport: Viewport): SafeViewport;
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
    [Symbol.dispose](): void;
}

type RenderableCanvas = HTMLCanvasElement | OffscreenCanvas;
type Canvas2DContext = CanvasRenderingContext2D | OffscreenCanvasRenderingContext2D;
declare class Canvas2DRenderer {
    readonly runtime: ChartplusRuntime;
    private readonly textDecoder;
    private readonly colorCache;
    private cachedBuffer;
    private cachedView;
    private readonly offCmdPayload;
    private readonly offLineStroke;
    private readonly offRectFill;
    private readonly offRectStroke;
    private readonly offCircleRadius;
    private readonly offCircleFill;
    private readonly offCircleStroke;
    private readonly offPolyCount;
    private readonly offPolyStroke;
    private readonly offPolygonCount;
    private readonly offPolygonFill;
    private readonly offPolygonStroke;
    private readonly offArcInnerR;
    private readonly offArcOuterR;
    private readonly offArcStartRad;
    private readonly offArcSweepRad;
    private readonly offArcFill;
    private readonly offArcStroke;
    private readonly offTextOffset;
    private readonly offTextLength;
    private readonly offTextFontPt;
    private readonly offTextColor;
    private readonly offTextAlign;
    private readonly offTextBaseline;
    private readonly offTextRotation;
    private readonly offStrokeWidth;
    private readonly offStrokeDash;
    constructor(runtime: ChartplusRuntime);
    syncCanvasSize(canvas: RenderableCanvas, dprOverride?: number): {
        width: number;
        height: number;
    };
    renderFrameList(canvas: RenderableCanvas, frameList: FrameList, cssWidth?: number, cssHeight?: number, dprOverride?: number): void;
    private getDataView;
    private traceVertices;
    private readRgba;
    private mapTextAlign;
    private mapTextBaseline;
}

interface InteractiveCanvasOptions {
    readonly enableHover?: boolean;
    readonly enableLegendToggle?: boolean;
    readonly formatHoverReadout?: (cursor: ScreenPoint) => string | undefined;
    readonly onLegendClick?: (seriesIdx: number, nextVisible: boolean) => void;
    readonly onAfterRender?: () => void;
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
    hasCartesianAxes(): boolean;
    setLegendItemVisible(itemIdx: number, visible: boolean): this;
    setConfig(config: ChartConfig | RadialChartConfig): this;
    setHoverOverlay(overlay: HoverOverlay): this;
    clearHoverOverlay(): this;
    getPrimaryDataBounds(): DataBounds | null;
    clearData(): this;
    protected ensureOwnedFrameList(viewport: Viewport): FrameList;
    protected ensureOwnedRenderer(): Canvas2DRenderer;
    buildFrame(viewport: Viewport, targetFrameList?: FrameList): FrameList;
    exportSvg(viewport: Viewport, options?: ExportOptions): string;
    exportPdf(viewport: Viewport, options?: ExportOptions): Uint8Array;
    exportPng(viewport: Viewport, options?: ExportOptions): Uint8Array;
    computeLegendItems(viewport: Viewport): LegendItemInfo[];
    attachInteractiveCanvas(canvas: HTMLCanvasElement, options?: InteractiveCanvasOptions): InteractiveCanvasHandle;
    destroy(): void;
    [Symbol.dispose](): void;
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
    constructor(runtime: ChartplusRuntime, config?: RadialChartConfig, options?: PieChartOptions);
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
    [Symbol.dispose](): void;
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
    [Symbol.dispose](): void;
}
declare class LiveTelemetryChart extends LineChart {
    private readonly queue;
    private readonly seriesIdx;
    private drainScratch;
    constructor(runtime: ChartplusRuntime, config: ChartConfig, seriesSpec?: LineSeriesSpec, queueCapacity?: number);
    pushSample(x: number, y: number): boolean;
    flushQueue(maxBatch?: number): number;
    destroy(): void;
}

declare function decimateLttb(runtime: ChartplusRuntime, points: Point2DInput, targetCount: number): Float64Array;
declare function decimateMinMax(runtime: ChartplusRuntime, points: Point2DInput, bucketCount: number): Float64Array;
declare function computeSeriesStats(runtime: ChartplusRuntime, points: Point2DInput): SeriesSummaryStats;

declare class FontFace {
    readonly runtime: ChartplusRuntime;
    private handle;
    private constructor();
    static fromBytes(runtime: ChartplusRuntime, ttfBytes: Uint8Array): FontFace;
    get rawHandle(): number;
    destroy(): void;
    [Symbol.dispose](): void;
}
declare function exportFrameToSvg(frame: FrameList, options?: ExportOptions): string;
declare function exportFrameToPdf(frame: FrameList, options?: ExportOptions): Uint8Array;
declare function exportFrameToPng(frame: FrameList, options?: ExportOptions): Uint8Array;
declare class PdfDocument {
    readonly runtime: ChartplusRuntime;
    private handle;
    constructor(runtime: ChartplusRuntime, options?: ExportOptions);
    get rawHandle(): number;
    addFrame(frame: FrameList): this;
    finalize(): Uint8Array;
    destroy(): void;
    [Symbol.dispose](): void;
}

declare function downloadSvg(chart: ChartBase, viewport: Viewport, filename?: string, options?: ExportOptions): void;
declare function downloadPdf(chart: ChartBase, viewport: Viewport, filename?: string, options?: ExportOptions): void;
declare function downloadPng(chart: ChartBase, viewport: Viewport, filename?: string, options?: ExportOptions): void;
/**
 * Copies a rendered chart PNG to the system clipboard using Safari-safe
 * synchronous `ClipboardItem` construction (passing a `Promise<Blob>` inside
 * the user gesture). Falls back to copying SVG markup as text if image
 * clipboard writes are unavailable.
 */
declare function copyChartToClipboard(chart: ChartBase, viewport: Viewport, options?: ExportOptions): Promise<"png" | "svg">;

declare class HeikinAshiChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig);
    setSamples(samples: readonly OhlcSample[]): this;
}
declare class RenkoChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, brickSize?: number);
    setPrices(prices: readonly number[] | Float64Array): this;
}
declare class KagiChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, usePercentage?: boolean, reversalValue?: number);
    setPrices(prices: readonly number[] | Float64Array): this;
}
declare class VolumeProfileChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, rowCount?: number, valueAreaRatio?: number);
    setBars(bars: readonly OhlcVolumeSample[]): this;
}
declare class BoxWhiskerChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, notched?: boolean, showOutliers?: boolean);
    addGroup(label: string, samples: readonly number[] | Float64Array, color?: ColorRgba): this;
}
declare class ViolinChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, showInnerBox?: boolean);
    addGroup(label: string, samples: readonly number[] | Float64Array, color?: ColorRgba): this;
}
declare class BubbleChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, minRadiusPx?: number, maxRadiusPx?: number);
    addSeries(name: string, points: readonly BubblePoint[], color?: ColorRgba): number;
}
declare class ContourChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, levelCount?: number, renderMode?: CpContourRenderMode);
    setUniformGrid(rows: number, cols: number, xMin: number, xMax: number, yMin: number, yMax: number, rowMajorValues: readonly number[] | Float64Array): this;
}
declare class ErrorBarChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig);
    addSeries(name: string, points: readonly ErrorBarPoint[], options?: {
        readonly connectLine?: boolean;
        readonly showConfidenceBand?: boolean;
        readonly color?: ColorRgba;
    }): number;
}
declare class HorizonChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, bandCount?: number, baseline?: number);
    addSeries(name: string, points: Point2DInput): number;
}
declare class RadarChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: RadialChartConfig, circleGrid?: boolean, ringCount?: number);
    setAxes(axes: readonly RadarAxisSpec[]): this;
    addSeries(name: string, values: readonly number[] | Float64Array, options?: {
        readonly fillArea?: boolean;
        readonly color?: ColorRgba;
    }): number;
    setSeriesVisible(seriesIdx: number, visible: boolean): this;
}
declare class GanttChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, showProgressFill?: boolean);
    addTask(task: GanttTaskSpec): number;
}
declare class WaterfallChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig, showConnectors?: boolean);
    addStep(step: WaterfallStepSpec): this;
}
declare class PolarChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: RadialChartConfig, useRadians?: boolean, clockwise?: boolean);
    addSeries(name: string, points: readonly PolarPoint[], options?: {
        readonly closeLoop?: boolean;
        readonly fillArea?: boolean;
        readonly color?: ColorRgba;
    }): number;
    setSeriesVisible(seriesIdx: number, visible: boolean): this;
}
declare class SmithChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: RadialChartConfig);
    addTrace(name: string, points: readonly SmithPoint[], options?: {
        readonly inputMode?: CpSmithInputMode;
        readonly showMarkers?: boolean;
        readonly color?: ColorRgba;
    }): number;
    setTraceVisible(traceIdx: number, visible: boolean): this;
}
declare class FunnelChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: RadialChartConfig, stepped?: boolean);
    addStage(stage: FunnelStageSpec): this;
    setStageVisible(stageIdx: number, visible: boolean): this;
}
declare class CompositeChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: ChartConfig);
    addLayer(layerChart: ChartBase, yAxis?: CpCompositeYAxis): number;
    setLayerVisible(layerIdx: number, visible: boolean): this;
    clearLayers(): this;
}
declare class WindRoseChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: RadialChartConfig, sectorCount?: number, calmRadiusRatio?: number);
    addBand(name: string, sectorValues: readonly number[] | Float64Array, color?: ColorRgba): number;
    setBandVisible(bandIdx: number, visible: boolean): this;
}
declare class SunburstChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: RadialChartConfig, innerRadiusRatio?: number, showLabels?: boolean);
    addNode(node: SunburstNodeSpec): number;
    setNodeVisible(nodeIdx: number, visible: boolean): this;
    setBranchVisible(branchIdx: number, visible: boolean): this;
}
declare class SankeyChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: RadialChartConfig, options?: SankeyOptions);
    addNode(node: SankeyNodeSpec): number;
    addLink(link: SankeyLinkSpec): number;
    setGraph(nodes: readonly SankeyNodeSpec[], links: readonly SankeyLinkSpec[]): this;
    setNodeVisible(nodeIdx: number, visible: boolean): this;
}
declare class TreemapChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: RadialChartConfig, options?: TreemapOptions);
    addNode(node: TreemapNodeSpec): number;
    setNodes(nodes: readonly TreemapNodeSpec[]): this;
    setNodeVisible(nodeIdx: number, visible: boolean): this;
    setBranchVisible(branchIdx: number, visible: boolean): this;
}
declare class CalendarHeatmapChart extends ChartBase {
    constructor(runtime: ChartplusRuntime, config?: RadialChartConfig, options?: CalendarHeatmapOptions);
    addSample(sample: CalendarDaySample): this;
    setSamples(samples: readonly CalendarDaySample[]): this;
}

export { type AbiCapabilities, type AbiVersion, type AxisScaleConfig, BarChart, type BarColumnOptions, BoxWhiskerChart, BubbleChart, type BubblePoint, type CalendarDaySample, CalendarHeatmapChart, type CalendarHeatmapOptions, CandlestickChart, type CandlestickOptions, type Canvas2DContext, Canvas2DRenderer, type CategoricalSeriesSpec, ChartBase, type ChartConfig, ChartplusError, ChartplusRuntime, type ChartplusWasmExports, type ColorRgba, ColumnChart, ComboChart, type ComboLineSeriesSpec, CompositeChart, ContourChart, CpAbiFeatureFlag, CpCalendarColorRamp, CpCandleStyle, CpCategoricalStackMode, CpChartScaleMode, CpChartType, CpCompositeYAxis, CpContourRenderMode, CpDecimationAlgorithm, CpDeflateLevel, CpDrawCommandType, CpExportFormat, CpFillMode, CpHeatmapPalette, CpHistogramBinRule, CpHistogramNormalization, CpLineDashStyle, CpLineSeriesMode, CpLiveWindowMode, CpOverflowPolicy, CpPdfOrientation, CpPdfPageSize, CpRenderDimension, CpSankeyLinkColorMode, CpScaleType, CpSmithInputMode, CpStatus, CpSvgTextMode, CpTextAlign, CpTextBaseline, CpThemePreset, CpWaterfallStepKind, type DataBounds, type DataPoint2D, ErrorBarChart, type ErrorBarPoint, type ExportOptions, type Extrusion3DConfig, FontFace, type FrameBufferView, FrameList, FunnelChart, type FunnelStageSpec, GanttChart, type GanttTaskSpec, HeatmapChart, type HeatmapOptions, HeikinAshiChart, type HistogramBin, HistogramChart, type HistogramOptions, HorizonChart, type HoverOverlay, type InteractiveCanvasHandle, type InteractiveCanvasOptions, KagiChart, LayoutIdx, type LegendItemInfo, LineChart, type LineHitResult, type LineSeriesSpec, type LiveStreamConfig, LiveTelemetryChart, type Margins, type OhlcSample, type OhlcVolumeSample, PdfDocument, PieChart, type PieChartOptions, type PieSliceSpec, type Point2DInput, PolarChart, type PolarPoint, type RadarAxisSpec, RadarChart, type RadialChartConfig, type RectBounds, type RenderableCanvas, RenkoChart, RingBuffer, type SafeViewport, SankeyChart, type SankeyLinkSpec, type SankeyNodeSpec, type SankeyOptions, ScatterChart, type ScatterSeriesSpec, ScratchArena, type ScreenPoint, type SeriesSummaryStats, SmithChart, type SmithPoint, SpscTelemetryQueue, SunburstChart, type SunburstNodeSpec, RingBuffer as TelemetryRingBuffer, TreemapChart, type TreemapNodeSpec, type TreemapOptions, type Viewport, ViolinChart, VolumeProfileChart, type WasmModuleFactory, WaterfallChart, type WaterfallStepSpec, WindRoseChart, computeSeriesStats, copyChartToClipboard, decimateLttb, decimateMinMax, downloadPdf, downloadPng, downloadSvg, exportFrameToPdf, exportFrameToPng, exportFrameToSvg, hexToRgba, initChartplus, packRgba, resolveSafeViewport, rgba };
