// bindings/js/src/types.ts
// SPDX-License-Identifier: Apache-2.0
import type {
    CpCandleStyle,
    CpCategoricalStackMode,
    CpChartScaleMode,
    CpDecimationAlgorithm,
    CpDeflateLevel,
    CpHeatmapPalette,
    CpHistogramBinRule,
    CpHistogramNormalization,
    CpLineDashStyle,
    CpLineSeriesMode,
    CpLiveWindowMode,
    CpPdfOrientation,
    CpPdfPageSize,
    CpRenderDimension,
    CpScaleType,
    CpSankeyLinkColorMode,
    CpCalendarColorRamp,
    CpSvgTextMode,
    CpThemePreset,
    CpWaterfallStepKind,
} from "./enums.js";

export interface AbiVersion {
    readonly major: number;
    readonly minor: number;
    readonly patch: number;
    readonly structAbi: number;
}

export interface ColorRgba {
    readonly r: number;
    readonly g: number;
    readonly b: number;
    readonly a?: number;
}

export function rgba(r: number, g: number, b: number, a = 255): Required<ColorRgba> {
    return { r: r & 0xff, g: g & 0xff, b: b & 0xff, a: a & 0xff };
}

export function hexToRgba(hex: string, alpha = 255): Required<ColorRgba> {
    const clean = hex.replace(/^#/, "");
    const full =
        clean.length === 3
            ? clean
                  .split("")
                  .map((ch) => ch + ch)
                  .join("")
            : clean;
    const num = Number.parseInt(full.slice(0, 6), 16);
    const resolvedAlpha = full.length >= 8 ? Number.parseInt(full.slice(6, 8), 16) : alpha;
    return rgba((num >> 16) & 0xff, (num >> 8) & 0xff, num & 0xff, resolvedAlpha);
}

export interface ScreenPoint {
    readonly x: number;
    readonly y: number;
}

export interface RectBounds {
    readonly left: number;
    readonly top: number;
    readonly width: number;
    readonly height: number;
}

export interface DataBounds {
    readonly minX: number;
    readonly maxX: number;
    readonly minY: number;
    readonly maxY: number;
}

export interface Margins {
    readonly left: number;
    readonly right: number;
    readonly top: number;
    readonly bottom: number;
}

export interface Viewport {
    readonly width: number;
    readonly height: number;
    readonly margins?: Partial<Margins>;
}

export interface DataPoint2D {
    readonly x: number;
    readonly y: number;
}

/**
 * Accepts either an array of `{ x, y }` objects or a contiguous interleaved
 * `Float64Array` `[x0, y0, x1, y1, ...]` for zero-marshal bulk transfer.
 */
export type Point2DInput = readonly DataPoint2D[] | Float64Array;

export interface OhlcSample {
    readonly open: number;
    readonly high: number;
    readonly low: number;
    readonly close: number;
    readonly label?: string;
}

export interface OhlcVolumeSample {
    readonly open: number;
    readonly high: number;
    readonly low: number;
    readonly close: number;
    readonly volume: number;
}

export interface BubblePoint {
    readonly x: number;
    readonly y: number;
    readonly size: number;
}

export interface ErrorBarPoint {
    readonly x: number;
    readonly y: number;
    readonly yErrLow: number;
    readonly yErrHigh: number;
    readonly xErrLow?: number;
    readonly xErrHigh?: number;
}

export interface PolarPoint {
    readonly angle: number;
    readonly radius: number;
}

export interface SmithPoint {
    readonly realPart: number;
    readonly imagPart: number;
}

export interface RadarAxisSpec {
    readonly label: string;
    readonly minValue?: number;
    readonly maxValue?: number;
}

export interface GanttTaskSpec {
    readonly label: string;
    readonly group?: string;
    readonly start: number;
    readonly end: number;
    readonly progress?: number;
    readonly isMilestone?: boolean;
    readonly color?: ColorRgba;
}

export interface WaterfallStepSpec {
    readonly label: string;
    readonly value: number;
    readonly kind?: CpWaterfallStepKind;
    readonly color?: ColorRgba;
}

export interface FunnelStageSpec {
    readonly label: string;
    readonly value: number;
    readonly color?: ColorRgba;
}

export interface SunburstNodeSpec {
    readonly id: string;
    readonly parentId?: string;
    readonly label?: string;
    readonly value?: number;
    readonly color?: ColorRgba;
}

export interface Extrusion3DConfig {
    readonly dimension?: CpRenderDimension;
    readonly depthPixels?: number;
    readonly angleDeg?: number;
    readonly topLightFactor?: number;
    readonly sideShadeFactor?: number;
}

export interface AxisScaleConfig {
    readonly scaleType?: CpScaleType;
    readonly targetTickCount?: number;
    readonly snapBoundsToTicks?: boolean;
    readonly anchorZero?: boolean;
}

export interface LiveStreamConfig {
    readonly windowMode?: CpLiveWindowMode;
    readonly windowDuration?: number;
    readonly windowSampleCount?: number;
    readonly yHeadroomRatio?: number;
    readonly includeZeroOrigin?: boolean;
    readonly adaptiveGridDensity?: boolean;
    readonly minLabelFontPt?: number;
    readonly pageAdvanceRatio?: number;
}

export interface RadialChartConfig {
    readonly title?: string;
    readonly subtitle?: string;
    readonly showGrid?: boolean;
    readonly showLegend?: boolean;
    readonly themePreset?: CpThemePreset;
    readonly projection3d?: Extrusion3DConfig;
}

export interface ChartConfig extends RadialChartConfig {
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

export interface ExportOptions {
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

export interface HoverOverlay {
    readonly active: boolean;
    readonly cursorPos: ScreenPoint;
    readonly readoutText?: string;
}

export interface LegendItemInfo {
    readonly seriesIdx: number;
    readonly swatchRect: RectBounds;
    readonly hitRect: RectBounds;
    readonly color: Required<ColorRgba>;
    readonly visible: boolean;
}

export interface SeriesSummaryStats {
    readonly count: number;
    readonly minY: number;
    readonly maxY: number;
    readonly meanY: number;
    readonly varianceY: number;
    readonly stdDevY: number;
}

export interface LineSeriesSpec {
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

export interface LineHitResult {
    readonly seriesIdx: number;
    readonly sampleIdx: number;
    readonly dataPoint: DataPoint2D;
    readonly screenPoint: ScreenPoint;
    readonly distanceSq: number;
}

export interface ScatterSeriesSpec {
    readonly name?: string;
    readonly color?: ColorRgba;
    readonly pointRadius?: number;
    readonly fillAlpha?: number;
    readonly showDropStemsIn3d?: boolean;
    readonly visible?: boolean;
    readonly decimation?: CpDecimationAlgorithm;
    readonly maxRenderPoints?: number;
}

export interface CategoricalSeriesSpec {
    readonly name?: string;
    readonly color?: ColorRgba;
    readonly visible?: boolean;
    readonly values: readonly number[] | Float64Array;
}

export interface BarColumnOptions {
    readonly stackMode?: CpCategoricalStackMode;
    readonly categoryFillRatio?: number;
    readonly groupGapRatio?: number;
    readonly showCategoryLabels?: boolean;
    readonly showValueLabels?: boolean;
}

export interface ComboLineSeriesSpec {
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

export interface CandlestickOptions {
    readonly style?: CpCandleStyle;
    readonly bodyWidthRatio?: number;
    readonly wickWidthPx?: number;
    readonly hollowBullish?: boolean;
    readonly showCategoryLabels?: boolean;
    readonly bullishColor?: ColorRgba;
    readonly bearishColor?: ColorRgba;
}

export interface PieSliceSpec {
    readonly label?: string;
    readonly value: number;
    readonly color?: ColorRgba;
    readonly exploded?: boolean;
    readonly visible?: boolean;
}

export interface PieChartOptions {
    readonly innerRadiusRatio?: number;
    readonly startAngleDeg?: number;
    readonly explodeOffsetPx?: number;
    readonly extrudeDepthPx?: number;
    readonly showSliceLabels?: boolean;
    readonly showPercentages?: boolean;
}

export interface HeatmapOptions {
    readonly palette?: CpHeatmapPalette;
    readonly minValue?: number;
    readonly maxValue?: number;
    readonly cellGapPx?: number;
    readonly showAxisLabels?: boolean;
    readonly showCellValues?: boolean;
    readonly valuePrecision?: number;
}

export interface HistogramBin {
    readonly lower: number;
    readonly upper: number;
    readonly count: number;
    readonly normalizedValue: number;
}

export interface HistogramOptions {
    readonly seriesName?: string;
    readonly binRule?: CpHistogramBinRule;
    readonly normalization?: CpHistogramNormalization;
    readonly fixedBinCount?: number;
    readonly maxBinCount?: number;
    readonly binGapPx?: number;
    readonly color?: ColorRgba;
    readonly showBinLabels?: boolean;
}

export interface AbiCapabilities {
    readonly structSize: number;
    readonly chartTypeCount: number;
    readonly pointerWidthBytes: number;
    readonly featureFlags: number;
    readonly maxStringBytes: number;
    readonly maxElementCount: number;
}

export interface SankeyOptions {
    readonly nodeWidthPx?: number;
    readonly nodePaddingPx?: number;
    readonly linkOpacity?: number;
    readonly curvature?: number;
    readonly layoutIterations?: number;
    readonly colorMode?: CpSankeyLinkColorMode;
    readonly showLabels?: boolean;
    readonly showValues?: boolean;
}

export interface SankeyNodeSpec {
    readonly id: string;
    readonly label?: string;
    readonly layer?: number;
    readonly color?: ColorRgba;
    readonly visible?: boolean;
}

export interface SankeyLinkSpec {
    readonly sourceId: string;
    readonly targetId: string;
    readonly value: number;
    readonly label?: string;
    readonly color?: ColorRgba;
    readonly visible?: boolean;
}

export interface TreemapOptions {
    readonly outerPaddingPx?: number;
    readonly innerPaddingPx?: number;
    readonly headerHeightPx?: number;
    readonly borderWidthPx?: number;
    readonly showGroupHeaders?: boolean;
    readonly showLabels?: boolean;
    readonly showValues?: boolean;
}

export interface TreemapNodeSpec {
    readonly id: string;
    readonly parentId?: string;
    readonly label?: string;
    readonly value?: number;
    readonly color?: ColorRgba;
    readonly visible?: boolean;
}

export interface CalendarHeatmapOptions {
    readonly colorRamp?: CpCalendarColorRamp;
    readonly cellGapPx?: number;
    readonly weekStartsMonday?: boolean;
    readonly showMonthLabels?: boolean;
    readonly showWeekdayLabels?: boolean;
    readonly showEmptyDays?: boolean;
    readonly minValueOverride?: number;
    readonly maxValueOverride?: number;
}

export interface CalendarDaySample {
    readonly year: number;
    readonly month: number;
    readonly day: number;
    readonly value: number;
}
