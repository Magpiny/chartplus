// SPDX-License-Identifier: Apache-2.0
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
    CpLiveWindowMode,
    CpRenderDimension,
    CpScaleType,
    CpThemePreset,
} from "./enums.js";

export interface AbiVersion {
    major: number;
    minor: number;
    patch: number;
    structAbi: number;
}

export interface ColorRgba {
    r: number;
    g: number;
    b: number;
    a?: number;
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
                .map((c) => c + c)
                .join("")
            : clean;
    const num = Number.parseInt(full.slice(0, 6), 16);
    const a = full.length >= 8 ? Number.parseInt(full.slice(6, 8), 16) : alpha;
    return rgba((num >> 16) & 0xff, (num >> 8) & 0xff, num & 0xff, a);
}

export interface ScreenPoint {
    x: number;
    y: number;
}

export interface RectBounds {
    left: number;
    top: number;
    width: number;
    height: number;
}

export interface Margins {
    left: number;
    right: number;
    top: number;
    bottom: number;
}

export interface Viewport {
    width: number;
    height: number;
    margins?: Partial<Margins>;
}

export interface DataPoint2D {
    x: number;
    y: number;
}

/**
 * Accepts either an array of `{ x, y }` objects or a contiguous interleaved
 * `Float64Array` `[x0, y0, x1, y1, ...]` for zero-marshal bulk transfer.
 */
export type Point2DInput = readonly DataPoint2D[] | Float64Array;

export interface OhlcSample {
    open: number;
    high: number;
    low: number;
    close: number;
    label?: string;
}

export interface Extrusion3DConfig {
    dimension?: CpRenderDimension;
    depthPixels?: number;
    angleDeg?: number;
    topLightFactor?: number;
    sideShadeFactor?: number;
}

export interface AxisScaleConfig {
    scaleType?: CpScaleType;
    targetTickCount?: number;
    snapBoundsToTicks?: boolean;
    anchorZero?: boolean;
}

export interface LiveStreamConfig {
    windowMode?: CpLiveWindowMode;
    windowDuration?: number;
    windowSampleCount?: number;
    yHeadroomRatio?: number;
    includeZeroOrigin?: boolean;
    adaptiveGridDensity?: boolean;
    minLabelFontPt?: number;
}

export interface ChartConfig {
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

export interface HoverOverlay {
    active: boolean;
    cursorPos: ScreenPoint;
    readoutText?: string;
}

export interface LegendItemInfo {
    seriesIdx: number;
    swatchRect: RectBounds;
    hitRect: RectBounds;
    color: Required<ColorRgba>;
    visible: boolean;
}

export interface SeriesSummaryStats {
    count: number;
    minY: number;
    maxY: number;
    meanY: number;
    varianceY: number;
    stdDevY: number;
}

export interface LineSeriesSpec {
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

export interface LineHitResult {
    seriesIdx: number;
    sampleIdx: number;
    dataPoint: DataPoint2D;
    screenPoint: ScreenPoint;
    distanceSq: number;
}

// new sth
export interface ResolvedViewport {
    width: number;
    height: number;
    left: number;
    right: number;
    top: number;
    bottom: number;
}

export interface ScatterSeriesSpec {
    name?: string;
    color?: ColorRgba;
    pointRadius?: number;
    fillAlpha?: number;
    showDropStemsIn3d?: boolean;
    visible?: boolean;
    decimation?: CpDecimationAlgorithm;
    maxRenderPoints?: number;
}

export interface CategoricalSeriesSpec {
    name?: string;
    color?: ColorRgba;
    visible?: boolean;
    values: readonly number[] | Float64Array;
}

export interface BarColumnOptions {
    stackMode?: CpCategoricalStackMode;
    categoryFillRatio?: number;
    groupGapRatio?: number;
    showCategoryLabels?: boolean;
    showValueLabels?: boolean;
}

export interface ComboLineSeriesSpec {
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

export interface CandlestickOptions {
    style?: CpCandleStyle;
    bodyWidthRatio?: number;
    wickWidthPx?: number;
    hollowBullish?: boolean;
    showCategoryLabels?: boolean;
    bullishColor?: ColorRgba;
    bearishColor?: ColorRgba;
}

export interface PieSliceSpec {
    label?: string;
    value: number;
    color?: ColorRgba;
    exploded?: boolean;
    visible?: boolean;
}

export interface PieChartOptions {
    innerRadiusRatio?: number;
    startAngleDeg?: number;
    explodeOffsetPx?: number;
    extrudeDepthPx?: number;
    showSliceLabels?: boolean;
    showPercentages?: boolean;
}

export interface HeatmapOptions {
    palette?: CpHeatmapPalette;
    minValue?: number;
    maxValue?: number;
    cellGapPx?: number;
    showAxisLabels?: boolean;
    showCellValues?: boolean;
    valuePrecision?: number;
}

export interface HistogramBin {
    lower: number;
    upper: number;
    count: number;
    normalizedValue: number;
}

export interface HistogramOptions {
    seriesName?: string;
    binRule?: CpHistogramBinRule;
    normalization?: CpHistogramNormalization;
    fixedBinCount?: number;
    maxBinCount?: number;
    binGapPx?: number;
    color?: ColorRgba;
    showBinLabels?: boolean;
}
