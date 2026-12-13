// bindings/js/src/enums.ts
// SPDX-License-Identifier: Apache-2.0

export enum CpStatus {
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
    INTERNAL_ERROR = 13,
}

export enum CpOverflowPolicy {
    OVERWRITE_OLDEST = 0,
    REJECT_NEW = 1,
}

export enum CpLineDashStyle {
    SOLID = 0,
    DASHED = 1,
    DOTTED = 2,
}

export enum CpFillMode {
    NONE = 0,
    SOLID = 1,
}

export enum CpTextAlign {
    LEFT = 0,
    CENTER = 1,
    RIGHT = 2,
}

export enum CpTextBaseline {
    TOP = 0,
    MIDDLE = 1,
    BOTTOM = 2,
}

export enum CpDrawCommandType {
    CLEAR = 0,
    SET_CLIP = 1,
    RESET_CLIP = 2,
    DRAW_LINE = 3,
    DRAW_RECT = 4,
    DRAW_CIRCLE = 5,
    DRAW_POLYLINE = 6,
    DRAW_POLYGON = 7,
    DRAW_ARC_SECTOR = 8,
    DRAW_TEXT = 9,
}

export enum CpThemePreset {
    MIDNIGHT_PRO = 0,
    CLINICAL_LIGHT = 1,
    NORDIC_SLATE = 2,
    TERMINAL_AMBER = 3,
}

export enum CpRenderDimension {
    DIM_2D = 0,
    DIM_3D = 1,
}

export enum CpScaleType {
    LINEAR = 0,
    LOGARITHMIC = 1,
}

export enum CpChartScaleMode {
    STATIC_FIT = 0,
    LIVE_SLIDING = 1,
}

export enum CpLiveWindowMode {
    SLIDING_DURATION = 0,
    SLIDING_SAMPLE_COUNT = 1,
    PAGED_SWEEP = 2,
}

export enum CpChartType {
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
    CALENDAR_HEATMAP = 30,
}

export enum CpDecimationAlgorithm {
    NONE = 0,
    LTTB = 1,
    MIN_MAX = 2,
}

export enum CpLineSeriesMode {
    LINE_ONLY = 0,
    AREA_FILLED = 1,
}

export enum CpCategoricalStackMode {
    GROUPED = 0,
    STACKED = 1,
}

export enum CpCandleStyle {
    CANDLESTICK = 0,
    OHLC_BAR = 1,
}

export enum CpHeatmapPalette {
    VIRIDIS = 0,
    PLASMA = 1,
    THERMAL = 2,
    DIVERGING_COOL_WARM = 3,
}

export enum CpHistogramBinRule {
    STURGES = 0,
    SCOTT = 1,
    FREEDMAN_DIACONIS = 2,
    FIXED_COUNT = 3,
}

export enum CpHistogramNormalization {
    COUNT = 0,
    PROBABILITY = 1,
    DENSITY = 2,
}

export enum CpExportFormat {
    SVG = 0,
    PDF = 1,
    PNG = 2,
}

export enum CpSvgTextMode {
    NATIVE = 0,
    EMBED_FONT = 1,
    OUTLINE_PATHS = 2,
}

export enum CpPdfPageSize {
    VIEWPORT = 0,
    A4 = 1,
    LETTER = 2,
    CUSTOM_MM = 3,
}

export enum CpPdfOrientation {
    AUTO = 0,
    PORTRAIT = 1,
    LANDSCAPE = 2,
}

export enum CpDeflateLevel {
    STORE_ONLY = 0,
    FAST = 1,
    BALANCED = 2,
}

export enum CpContourRenderMode {
    FILLED_AND_LINES = 0,
    FILLED_ONLY = 1,
    LINES_ONLY = 2,
}

export enum CpWaterfallStepKind {
    DELTA = 0,
    SUBTOTAL = 1,
    TOTAL = 2,
}

export enum CpSmithInputMode {
    NORMALIZED_IMPEDANCE = 0,
    NORMALIZED_ADMITTANCE = 1,
    REFLECTION_GAMMA = 2,
}

export enum CpCompositeYAxis {
    PRIMARY = 0,
    SECONDARY = 1,
}

export enum CpSankeyLinkColorMode {
    SOURCE = 0,
    TARGET = 1,
    GRADIENT_MIDPOINT = 2,
}

export enum CpCalendarColorRamp {
    GITHUB_GREEN = 0,
    VIRIDIS = 1,
    PLASMA = 2,
    THERMAL = 3,
    OCEAN_TEAL = 4,
}

export enum CpAbiFeatureFlag {
    SVG_EXPORT = 1 << 0,
    PDF_EXPORT = 1 << 1,
    PNG_EXPORT = 1 << 2,
    TELEMETRY_SPSC = 1 << 3,
    LEGEND_TOGGLE = 1 << 4,
}
