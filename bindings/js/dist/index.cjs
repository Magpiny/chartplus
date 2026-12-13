"use strict";
var __create = Object.create;
var __defProp = Object.defineProperty;
var __getOwnPropDesc = Object.getOwnPropertyDescriptor;
var __getOwnPropNames = Object.getOwnPropertyNames;
var __getProtoOf = Object.getPrototypeOf;
var __hasOwnProp = Object.prototype.hasOwnProperty;
var __export = (target, all) => {
  for (var name in all)
    __defProp(target, name, { get: all[name], enumerable: true });
};
var __copyProps = (to, from, except, desc) => {
  if (from && typeof from === "object" || typeof from === "function") {
    for (let key of __getOwnPropNames(from))
      if (!__hasOwnProp.call(to, key) && key !== except)
        __defProp(to, key, { get: () => from[key], enumerable: !(desc = __getOwnPropDesc(from, key)) || desc.enumerable });
  }
  return to;
};
var __toESM = (mod, isNodeMode, target) => (target = mod != null ? __create(__getProtoOf(mod)) : {}, __copyProps(
  // If the importer is in node compatibility mode or this is not an ESM
  // file that has been converted to a CommonJS file using a Babel-
  // compatible transform (i.e. "__esModule" has not been set), then set
  // "default" to the CommonJS "module.exports" for node compatibility.
  isNodeMode || !mod || !mod.__esModule ? __defProp(target, "default", { value: mod, enumerable: true }) : target,
  mod
));
var __toCommonJS = (mod) => __copyProps(__defProp({}, "__esModule", { value: true }), mod);

// src/index.ts
var index_exports = {};
__export(index_exports, {
  BarChart: () => BarChart,
  BoxWhiskerChart: () => BoxWhiskerChart,
  BubbleChart: () => BubbleChart,
  CandlestickChart: () => CandlestickChart,
  Canvas2DRenderer: () => Canvas2DRenderer,
  ChartBase: () => ChartBase,
  ChartplusError: () => ChartplusError,
  ChartplusRuntime: () => ChartplusRuntime,
  ColumnChart: () => ColumnChart,
  ComboChart: () => ComboChart,
  CompositeChart: () => CompositeChart,
  ContourChart: () => ContourChart,
  CpCandleStyle: () => CpCandleStyle,
  CpCategoricalStackMode: () => CpCategoricalStackMode,
  CpChartScaleMode: () => CpChartScaleMode,
  CpChartType: () => CpChartType,
  CpCompositeYAxis: () => CpCompositeYAxis,
  CpContourRenderMode: () => CpContourRenderMode,
  CpDecimationAlgorithm: () => CpDecimationAlgorithm,
  CpDeflateLevel: () => CpDeflateLevel,
  CpDrawCommandType: () => CpDrawCommandType,
  CpExportFormat: () => CpExportFormat,
  CpFillMode: () => CpFillMode,
  CpHeatmapPalette: () => CpHeatmapPalette,
  CpHistogramBinRule: () => CpHistogramBinRule,
  CpHistogramNormalization: () => CpHistogramNormalization,
  CpLineDashStyle: () => CpLineDashStyle,
  CpLineSeriesMode: () => CpLineSeriesMode,
  CpLiveWindowMode: () => CpLiveWindowMode,
  CpOverflowPolicy: () => CpOverflowPolicy,
  CpPdfOrientation: () => CpPdfOrientation,
  CpPdfPageSize: () => CpPdfPageSize,
  CpRenderDimension: () => CpRenderDimension,
  CpScaleType: () => CpScaleType,
  CpSmithInputMode: () => CpSmithInputMode,
  CpStatus: () => CpStatus,
  CpSvgTextMode: () => CpSvgTextMode,
  CpTextAlign: () => CpTextAlign,
  CpTextBaseline: () => CpTextBaseline,
  CpThemePreset: () => CpThemePreset,
  CpWaterfallStepKind: () => CpWaterfallStepKind,
  ErrorBarChart: () => ErrorBarChart,
  FontFace: () => FontFace,
  FrameList: () => FrameList,
  FunnelChart: () => FunnelChart,
  GanttChart: () => GanttChart,
  HeatmapChart: () => HeatmapChart,
  HeikinAshiChart: () => HeikinAshiChart,
  HistogramChart: () => HistogramChart,
  HorizonChart: () => HorizonChart,
  KagiChart: () => KagiChart,
  LayoutIdx: () => LayoutIdx,
  LineChart: () => LineChart,
  LiveTelemetryChart: () => LiveTelemetryChart,
  PdfDocument: () => PdfDocument,
  PieChart: () => PieChart,
  PolarChart: () => PolarChart,
  RadarChart: () => RadarChart,
  RenkoChart: () => RenkoChart,
  RingBuffer: () => RingBuffer,
  ScatterChart: () => ScatterChart,
  ScratchArena: () => ScratchArena,
  SmithChart: () => SmithChart,
  SpscTelemetryQueue: () => SpscTelemetryQueue,
  SunburstChart: () => SunburstChart,
  TelemetryRingBuffer: () => RingBuffer,
  ViolinChart: () => ViolinChart,
  VolumeProfileChart: () => VolumeProfileChart,
  WaterfallChart: () => WaterfallChart,
  WindRoseChart: () => WindRoseChart,
  computeSeriesStats: () => computeSeriesStats,
  copyChartToClipboard: () => copyChartToClipboard,
  decimateLttb: () => decimateLttb,
  decimateMinMax: () => decimateMinMax,
  downloadPdf: () => downloadPdf,
  downloadPng: () => downloadPng,
  downloadSvg: () => downloadSvg,
  exportFrameToPdf: () => exportFrameToPdf,
  exportFrameToPng: () => exportFrameToPng,
  exportFrameToSvg: () => exportFrameToSvg,
  hexToRgba: () => hexToRgba,
  initChartplus: () => initChartplus,
  packRgba: () => packRgba,
  resolveSafeViewport: () => resolveSafeViewport,
  rgba: () => rgba
});
module.exports = __toCommonJS(index_exports);

// src/enums.ts
var CpStatus = /* @__PURE__ */ ((CpStatus2) => {
  CpStatus2[CpStatus2["OK"] = 0] = "OK";
  CpStatus2[CpStatus2["NULL_POINTER"] = 1] = "NULL_POINTER";
  CpStatus2[CpStatus2["INVALID_ARGUMENT"] = 2] = "INVALID_ARGUMENT";
  CpStatus2[CpStatus2["OUT_OF_RANGE"] = 3] = "OUT_OF_RANGE";
  CpStatus2[CpStatus2["NON_FINITE_DATA"] = 4] = "NON_FINITE_DATA";
  CpStatus2[CpStatus2["EMPTY_DATA"] = 5] = "EMPTY_DATA";
  CpStatus2[CpStatus2["GEOMETRY_ERROR"] = 6] = "GEOMETRY_ERROR";
  CpStatus2[CpStatus2["RENDER_ERROR"] = 7] = "RENDER_ERROR";
  CpStatus2[CpStatus2["BUFFER_FULL"] = 8] = "BUFFER_FULL";
  CpStatus2[CpStatus2["BUFFER_EMPTY"] = 9] = "BUFFER_EMPTY";
  CpStatus2[CpStatus2["BUFFER_TOO_SMALL"] = 10] = "BUFFER_TOO_SMALL";
  CpStatus2[CpStatus2["UNSUPPORTED_OPERATION"] = 11] = "UNSUPPORTED_OPERATION";
  CpStatus2[CpStatus2["OUT_OF_MEMORY"] = 12] = "OUT_OF_MEMORY";
  CpStatus2[CpStatus2["INTERNAL_ERROR"] = 13] = "INTERNAL_ERROR";
  return CpStatus2;
})(CpStatus || {});
var CpOverflowPolicy = /* @__PURE__ */ ((CpOverflowPolicy2) => {
  CpOverflowPolicy2[CpOverflowPolicy2["OVERWRITE_OLDEST"] = 0] = "OVERWRITE_OLDEST";
  CpOverflowPolicy2[CpOverflowPolicy2["REJECT_NEW"] = 1] = "REJECT_NEW";
  return CpOverflowPolicy2;
})(CpOverflowPolicy || {});
var CpLineDashStyle = /* @__PURE__ */ ((CpLineDashStyle2) => {
  CpLineDashStyle2[CpLineDashStyle2["SOLID"] = 0] = "SOLID";
  CpLineDashStyle2[CpLineDashStyle2["DASHED"] = 1] = "DASHED";
  CpLineDashStyle2[CpLineDashStyle2["DOTTED"] = 2] = "DOTTED";
  return CpLineDashStyle2;
})(CpLineDashStyle || {});
var CpFillMode = /* @__PURE__ */ ((CpFillMode2) => {
  CpFillMode2[CpFillMode2["NONE"] = 0] = "NONE";
  CpFillMode2[CpFillMode2["SOLID"] = 1] = "SOLID";
  return CpFillMode2;
})(CpFillMode || {});
var CpTextAlign = /* @__PURE__ */ ((CpTextAlign2) => {
  CpTextAlign2[CpTextAlign2["LEFT"] = 0] = "LEFT";
  CpTextAlign2[CpTextAlign2["CENTER"] = 1] = "CENTER";
  CpTextAlign2[CpTextAlign2["RIGHT"] = 2] = "RIGHT";
  return CpTextAlign2;
})(CpTextAlign || {});
var CpTextBaseline = /* @__PURE__ */ ((CpTextBaseline2) => {
  CpTextBaseline2[CpTextBaseline2["TOP"] = 0] = "TOP";
  CpTextBaseline2[CpTextBaseline2["MIDDLE"] = 1] = "MIDDLE";
  CpTextBaseline2[CpTextBaseline2["BOTTOM"] = 2] = "BOTTOM";
  return CpTextBaseline2;
})(CpTextBaseline || {});
var CpDrawCommandType = /* @__PURE__ */ ((CpDrawCommandType2) => {
  CpDrawCommandType2[CpDrawCommandType2["CLEAR"] = 0] = "CLEAR";
  CpDrawCommandType2[CpDrawCommandType2["SET_CLIP"] = 1] = "SET_CLIP";
  CpDrawCommandType2[CpDrawCommandType2["RESET_CLIP"] = 2] = "RESET_CLIP";
  CpDrawCommandType2[CpDrawCommandType2["DRAW_LINE"] = 3] = "DRAW_LINE";
  CpDrawCommandType2[CpDrawCommandType2["DRAW_RECT"] = 4] = "DRAW_RECT";
  CpDrawCommandType2[CpDrawCommandType2["DRAW_CIRCLE"] = 5] = "DRAW_CIRCLE";
  CpDrawCommandType2[CpDrawCommandType2["DRAW_POLYLINE"] = 6] = "DRAW_POLYLINE";
  CpDrawCommandType2[CpDrawCommandType2["DRAW_POLYGON"] = 7] = "DRAW_POLYGON";
  CpDrawCommandType2[CpDrawCommandType2["DRAW_ARC_SECTOR"] = 8] = "DRAW_ARC_SECTOR";
  CpDrawCommandType2[CpDrawCommandType2["DRAW_TEXT"] = 9] = "DRAW_TEXT";
  return CpDrawCommandType2;
})(CpDrawCommandType || {});
var CpThemePreset = /* @__PURE__ */ ((CpThemePreset2) => {
  CpThemePreset2[CpThemePreset2["MIDNIGHT_PRO"] = 0] = "MIDNIGHT_PRO";
  CpThemePreset2[CpThemePreset2["CLINICAL_LIGHT"] = 1] = "CLINICAL_LIGHT";
  CpThemePreset2[CpThemePreset2["NORDIC_SLATE"] = 2] = "NORDIC_SLATE";
  CpThemePreset2[CpThemePreset2["TERMINAL_AMBER"] = 3] = "TERMINAL_AMBER";
  return CpThemePreset2;
})(CpThemePreset || {});
var CpRenderDimension = /* @__PURE__ */ ((CpRenderDimension2) => {
  CpRenderDimension2[CpRenderDimension2["DIM_2D"] = 0] = "DIM_2D";
  CpRenderDimension2[CpRenderDimension2["DIM_3D"] = 1] = "DIM_3D";
  return CpRenderDimension2;
})(CpRenderDimension || {});
var CpScaleType = /* @__PURE__ */ ((CpScaleType2) => {
  CpScaleType2[CpScaleType2["LINEAR"] = 0] = "LINEAR";
  CpScaleType2[CpScaleType2["LOGARITHMIC"] = 1] = "LOGARITHMIC";
  return CpScaleType2;
})(CpScaleType || {});
var CpChartScaleMode = /* @__PURE__ */ ((CpChartScaleMode2) => {
  CpChartScaleMode2[CpChartScaleMode2["STATIC_FIT"] = 0] = "STATIC_FIT";
  CpChartScaleMode2[CpChartScaleMode2["LIVE_SLIDING"] = 1] = "LIVE_SLIDING";
  return CpChartScaleMode2;
})(CpChartScaleMode || {});
var CpLiveWindowMode = /* @__PURE__ */ ((CpLiveWindowMode2) => {
  CpLiveWindowMode2[CpLiveWindowMode2["SLIDING_DURATION"] = 0] = "SLIDING_DURATION";
  CpLiveWindowMode2[CpLiveWindowMode2["SLIDING_SAMPLE_COUNT"] = 1] = "SLIDING_SAMPLE_COUNT";
  CpLiveWindowMode2[CpLiveWindowMode2["PAGED_SWEEP"] = 2] = "PAGED_SWEEP";
  return CpLiveWindowMode2;
})(CpLiveWindowMode || {});
var CpChartType = /* @__PURE__ */ ((CpChartType2) => {
  CpChartType2[CpChartType2["LINE"] = 0] = "LINE";
  CpChartType2[CpChartType2["SCATTER"] = 1] = "SCATTER";
  CpChartType2[CpChartType2["COLUMN"] = 2] = "COLUMN";
  CpChartType2[CpChartType2["BAR"] = 3] = "BAR";
  CpChartType2[CpChartType2["COMBO"] = 4] = "COMBO";
  CpChartType2[CpChartType2["CANDLESTICK"] = 5] = "CANDLESTICK";
  CpChartType2[CpChartType2["PIE"] = 6] = "PIE";
  CpChartType2[CpChartType2["HEATMAP"] = 7] = "HEATMAP";
  CpChartType2[CpChartType2["HISTOGRAM"] = 8] = "HISTOGRAM";
  CpChartType2[CpChartType2["HEIKIN_ASHI"] = 9] = "HEIKIN_ASHI";
  CpChartType2[CpChartType2["RENKO"] = 10] = "RENKO";
  CpChartType2[CpChartType2["KAGI"] = 11] = "KAGI";
  CpChartType2[CpChartType2["VOLUME_PROFILE"] = 12] = "VOLUME_PROFILE";
  CpChartType2[CpChartType2["BOX_WHISKER"] = 13] = "BOX_WHISKER";
  CpChartType2[CpChartType2["VIOLIN"] = 14] = "VIOLIN";
  CpChartType2[CpChartType2["BUBBLE"] = 15] = "BUBBLE";
  CpChartType2[CpChartType2["CONTOUR"] = 16] = "CONTOUR";
  CpChartType2[CpChartType2["RADAR"] = 17] = "RADAR";
  CpChartType2[CpChartType2["GANTT"] = 18] = "GANTT";
  CpChartType2[CpChartType2["ERROR_BAR"] = 19] = "ERROR_BAR";
  CpChartType2[CpChartType2["HORIZON"] = 20] = "HORIZON";
  CpChartType2[CpChartType2["WATERFALL"] = 21] = "WATERFALL";
  CpChartType2[CpChartType2["POLAR"] = 22] = "POLAR";
  CpChartType2[CpChartType2["SMITH"] = 23] = "SMITH";
  CpChartType2[CpChartType2["FUNNEL"] = 24] = "FUNNEL";
  CpChartType2[CpChartType2["COMPOSITE"] = 25] = "COMPOSITE";
  CpChartType2[CpChartType2["WIND_ROSE"] = 26] = "WIND_ROSE";
  CpChartType2[CpChartType2["SUNBURST"] = 27] = "SUNBURST";
  return CpChartType2;
})(CpChartType || {});
var CpDecimationAlgorithm = /* @__PURE__ */ ((CpDecimationAlgorithm2) => {
  CpDecimationAlgorithm2[CpDecimationAlgorithm2["NONE"] = 0] = "NONE";
  CpDecimationAlgorithm2[CpDecimationAlgorithm2["LTTB"] = 1] = "LTTB";
  CpDecimationAlgorithm2[CpDecimationAlgorithm2["MIN_MAX"] = 2] = "MIN_MAX";
  return CpDecimationAlgorithm2;
})(CpDecimationAlgorithm || {});
var CpLineSeriesMode = /* @__PURE__ */ ((CpLineSeriesMode2) => {
  CpLineSeriesMode2[CpLineSeriesMode2["LINE_ONLY"] = 0] = "LINE_ONLY";
  CpLineSeriesMode2[CpLineSeriesMode2["AREA_FILLED"] = 1] = "AREA_FILLED";
  return CpLineSeriesMode2;
})(CpLineSeriesMode || {});
var CpCategoricalStackMode = /* @__PURE__ */ ((CpCategoricalStackMode2) => {
  CpCategoricalStackMode2[CpCategoricalStackMode2["GROUPED"] = 0] = "GROUPED";
  CpCategoricalStackMode2[CpCategoricalStackMode2["STACKED"] = 1] = "STACKED";
  return CpCategoricalStackMode2;
})(CpCategoricalStackMode || {});
var CpCandleStyle = /* @__PURE__ */ ((CpCandleStyle2) => {
  CpCandleStyle2[CpCandleStyle2["CANDLESTICK"] = 0] = "CANDLESTICK";
  CpCandleStyle2[CpCandleStyle2["OHLC_BAR"] = 1] = "OHLC_BAR";
  return CpCandleStyle2;
})(CpCandleStyle || {});
var CpHeatmapPalette = /* @__PURE__ */ ((CpHeatmapPalette2) => {
  CpHeatmapPalette2[CpHeatmapPalette2["VIRIDIS"] = 0] = "VIRIDIS";
  CpHeatmapPalette2[CpHeatmapPalette2["PLASMA"] = 1] = "PLASMA";
  CpHeatmapPalette2[CpHeatmapPalette2["THERMAL"] = 2] = "THERMAL";
  CpHeatmapPalette2[CpHeatmapPalette2["DIVERGING_COOL_WARM"] = 3] = "DIVERGING_COOL_WARM";
  return CpHeatmapPalette2;
})(CpHeatmapPalette || {});
var CpHistogramBinRule = /* @__PURE__ */ ((CpHistogramBinRule2) => {
  CpHistogramBinRule2[CpHistogramBinRule2["STURGES"] = 0] = "STURGES";
  CpHistogramBinRule2[CpHistogramBinRule2["SCOTT"] = 1] = "SCOTT";
  CpHistogramBinRule2[CpHistogramBinRule2["FREEDMAN_DIACONIS"] = 2] = "FREEDMAN_DIACONIS";
  CpHistogramBinRule2[CpHistogramBinRule2["FIXED_COUNT"] = 3] = "FIXED_COUNT";
  return CpHistogramBinRule2;
})(CpHistogramBinRule || {});
var CpHistogramNormalization = /* @__PURE__ */ ((CpHistogramNormalization2) => {
  CpHistogramNormalization2[CpHistogramNormalization2["COUNT"] = 0] = "COUNT";
  CpHistogramNormalization2[CpHistogramNormalization2["PROBABILITY"] = 1] = "PROBABILITY";
  CpHistogramNormalization2[CpHistogramNormalization2["DENSITY"] = 2] = "DENSITY";
  return CpHistogramNormalization2;
})(CpHistogramNormalization || {});
var CpExportFormat = /* @__PURE__ */ ((CpExportFormat2) => {
  CpExportFormat2[CpExportFormat2["SVG"] = 0] = "SVG";
  CpExportFormat2[CpExportFormat2["PDF"] = 1] = "PDF";
  CpExportFormat2[CpExportFormat2["PNG"] = 2] = "PNG";
  return CpExportFormat2;
})(CpExportFormat || {});
var CpSvgTextMode = /* @__PURE__ */ ((CpSvgTextMode2) => {
  CpSvgTextMode2[CpSvgTextMode2["NATIVE"] = 0] = "NATIVE";
  CpSvgTextMode2[CpSvgTextMode2["EMBED_FONT"] = 1] = "EMBED_FONT";
  CpSvgTextMode2[CpSvgTextMode2["OUTLINE_PATHS"] = 2] = "OUTLINE_PATHS";
  return CpSvgTextMode2;
})(CpSvgTextMode || {});
var CpPdfPageSize = /* @__PURE__ */ ((CpPdfPageSize2) => {
  CpPdfPageSize2[CpPdfPageSize2["VIEWPORT"] = 0] = "VIEWPORT";
  CpPdfPageSize2[CpPdfPageSize2["A4"] = 1] = "A4";
  CpPdfPageSize2[CpPdfPageSize2["LETTER"] = 2] = "LETTER";
  CpPdfPageSize2[CpPdfPageSize2["CUSTOM_MM"] = 3] = "CUSTOM_MM";
  return CpPdfPageSize2;
})(CpPdfPageSize || {});
var CpPdfOrientation = /* @__PURE__ */ ((CpPdfOrientation2) => {
  CpPdfOrientation2[CpPdfOrientation2["AUTO"] = 0] = "AUTO";
  CpPdfOrientation2[CpPdfOrientation2["PORTRAIT"] = 1] = "PORTRAIT";
  CpPdfOrientation2[CpPdfOrientation2["LANDSCAPE"] = 2] = "LANDSCAPE";
  return CpPdfOrientation2;
})(CpPdfOrientation || {});
var CpDeflateLevel = /* @__PURE__ */ ((CpDeflateLevel2) => {
  CpDeflateLevel2[CpDeflateLevel2["STORE_ONLY"] = 0] = "STORE_ONLY";
  CpDeflateLevel2[CpDeflateLevel2["FAST"] = 1] = "FAST";
  CpDeflateLevel2[CpDeflateLevel2["BALANCED"] = 2] = "BALANCED";
  return CpDeflateLevel2;
})(CpDeflateLevel || {});
var CpContourRenderMode = /* @__PURE__ */ ((CpContourRenderMode2) => {
  CpContourRenderMode2[CpContourRenderMode2["FILLED_AND_LINES"] = 0] = "FILLED_AND_LINES";
  CpContourRenderMode2[CpContourRenderMode2["FILLED_ONLY"] = 1] = "FILLED_ONLY";
  CpContourRenderMode2[CpContourRenderMode2["LINES_ONLY"] = 2] = "LINES_ONLY";
  return CpContourRenderMode2;
})(CpContourRenderMode || {});
var CpWaterfallStepKind = /* @__PURE__ */ ((CpWaterfallStepKind2) => {
  CpWaterfallStepKind2[CpWaterfallStepKind2["DELTA"] = 0] = "DELTA";
  CpWaterfallStepKind2[CpWaterfallStepKind2["SUBTOTAL"] = 1] = "SUBTOTAL";
  CpWaterfallStepKind2[CpWaterfallStepKind2["TOTAL"] = 2] = "TOTAL";
  return CpWaterfallStepKind2;
})(CpWaterfallStepKind || {});
var CpSmithInputMode = /* @__PURE__ */ ((CpSmithInputMode2) => {
  CpSmithInputMode2[CpSmithInputMode2["NORMALIZED_IMPEDANCE"] = 0] = "NORMALIZED_IMPEDANCE";
  CpSmithInputMode2[CpSmithInputMode2["NORMALIZED_ADMITTANCE"] = 1] = "NORMALIZED_ADMITTANCE";
  CpSmithInputMode2[CpSmithInputMode2["REFLECTION_GAMMA"] = 2] = "REFLECTION_GAMMA";
  return CpSmithInputMode2;
})(CpSmithInputMode || {});
var CpCompositeYAxis = /* @__PURE__ */ ((CpCompositeYAxis2) => {
  CpCompositeYAxis2[CpCompositeYAxis2["PRIMARY"] = 0] = "PRIMARY";
  CpCompositeYAxis2[CpCompositeYAxis2["SECONDARY"] = 1] = "SECONDARY";
  return CpCompositeYAxis2;
})(CpCompositeYAxis || {});

// src/types.ts
function rgba(r, g, b, a = 255) {
  return { r: r & 255, g: g & 255, b: b & 255, a: a & 255 };
}
function hexToRgba(hex, alpha = 255) {
  const clean = hex.replace(/^#/, "");
  const full = clean.length === 3 ? clean.split("").map((ch) => ch + ch).join("") : clean;
  const num = Number.parseInt(full.slice(0, 6), 16);
  const resolvedAlpha = full.length >= 8 ? Number.parseInt(full.slice(6, 8), 16) : alpha;
  return rgba(num >> 16 & 255, num >> 8 & 255, num & 255, resolvedAlpha);
}

// src/errors.ts
var ChartplusError = class extends Error {
  status;
  statusName;
  nativeDetail;
  constructor(status, statusName, nativeDetail, context) {
    const prefix = context ? `${context}: ` : "";
    const suffix = nativeDetail ? ` \u2014 ${nativeDetail}` : "";
    super(`${prefix}${statusName} (${status})${suffix}`);
    this.name = "ChartplusError";
    this.status = status;
    this.statusName = statusName;
    this.nativeDetail = nativeDetail;
  }
};

// src/wasm_loader.ts
var DEFAULT_SCRATCH_BYTES = 64 * 1024;
var MAX_RETAINED_SCRATCH_BYTES = 256 * 1024;
var LayoutIdx = {
  SIZE_PTR: 0,
  SIZE_SIZE_T: 1,
  SIZE_ABI_VERSION: 2,
  SIZE_COLOR_RGBA: 3,
  SIZE_SCREEN_POINT: 4,
  SIZE_SCREEN_SEGMENT: 5,
  SIZE_RECT_BOUNDS: 6,
  SIZE_MARGINS: 7,
  SIZE_VIEWPORT: 8,
  SIZE_DATA_POINT_2D: 9,
  SIZE_OHLC_SAMPLE: 10,
  OFF_VP_WIDTH: 11,
  OFF_VP_HEIGHT: 12,
  OFF_VP_MARGINS: 13,
  OFF_OHLC_LABEL: 14,
  SIZE_DRAW_COMMAND: 15,
  OFF_CMD_TYPE: 16,
  OFF_CMD_PAYLOAD: 17,
  OFF_LINE_SEGMENT: 18,
  OFF_LINE_STROKE: 19,
  OFF_RECT_BOUNDS: 20,
  OFF_RECT_FILL: 21,
  OFF_RECT_STROKE: 22,
  OFF_CIRCLE_CENTER: 23,
  OFF_CIRCLE_RADIUS: 24,
  OFF_CIRCLE_FILL: 25,
  OFF_CIRCLE_STROKE: 26,
  OFF_POLYLINE_OFFSET: 27,
  OFF_POLYLINE_COUNT: 28,
  OFF_POLYLINE_STROKE: 29,
  OFF_POLYGON_OFFSET: 30,
  OFF_POLYGON_COUNT: 31,
  OFF_POLYGON_FILL: 32,
  OFF_POLYGON_STROKE: 33,
  OFF_ARC_CENTER: 34,
  OFF_ARC_INNER_R: 35,
  OFF_ARC_OUTER_R: 36,
  OFF_ARC_START_RAD: 37,
  OFF_ARC_SWEEP_RAD: 38,
  OFF_ARC_FILL: 39,
  OFF_ARC_STROKE: 40,
  OFF_TEXT_ANCHOR: 41,
  OFF_TEXT_OFFSET: 42,
  OFF_TEXT_LENGTH: 43,
  OFF_TEXT_FONT_PT: 44,
  OFF_TEXT_COLOR: 45,
  OFF_TEXT_ALIGN: 46,
  OFF_TEXT_BASELINE: 47,
  OFF_TEXT_ROTATION: 48,
  OFF_STROKE_COLOR: 49,
  OFF_STROKE_WIDTH: 50,
  OFF_STROKE_DASH: 51,
  SIZE_CHART_CONFIG: 52,
  OFF_CFG_TITLE: 53,
  OFF_CFG_SUBTITLE: 54,
  OFF_CFG_X_TITLE: 55,
  OFF_CFG_Y_TITLE: 56,
  OFF_CFG_SEC_Y_TITLE: 57,
  OFF_CFG_HAS_SEC_Y: 58,
  OFF_CFG_SHOW_GRID: 59,
  OFF_CFG_SHOW_LEGEND: 60,
  OFF_CFG_HIGHLIGHT_ZERO: 61,
  OFF_CFG_SCALE_MODE: 62,
  OFF_CFG_LIVE_STREAM: 63,
  OFF_CFG_THEME: 64,
  OFF_CFG_PROJ_3D: 65,
  OFF_CFG_X_AXIS: 66,
  OFF_CFG_Y_AXIS: 67,
  OFF_CFG_SEC_Y_AXIS: 68,
  SIZE_LIVE_STREAM_CFG: 69,
  SIZE_EXTRUSION_3D_CFG: 70,
  SIZE_AXIS_SCALE_CFG: 71,
  OFF_LIVE_MODE: 72,
  OFF_LIVE_DURATION: 73,
  OFF_LIVE_SAMPLES: 74,
  OFF_LIVE_HEADROOM: 75,
  OFF_LIVE_ZERO: 76,
  OFF_LIVE_ADAPTIVE: 77,
  OFF_LIVE_MIN_FONT: 78,
  OFF_3D_DIM: 79,
  OFF_3D_DEPTH: 80,
  OFF_3D_ANGLE: 81,
  OFF_3D_TOP_LIGHT: 82,
  OFF_3D_SIDE_SHADE: 83,
  OFF_AXIS_TYPE: 84,
  OFF_AXIS_TICKS: 85,
  OFF_AXIS_SNAP: 86,
  OFF_AXIS_ANCHOR_ZERO: 87,
  SIZE_HOVER_OVERLAY: 88,
  OFF_HOVER_ACTIVE: 89,
  OFF_HOVER_CURSOR: 90,
  OFF_HOVER_TEXT: 91,
  SIZE_LEGEND_ITEM: 92,
  OFF_LEGEND_IDX: 93,
  OFF_LEGEND_SWATCH: 94,
  OFF_LEGEND_HIT: 95,
  OFF_LEGEND_COLOR: 96,
  OFF_LEGEND_VISIBLE: 97,
  SIZE_SUMMARY_STATS: 98,
  SIZE_LINE_SPEC: 99,
  SIZE_LINE_HIT: 100,
  SIZE_SCATTER_SPEC: 101,
  SIZE_CAT_SPEC: 102,
  SIZE_BAR_COL_OPTS: 103,
  SIZE_COMBO_LINE_SPEC: 104,
  SIZE_CANDLE_OPTS: 105,
  SIZE_PIE_SLICE_SPEC: 106,
  SIZE_PIE_OPTS: 107,
  SIZE_HEATMAP_OPTS: 108,
  SIZE_HIST_BIN: 109,
  SIZE_HIST_OPTS: 110,
  OFF_LINE_MAX_RETAINED: 111,
  OFF_LINE_HAS_COLOR: 112,
  OFF_LINE_COLOR: 113,
  OFF_LINE_MODE: 114,
  OFF_LINE_DASH: 115,
  OFF_LINE_WIDTH: 116,
  OFF_LINE_MARKERS: 117,
  OFF_LINE_VISIBLE: 118,
  OFF_LINE_DECIM: 119,
  OFF_LINE_MAX_PTS: 120,
  OFF_SCAT_HAS_COLOR: 121,
  OFF_SCAT_COLOR: 122,
  OFF_SCAT_RADIUS: 123,
  OFF_SCAT_ALPHA: 124,
  OFF_SCAT_STEMS: 125,
  OFF_SCAT_VISIBLE: 126,
  OFF_SCAT_DECIM: 127,
  OFF_SCAT_MAX_PTS: 128,
  OFF_CAT_HAS_COLOR: 129,
  OFF_CAT_COLOR: 130,
  OFF_CAT_VISIBLE: 131,
  OFF_CAT_VALUES: 132,
  OFF_CAT_COUNT: 133,
  OFF_BC_STACK: 134,
  OFF_BC_FILL_RATIO: 135,
  OFF_BC_GAP_RATIO: 136,
  OFF_BC_SHOW_CAT: 137,
  OFF_BC_SHOW_VAL: 138,
  OFF_COMBO_HAS_COLOR: 139,
  OFF_COMBO_COLOR: 140,
  OFF_COMBO_MODE: 141,
  OFF_COMBO_DASH: 142,
  OFF_COMBO_WIDTH: 143,
  OFF_COMBO_MARKERS: 144,
  OFF_COMBO_SEC_Y: 145,
  OFF_COMBO_VISIBLE: 146,
  OFF_COMBO_VALUES: 147,
  OFF_COMBO_COUNT: 148,
  OFF_CND_STYLE: 149,
  OFF_CND_BODY_RATIO: 150,
  OFF_CND_WICK_PX: 151,
  OFF_CND_HOLLOW: 152,
  OFF_CND_SHOW_CAT: 153,
  OFF_CND_HAS_BULL: 154,
  OFF_CND_BULL_COLOR: 155,
  OFF_CND_HAS_BEAR: 156,
  OFF_CND_BEAR_COLOR: 157,
  OFF_PIE_VALUE: 158,
  OFF_PIE_HAS_COLOR: 159,
  OFF_PIE_COLOR: 160,
  OFF_PIE_EXPLODED: 161,
  OFF_PIE_VISIBLE: 162,
  OFF_PIE_INNER_RATIO: 163,
  OFF_PIE_START_DEG: 164,
  OFF_PIE_EXPLODE_PX: 165,
  OFF_PIE_EXTRUDE_PX: 166,
  OFF_PIE_SHOW_LABELS: 167,
  OFF_PIE_SHOW_PCT: 168,
  OFF_HM_PALETTE: 169,
  OFF_HM_HAS_MIN: 170,
  OFF_HM_MIN_VAL: 171,
  OFF_HM_HAS_MAX: 172,
  OFF_HM_MAX_VAL: 173,
  OFF_HM_GAP_PX: 174,
  OFF_HM_SHOW_AXIS: 175,
  OFF_HM_SHOW_CELL: 176,
  OFF_HM_PRECISION: 177,
  OFF_HIST_NAME: 178,
  OFF_HIST_RULE: 179,
  OFF_HIST_NORM: 180,
  OFF_HIST_FIXED_CNT: 181,
  OFF_HIST_MAX_CNT: 182,
  OFF_HIST_GAP_PX: 183,
  OFF_HIST_HAS_COLOR: 184,
  OFF_HIST_COLOR: 185,
  OFF_HIST_SHOW_LABELS: 186,
  OFF_BIN_UPPER: 187,
  OFF_BIN_COUNT: 188,
  OFF_BIN_NORM_VAL: 189,
  OFF_LIVE_PAGE_ADVANCE: 190,
  SIZE_DATA_BOUNDS: 191,
  SIZE_EXPORT_OPTIONS: 192,
  OFF_EXP_SCALE: 193,
  OFF_EXP_DPI: 194,
  OFF_EXP_TRANSPARENT: 195,
  OFF_EXP_DETERMINISTIC: 196,
  OFF_EXP_COMPRESS_PDF: 197,
  OFF_EXP_SVG_RESPONSIVE: 198,
  OFF_EXP_LINEAR_ALPHA: 199,
  OFF_EXP_PRECISION: 200,
  OFF_EXP_COMPRESSION: 201,
  OFF_EXP_SVG_TEXT_MODE: 202,
  OFF_EXP_PDF_PAGE_SIZE: 203,
  OFF_EXP_PDF_ORIENT: 204,
  OFF_EXP_PDF_MARGIN_MM: 205,
  OFF_EXP_PDF_CUSTOM_W: 206,
  OFF_EXP_PDF_CUSTOM_H: 207,
  OFF_EXP_MAX_PIXEL_DIM: 208,
  OFF_EXP_MAX_OUTPUT_BYTES: 209,
  OFF_EXP_FONT: 210,
  OFF_EXP_FONT_FAMILY: 211,
  OFF_EXP_TITLE: 212,
  OFF_EXP_DESCRIPTION: 213,
  OFF_EXP_AUTHOR: 214,
  SIZE_OHLC_VOLUME_SAMPLE: 215,
  SIZE_BUBBLE_POINT: 216,
  SIZE_ERROR_BAR_POINT: 217,
  SIZE_POLAR_POINT: 218,
  SIZE_SMITH_POINT: 219
};
function packRgba(color) {
  if (!color) {
    return 0;
  }
  const r = color.r & 255;
  const g = color.g & 255;
  const b = color.b & 255;
  const a = (color.a ?? 255) & 255;
  return (r | g << 8 | b << 16 | a << 24) >>> 0;
}
var nativeHandleRegistry = typeof FinalizationRegistry === "function" ? new FinalizationRegistry((held) => {
  held.disposeFn();
}) : null;
function registerNativeFinalizer(target, disposeFn) {
  nativeHandleRegistry?.register(target, { disposeFn }, target);
}
function unregisterNativeFinalizer(target) {
  nativeHandleRegistry?.unregister(target);
}
var ChartplusRuntime = class {
  exports;
  layout;
  scratchPtr;
  scratchCap;
  scratchOffset = 0;
  retiredScratchPtrs = [];
  constructor(exports2) {
    this.exports = exports2;
    const len = exports2._CpWasmGetLayoutTableLength();
    const tablePtr = exports2._malloc(len * 4);
    exports2._CpWasmGetLayoutTable(tablePtr, len);
    this.layout = new Uint32Array(
      exports2.HEAPU32.subarray(tablePtr >> 2, (tablePtr >> 2) + len)
    );
    exports2._free(tablePtr);
    this.scratchCap = DEFAULT_SCRATCH_BYTES;
    this.scratchPtr = exports2._malloc(this.scratchCap);
  }
  destroy() {
    for (let i = 0; i < this.retiredScratchPtrs.length; ++i) {
      this.exports._free(this.retiredScratchPtrs[i]);
    }
    this.retiredScratchPtrs.length = 0;
    if (this.scratchPtr !== 0) {
      this.exports._free(this.scratchPtr);
      this.scratchPtr = 0;
      this.scratchCap = 0;
    }
  }
  [Symbol.dispose]() {
    this.destroy();
  }
  withScratch(fn) {
    const savedOffset = this.scratchOffset;
    const arena = new ScratchArena(this);
    try {
      return fn(arena);
    } finally {
      this.scratchOffset = savedOffset;
      if (savedOffset === 0) {
        if (this.retiredScratchPtrs.length > 0) {
          for (let i = 0; i < this.retiredScratchPtrs.length; ++i) {
            this.exports._free(this.retiredScratchPtrs[i]);
          }
          this.retiredScratchPtrs.length = 0;
        }
        if (this.scratchCap > MAX_RETAINED_SCRATCH_BYTES && this.scratchPtr !== 0) {
          this.exports._free(this.scratchPtr);
          this.scratchCap = DEFAULT_SCRATCH_BYTES;
          this.scratchPtr = this.exports._malloc(this.scratchCap);
        }
      }
    }
  }
  allocScratch(bytes, align = 8) {
    let aligned = this.scratchOffset + (align - 1) & ~(align - 1);
    let next = aligned + Math.max(bytes, 8);
    if (next > this.scratchCap) {
      let newCap = Math.max(this.scratchCap, DEFAULT_SCRATCH_BYTES) * 2;
      while (newCap < next) {
        newCap *= 2;
      }
      const newPtr = this.exports._malloc(newCap);
      if (newPtr === 0) {
        throw new Error(
          `ChartplusRuntime: failed to allocate ${newCap} bytes for scratch arena.`
        );
      }
      if (this.scratchPtr !== 0) {
        if (this.scratchOffset > 0) {
          this.retiredScratchPtrs.push(this.scratchPtr);
        } else {
          this.exports._free(this.scratchPtr);
        }
      }
      this.scratchPtr = newPtr;
      this.scratchCap = newCap;
      aligned = 0;
      next = Math.max(bytes, 8);
    }
    this.scratchOffset = next;
    return this.scratchPtr + aligned;
  }
  checkStatus(status, context) {
    const code = status;
    if (code === 0 /* OK */) {
      return;
    }
    const statusPtr = this.exports._CpStatusToString(status);
    const statusName = statusPtr ? this.exports.UTF8ToString(statusPtr) : "UNKNOWN";
    const errPtr = this.exports._CpGetLastErrorMessage();
    const nativeDetail = errPtr ? this.exports.UTF8ToString(errPtr) : "";
    throw new ChartplusError(code, statusName, nativeDetail, context);
  }
  getAbiVersion() {
    return this.withScratch((arena) => {
      const ptr = arena.alloc(this.layout[LayoutIdx.SIZE_ABI_VERSION], 4);
      this.exports._CpWasmGetAbiVersion(ptr);
      const u32 = this.exports.HEAPU32;
      const idx = ptr >> 2;
      return {
        major: u32[idx],
        minor: u32[idx + 1],
        patch: u32[idx + 2],
        structAbi: u32[idx + 3]
      };
    });
  }
  resolveViewport(vp) {
    return this.withScratch((arena) => {
      const mPtr = arena.alloc(this.layout[LayoutIdx.SIZE_MARGINS], 8);
      this.exports._CpWasmDefaultMargins(mPtr);
      const f64 = this.exports.HEAPF64;
      const idx = mPtr >> 3;
      return {
        width: vp.width,
        height: vp.height,
        left: vp.margins?.left ?? f64[idx],
        right: vp.margins?.right ?? f64[idx + 1],
        top: vp.margins?.top ?? f64[idx + 2],
        bottom: vp.margins?.bottom ?? f64[idx + 3]
      };
    });
  }
  writeRgba(ptr, color) {
    const u8 = this.exports.HEAPU8;
    u8[ptr] = color.r & 255;
    u8[ptr + 1] = color.g & 255;
    u8[ptr + 2] = color.b & 255;
    u8[ptr + 3] = (color.a ?? 255) & 255;
  }
  writeChartConfig(arena, config) {
    const L = this.layout;
    const cfgPtr = arena.alloc(L[LayoutIdx.SIZE_CHART_CONFIG], 8);
    this.exports._CpWasmDefaultChartConfig(cfgPtr);
    if (!config) {
      return cfgPtr;
    }
    const titlePtr = config.title !== void 0 ? arena.writeUtf8(config.title) : -1;
    const subtitlePtr = config.subtitle !== void 0 ? arena.writeUtf8(config.subtitle) : -1;
    const xTitlePtr = config.xAxisTitle !== void 0 ? arena.writeUtf8(config.xAxisTitle) : -1;
    const yTitlePtr = config.yAxisTitle !== void 0 ? arena.writeUtf8(config.yAxisTitle) : -1;
    const secYTitlePtr = config.secondaryYAxisTitle !== void 0 ? arena.writeUtf8(config.secondaryYAxisTitle) : -1;
    const u8 = this.exports.HEAPU8;
    const i32 = this.exports.HEAP32;
    const u32 = this.exports.HEAPU32;
    const f64 = this.exports.HEAPF64;
    if (titlePtr >= 0) u32[cfgPtr + L[LayoutIdx.OFF_CFG_TITLE] >> 2] = titlePtr;
    if (subtitlePtr >= 0) u32[cfgPtr + L[LayoutIdx.OFF_CFG_SUBTITLE] >> 2] = subtitlePtr;
    if (xTitlePtr >= 0) u32[cfgPtr + L[LayoutIdx.OFF_CFG_X_TITLE] >> 2] = xTitlePtr;
    if (yTitlePtr >= 0) u32[cfgPtr + L[LayoutIdx.OFF_CFG_Y_TITLE] >> 2] = yTitlePtr;
    if (secYTitlePtr >= 0) u32[cfgPtr + L[LayoutIdx.OFF_CFG_SEC_Y_TITLE] >> 2] = secYTitlePtr;
    if (config.hasSecondaryYAxis !== void 0) {
      u8[cfgPtr + L[LayoutIdx.OFF_CFG_HAS_SEC_Y]] = config.hasSecondaryYAxis ? 1 : 0;
    }
    if (config.showGrid !== void 0) {
      u8[cfgPtr + L[LayoutIdx.OFF_CFG_SHOW_GRID]] = config.showGrid ? 1 : 0;
    }
    if (config.showLegend !== void 0) {
      u8[cfgPtr + L[LayoutIdx.OFF_CFG_SHOW_LEGEND]] = config.showLegend ? 1 : 0;
    }
    if (config.highlightZeroOrigin !== void 0) {
      u8[cfgPtr + L[LayoutIdx.OFF_CFG_HIGHLIGHT_ZERO]] = config.highlightZeroOrigin ? 1 : 0;
    }
    if (config.scaleMode !== void 0) {
      i32[cfgPtr + L[LayoutIdx.OFF_CFG_SCALE_MODE] >> 2] = config.scaleMode;
    }
    if (config.themePreset !== void 0) {
      i32[cfgPtr + L[LayoutIdx.OFF_CFG_THEME] >> 2] = config.themePreset;
    }
    if (config.liveStreamConfig) {
      const base = cfgPtr + L[LayoutIdx.OFF_CFG_LIVE_STREAM];
      const ls = config.liveStreamConfig;
      if (ls.windowMode !== void 0) {
        i32[base + L[LayoutIdx.OFF_LIVE_MODE] >> 2] = ls.windowMode;
      }
      if (ls.windowDuration !== void 0) {
        f64[base + L[LayoutIdx.OFF_LIVE_DURATION] >> 3] = ls.windowDuration;
      }
      if (ls.windowSampleCount !== void 0) {
        u32[base + L[LayoutIdx.OFF_LIVE_SAMPLES] >> 2] = ls.windowSampleCount;
      }
      if (ls.yHeadroomRatio !== void 0) {
        f64[base + L[LayoutIdx.OFF_LIVE_HEADROOM] >> 3] = ls.yHeadroomRatio;
      }
      if (ls.includeZeroOrigin !== void 0) {
        u8[base + L[LayoutIdx.OFF_LIVE_ZERO]] = ls.includeZeroOrigin ? 1 : 0;
      }
      if (ls.adaptiveGridDensity !== void 0) {
        u8[base + L[LayoutIdx.OFF_LIVE_ADAPTIVE]] = ls.adaptiveGridDensity ? 1 : 0;
      }
      if (ls.minLabelFontPt !== void 0) {
        f64[base + L[LayoutIdx.OFF_LIVE_MIN_FONT] >> 3] = ls.minLabelFontPt;
      }
      if (ls.pageAdvanceRatio !== void 0 && L.length > LayoutIdx.OFF_LIVE_PAGE_ADVANCE) {
        f64[base + L[LayoutIdx.OFF_LIVE_PAGE_ADVANCE] >> 3] = ls.pageAdvanceRatio;
      }
    }
    if (config.projection3d) {
      const base = cfgPtr + L[LayoutIdx.OFF_CFG_PROJ_3D];
      const p3 = config.projection3d;
      if (p3.dimension !== void 0) {
        i32[base + L[LayoutIdx.OFF_3D_DIM] >> 2] = p3.dimension;
      }
      if (p3.depthPixels !== void 0) {
        f64[base + L[LayoutIdx.OFF_3D_DEPTH] >> 3] = p3.depthPixels;
      }
      if (p3.angleDeg !== void 0) {
        f64[base + L[LayoutIdx.OFF_3D_ANGLE] >> 3] = p3.angleDeg;
      }
      if (p3.topLightFactor !== void 0) {
        f64[base + L[LayoutIdx.OFF_3D_TOP_LIGHT] >> 3] = p3.topLightFactor;
      }
      if (p3.sideShadeFactor !== void 0) {
        f64[base + L[LayoutIdx.OFF_3D_SIDE_SHADE] >> 3] = p3.sideShadeFactor;
      }
    }
    const writeAxis = (baseOffset, ax) => {
      if (!ax) {
        return;
      }
      const base = cfgPtr + baseOffset;
      if (ax.scaleType !== void 0) {
        i32[base + L[LayoutIdx.OFF_AXIS_TYPE] >> 2] = ax.scaleType;
      }
      if (ax.targetTickCount !== void 0) {
        u32[base + L[LayoutIdx.OFF_AXIS_TICKS] >> 2] = ax.targetTickCount;
      }
      if (ax.snapBoundsToTicks !== void 0) {
        u8[base + L[LayoutIdx.OFF_AXIS_SNAP]] = ax.snapBoundsToTicks ? 1 : 0;
      }
      if (ax.anchorZero !== void 0) {
        u8[base + L[LayoutIdx.OFF_AXIS_ANCHOR_ZERO]] = ax.anchorZero ? 1 : 0;
      }
    };
    writeAxis(L[LayoutIdx.OFF_CFG_X_AXIS], config.xAxisConfig);
    writeAxis(L[LayoutIdx.OFF_CFG_Y_AXIS], config.yAxisConfig);
    writeAxis(L[LayoutIdx.OFF_CFG_SEC_Y_AXIS], config.secondaryYAxisConfig);
    return cfgPtr;
  }
  writeExportOptions(arena, options) {
    const L = this.layout;
    const optPtr = arena.alloc(L[LayoutIdx.SIZE_EXPORT_OPTIONS], 8);
    this.exports._CpWasmDefaultExportOptions(optPtr);
    if (!options) {
      return optPtr;
    }
    const fontFamilyPtr = options.fontFamily !== void 0 ? arena.writeUtf8(options.fontFamily) : -1;
    const titlePtr = options.title !== void 0 ? arena.writeUtf8(options.title) : -1;
    const descPtr = options.description !== void 0 ? arena.writeUtf8(options.description) : -1;
    const authorPtr = options.author !== void 0 ? arena.writeUtf8(options.author) : -1;
    const u8 = this.exports.HEAPU8;
    const i32 = this.exports.HEAP32;
    const u32 = this.exports.HEAPU32;
    const f64 = this.exports.HEAPF64;
    if (options.scale !== void 0) {
      f64[optPtr + L[LayoutIdx.OFF_EXP_SCALE] >> 3] = options.scale;
    }
    if (options.dpi !== void 0) {
      f64[optPtr + L[LayoutIdx.OFF_EXP_DPI] >> 3] = options.dpi;
    }
    if (options.transparentBackground !== void 0) {
      u8[optPtr + L[LayoutIdx.OFF_EXP_TRANSPARENT]] = options.transparentBackground ? 1 : 0;
    }
    if (options.deterministic !== void 0) {
      u8[optPtr + L[LayoutIdx.OFF_EXP_DETERMINISTIC]] = options.deterministic ? 1 : 0;
    }
    if (options.compressPdf !== void 0) {
      u8[optPtr + L[LayoutIdx.OFF_EXP_COMPRESS_PDF]] = options.compressPdf ? 1 : 0;
    }
    if (options.svgResponsive !== void 0) {
      u8[optPtr + L[LayoutIdx.OFF_EXP_SVG_RESPONSIVE]] = options.svgResponsive ? 1 : 0;
    }
    if (options.linearAlphaBlend !== void 0) {
      u8[optPtr + L[LayoutIdx.OFF_EXP_LINEAR_ALPHA]] = options.linearAlphaBlend ? 1 : 0;
    }
    if (options.floatPrecision !== void 0) {
      u8[optPtr + L[LayoutIdx.OFF_EXP_PRECISION]] = options.floatPrecision & 255;
    }
    if (options.compression !== void 0) {
      i32[optPtr + L[LayoutIdx.OFF_EXP_COMPRESSION] >> 2] = options.compression;
    }
    if (options.svgTextMode !== void 0) {
      i32[optPtr + L[LayoutIdx.OFF_EXP_SVG_TEXT_MODE] >> 2] = options.svgTextMode;
    }
    if (options.pdfPageSize !== void 0) {
      i32[optPtr + L[LayoutIdx.OFF_EXP_PDF_PAGE_SIZE] >> 2] = options.pdfPageSize;
    }
    if (options.pdfOrientation !== void 0) {
      i32[optPtr + L[LayoutIdx.OFF_EXP_PDF_ORIENT] >> 2] = options.pdfOrientation;
    }
    if (options.pdfMarginMm !== void 0) {
      f64[optPtr + L[LayoutIdx.OFF_EXP_PDF_MARGIN_MM] >> 3] = options.pdfMarginMm;
    }
    if (options.pdfCustomWidthMm !== void 0) {
      f64[optPtr + L[LayoutIdx.OFF_EXP_PDF_CUSTOM_W] >> 3] = options.pdfCustomWidthMm;
    }
    if (options.pdfCustomHeightMm !== void 0) {
      f64[optPtr + L[LayoutIdx.OFF_EXP_PDF_CUSTOM_H] >> 3] = options.pdfCustomHeightMm;
    }
    if (options.maxPixelDim !== void 0) {
      u32[optPtr + L[LayoutIdx.OFF_EXP_MAX_PIXEL_DIM] >> 2] = options.maxPixelDim;
    }
    if (options.maxOutputBytes !== void 0) {
      u32[optPtr + L[LayoutIdx.OFF_EXP_MAX_OUTPUT_BYTES] >> 2] = options.maxOutputBytes;
    }
    if (options.fontHandle !== void 0) {
      u32[optPtr + L[LayoutIdx.OFF_EXP_FONT] >> 2] = options.fontHandle;
    }
    if (fontFamilyPtr >= 0) {
      u32[optPtr + L[LayoutIdx.OFF_EXP_FONT_FAMILY] >> 2] = fontFamilyPtr;
    }
    if (titlePtr >= 0) u32[optPtr + L[LayoutIdx.OFF_EXP_TITLE] >> 2] = titlePtr;
    if (descPtr >= 0) u32[optPtr + L[LayoutIdx.OFF_EXP_DESCRIPTION] >> 2] = descPtr;
    if (authorPtr >= 0) u32[optPtr + L[LayoutIdx.OFF_EXP_AUTHOR] >> 2] = authorPtr;
    return optPtr;
  }
};
var ScratchArena = class {
  constructor(rt) {
    this.rt = rt;
  }
  rt;
  alloc(bytes, align = 8) {
    return this.rt.allocScratch(bytes, align);
  }
  zero(bytes, align = 8) {
    const ptr = this.alloc(bytes, align);
    this.rt.exports.HEAPU8.fill(0, ptr, ptr + bytes);
    return ptr;
  }
  writeUtf8(str) {
    const byteLen = this.rt.exports.lengthBytesUTF8(str) + 1;
    const ptr = this.alloc(byteLen, 1);
    this.rt.exports.stringToUTF8(str, ptr, byteLen);
    return ptr;
  }
  writeStringArray(strings) {
    const ptrArray = this.alloc(Math.max(strings.length * 4, 4), 4);
    const sPtrs = new Array(strings.length);
    for (let i = 0; i < strings.length; ++i) {
      sPtrs[i] = this.writeUtf8(strings[i]);
    }
    const u32 = this.rt.exports.HEAPU32;
    const baseIdx = ptrArray >> 2;
    for (let i = 0; i < strings.length; ++i) {
      u32[baseIdx + i] = sPtrs[i];
    }
    return ptrArray;
  }
  writeFloat64Array(values) {
    const count = values.length;
    if (count === 0) {
      return { ptr: 0, count: 0 };
    }
    const ptr = this.alloc(count * 8, 8);
    const f64 = this.rt.exports.HEAPF64;
    if (values instanceof Float64Array) {
      f64.set(values, ptr >> 3);
    } else {
      const base = ptr >> 3;
      for (let i = 0; i < count; ++i) {
        f64[base + i] = values[i];
      }
    }
    return { ptr, count };
  }
  writePoints2D(points) {
    if (points instanceof Float64Array) {
      const count2 = Math.floor(points.length / 2);
      if (count2 === 0) {
        return { ptr: 0, count: 0 };
      }
      const ptr2 = this.alloc(count2 * 16, 8);
      this.rt.exports.HEAPF64.set(points.subarray(0, count2 * 2), ptr2 >> 3);
      return { ptr: ptr2, count: count2 };
    }
    const count = points.length;
    if (count === 0) {
      return { ptr: 0, count: 0 };
    }
    const ptr = this.alloc(count * 16, 8);
    const f64 = this.rt.exports.HEAPF64;
    const base = ptr >> 3;
    for (let i = 0; i < count; ++i) {
      const pt = points[i];
      f64[base + i * 2] = pt.x;
      f64[base + i * 2 + 1] = pt.y;
    }
    return { ptr, count };
  }
  writePoint2D(x, y) {
    const ptr = this.alloc(16, 8);
    const f64 = this.rt.exports.HEAPF64;
    const base = ptr >> 3;
    f64[base] = x;
    f64[base + 1] = y;
    return ptr;
  }
  writeViewport(vp) {
    const ptr = this.alloc(this.rt.layout[LayoutIdx.SIZE_VIEWPORT], 8);
    const f64 = this.rt.exports.HEAPF64;
    const base = ptr >> 3;
    f64[base] = vp.width;
    f64[base + 1] = vp.height;
    f64[base + 2] = vp.left;
    f64[base + 3] = vp.right;
    f64[base + 4] = vp.top;
    f64[base + 5] = vp.bottom;
    return ptr;
  }
};
var defaultRuntimePromise = null;
async function initChartplus(options) {
  if (typeof options === "function") {
    const exports2 = await options();
    return new ChartplusRuntime(exports2);
  }
  if (!defaultRuntimePromise) {
    defaultRuntimePromise = (async () => {
      const mod = await import("../wasm-dist/chartplus_wasm.js");
      const factory = mod.default;
      const exports2 = await factory(options);
      return new ChartplusRuntime(exports2);
    })().catch((err) => {
      defaultRuntimePromise = null;
      throw err;
    });
  }
  return defaultRuntimePromise;
}

// src/frame_list.ts
function resolveSafeViewport(runtime, viewport) {
  const vp = runtime.resolveViewport(viewport);
  const left = Number.isFinite(vp.left) && vp.left >= 0 ? vp.left : 56;
  const right = Number.isFinite(vp.right) && vp.right >= 0 ? vp.right : 20;
  const top = Number.isFinite(vp.top) && vp.top >= 0 ? vp.top : 24;
  const bottom = Number.isFinite(vp.bottom) && vp.bottom >= 0 ? vp.bottom : 40;
  const rawW = Number.isFinite(vp.width) && vp.width > 0 ? vp.width : 800;
  const rawH = Number.isFinite(vp.height) && vp.height > 0 ? vp.height : 450;
  return {
    width: Math.max(left + right + 16, rawW),
    height: Math.max(top + bottom + 16, rawH),
    left,
    right,
    top,
    bottom
  };
}
var FrameList = class {
  runtime;
  handle;
  constructor(runtime, initialViewport = { width: 800, height: 450 }) {
    this.runtime = runtime;
    const vp = resolveSafeViewport(runtime, initialViewport);
    this.handle = runtime.withScratch((arena) => {
      const vpPtr = arena.writeViewport(vp);
      const outPtr = arena.alloc(4, 4);
      const status = runtime.exports._CpFrameListCreate(vpPtr, outPtr);
      runtime.checkStatus(status, "CpFrameListCreate");
      return runtime.exports.HEAPU32[outPtr >> 2];
    });
    const capturedHandle = this.handle;
    registerNativeFinalizer(this, () => {
      runtime.exports._CpFrameListDestroy(capturedHandle);
    });
  }
  get rawHandle() {
    if (this.handle === 0) {
      throw new Error("FrameList has already been destroyed.");
    }
    return this.handle;
  }
  reserve(commandCapacity, pointCapacity, textCapacity) {
    const status = this.runtime.exports._CpFrameListReserve(
      this.rawHandle,
      commandCapacity,
      pointCapacity,
      textCapacity
    );
    this.runtime.checkStatus(status, "CpFrameListReserve");
    return this;
  }
  reset(viewport) {
    const vp = resolveSafeViewport(this.runtime, viewport);
    this.runtime.withScratch((arena) => {
      const vpPtr = arena.writeViewport(vp);
      const status = this.runtime.exports._CpFrameListReset(this.rawHandle, vpPtr);
      this.runtime.checkStatus(status, "CpFrameListReset");
    });
    return this;
  }
  getBufferView() {
    const rt = this.runtime;
    const h = this.rawHandle;
    return rt.withScratch((arena) => {
      const slots = arena.alloc(24, 4);
      rt.checkStatus(
        rt.exports._CpFrameListGetCommands(h, slots, slots + 4),
        "CpFrameListGetCommands"
      );
      rt.checkStatus(
        rt.exports._CpFrameListGetPointArena(h, slots + 8, slots + 12),
        "CpFrameListGetPointArena"
      );
      rt.checkStatus(
        rt.exports._CpFrameListGetTextArena(h, slots + 16, slots + 20),
        "CpFrameListGetTextArena"
      );
      const u32 = rt.exports.HEAPU32;
      const base = slots >> 2;
      const rawIdx = rt.exports._CpFrameListGetFrameIndex(h);
      return {
        commandsPtr: u32[base],
        commandCount: u32[base + 1],
        pointArenaPtr: u32[base + 2],
        pointCount: u32[base + 3],
        textArenaPtr: u32[base + 4],
        textByteLength: u32[base + 5],
        frameIndex: typeof rawIdx === "bigint" ? Number(rawIdx) : rawIdx
      };
    });
  }
  get commandStrideBytes() {
    return this.runtime.layout[LayoutIdx.SIZE_DRAW_COMMAND];
  }
  destroy() {
    if (this.handle !== 0) {
      unregisterNativeFinalizer(this);
      this.runtime.exports._CpFrameListDestroy(this.handle);
      this.handle = 0;
    }
  }
  [Symbol.dispose]() {
    this.destroy();
  }
};

// src/canvas_renderer.ts
var MAX_COLOR_CACHE_SIZE = 512;
var DASH_SOLID = [];
var DASH_DASHED = [6, 4];
var DASH_DOTTED = [2, 3];
function getDevicePixelRatio() {
  const raw = globalThis.devicePixelRatio;
  return typeof raw === "number" && Number.isFinite(raw) && raw > 0 ? raw : 1;
}
function isHtmlCanvas(canvas) {
  return typeof HTMLCanvasElement !== "undefined" && canvas instanceof HTMLCanvasElement;
}
var Canvas2DRenderer = class {
  runtime;
  textDecoder = new TextDecoder("utf-8");
  colorCache = /* @__PURE__ */ new Map();
  cachedBuffer = null;
  cachedView = null;
  // Layout offsets cached once from the authoritative wasm32 runtime layout table
  offCmdPayload;
  offLineStroke;
  offRectFill;
  offRectStroke;
  offCircleRadius;
  offCircleFill;
  offCircleStroke;
  offPolyCount;
  offPolyStroke;
  offPolygonCount;
  offPolygonFill;
  offPolygonStroke;
  offArcInnerR;
  offArcOuterR;
  offArcStartRad;
  offArcSweepRad;
  offArcFill;
  offArcStroke;
  offTextOffset;
  offTextLength;
  offTextFontPt;
  offTextColor;
  offTextAlign;
  offTextBaseline;
  offTextRotation;
  offStrokeWidth;
  offStrokeDash;
  constructor(runtime) {
    this.runtime = runtime;
    const L = runtime.layout;
    this.offCmdPayload = L[LayoutIdx.OFF_CMD_PAYLOAD];
    this.offLineStroke = L[LayoutIdx.OFF_LINE_STROKE];
    this.offRectFill = L[LayoutIdx.OFF_RECT_FILL];
    this.offRectStroke = L[LayoutIdx.OFF_RECT_STROKE];
    this.offCircleRadius = L[LayoutIdx.OFF_CIRCLE_RADIUS];
    this.offCircleFill = L[LayoutIdx.OFF_CIRCLE_FILL];
    this.offCircleStroke = L[LayoutIdx.OFF_CIRCLE_STROKE];
    this.offPolyCount = L[LayoutIdx.OFF_POLYLINE_COUNT];
    this.offPolyStroke = L[LayoutIdx.OFF_POLYLINE_STROKE];
    this.offPolygonCount = L[LayoutIdx.OFF_POLYGON_COUNT];
    this.offPolygonFill = L[LayoutIdx.OFF_POLYGON_FILL];
    this.offPolygonStroke = L[LayoutIdx.OFF_POLYGON_STROKE];
    this.offArcInnerR = L[LayoutIdx.OFF_ARC_INNER_R];
    this.offArcOuterR = L[LayoutIdx.OFF_ARC_OUTER_R];
    this.offArcStartRad = L[LayoutIdx.OFF_ARC_START_RAD];
    this.offArcSweepRad = L[LayoutIdx.OFF_ARC_SWEEP_RAD];
    this.offArcFill = L[LayoutIdx.OFF_ARC_FILL];
    this.offArcStroke = L[LayoutIdx.OFF_ARC_STROKE];
    this.offTextOffset = L[LayoutIdx.OFF_TEXT_OFFSET];
    this.offTextLength = L[LayoutIdx.OFF_TEXT_LENGTH];
    this.offTextFontPt = L[LayoutIdx.OFF_TEXT_FONT_PT];
    this.offTextColor = L[LayoutIdx.OFF_TEXT_COLOR];
    this.offTextAlign = L[LayoutIdx.OFF_TEXT_ALIGN];
    this.offTextBaseline = L[LayoutIdx.OFF_TEXT_BASELINE];
    this.offTextRotation = L[LayoutIdx.OFF_TEXT_ROTATION];
    this.offStrokeWidth = L[LayoutIdx.OFF_STROKE_WIDTH];
    this.offStrokeDash = L[LayoutIdx.OFF_STROKE_DASH];
  }
  syncCanvasSize(canvas, dprOverride) {
    const dpr = Math.max(1, dprOverride ?? getDevicePixelRatio());
    let cssWidth;
    let cssHeight;
    if (isHtmlCanvas(canvas)) {
      const rect = canvas.getBoundingClientRect();
      cssWidth = Math.max(1, Math.floor(rect.width || canvas.clientWidth || 800));
      cssHeight = Math.max(1, Math.floor(rect.height || canvas.clientHeight || 450));
    } else {
      cssWidth = Math.max(1, Math.floor(canvas.width / dpr) || 800);
      cssHeight = Math.max(1, Math.floor(canvas.height / dpr) || 450);
    }
    const targetW = Math.round(cssWidth * dpr);
    const targetH = Math.round(cssHeight * dpr);
    if (canvas.width !== targetW || canvas.height !== targetH) {
      canvas.width = targetW;
      canvas.height = targetH;
    }
    return { width: cssWidth, height: cssHeight };
  }
  renderFrameList(canvas, frameList, cssWidth, cssHeight, dprOverride) {
    const ctx = canvas.getContext("2d");
    if (!ctx) {
      throw new Error("Failed to acquire 2D rendering context from canvas.");
    }
    const dpr = Math.max(1, dprOverride ?? getDevicePixelRatio());
    const measured = cssWidth !== void 0 && cssHeight !== void 0 ? { width: cssWidth, height: cssHeight } : this.syncCanvasSize(canvas, dpr);
    ctx.save();
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    const buf = frameList.getBufferView();
    if (buf.commandCount === 0 || buf.commandsPtr === 0) {
      ctx.restore();
      return;
    }
    const stride = frameList.commandStrideBytes;
    const heapU8 = this.runtime.exports.HEAPU8;
    const heapF64 = this.runtime.exports.HEAPF64;
    const view = this.getDataView(heapU8);
    const pointArenaBaseF64 = buf.pointArenaPtr >> 3;
    let clipDepth = 0;
    let lastFill = "";
    let lastStroke = "";
    let lastLineWidth = -1;
    let lastDash = 0 /* SOLID */;
    let lastFont = "";
    const setFill = (css) => {
      if (css !== lastFill) {
        ctx.fillStyle = css;
        lastFill = css;
      }
    };
    const applyFill = (fillPtr) => {
      const alpha = view.getUint8(fillPtr + 3);
      const mode = view.getInt32(fillPtr + 4, true);
      if (mode === 0 /* NONE */ || alpha === 0) {
        return false;
      }
      setFill(this.readRgba(view, fillPtr));
      return true;
    };
    const applyStroke = (strokePtr) => {
      const alpha = view.getUint8(strokePtr + 3);
      const width = view.getFloat64(strokePtr + this.offStrokeWidth, true);
      const dash = view.getInt32(strokePtr + this.offStrokeDash, true);
      if (width <= 0 || alpha === 0) {
        return false;
      }
      const css = this.readRgba(view, strokePtr);
      if (css !== lastStroke) {
        ctx.strokeStyle = css;
        lastStroke = css;
      }
      if (width !== lastLineWidth) {
        ctx.lineWidth = width;
        lastLineWidth = width;
      }
      if (dash !== lastDash) {
        ctx.setLineDash(
          dash === 1 /* DASHED */ ? DASH_DASHED : dash === 2 /* DOTTED */ ? DASH_DOTTED : DASH_SOLID
        );
        lastDash = dash;
      }
      return true;
    };
    for (let i = 0; i < buf.commandCount; ++i) {
      const cmdPtr = buf.commandsPtr + i * stride;
      const type = view.getInt32(cmdPtr, true);
      const p = cmdPtr + this.offCmdPayload;
      switch (type) {
        case 0 /* CLEAR */: {
          setFill(this.readRgba(view, p));
          ctx.fillRect(0, 0, measured.width, measured.height);
          break;
        }
        case 1 /* SET_CLIP */: {
          const left = view.getFloat64(p, true);
          const top = view.getFloat64(p + 8, true);
          const width = view.getFloat64(p + 16, true);
          const height = view.getFloat64(p + 24, true);
          ctx.save();
          ++clipDepth;
          ctx.beginPath();
          ctx.rect(left, top, width, height);
          ctx.clip();
          break;
        }
        case 2 /* RESET_CLIP */: {
          if (clipDepth > 0) {
            ctx.restore();
            --clipDepth;
            lastFill = "";
            lastStroke = "";
            lastLineWidth = -1;
            lastDash = 0 /* SOLID */;
            lastFont = "";
          }
          break;
        }
        case 3 /* DRAW_LINE */: {
          const x1 = view.getFloat64(p, true);
          const y1 = view.getFloat64(p + 8, true);
          const x2 = view.getFloat64(p + 16, true);
          const y2 = view.getFloat64(p + 24, true);
          if (applyStroke(p + this.offLineStroke)) {
            ctx.beginPath();
            ctx.moveTo(x1, y1);
            ctx.lineTo(x2, y2);
            ctx.stroke();
          }
          break;
        }
        case 4 /* DRAW_RECT */: {
          const left = view.getFloat64(p, true);
          const top = view.getFloat64(p + 8, true);
          const width = view.getFloat64(p + 16, true);
          const height = view.getFloat64(p + 24, true);
          if (applyFill(p + this.offRectFill)) {
            ctx.fillRect(left, top, width, height);
          }
          if (applyStroke(p + this.offRectStroke)) {
            ctx.strokeRect(left, top, width, height);
          }
          break;
        }
        case 5 /* DRAW_CIRCLE */: {
          const cx = view.getFloat64(p, true);
          const cy = view.getFloat64(p + 8, true);
          const radius = view.getFloat64(p + this.offCircleRadius, true);
          ctx.beginPath();
          ctx.arc(cx, cy, Math.max(0, radius), 0, Math.PI * 2);
          if (applyFill(p + this.offCircleFill)) {
            ctx.fill();
          }
          if (applyStroke(p + this.offCircleStroke)) {
            ctx.stroke();
          }
          break;
        }
        case 6 /* DRAW_POLYLINE */: {
          const ptOffset = view.getUint32(p, true);
          const ptCount = view.getUint32(p + this.offPolyCount, true);
          if (ptCount >= 2 && applyStroke(p + this.offPolyStroke)) {
            this.traceVertices(
              ctx,
              heapF64,
              pointArenaBaseF64,
              buf.pointArenaPtr,
              ptOffset,
              ptCount,
              false
            );
            ctx.stroke();
          }
          break;
        }
        case 7 /* DRAW_POLYGON */: {
          const ptOffset = view.getUint32(p, true);
          const ptCount = view.getUint32(p + this.offPolygonCount, true);
          if (ptCount >= 3) {
            this.traceVertices(
              ctx,
              heapF64,
              pointArenaBaseF64,
              buf.pointArenaPtr,
              ptOffset,
              ptCount,
              true
            );
            if (applyFill(p + this.offPolygonFill)) {
              ctx.fill("evenodd");
            }
            if (applyStroke(p + this.offPolygonStroke)) {
              ctx.stroke();
            }
          }
          break;
        }
        case 8 /* DRAW_ARC_SECTOR */: {
          const cx = view.getFloat64(p, true);
          const cy = view.getFloat64(p + 8, true);
          const innerR = view.getFloat64(p + this.offArcInnerR, true);
          const outerR = view.getFloat64(p + this.offArcOuterR, true);
          const startRad = view.getFloat64(p + this.offArcStartRad, true);
          const sweepRad = view.getFloat64(p + this.offArcSweepRad, true);
          const endRad = startRad + sweepRad;
          const ccw = sweepRad < 0;
          ctx.beginPath();
          if (innerR > 0) {
            ctx.arc(cx, cy, outerR, startRad, endRad, ccw);
            ctx.arc(cx, cy, innerR, endRad, startRad, !ccw);
          } else {
            ctx.moveTo(cx, cy);
            ctx.arc(cx, cy, outerR, startRad, endRad, ccw);
          }
          ctx.closePath();
          if (applyFill(p + this.offArcFill)) {
            ctx.fill("evenodd");
          }
          if (applyStroke(p + this.offArcStroke)) {
            ctx.stroke();
          }
          break;
        }
        case 9 /* DRAW_TEXT */: {
          const ax = view.getFloat64(p, true);
          const ay = view.getFloat64(p + 8, true);
          const textOffset = view.getUint32(p + this.offTextOffset, true);
          const textLength = view.getUint32(p + this.offTextLength, true);
          const fontSizePt = view.getFloat64(p + this.offTextFontPt, true);
          const colorCss = this.readRgba(view, p + this.offTextColor);
          const align = view.getInt32(p + this.offTextAlign, true);
          const baseline = view.getInt32(
            p + this.offTextBaseline,
            true
          );
          const rotationDeg = view.getFloat64(p + this.offTextRotation, true);
          if (textLength === 0 || buf.textArenaPtr === 0) {
            break;
          }
          const startByte = buf.textArenaPtr + textOffset;
          const slice = heapU8.subarray(startByte, startByte + textLength);
          const textBytes = typeof SharedArrayBuffer !== "undefined" && heapU8.buffer instanceof SharedArrayBuffer ? new Uint8Array(slice) : slice;
          const label = this.textDecoder.decode(textBytes);
          const fontSizePx = fontSizePt * (96 / 72);
          const fontSpec = `500 ${fontSizePx.toFixed(2)}px system-ui, -apple-system, sans-serif`;
          if (rotationDeg !== 0) {
            ctx.save();
            ctx.translate(ax, ay);
            ctx.rotate(rotationDeg * Math.PI / 180);
            ctx.font = fontSpec;
            ctx.fillStyle = colorCss;
            ctx.textAlign = this.mapTextAlign(align);
            ctx.textBaseline = this.mapTextBaseline(baseline);
            ctx.fillText(label, 0, 0);
            ctx.restore();
            lastFill = "";
            lastFont = "";
          } else {
            if (fontSpec !== lastFont) {
              ctx.font = fontSpec;
              lastFont = fontSpec;
            }
            setFill(colorCss);
            ctx.textAlign = this.mapTextAlign(align);
            ctx.textBaseline = this.mapTextBaseline(baseline);
            ctx.fillText(label, ax, ay);
          }
          break;
        }
        default:
          break;
      }
    }
    while (clipDepth > 0) {
      ctx.restore();
      --clipDepth;
    }
    ctx.restore();
  }
  getDataView(heapU8) {
    if (this.cachedBuffer !== heapU8.buffer || this.cachedView === null) {
      this.cachedBuffer = heapU8.buffer;
      this.cachedView = new DataView(heapU8.buffer, heapU8.byteOffset, heapU8.byteLength);
    }
    return this.cachedView;
  }
  traceVertices(ctx, heapF64, pointArenaBaseF64, pointArenaPtr, pointOffset, pointCount, closePath) {
    if (pointArenaPtr === 0 || pointCount === 0) {
      return;
    }
    ctx.beginPath();
    const startIdx = pointArenaBaseF64 + pointOffset * 2;
    ctx.moveTo(heapF64[startIdx], heapF64[startIdx + 1]);
    for (let i = 1; i < pointCount; ++i) {
      const idx = startIdx + i * 2;
      ctx.lineTo(heapF64[idx], heapF64[idx + 1]);
    }
    if (closePath) {
      ctx.closePath();
    }
  }
  readRgba(view, ptr) {
    const packed = view.getUint32(ptr, true);
    const cached = this.colorCache.get(packed);
    if (cached !== void 0) {
      return cached;
    }
    const r = packed & 255;
    const g = packed >>> 8 & 255;
    const b = packed >>> 16 & 255;
    const aByte = packed >>> 24 & 255;
    const css = aByte === 255 ? `rgb(${r},${g},${b})` : `rgba(${r},${g},${b},${(aByte / 255).toFixed(4)})`;
    if (this.colorCache.size >= MAX_COLOR_CACHE_SIZE) {
      this.colorCache.clear();
    }
    this.colorCache.set(packed, css);
    return css;
  }
  mapTextAlign(align) {
    switch (align) {
      case 1 /* CENTER */:
        return "center";
      case 2 /* RIGHT */:
        return "right";
      case 0 /* LEFT */:
      default:
        return "left";
    }
  }
  mapTextBaseline(baseline) {
    switch (baseline) {
      case 0 /* TOP */:
        return "top";
      case 2 /* BOTTOM */:
        return "bottom";
      case 1 /* MIDDLE */:
      default:
        return "middle";
    }
  }
};

// src/exporter.ts
var utf8Decoder = new TextDecoder("utf-8");
function readAndDestroyExportBuffer(runtime, bufHandle) {
  try {
    const ptr = runtime.exports._CpExportBufferGetData(bufHandle);
    const size = runtime.exports._CpExportBufferGetSize(bufHandle);
    if (ptr === 0 || size === 0) {
      return new Uint8Array(0);
    }
    return runtime.exports.HEAPU8.slice(ptr, ptr + size);
  } finally {
    runtime.exports._CpExportBufferDestroy(bufHandle);
  }
}
var FontFace = class _FontFace {
  runtime;
  handle;
  constructor(runtime, handle) {
    this.runtime = runtime;
    this.handle = handle;
    const capturedHandle = handle;
    registerNativeFinalizer(this, () => {
      runtime.exports._CpFontFaceDestroy(capturedHandle);
    });
  }
  static fromBytes(runtime, ttfBytes) {
    const handle = runtime.withScratch((arena) => {
      const bytesPtr = arena.alloc(Math.max(ttfBytes.byteLength, 1), 8);
      if (ttfBytes.byteLength > 0) {
        runtime.exports.HEAPU8.set(ttfBytes, bytesPtr);
      }
      const outPtr = arena.alloc(4, 4);
      const status = runtime.exports._CpFontFaceCreateFromMemory(
        bytesPtr,
        ttfBytes.byteLength,
        outPtr
      );
      runtime.checkStatus(status, "CpFontFaceCreateFromMemory");
      return runtime.exports.HEAPU32[outPtr >> 2];
    });
    return new _FontFace(runtime, handle);
  }
  get rawHandle() {
    if (this.handle === 0) {
      throw new Error("FontFace has already been destroyed.");
    }
    return this.handle;
  }
  destroy() {
    if (this.handle !== 0) {
      unregisterNativeFinalizer(this);
      this.runtime.exports._CpFontFaceDestroy(this.handle);
      this.handle = 0;
    }
  }
  [Symbol.dispose]() {
    this.destroy();
  }
};
function exportFrameToSvg(frame, options) {
  const rt = frame.runtime;
  const bufHandle = rt.withScratch((arena) => {
    const optPtr = options ? rt.writeExportOptions(arena, options) : 0;
    const outPtr = arena.alloc(4, 4);
    const status = rt.exports._CpExportFrameToSvg(frame.rawHandle, optPtr, outPtr);
    rt.checkStatus(status, "CpExportFrameToSvg");
    return rt.exports.HEAPU32[outPtr >> 2];
  });
  const bytes = readAndDestroyExportBuffer(rt, bufHandle);
  return utf8Decoder.decode(bytes);
}
function exportFrameToPdf(frame, options) {
  const rt = frame.runtime;
  const bufHandle = rt.withScratch((arena) => {
    const optPtr = options ? rt.writeExportOptions(arena, options) : 0;
    const outPtr = arena.alloc(4, 4);
    const status = rt.exports._CpExportFrameToPdf(frame.rawHandle, optPtr, outPtr);
    rt.checkStatus(status, "CpExportFrameToPdf");
    return rt.exports.HEAPU32[outPtr >> 2];
  });
  return readAndDestroyExportBuffer(rt, bufHandle);
}
function exportFrameToPng(frame, options) {
  const rt = frame.runtime;
  const bufHandle = rt.withScratch((arena) => {
    const optPtr = options ? rt.writeExportOptions(arena, options) : 0;
    const outPtr = arena.alloc(4, 4);
    const status = rt.exports._CpExportFrameToPng(frame.rawHandle, optPtr, outPtr);
    rt.checkStatus(status, "CpExportFrameToPng");
    return rt.exports.HEAPU32[outPtr >> 2];
  });
  return readAndDestroyExportBuffer(rt, bufHandle);
}
var PdfDocument = class {
  runtime;
  handle;
  constructor(runtime, options) {
    this.runtime = runtime;
    this.handle = runtime.withScratch((arena) => {
      const optPtr = options ? runtime.writeExportOptions(arena, options) : 0;
      const outPtr = arena.alloc(4, 4);
      const status = runtime.exports._CpPdfDocumentCreate(optPtr, outPtr);
      runtime.checkStatus(status, "CpPdfDocumentCreate");
      return runtime.exports.HEAPU32[outPtr >> 2];
    });
    const capturedHandle = this.handle;
    registerNativeFinalizer(this, () => {
      runtime.exports._CpPdfDocumentDestroy(capturedHandle);
    });
  }
  get rawHandle() {
    if (this.handle === 0) {
      throw new Error("PdfDocument has already been destroyed.");
    }
    return this.handle;
  }
  addFrame(frame) {
    const status = this.runtime.exports._CpPdfDocumentAddFrame(this.rawHandle, frame.rawHandle);
    this.runtime.checkStatus(status, "CpPdfDocumentAddFrame");
    return this;
  }
  finalize() {
    const bufHandle = this.runtime.withScratch((arena) => {
      const outPtr = arena.alloc(4, 4);
      const status = this.runtime.exports._CpPdfDocumentFinalize(this.rawHandle, outPtr);
      this.runtime.checkStatus(status, "CpPdfDocumentFinalize");
      return this.runtime.exports.HEAPU32[outPtr >> 2];
    });
    return readAndDestroyExportBuffer(this.runtime, bufHandle);
  }
  destroy() {
    if (this.handle !== 0) {
      unregisterNativeFinalizer(this);
      this.runtime.exports._CpPdfDocumentDestroy(this.handle);
      this.handle = 0;
    }
  }
  [Symbol.dispose]() {
    this.destroy();
  }
};

// src/chart_base.ts
var ChartBase = class {
  runtime;
  handle;
  ownedFrameList = null;
  ownedRenderer = null;
  constructor(runtime, handle) {
    this.runtime = runtime;
    this.handle = handle;
    const capturedHandle = handle;
    registerNativeFinalizer(this, () => {
      runtime.exports._CpChartDestroy(capturedHandle);
    });
  }
  get rawHandle() {
    if (this.handle === 0) {
      throw new Error("Chart instance has already been destroyed.");
    }
    return this.handle;
  }
  getType() {
    return this.runtime.withScratch((arena) => {
      const outPtr = arena.alloc(4, 4);
      const status = this.runtime.exports._CpChartGetType(this.rawHandle, outPtr);
      this.runtime.checkStatus(status, "CpChartGetType");
      return this.runtime.exports.HEAPU32[outPtr >> 2];
    });
  }
  hasCartesianAxes() {
    return this.runtime.withScratch((arena) => {
      const outPtr = arena.alloc(4, 4);
      const status = this.runtime.exports._CpChartHasCartesianAxes(this.rawHandle, outPtr);
      this.runtime.checkStatus(status, "CpChartHasCartesianAxes");
      return this.runtime.exports.HEAPU8[outPtr] !== 0;
    });
  }
  setLegendItemVisible(itemIdx, visible) {
    const status = this.runtime.exports._CpChartSetLegendItemVisible(
      this.rawHandle,
      itemIdx,
      visible ? 1 : 0
    );
    this.runtime.checkStatus(status, "CpChartSetLegendItemVisible");
    return this;
  }
  setConfig(config) {
    this.runtime.withScratch((arena) => {
      const cfgPtr = this.runtime.writeChartConfig(arena, config);
      const status = this.runtime.exports._CpChartSetConfig(this.rawHandle, cfgPtr);
      this.runtime.checkStatus(status, "CpChartSetConfig");
    });
    return this;
  }
  setHoverOverlay(overlay) {
    const L = this.runtime.layout;
    this.runtime.withScratch((arena) => {
      const ovPtr = arena.zero(L[LayoutIdx.SIZE_HOVER_OVERLAY], 8);
      const textPtr = overlay.readoutText !== void 0 ? arena.writeUtf8(overlay.readoutText) : 0;
      const u8 = this.runtime.exports.HEAPU8;
      const u32 = this.runtime.exports.HEAPU32;
      const f64 = this.runtime.exports.HEAPF64;
      u8[ovPtr + L[LayoutIdx.OFF_HOVER_ACTIVE]] = overlay.active ? 1 : 0;
      const cursorIdx = ovPtr + L[LayoutIdx.OFF_HOVER_CURSOR] >> 3;
      f64[cursorIdx] = overlay.cursorPos.x;
      f64[cursorIdx + 1] = overlay.cursorPos.y;
      u32[ovPtr + L[LayoutIdx.OFF_HOVER_TEXT] >> 2] = textPtr;
      const status = this.runtime.exports._CpChartSetHoverOverlay(this.rawHandle, ovPtr);
      this.runtime.checkStatus(status, "CpChartSetHoverOverlay");
    });
    return this;
  }
  clearHoverOverlay() {
    const status = this.runtime.exports._CpChartClearHoverOverlay(this.rawHandle);
    this.runtime.checkStatus(status, "CpChartClearHoverOverlay");
    return this;
  }
  getPrimaryDataBounds() {
    const L = this.runtime.layout;
    return this.runtime.withScratch((arena) => {
      const hasPtr = arena.alloc(4, 4);
      const boundsPtr = arena.alloc(L[LayoutIdx.SIZE_DATA_BOUNDS], 8);
      const status = this.runtime.exports._CpChartGetPrimaryDataBounds(
        this.rawHandle,
        hasPtr,
        boundsPtr
      );
      this.runtime.checkStatus(status, "CpChartGetPrimaryDataBounds");
      if (this.runtime.exports.HEAPU8[hasPtr] === 0) {
        return null;
      }
      const f64 = this.runtime.exports.HEAPF64;
      const idx = boundsPtr >> 3;
      return {
        minX: f64[idx],
        maxX: f64[idx + 1],
        minY: f64[idx + 2],
        maxY: f64[idx + 3]
      };
    });
  }
  clearData() {
    const status = this.runtime.exports._CpChartClearData(this.rawHandle);
    this.runtime.checkStatus(status, "CpChartClearData");
    return this;
  }
  ensureOwnedFrameList(viewport) {
    if (this.ownedFrameList === null) {
      this.ownedFrameList = new FrameList(this.runtime, viewport).reserve(128, 512, 1024);
    }
    return this.ownedFrameList;
  }
  ensureOwnedRenderer() {
    if (this.ownedRenderer === null) {
      this.ownedRenderer = new Canvas2DRenderer(this.runtime);
    }
    return this.ownedRenderer;
  }
  buildFrame(viewport, targetFrameList) {
    const frameList = targetFrameList ?? this.ensureOwnedFrameList(viewport);
    const vp = resolveSafeViewport(this.runtime, viewport);
    this.runtime.withScratch((arena) => {
      const vpPtr = arena.writeViewport(vp);
      const status = this.runtime.exports._CpChartBuildFrame(
        this.rawHandle,
        vpPtr,
        frameList.rawHandle
      );
      this.runtime.checkStatus(status, "CpChartBuildFrame");
    });
    return frameList;
  }
  exportSvg(viewport, options) {
    const frame = this.buildFrame(viewport);
    return exportFrameToSvg(frame, options);
  }
  exportPdf(viewport, options) {
    const frame = this.buildFrame(viewport);
    return exportFrameToPdf(frame, options);
  }
  exportPng(viewport, options) {
    const frame = this.buildFrame(viewport);
    return exportFrameToPng(frame, options);
  }
  computeLegendItems(viewport) {
    const L = this.runtime.layout;
    const itemSize = L[LayoutIdx.SIZE_LEGEND_ITEM];
    const vp = resolveSafeViewport(this.runtime, viewport);
    return this.runtime.withScratch((arena) => {
      const vpPtr = arena.writeViewport(vp);
      const countPtr = arena.alloc(4, 4);
      const qStatus = this.runtime.exports._CpChartComputeLegendItems(
        this.rawHandle,
        vpPtr,
        0,
        0,
        countPtr
      );
      if (qStatus !== 0 /* OK */ && qStatus !== 10 /* BUFFER_TOO_SMALL */) {
        this.runtime.checkStatus(qStatus, "CpChartComputeLegendItems");
      }
      const count = this.runtime.exports.HEAPU32[countPtr >> 2];
      if (count === 0) {
        return [];
      }
      const itemsPtr = arena.alloc(count * itemSize, 8);
      const fStatus = this.runtime.exports._CpChartComputeLegendItems(
        this.rawHandle,
        vpPtr,
        itemsPtr,
        count,
        countPtr
      );
      this.runtime.checkStatus(fStatus, "CpChartComputeLegendItems");
      const u8 = this.runtime.exports.HEAPU8;
      const u32 = this.runtime.exports.HEAPU32;
      const f64 = this.runtime.exports.HEAPF64;
      const result = [];
      for (let i = 0; i < count; ++i) {
        const base = itemsPtr + i * itemSize;
        const swIdx = base + L[LayoutIdx.OFF_LEGEND_SWATCH] >> 3;
        const hitIdx = base + L[LayoutIdx.OFF_LEGEND_HIT] >> 3;
        const cPtr = base + L[LayoutIdx.OFF_LEGEND_COLOR];
        result.push({
          seriesIdx: u32[base + L[LayoutIdx.OFF_LEGEND_IDX] >> 2],
          swatchRect: {
            left: f64[swIdx],
            top: f64[swIdx + 1],
            width: f64[swIdx + 2],
            height: f64[swIdx + 3]
          },
          hitRect: {
            left: f64[hitIdx],
            top: f64[hitIdx + 1],
            width: f64[hitIdx + 2],
            height: f64[hitIdx + 3]
          },
          color: {
            r: u8[cPtr],
            g: u8[cPtr + 1],
            b: u8[cPtr + 2],
            a: u8[cPtr + 3]
          },
          visible: u8[base + L[LayoutIdx.OFF_LEGEND_VISIBLE]] !== 0
        });
      }
      return result;
    });
  }
  attachInteractiveCanvas(canvas, options = {}) {
    const renderer = this.ensureOwnedRenderer();
    const enableHover = options.enableHover ?? true;
    const enableLegendToggle = options.enableLegendToggle ?? true;
    let currentViewport = { width: 800, height: 450 };
    let disposed = false;
    let pendingRafId = null;
    const renderNow = () => {
      pendingRafId = null;
      if (disposed || this.handle === 0) {
        return;
      }
      const { width, height } = renderer.syncCanvasSize(canvas);
      currentViewport = { width, height };
      try {
        const frameList = this.buildFrame(currentViewport);
        renderer.renderFrameList(canvas, frameList, width, height);
      } catch (err) {
        if (err?.status === 5 /* EMPTY_DATA */) {
          const ctx = canvas.getContext("2d");
          ctx?.clearRect(0, 0, canvas.width, canvas.height);
        } else {
          throw err;
        }
      }
      options.onAfterRender?.();
    };
    const scheduleRender = () => {
      if (disposed || this.handle === 0) {
        return;
      }
      if (typeof requestAnimationFrame === "function") {
        if (pendingRafId === null) {
          pendingRafId = requestAnimationFrame(renderNow);
        }
      } else {
        renderNow();
      }
    };
    let hoverActive = false;
    const onPointerMove = (evt) => {
      if (!enableHover || disposed || this.handle === 0) {
        return;
      }
      const rect = canvas.getBoundingClientRect();
      const cursor = {
        x: evt.clientX - rect.left,
        y: evt.clientY - rect.top
      };
      const readoutText = options.formatHoverReadout?.(cursor);
      if (!this.hasCartesianAxes() && readoutText === void 0) {
        if (hoverActive) {
          hoverActive = false;
          this.clearHoverOverlay();
          scheduleRender();
        }
        return;
      }
      hoverActive = true;
      this.setHoverOverlay({
        active: true,
        cursorPos: cursor,
        ...readoutText !== void 0 ? { readoutText } : {}
      });
      scheduleRender();
    };
    const onPointerLeave = () => {
      if (!enableHover || disposed || this.handle === 0) {
        return;
      }
      if (!hoverActive && !this.hasCartesianAxes()) {
        return;
      }
      hoverActive = false;
      this.clearHoverOverlay();
      scheduleRender();
    };
    const onClick = (evt) => {
      if (!enableLegendToggle || disposed || this.handle === 0) {
        return;
      }
      const rect = canvas.getBoundingClientRect();
      const px = evt.clientX - rect.left;
      const py = evt.clientY - rect.top;
      const items = this.computeLegendItems(currentViewport);
      for (const item of items) {
        const hr = item.hitRect;
        if (px >= hr.left && px <= hr.left + hr.width && py >= hr.top && py <= hr.top + hr.height) {
          const nextVisible = !item.visible;
          if (options.onLegendClick) {
            options.onLegendClick(item.seriesIdx, nextVisible);
          } else {
            const st = this.runtime.exports._CpChartSetLegendItemVisible(
              this.rawHandle,
              item.seriesIdx,
              nextVisible ? 1 : 0
            );
            if (st !== 0 /* OK */ && st !== 2 /* INVALID_ARGUMENT */) {
              this.runtime.checkStatus(st, "CpChartSetLegendItemVisible");
            }
          }
          scheduleRender();
          break;
        }
      }
    };
    const observer = typeof ResizeObserver !== "undefined" ? new ResizeObserver(() => {
      scheduleRender();
    }) : null;
    observer?.observe(canvas);
    let dprMedia = null;
    const bindDprListener = () => {
      if (typeof matchMedia !== "function") {
        return;
      }
      const dpr = globalThis.devicePixelRatio ?? 1;
      dprMedia = matchMedia(`(resolution: ${dpr}dppx)`);
      const onDprChange = () => {
        if (disposed) {
          return;
        }
        scheduleRender();
        bindDprListener();
      };
      dprMedia.addEventListener("change", onDprChange, { once: true });
    };
    bindDprListener();
    if (enableHover) {
      canvas.addEventListener("pointermove", onPointerMove, { passive: true });
      canvas.addEventListener("pointerleave", onPointerLeave, { passive: true });
    }
    if (enableLegendToggle) {
      canvas.addEventListener("click", onClick);
    }
    renderNow();
    return {
      rerender: renderNow,
      dispose: () => {
        if (disposed) {
          return;
        }
        disposed = true;
        if (pendingRafId !== null && typeof cancelAnimationFrame === "function") {
          cancelAnimationFrame(pendingRafId);
          pendingRafId = null;
        }
        observer?.disconnect();
        dprMedia = null;
        canvas.removeEventListener("pointermove", onPointerMove);
        canvas.removeEventListener("pointerleave", onPointerLeave);
        canvas.removeEventListener("click", onClick);
      }
    };
  }
  destroy() {
    if (this.ownedFrameList !== null) {
      this.ownedFrameList.destroy();
      this.ownedFrameList = null;
    }
    this.ownedRenderer = null;
    if (this.handle !== 0) {
      unregisterNativeFinalizer(this);
      this.runtime.exports._CpChartDestroy(this.handle);
      this.handle = 0;
    }
  }
  [Symbol.dispose]() {
    this.destroy();
  }
};

// src/charts.ts
function allocHandle(runtime, fn, context) {
  return runtime.withScratch((arena) => {
    const outPtr = arena.alloc(4, 4);
    const status = fn(arena, outPtr);
    runtime.checkStatus(status, context);
    return runtime.exports.HEAPU32[outPtr >> 2];
  });
}
function writeLineSeriesSpec(arena, rt, spec) {
  const L = rt.layout;
  const ptr = arena.zero(L[LayoutIdx.SIZE_LINE_SPEC], 8);
  const namePtr = spec.name !== void 0 ? arena.writeUtf8(spec.name) : 0;
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const u32 = rt.exports.HEAPU32;
  const f64 = rt.exports.HEAPF64;
  u32[ptr >> 2] = namePtr;
  if (spec.color !== void 0) {
    u8[ptr + L[LayoutIdx.OFF_LINE_HAS_COLOR]] = 1;
    rt.writeRgba(ptr + L[LayoutIdx.OFF_LINE_COLOR], spec.color);
  }
  i32[ptr + L[LayoutIdx.OFF_LINE_MODE] >> 2] = spec.mode ?? 0 /* LINE_ONLY */;
  i32[ptr + L[LayoutIdx.OFF_LINE_DASH] >> 2] = spec.dashStyle ?? 0 /* SOLID */;
  f64[ptr + L[LayoutIdx.OFF_LINE_WIDTH] >> 3] = spec.lineWidth ?? 0;
  u8[ptr + L[LayoutIdx.OFF_LINE_MARKERS]] = spec.showMarkers ? 1 : 0;
  u8[ptr + L[LayoutIdx.OFF_LINE_VISIBLE]] = spec.visible ?? true ? 1 : 0;
  i32[ptr + L[LayoutIdx.OFF_LINE_DECIM] >> 2] = spec.decimation ?? 1 /* LTTB */;
  u32[ptr + L[LayoutIdx.OFF_LINE_MAX_PTS] >> 2] = spec.maxRenderPoints ?? 4e3;
  u32[ptr + L[LayoutIdx.OFF_LINE_MAX_RETAINED] >> 2] = spec.maxRetainedSamples ?? 65536;
  return ptr;
}
function writeScatterSeriesSpec(arena, rt, spec) {
  const L = rt.layout;
  const ptr = arena.zero(L[LayoutIdx.SIZE_SCATTER_SPEC], 8);
  const namePtr = spec.name !== void 0 ? arena.writeUtf8(spec.name) : 0;
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const u32 = rt.exports.HEAPU32;
  const f64 = rt.exports.HEAPF64;
  u32[ptr >> 2] = namePtr;
  if (spec.color !== void 0) {
    u8[ptr + L[LayoutIdx.OFF_SCAT_HAS_COLOR]] = 1;
    rt.writeRgba(ptr + L[LayoutIdx.OFF_SCAT_COLOR], spec.color);
  }
  f64[ptr + L[LayoutIdx.OFF_SCAT_RADIUS] >> 3] = spec.pointRadius ?? 4;
  u8[ptr + L[LayoutIdx.OFF_SCAT_ALPHA]] = (spec.fillAlpha ?? 210) & 255;
  u8[ptr + L[LayoutIdx.OFF_SCAT_STEMS]] = spec.showDropStemsIn3d ?? true ? 1 : 0;
  u8[ptr + L[LayoutIdx.OFF_SCAT_VISIBLE]] = spec.visible ?? true ? 1 : 0;
  i32[ptr + L[LayoutIdx.OFF_SCAT_DECIM] >> 2] = spec.decimation ?? 0 /* NONE */;
  u32[ptr + L[LayoutIdx.OFF_SCAT_MAX_PTS] >> 2] = spec.maxRenderPoints ?? 1e4;
  return ptr;
}
function writeBarColumnOptions(arena, rt, options) {
  const L = rt.layout;
  const ptr = arena.zero(L[LayoutIdx.SIZE_BAR_COL_OPTS], 8);
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const f64 = rt.exports.HEAPF64;
  i32[ptr + L[LayoutIdx.OFF_BC_STACK] >> 2] = options?.stackMode ?? 0 /* GROUPED */;
  f64[ptr + L[LayoutIdx.OFF_BC_FILL_RATIO] >> 3] = options?.categoryFillRatio ?? 0.72;
  f64[ptr + L[LayoutIdx.OFF_BC_GAP_RATIO] >> 3] = options?.groupGapRatio ?? 0.14;
  u8[ptr + L[LayoutIdx.OFF_BC_SHOW_CAT]] = options?.showCategoryLabels ?? true ? 1 : 0;
  u8[ptr + L[LayoutIdx.OFF_BC_SHOW_VAL]] = options?.showValueLabels ? 1 : 0;
  return ptr;
}
function writeCategoricalSeriesSpec(arena, rt, spec) {
  const L = rt.layout;
  const ptr = arena.zero(L[LayoutIdx.SIZE_CAT_SPEC], 8);
  const namePtr = spec.name !== void 0 ? arena.writeUtf8(spec.name) : 0;
  const vals = arena.writeFloat64Array(spec.values);
  const u8 = rt.exports.HEAPU8;
  const u32 = rt.exports.HEAPU32;
  u32[ptr >> 2] = namePtr;
  if (spec.color !== void 0) {
    u8[ptr + L[LayoutIdx.OFF_CAT_HAS_COLOR]] = 1;
    rt.writeRgba(ptr + L[LayoutIdx.OFF_CAT_COLOR], spec.color);
  }
  u8[ptr + L[LayoutIdx.OFF_CAT_VISIBLE]] = spec.visible ?? true ? 1 : 0;
  u32[ptr + L[LayoutIdx.OFF_CAT_VALUES] >> 2] = vals.ptr;
  u32[ptr + L[LayoutIdx.OFF_CAT_COUNT] >> 2] = vals.count;
  return ptr;
}
function writeComboLineSeriesSpec(arena, rt, spec) {
  const L = rt.layout;
  const ptr = arena.zero(L[LayoutIdx.SIZE_COMBO_LINE_SPEC], 8);
  const namePtr = spec.name !== void 0 ? arena.writeUtf8(spec.name) : 0;
  const vals = arena.writeFloat64Array(spec.values);
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const u32 = rt.exports.HEAPU32;
  const f64 = rt.exports.HEAPF64;
  u32[ptr >> 2] = namePtr;
  if (spec.color !== void 0) {
    u8[ptr + L[LayoutIdx.OFF_COMBO_HAS_COLOR]] = 1;
    rt.writeRgba(ptr + L[LayoutIdx.OFF_COMBO_COLOR], spec.color);
  }
  i32[ptr + L[LayoutIdx.OFF_COMBO_MODE] >> 2] = spec.mode ?? 0 /* LINE_ONLY */;
  i32[ptr + L[LayoutIdx.OFF_COMBO_DASH] >> 2] = spec.dashStyle ?? 0 /* SOLID */;
  f64[ptr + L[LayoutIdx.OFF_COMBO_WIDTH] >> 3] = spec.lineWidth ?? 0;
  u8[ptr + L[LayoutIdx.OFF_COMBO_MARKERS]] = spec.showMarkers ? 1 : 0;
  u8[ptr + L[LayoutIdx.OFF_COMBO_SEC_Y]] = spec.useSecondaryYAxis ? 1 : 0;
  u8[ptr + L[LayoutIdx.OFF_COMBO_VISIBLE]] = spec.visible ?? true ? 1 : 0;
  u32[ptr + L[LayoutIdx.OFF_COMBO_VALUES] >> 2] = vals.ptr;
  u32[ptr + L[LayoutIdx.OFF_COMBO_COUNT] >> 2] = vals.count;
  return ptr;
}
function writeCandlestickOptions(arena, rt, options) {
  const L = rt.layout;
  const ptr = arena.zero(L[LayoutIdx.SIZE_CANDLE_OPTS], 8);
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const f64 = rt.exports.HEAPF64;
  i32[ptr + L[LayoutIdx.OFF_CND_STYLE] >> 2] = options?.style ?? 0 /* CANDLESTICK */;
  f64[ptr + L[LayoutIdx.OFF_CND_BODY_RATIO] >> 3] = options?.bodyWidthRatio ?? 0.64;
  f64[ptr + L[LayoutIdx.OFF_CND_WICK_PX] >> 3] = options?.wickWidthPx ?? 1.5;
  u8[ptr + L[LayoutIdx.OFF_CND_HOLLOW]] = options?.hollowBullish ? 1 : 0;
  u8[ptr + L[LayoutIdx.OFF_CND_SHOW_CAT]] = options?.showCategoryLabels ?? true ? 1 : 0;
  if (options?.bullishColor !== void 0) {
    u8[ptr + L[LayoutIdx.OFF_CND_HAS_BULL]] = 1;
    rt.writeRgba(ptr + L[LayoutIdx.OFF_CND_BULL_COLOR], options.bullishColor);
  }
  if (options?.bearishColor !== void 0) {
    u8[ptr + L[LayoutIdx.OFF_CND_HAS_BEAR]] = 1;
    rt.writeRgba(ptr + L[LayoutIdx.OFF_CND_BEAR_COLOR], options.bearishColor);
  }
  return ptr;
}
function writeOhlcSampleAt(arena, rt, ptr, sample) {
  const L = rt.layout;
  const labelPtr = sample.label !== void 0 ? arena.writeUtf8(sample.label) : 0;
  const f64 = rt.exports.HEAPF64;
  const u32 = rt.exports.HEAPU32;
  const base = ptr >> 3;
  f64[base] = sample.open;
  f64[base + 1] = sample.high;
  f64[base + 2] = sample.low;
  f64[base + 3] = sample.close;
  u32[ptr + L[LayoutIdx.OFF_OHLC_LABEL] >> 2] = labelPtr;
}
function writePieChartOptions(arena, rt, options) {
  const L = rt.layout;
  const ptr = arena.zero(L[LayoutIdx.SIZE_PIE_OPTS], 8);
  const u8 = rt.exports.HEAPU8;
  const f64 = rt.exports.HEAPF64;
  f64[ptr + L[LayoutIdx.OFF_PIE_INNER_RATIO] >> 3] = options?.innerRadiusRatio ?? 0;
  f64[ptr + L[LayoutIdx.OFF_PIE_START_DEG] >> 3] = options?.startAngleDeg ?? -90;
  f64[ptr + L[LayoutIdx.OFF_PIE_EXPLODE_PX] >> 3] = options?.explodeOffsetPx ?? 12;
  f64[ptr + L[LayoutIdx.OFF_PIE_EXTRUDE_PX] >> 3] = options?.extrudeDepthPx ?? 18;
  u8[ptr + L[LayoutIdx.OFF_PIE_SHOW_LABELS]] = options?.showSliceLabels ?? true ? 1 : 0;
  u8[ptr + L[LayoutIdx.OFF_PIE_SHOW_PCT]] = options?.showPercentages ?? true ? 1 : 0;
  return ptr;
}
function writePieSliceAt(arena, rt, ptr, slice) {
  const L = rt.layout;
  const labelPtr = slice.label !== void 0 ? arena.writeUtf8(slice.label) : 0;
  const u8 = rt.exports.HEAPU8;
  const u32 = rt.exports.HEAPU32;
  const f64 = rt.exports.HEAPF64;
  u32[ptr >> 2] = labelPtr;
  f64[ptr + L[LayoutIdx.OFF_PIE_VALUE] >> 3] = slice.value;
  if (slice.color !== void 0) {
    u8[ptr + L[LayoutIdx.OFF_PIE_HAS_COLOR]] = 1;
    rt.writeRgba(ptr + L[LayoutIdx.OFF_PIE_COLOR], slice.color);
  }
  u8[ptr + L[LayoutIdx.OFF_PIE_EXPLODED]] = slice.exploded ? 1 : 0;
  u8[ptr + L[LayoutIdx.OFF_PIE_VISIBLE]] = slice.visible ?? true ? 1 : 0;
}
function writeHeatmapOptions(arena, rt, options) {
  const L = rt.layout;
  const ptr = arena.zero(L[LayoutIdx.SIZE_HEATMAP_OPTS], 8);
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const f64 = rt.exports.HEAPF64;
  i32[ptr + L[LayoutIdx.OFF_HM_PALETTE] >> 2] = options?.palette ?? 0 /* VIRIDIS */;
  if (options?.minValue !== void 0) {
    u8[ptr + L[LayoutIdx.OFF_HM_HAS_MIN]] = 1;
    f64[ptr + L[LayoutIdx.OFF_HM_MIN_VAL] >> 3] = options.minValue;
  }
  if (options?.maxValue !== void 0) {
    u8[ptr + L[LayoutIdx.OFF_HM_HAS_MAX]] = 1;
    f64[ptr + L[LayoutIdx.OFF_HM_MAX_VAL] >> 3] = options.maxValue;
  }
  f64[ptr + L[LayoutIdx.OFF_HM_GAP_PX] >> 3] = options?.cellGapPx ?? 1;
  u8[ptr + L[LayoutIdx.OFF_HM_SHOW_AXIS]] = options?.showAxisLabels ?? true ? 1 : 0;
  u8[ptr + L[LayoutIdx.OFF_HM_SHOW_CELL]] = options?.showCellValues ? 1 : 0;
  u8[ptr + L[LayoutIdx.OFF_HM_PRECISION]] = (options?.valuePrecision ?? 2) & 255;
  return ptr;
}
function writeHistogramOptions(arena, rt, options) {
  const L = rt.layout;
  const ptr = arena.zero(L[LayoutIdx.SIZE_HIST_OPTS], 8);
  const namePtr = options?.seriesName !== void 0 ? arena.writeUtf8(options.seriesName) : 0;
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const u32 = rt.exports.HEAPU32;
  const f64 = rt.exports.HEAPF64;
  if (options?.seriesName !== void 0) {
    u32[ptr + L[LayoutIdx.OFF_HIST_NAME] >> 2] = namePtr;
  }
  i32[ptr + L[LayoutIdx.OFF_HIST_RULE] >> 2] = options?.binRule ?? 2 /* FREEDMAN_DIACONIS */;
  i32[ptr + L[LayoutIdx.OFF_HIST_NORM] >> 2] = options?.normalization ?? 0 /* COUNT */;
  u32[ptr + L[LayoutIdx.OFF_HIST_FIXED_CNT] >> 2] = options?.fixedBinCount ?? 10;
  u32[ptr + L[LayoutIdx.OFF_HIST_MAX_CNT] >> 2] = options?.maxBinCount ?? 128;
  f64[ptr + L[LayoutIdx.OFF_HIST_GAP_PX] >> 3] = options?.binGapPx ?? 1.5;
  if (options?.color !== void 0) {
    u8[ptr + L[LayoutIdx.OFF_HIST_HAS_COLOR]] = 1;
    rt.writeRgba(ptr + L[LayoutIdx.OFF_HIST_COLOR], options.color);
  }
  u8[ptr + L[LayoutIdx.OFF_HIST_SHOW_LABELS]] = options?.showBinLabels ? 1 : 0;
  return ptr;
}
var LineChart = class extends ChartBase {
  constructor(runtime, config) {
    const handle = allocHandle(
      runtime,
      (arena, outPtr) => {
        const cfgPtr = runtime.writeChartConfig(arena, config);
        return runtime.exports._CpChartLineCreate(cfgPtr, outPtr);
      },
      "CpChartLineCreate"
    );
    super(runtime, handle);
  }
  addSeries(spec, points) {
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
        outIdxPtr
      );
      this.runtime.checkStatus(status, "CpChartLineAddSeries");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
  updateSeriesData(seriesIdx, points) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const pts = arena.writePoints2D(points);
      const status = this.runtime.exports._CpChartLineUpdateSeriesData(
        h,
        seriesIdx,
        pts.ptr,
        pts.count
      );
      this.runtime.checkStatus(status, "CpChartLineUpdateSeriesData");
    });
    return this;
  }
  pushLiveSample(seriesIdx, x, y) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const ptPtr = arena.writePoint2D(x, y);
      const status = this.runtime.exports._CpChartLinePushLiveSample(h, seriesIdx, ptPtr);
      this.runtime.checkStatus(status, "CpChartLinePushLiveSample");
    });
    return this;
  }
  pushLiveSamples(seriesIdx, points) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const pts = arena.writePoints2D(points);
      if (pts.count === 0) return;
      const status = this.runtime.exports._CpChartLinePushLiveSamples(
        h,
        seriesIdx,
        pts.ptr,
        pts.count
      );
      this.runtime.checkStatus(status, "CpChartLinePushLiveSamples");
    });
    return this;
  }
  resetLiveSessionYBounds() {
    const status = this.runtime.exports._CpChartLineResetLiveSessionYBounds(this.rawHandle);
    this.runtime.checkStatus(status, "CpChartLineResetLiveSessionYBounds");
    return this;
  }
  setSeriesVisible(seriesIdx, visible) {
    const status = this.runtime.exports._CpChartLineSetSeriesVisible(
      this.rawHandle,
      seriesIdx,
      visible ? 1 : 0
    );
    this.runtime.checkStatus(status, "CpChartLineSetSeriesVisible");
    return this;
  }
  clearSeries() {
    const status = this.runtime.exports._CpChartLineClearSeries(this.rawHandle);
    this.runtime.checkStatus(status, "CpChartLineClearSeries");
    return this;
  }
  findNearestPoint(viewport, cursorPos, maxRadiusPx = 16) {
    const h = this.rawHandle;
    const vp = resolveSafeViewport(this.runtime, viewport);
    const L = this.runtime.layout;
    return this.runtime.withScratch((arena) => {
      const vpPtr = arena.writeViewport(vp);
      const cursorPtr = arena.writePoint2D(cursorPos.x, cursorPos.y);
      const foundPtr = arena.zero(4, 4);
      const hitPtr = arena.zero(L[LayoutIdx.SIZE_LINE_HIT], 8);
      const status = this.runtime.exports._CpChartLineFindNearestPoint(
        h,
        vpPtr,
        cursorPtr,
        maxRadiusPx,
        foundPtr,
        hitPtr
      );
      this.runtime.checkStatus(status, "CpChartLineFindNearestPoint");
      if (this.runtime.exports.HEAPU8[foundPtr] === 0) {
        return null;
      }
      const u32 = this.runtime.exports.HEAPU32;
      const f64 = this.runtime.exports.HEAPF64;
      const uIdx = hitPtr >> 2;
      const fIdx = hitPtr >> 3;
      return {
        seriesIdx: u32[uIdx],
        sampleIdx: u32[uIdx + 1],
        dataPoint: {
          x: f64[fIdx + 1],
          y: f64[fIdx + 2]
        },
        screenPoint: {
          x: f64[fIdx + 3],
          y: f64[fIdx + 4]
        },
        distanceSq: f64[fIdx + 5]
      };
    });
  }
  toggleLegendItem(seriesIdx, visible) {
    this.setSeriesVisible(seriesIdx, visible);
  }
};
var ScatterChart = class extends ChartBase {
  constructor(runtime, config) {
    const handle = allocHandle(
      runtime,
      (arena, outPtr) => {
        const cfgPtr = runtime.writeChartConfig(arena, config);
        return runtime.exports._CpChartScatterCreate(cfgPtr, outPtr);
      },
      "CpChartScatterCreate"
    );
    super(runtime, handle);
  }
  addSeries(spec, points) {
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
        outIdxPtr
      );
      this.runtime.checkStatus(status, "CpChartScatterAddSeries");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
  updateSeriesData(seriesIdx, points) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const pts = arena.writePoints2D(points);
      const status = this.runtime.exports._CpChartScatterUpdateSeriesData(
        h,
        seriesIdx,
        pts.ptr,
        pts.count
      );
      this.runtime.checkStatus(status, "CpChartScatterUpdateSeriesData");
    });
    return this;
  }
  setSeriesVisible(seriesIdx, visible) {
    const status = this.runtime.exports._CpChartScatterSetSeriesVisible(
      this.rawHandle,
      seriesIdx,
      visible ? 1 : 0
    );
    this.runtime.checkStatus(status, "CpChartScatterSetSeriesVisible");
    return this;
  }
  clearSeries() {
    const status = this.runtime.exports._CpChartScatterClearSeries(this.rawHandle);
    this.runtime.checkStatus(status, "CpChartScatterClearSeries");
    return this;
  }
  toggleLegendItem(seriesIdx, visible) {
    this.setSeriesVisible(seriesIdx, visible);
  }
};
var CategoricalBarColumnBase = class extends ChartBase {
  setOptions(options) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const optsPtr = writeBarColumnOptions(arena, this.runtime, options);
      const status = this.runtime.exports._CpChartBarColumnSetOptions(h, optsPtr);
      this.runtime.checkStatus(status, "CpChartBarColumnSetOptions");
    });
    return this;
  }
  setCategories(categories) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const catsPtr = arena.writeStringArray(categories);
      const status = this.runtime.exports._CpChartCategoricalSetCategories(
        h,
        catsPtr,
        categories.length
      );
      this.runtime.checkStatus(status, "CpChartCategoricalSetCategories");
    });
    return this;
  }
  addSeries(spec) {
    const h = this.rawHandle;
    return this.runtime.withScratch((arena) => {
      const specPtr = writeCategoricalSeriesSpec(arena, this.runtime, spec);
      const outIdxPtr = arena.alloc(4, 4);
      const status = this.runtime.exports._CpChartBarColumnAddSeries(h, specPtr, outIdxPtr);
      this.runtime.checkStatus(status, "CpChartBarColumnAddSeries");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
  updateSeriesValues(seriesIdx, values) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const vals = arena.writeFloat64Array(values);
      const status = this.runtime.exports._CpChartBarColumnUpdateSeriesValues(
        h,
        seriesIdx,
        vals.ptr,
        vals.count
      );
      this.runtime.checkStatus(status, "CpChartBarColumnUpdateSeriesValues");
    });
    return this;
  }
  setSeriesVisible(seriesIdx, visible) {
    const status = this.runtime.exports._CpChartBarColumnSetSeriesVisible(
      this.rawHandle,
      seriesIdx,
      visible ? 1 : 0
    );
    this.runtime.checkStatus(status, "CpChartBarColumnSetSeriesVisible");
    return this;
  }
  toggleLegendItem(seriesIdx, visible) {
    this.setSeriesVisible(seriesIdx, visible);
  }
};
var ColumnChart = class extends CategoricalBarColumnBase {
  constructor(runtime, config, options) {
    const handle = allocHandle(
      runtime,
      (arena, outPtr) => {
        const cfgPtr = runtime.writeChartConfig(arena, config);
        const optsPtr = writeBarColumnOptions(arena, runtime, options);
        return runtime.exports._CpChartColumnCreate(cfgPtr, optsPtr, outPtr);
      },
      "CpChartColumnCreate"
    );
    super(runtime, handle);
  }
};
var BarChart = class extends CategoricalBarColumnBase {
  constructor(runtime, config, options) {
    const handle = allocHandle(
      runtime,
      (arena, outPtr) => {
        const cfgPtr = runtime.writeChartConfig(arena, config);
        const optsPtr = writeBarColumnOptions(arena, runtime, options);
        return runtime.exports._CpChartBarCreate(cfgPtr, optsPtr, outPtr);
      },
      "CpChartBarCreate"
    );
    super(runtime, handle);
  }
};
var ComboChart = class extends ChartBase {
  constructor(runtime, config, columnStackMode = 0 /* GROUPED */) {
    const handle = allocHandle(
      runtime,
      (arena, outPtr) => {
        const cfgPtr = runtime.writeChartConfig(arena, config);
        return runtime.exports._CpChartComboCreate(cfgPtr, columnStackMode, outPtr);
      },
      "CpChartComboCreate"
    );
    super(runtime, handle);
  }
  setCategories(categories) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const catsPtr = arena.writeStringArray(categories);
      const status = this.runtime.exports._CpChartCategoricalSetCategories(
        h,
        catsPtr,
        categories.length
      );
      this.runtime.checkStatus(status, "CpChartCategoricalSetCategories");
    });
    return this;
  }
  addColumnSeries(spec) {
    const h = this.rawHandle;
    return this.runtime.withScratch((arena) => {
      const specPtr = writeCategoricalSeriesSpec(arena, this.runtime, spec);
      const outIdxPtr = arena.alloc(4, 4);
      const status = this.runtime.exports._CpChartComboAddColumnSeries(h, specPtr, outIdxPtr);
      this.runtime.checkStatus(status, "CpChartComboAddColumnSeries");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
  addLineSeries(spec) {
    const h = this.rawHandle;
    return this.runtime.withScratch((arena) => {
      const specPtr = writeComboLineSeriesSpec(arena, this.runtime, spec);
      const outIdxPtr = arena.alloc(4, 4);
      const status = this.runtime.exports._CpChartComboAddLineSeries(h, specPtr, outIdxPtr);
      this.runtime.checkStatus(status, "CpChartComboAddLineSeries");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
};
var CandlestickChart = class extends ChartBase {
  constructor(runtime, config, options) {
    const handle = allocHandle(
      runtime,
      (arena, outPtr) => {
        const cfgPtr = runtime.writeChartConfig(arena, config);
        const optsPtr = writeCandlestickOptions(arena, runtime, options);
        return runtime.exports._CpChartCandlestickCreate(cfgPtr, optsPtr, outPtr);
      },
      "CpChartCandlestickCreate"
    );
    super(runtime, handle);
  }
  setOptions(options) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const optsPtr = writeCandlestickOptions(arena, this.runtime, options);
      const status = this.runtime.exports._CpChartCandlestickSetOptions(h, optsPtr);
      this.runtime.checkStatus(status, "CpChartCandlestickSetOptions");
    });
    return this;
  }
  setSamples(samples) {
    const h = this.rawHandle;
    const sampleSize = this.runtime.layout[LayoutIdx.SIZE_OHLC_SAMPLE];
    this.runtime.withScratch((arena) => {
      const count = samples.length;
      const bufPtr = count > 0 ? arena.zero(count * sampleSize, 8) : 0;
      for (let i = 0; i < count; ++i) {
        writeOhlcSampleAt(arena, this.runtime, bufPtr + i * sampleSize, samples[i]);
      }
      const status = this.runtime.exports._CpChartCandlestickSetSamples(h, bufPtr, count);
      this.runtime.checkStatus(status, "CpChartCandlestickSetSamples");
    });
    return this;
  }
  appendSample(sample) {
    const h = this.rawHandle;
    const sampleSize = this.runtime.layout[LayoutIdx.SIZE_OHLC_SAMPLE];
    this.runtime.withScratch((arena) => {
      const samplePtr = arena.zero(sampleSize, 8);
      writeOhlcSampleAt(arena, this.runtime, samplePtr, sample);
      const status = this.runtime.exports._CpChartCandlestickAppendSample(h, samplePtr);
      this.runtime.checkStatus(status, "CpChartCandlestickAppendSample");
    });
    return this;
  }
  updateLastSample(sample) {
    const h = this.rawHandle;
    const sampleSize = this.runtime.layout[LayoutIdx.SIZE_OHLC_SAMPLE];
    this.runtime.withScratch((arena) => {
      const samplePtr = arena.zero(sampleSize, 8);
      writeOhlcSampleAt(arena, this.runtime, samplePtr, sample);
      const status = this.runtime.exports._CpChartCandlestickUpdateLastSample(h, samplePtr);
      this.runtime.checkStatus(status, "CpChartCandlestickUpdateLastSample");
    });
    return this;
  }
};
var PieChart = class extends ChartBase {
  constructor(runtime, config, options) {
    const handle = allocHandle(
      runtime,
      (arena, outPtr) => {
        const cfgPtr = runtime.writeChartConfig(arena, config);
        const optsPtr = writePieChartOptions(arena, runtime, options);
        return runtime.exports._CpChartPieCreate(cfgPtr, optsPtr, outPtr);
      },
      "CpChartPieCreate"
    );
    super(runtime, handle);
  }
  setOptions(options) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const optsPtr = writePieChartOptions(arena, this.runtime, options);
      const status = this.runtime.exports._CpChartPieSetOptions(h, optsPtr);
      this.runtime.checkStatus(status, "CpChartPieSetOptions");
    });
    return this;
  }
  addSlice(slice) {
    const h = this.rawHandle;
    const sliceSize = this.runtime.layout[LayoutIdx.SIZE_PIE_SLICE_SPEC];
    return this.runtime.withScratch((arena) => {
      const slicePtr = arena.zero(sliceSize, 8);
      writePieSliceAt(arena, this.runtime, slicePtr, slice);
      const outIdxPtr = arena.alloc(4, 4);
      const status = this.runtime.exports._CpChartPieAddSlice(h, slicePtr, outIdxPtr);
      this.runtime.checkStatus(status, "CpChartPieAddSlice");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
  setSlices(slices) {
    const h = this.rawHandle;
    const sliceSize = this.runtime.layout[LayoutIdx.SIZE_PIE_SLICE_SPEC];
    this.runtime.withScratch((arena) => {
      const count = slices.length;
      const bufPtr = count > 0 ? arena.zero(count * sliceSize, 8) : 0;
      for (let i = 0; i < count; ++i) {
        writePieSliceAt(arena, this.runtime, bufPtr + i * sliceSize, slices[i]);
      }
      const status = this.runtime.exports._CpChartPieSetSlices(h, bufPtr, count);
      this.runtime.checkStatus(status, "CpChartPieSetSlices");
    });
    return this;
  }
  setSliceVisible(sliceIdx, visible) {
    const status = this.runtime.exports._CpChartPieSetSliceVisible(
      this.rawHandle,
      sliceIdx,
      visible ? 1 : 0
    );
    this.runtime.checkStatus(status, "CpChartPieSetSliceVisible");
    return this;
  }
  toggleLegendItem(seriesIdx, visible) {
    this.setSliceVisible(seriesIdx, visible);
  }
};
var HeatmapChart = class extends ChartBase {
  constructor(runtime, config, options) {
    const handle = allocHandle(
      runtime,
      (arena, outPtr) => {
        const cfgPtr = runtime.writeChartConfig(arena, config);
        const optsPtr = writeHeatmapOptions(arena, runtime, options);
        return runtime.exports._CpChartHeatmapCreate(cfgPtr, optsPtr, outPtr);
      },
      "CpChartHeatmapCreate"
    );
    super(runtime, handle);
  }
  static samplePalette(runtime, palette, normalizedT) {
    return runtime.withScratch((arena) => {
      const colorPtr = arena.alloc(runtime.layout[LayoutIdx.SIZE_COLOR_RGBA], 4);
      runtime.exports._CpWasmHeatmapSamplePalette(palette, normalizedT, colorPtr);
      const u8 = runtime.exports.HEAPU8;
      return {
        r: u8[colorPtr],
        g: u8[colorPtr + 1],
        b: u8[colorPtr + 2],
        a: u8[colorPtr + 3]
      };
    });
  }
  setOptions(options) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const optsPtr = writeHeatmapOptions(arena, this.runtime, options);
      const status = this.runtime.exports._CpChartHeatmapSetOptions(h, optsPtr);
      this.runtime.checkStatus(status, "CpChartHeatmapSetOptions");
    });
    return this;
  }
  setMatrix(rows, cols, rowMajorValues) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const vals = arena.writeFloat64Array(rowMajorValues);
      const status = this.runtime.exports._CpChartHeatmapSetMatrix(
        h,
        rows,
        cols,
        vals.ptr,
        vals.count
      );
      this.runtime.checkStatus(status, "CpChartHeatmapSetMatrix");
    });
    return this;
  }
  setCellValue(row, col, value) {
    const status = this.runtime.exports._CpChartHeatmapSetCellValue(
      this.rawHandle,
      row,
      col,
      value
    );
    this.runtime.checkStatus(status, "CpChartHeatmapSetCellValue");
    return this;
  }
  setColumnLabels(labels) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const ptr = arena.writeStringArray(labels);
      const status = this.runtime.exports._CpChartHeatmapSetColumnLabels(
        h,
        ptr,
        labels.length
      );
      this.runtime.checkStatus(status, "CpChartHeatmapSetColumnLabels");
    });
    return this;
  }
  setRowLabels(labels) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const ptr = arena.writeStringArray(labels);
      const status = this.runtime.exports._CpChartHeatmapSetRowLabels(
        h,
        ptr,
        labels.length
      );
      this.runtime.checkStatus(status, "CpChartHeatmapSetRowLabels");
    });
    return this;
  }
};
var HistogramChart = class extends ChartBase {
  constructor(runtime, config, options) {
    const handle = allocHandle(
      runtime,
      (arena, outPtr) => {
        const cfgPtr = runtime.writeChartConfig(arena, config);
        const optsPtr = writeHistogramOptions(arena, runtime, options);
        return runtime.exports._CpChartHistogramCreate(cfgPtr, optsPtr, outPtr);
      },
      "CpChartHistogramCreate"
    );
    super(runtime, handle);
  }
  setOptions(options) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const optsPtr = writeHistogramOptions(arena, this.runtime, options);
      const status = this.runtime.exports._CpChartHistogramSetOptions(h, optsPtr);
      this.runtime.checkStatus(status, "CpChartHistogramSetOptions");
    });
    return this;
  }
  setSamples(samples) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const vals = arena.writeFloat64Array(samples);
      const status = this.runtime.exports._CpChartHistogramSetSamples(
        h,
        vals.ptr,
        vals.count
      );
      this.runtime.checkStatus(status, "CpChartHistogramSetSamples");
    });
    return this;
  }
  appendSample(sample) {
    const status = this.runtime.exports._CpChartHistogramAppendSample(this.rawHandle, sample);
    this.runtime.checkStatus(status, "CpChartHistogramAppendSample");
    return this;
  }
  appendSamples(samples) {
    const h = this.rawHandle;
    this.runtime.withScratch((arena) => {
      const vals = arena.writeFloat64Array(samples);
      if (vals.count === 0) return;
      const status = this.runtime.exports._CpChartHistogramAppendSamples(
        h,
        vals.ptr,
        vals.count
      );
      this.runtime.checkStatus(status, "CpChartHistogramAppendSamples");
    });
    return this;
  }
  getBins(maxBins = 512) {
    const h = this.rawHandle;
    const L = this.runtime.layout;
    const binSize = L[LayoutIdx.SIZE_HIST_BIN];
    return this.runtime.withScratch((arena) => {
      const binsPtr = arena.alloc(maxBins * binSize, 8);
      const countPtr = arena.alloc(4, 4);
      const status = this.runtime.exports._CpChartHistogramGetBins(
        h,
        binsPtr,
        maxBins,
        countPtr
      );
      this.runtime.checkStatus(status, "CpChartHistogramGetBins");
      const count = Math.min(maxBins, this.runtime.exports.HEAPU32[countPtr >> 2]);
      const u32 = this.runtime.exports.HEAPU32;
      const f64 = this.runtime.exports.HEAPF64;
      const result = [];
      for (let i = 0; i < count; ++i) {
        const ptr = binsPtr + i * binSize;
        result.push({
          lower: f64[ptr >> 3],
          upper: f64[ptr + L[LayoutIdx.OFF_BIN_UPPER] >> 3],
          count: u32[ptr + L[LayoutIdx.OFF_BIN_COUNT] >> 2],
          normalizedValue: f64[ptr + L[LayoutIdx.OFF_BIN_NORM_VAL] >> 3]
        });
      }
      return result;
    });
  }
};

// src/telemetry.ts
var SpscTelemetryQueue = class {
  runtime;
  handle;
  constructor(runtime, capacity) {
    this.runtime = runtime;
    this.handle = runtime.withScratch((arena) => {
      const outPtr = arena.alloc(4, 4);
      const status = runtime.exports._CpSpscQueueCreate(capacity, outPtr);
      runtime.checkStatus(status, "CpSpscQueueCreate");
      return runtime.exports.HEAPU32[outPtr >> 2];
    });
    const capturedHandle = this.handle;
    registerNativeFinalizer(this, () => {
      runtime.exports._CpSpscQueueDestroy(capturedHandle);
    });
  }
  get rawHandle() {
    if (this.handle === 0) {
      throw new Error("SpscTelemetryQueue has already been destroyed.");
    }
    return this.handle;
  }
  tryPush(x, y) {
    const h = this.rawHandle;
    return this.runtime.withScratch((arena) => {
      const ptPtr = arena.writePoint2D(x, y);
      const status = this.runtime.exports._CpSpscQueueTryPush(h, ptPtr);
      if (status === 0 /* OK */) {
        return true;
      }
      if (status === 8 /* BUFFER_FULL */) {
        return false;
      }
      this.runtime.checkStatus(status, "CpSpscQueueTryPush");
      return false;
    });
  }
  tryPop() {
    const h = this.rawHandle;
    return this.runtime.withScratch((arena) => {
      const outPtr = arena.alloc(16, 8);
      const status = this.runtime.exports._CpSpscQueueTryPop(h, outPtr);
      if (status === 0 /* OK */) {
        const base = outPtr >> 3;
        const f64 = this.runtime.exports.HEAPF64;
        return { x: f64[base], y: f64[base + 1] };
      }
      if (status === 9 /* BUFFER_EMPTY */) {
        return null;
      }
      this.runtime.checkStatus(status, "CpSpscQueueTryPop");
      return null;
    });
  }
  drainInto(target, maxCount = target.length >> 1) {
    const h = this.rawHandle;
    const capacityPairs = Math.min(maxCount, target.length >> 1);
    if (capacityPairs <= 0) {
      return 0;
    }
    return this.runtime.withScratch((arena) => {
      const bufPtr = arena.alloc(capacityPairs * 16, 8);
      const countPtr = arena.alloc(4, 4);
      const status = this.runtime.exports._CpSpscQueueDrainTo(
        h,
        bufPtr,
        capacityPairs,
        countPtr
      );
      this.runtime.checkStatus(status, "CpSpscQueueDrainTo");
      const drained = this.runtime.exports.HEAPU32[countPtr >> 2];
      if (drained > 0) {
        const srcBase = bufPtr >> 3;
        target.set(this.runtime.exports.HEAPF64.subarray(srcBase, srcBase + drained * 2));
      }
      return drained;
    });
  }
  get readAvailable() {
    return this.runtime.exports._CpSpscQueueReadAvailable(this.rawHandle);
  }
  get writeAvailable() {
    return this.runtime.exports._CpSpscQueueWriteAvailable(this.rawHandle);
  }
  reset() {
    this.runtime.exports._CpSpscQueueReset(this.rawHandle);
  }
  destroy() {
    if (this.handle !== 0) {
      unregisterNativeFinalizer(this);
      this.runtime.exports._CpSpscQueueDestroy(this.handle);
      this.handle = 0;
    }
  }
  [Symbol.dispose]() {
    this.destroy();
  }
};
var RingBuffer = class {
  runtime;
  handle;
  constructor(runtime, capacity, policy = 0 /* OVERWRITE_OLDEST */) {
    this.runtime = runtime;
    this.handle = runtime.withScratch((arena) => {
      const outPtr = arena.alloc(4, 4);
      const status = runtime.exports._CpRingBufferCreate(capacity, policy, outPtr);
      runtime.checkStatus(status, "CpRingBufferCreate");
      return runtime.exports.HEAPU32[outPtr >> 2];
    });
    const capturedHandle = this.handle;
    registerNativeFinalizer(this, () => {
      runtime.exports._CpRingBufferDestroy(capturedHandle);
    });
  }
  get rawHandle() {
    if (this.handle === 0) {
      throw new Error("RingBuffer has already been destroyed.");
    }
    return this.handle;
  }
  tryPush(x, y) {
    const h = this.rawHandle;
    return this.runtime.withScratch((arena) => {
      const ptPtr = arena.writePoint2D(x, y);
      const status = this.runtime.exports._CpRingBufferTryPush(h, ptPtr);
      if (status === 0 /* OK */) {
        return true;
      }
      if (status === 8 /* BUFFER_FULL */) {
        return false;
      }
      this.runtime.checkStatus(status, "CpRingBufferTryPush");
      return false;
    });
  }
  copySnapshot() {
    const h = this.rawHandle;
    const count = this.size;
    if (count === 0) {
      return new Float64Array(0);
    }
    return this.runtime.withScratch((arena) => {
      const destPtr = arena.alloc(count * 16, 8);
      const writtenPtr = arena.alloc(4, 4);
      const status = this.runtime.exports._CpRingBufferCopySnapshotTo(
        h,
        destPtr,
        count,
        writtenPtr
      );
      this.runtime.checkStatus(status, "CpRingBufferCopySnapshotTo");
      const written = this.runtime.exports.HEAPU32[writtenPtr >> 2];
      const base = destPtr >> 3;
      return this.runtime.exports.HEAPF64.slice(base, base + written * 2);
    });
  }
  get size() {
    return this.runtime.exports._CpRingBufferSize(this.rawHandle);
  }
  get capacity() {
    return this.runtime.exports._CpRingBufferCapacity(this.rawHandle);
  }
  clear() {
    this.runtime.exports._CpRingBufferClear(this.rawHandle);
  }
  destroy() {
    if (this.handle !== 0) {
      unregisterNativeFinalizer(this);
      this.runtime.exports._CpRingBufferDestroy(this.handle);
      this.handle = 0;
    }
  }
  [Symbol.dispose]() {
    this.destroy();
  }
};
var LiveTelemetryChart = class extends LineChart {
  queue;
  seriesIdx;
  drainScratch;
  constructor(runtime, config, seriesSpec = {}, queueCapacity = 16384) {
    super(runtime, config);
    this.queue = new SpscTelemetryQueue(runtime, queueCapacity);
    this.drainScratch = new Float64Array(2048 * 2);
    this.seriesIdx = this.addSeries(
      {
        name: seriesSpec.name ?? "Live Stream",
        mode: seriesSpec.mode ?? 0 /* LINE_ONLY */,
        decimation: seriesSpec.decimation ?? 1 /* LTTB */,
        maxRenderPoints: seriesSpec.maxRenderPoints ?? 2e3,
        maxRetainedSamples: seriesSpec.maxRetainedSamples ?? 65536,
        ...seriesSpec
      },
      new Float64Array(0)
    );
  }
  pushSample(x, y) {
    return this.queue.tryPush(x, y);
  }
  flushQueue(maxBatch = 2048) {
    if (this.drainScratch.length < maxBatch * 2) {
      this.drainScratch = new Float64Array(maxBatch * 2);
    }
    const drained = this.queue.drainInto(this.drainScratch, maxBatch);
    if (drained > 0) {
      this.pushLiveSamples(this.seriesIdx, this.drainScratch.subarray(0, drained * 2));
    }
    return drained;
  }
  destroy() {
    this.queue.destroy();
    this.drainScratch = new Float64Array(0);
    super.destroy();
  }
};

// src/decimation.ts
function decimateLttb(runtime, points, targetCount) {
  return runtime.withScratch((arena) => {
    const src = arena.writePoints2D(points);
    const dstCap = Math.max(targetCount, 3);
    const dstPtr = arena.alloc(dstCap * 16, 8);
    const writtenPtr = arena.alloc(4, 4);
    const status = runtime.exports._CpDecimateLttb(
      src.ptr,
      src.count,
      dstPtr,
      dstCap,
      targetCount,
      writtenPtr
    );
    runtime.checkStatus(status, "CpDecimateLttb");
    const written = runtime.exports.HEAPU32[writtenPtr >> 2];
    const out = new Float64Array(written * 2);
    out.set(runtime.exports.HEAPF64.subarray(dstPtr >> 3, (dstPtr >> 3) + written * 2));
    return out;
  });
}
function decimateMinMax(runtime, points, bucketCount) {
  return runtime.withScratch((arena) => {
    const src = arena.writePoints2D(points);
    const dstCap = Math.max(bucketCount * 2 + 2, 4);
    const dstPtr = arena.alloc(dstCap * 16, 8);
    const writtenPtr = arena.alloc(4, 4);
    const status = runtime.exports._CpDecimateMinMax(
      src.ptr,
      src.count,
      dstPtr,
      dstCap,
      bucketCount,
      writtenPtr
    );
    runtime.checkStatus(status, "CpDecimateMinMax");
    const written = runtime.exports.HEAPU32[writtenPtr >> 2];
    const out = new Float64Array(written * 2);
    out.set(runtime.exports.HEAPF64.subarray(dstPtr >> 3, (dstPtr >> 3) + written * 2));
    return out;
  });
}
function computeSeriesStats(runtime, points) {
  return runtime.withScratch((arena) => {
    const src = arena.writePoints2D(points);
    const statsPtr = arena.alloc(runtime.layout[LayoutIdx.SIZE_SUMMARY_STATS], 8);
    const status = runtime.exports._CpComputeSeriesStats(src.ptr, src.count, statsPtr);
    runtime.checkStatus(status, "CpComputeSeriesStats");
    const u32 = runtime.exports.HEAPU32;
    const f64 = runtime.exports.HEAPF64;
    const fIdx = statsPtr + 8 >> 3;
    return {
      count: u32[statsPtr >> 2],
      minY: f64[fIdx],
      maxY: f64[fIdx + 1],
      meanY: f64[fIdx + 2],
      varianceY: f64[fIdx + 3],
      stdDevY: f64[fIdx + 4]
    };
  });
}

// src/browser_io.ts
function toArrayBuffer(bytes) {
  const copy = new Uint8Array(bytes.byteLength);
  copy.set(bytes);
  return copy.buffer;
}
function triggerBrowserDownload(blob, filename) {
  if (typeof document === "undefined" || typeof URL === "undefined") {
    throw new Error("Browser download helpers require a DOM environment.");
  }
  const objectUrl = URL.createObjectURL(blob);
  const link = document.createElement("a");
  link.href = objectUrl;
  link.download = filename;
  link.rel = "noopener";
  link.style.display = "none";
  document.body.appendChild(link);
  link.click();
  document.body.removeChild(link);
  setTimeout(() => {
    URL.revokeObjectURL(objectUrl);
  }, 1e3);
}
function downloadSvg(chart, viewport, filename = "chart.svg", options) {
  const svg = chart.exportSvg(viewport, options);
  const blob = new Blob([svg], { type: "image/svg+xml;charset=utf-8" });
  triggerBrowserDownload(blob, filename);
}
function downloadPdf(chart, viewport, filename = "chart.pdf", options) {
  const pdfBytes = chart.exportPdf(viewport, options);
  const blob = new Blob([toArrayBuffer(pdfBytes)], { type: "application/pdf" });
  triggerBrowserDownload(blob, filename);
}
function downloadPng(chart, viewport, filename = "chart.png", options) {
  const pngBytes = chart.exportPng(viewport, options);
  const blob = new Blob([toArrayBuffer(pngBytes)], { type: "image/png" });
  triggerBrowserDownload(blob, filename);
}
async function copyChartToClipboard(chart, viewport, options) {
  if (typeof navigator === "undefined" || !navigator.clipboard) {
    throw new Error("Clipboard API is unavailable in this environment.");
  }
  if (typeof ClipboardItem !== "undefined" && typeof navigator.clipboard.write === "function") {
    const pngBlobPromise = Promise.resolve().then(() => {
      const pngBytes = chart.exportPng(viewport, options);
      return new Blob([toArrayBuffer(pngBytes)], { type: "image/png" });
    });
    try {
      const item = new ClipboardItem({ "image/png": pngBlobPromise });
      await navigator.clipboard.write([item]);
      return "png";
    } catch {
    }
  }
  if (typeof navigator.clipboard.writeText === "function") {
    const svg = chart.exportSvg(viewport, options);
    await navigator.clipboard.writeText(svg);
    return "svg";
  }
  throw new Error("Neither ClipboardItem.write nor clipboard.writeText is supported.");
}

// src/charts_extended.ts
function createExtChartHandle(runtime, config, createFn, context) {
  return runtime.withScratch((arena) => {
    const cfgPtr = config ? runtime.writeChartConfig(arena, config) : 0;
    const outPtr = arena.alloc(4, 4);
    const status = createFn(cfgPtr, outPtr);
    runtime.checkStatus(status, context);
    return runtime.exports.HEAPU32[outPtr >> 2];
  });
}
var HeikinAshiChart = class extends ChartBase {
  constructor(runtime, config) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartHeikinAshiCreate(cfgPtr, outPtr),
        "CpChartHeikinAshiCreate"
      )
    );
  }
  setSamples(samples) {
    const L = this.runtime.layout;
    const sampleSize = L[LayoutIdx.SIZE_OHLC_SAMPLE];
    const offLabel = L[LayoutIdx.OFF_OHLC_LABEL];
    this.runtime.withScratch((arena) => {
      const arrPtr = arena.zero(Math.max(samples.length * sampleSize, 8), 8);
      const labelPtrs = new Array(samples.length);
      for (let i = 0; i < samples.length; ++i) {
        const label = samples[i].label;
        labelPtrs[i] = label !== void 0 ? arena.writeUtf8(label) : 0;
      }
      const f64 = this.runtime.exports.HEAPF64;
      const u32 = this.runtime.exports.HEAPU32;
      for (let i = 0; i < samples.length; ++i) {
        const s = samples[i];
        const base = arrPtr + i * sampleSize;
        const fIdx = base >> 3;
        f64[fIdx] = s.open;
        f64[fIdx + 1] = s.high;
        f64[fIdx + 2] = s.low;
        f64[fIdx + 3] = s.close;
        u32[base + offLabel >> 2] = labelPtrs[i];
      }
      const status = this.runtime.exports._CpChartHeikinAshiSetSamples(
        this.rawHandle,
        arrPtr,
        samples.length
      );
      this.runtime.checkStatus(status, "CpChartHeikinAshiSetSamples");
    });
    return this;
  }
};
var RenkoChart = class extends ChartBase {
  constructor(runtime, config, brickSize = 1) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartRenkoCreate(cfgPtr, brickSize, outPtr),
        "CpChartRenkoCreate"
      )
    );
  }
  setPrices(prices) {
    this.runtime.withScratch((arena) => {
      const buf = arena.writeFloat64Array(prices);
      const status = this.runtime.exports._CpChartRenkoSetPrices(
        this.rawHandle,
        buf.ptr,
        buf.count
      );
      this.runtime.checkStatus(status, "CpChartRenkoSetPrices");
    });
    return this;
  }
};
var KagiChart = class extends ChartBase {
  constructor(runtime, config, usePercentage = true, reversalValue = 4) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartKagiCreate(
          cfgPtr,
          usePercentage ? 1 : 0,
          reversalValue,
          outPtr
        ),
        "CpChartKagiCreate"
      )
    );
  }
  setPrices(prices) {
    this.runtime.withScratch((arena) => {
      const buf = arena.writeFloat64Array(prices);
      const status = this.runtime.exports._CpChartKagiSetPrices(
        this.rawHandle,
        buf.ptr,
        buf.count
      );
      this.runtime.checkStatus(status, "CpChartKagiSetPrices");
    });
    return this;
  }
};
var VolumeProfileChart = class extends ChartBase {
  constructor(runtime, config, rowCount = 24, valueAreaRatio = 0.7) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartVolumeProfileCreate(
          cfgPtr,
          rowCount,
          valueAreaRatio,
          outPtr
        ),
        "CpChartVolumeProfileCreate"
      )
    );
  }
  setBars(bars) {
    const stride = this.runtime.layout[LayoutIdx.SIZE_OHLC_VOLUME_SAMPLE];
    this.runtime.withScratch((arena) => {
      const ptr = arena.alloc(Math.max(bars.length * stride, 8), 8);
      const f64 = this.runtime.exports.HEAPF64;
      for (let i = 0; i < bars.length; ++i) {
        const b = bars[i];
        const fIdx = ptr + i * stride >> 3;
        f64[fIdx] = b.open;
        f64[fIdx + 1] = b.high;
        f64[fIdx + 2] = b.low;
        f64[fIdx + 3] = b.close;
        f64[fIdx + 4] = b.volume;
      }
      const status = this.runtime.exports._CpChartVolumeProfileSetBars(
        this.rawHandle,
        ptr,
        bars.length
      );
      this.runtime.checkStatus(status, "CpChartVolumeProfileSetBars");
    });
    return this;
  }
};
var BoxWhiskerChart = class extends ChartBase {
  constructor(runtime, config, notched = false, showOutliers = true) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartBoxWhiskerCreate(
          cfgPtr,
          notched ? 1 : 0,
          showOutliers ? 1 : 0,
          outPtr
        ),
        "CpChartBoxWhiskerCreate"
      )
    );
  }
  addGroup(label, samples, color) {
    this.runtime.withScratch((arena) => {
      const labelPtr = arena.writeUtf8(label);
      const buf = arena.writeFloat64Array(samples);
      const status = this.runtime.exports._CpWasmBoxWhiskerAddGroup(
        this.rawHandle,
        labelPtr,
        buf.ptr,
        buf.count,
        color ? 1 : 0,
        packRgba(color)
      );
      this.runtime.checkStatus(status, "CpWasmBoxWhiskerAddGroup");
    });
    return this;
  }
};
var ViolinChart = class extends ChartBase {
  constructor(runtime, config, showInnerBox = true) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartViolinCreate(cfgPtr, showInnerBox ? 1 : 0, outPtr),
        "CpChartViolinCreate"
      )
    );
  }
  addGroup(label, samples, color) {
    this.runtime.withScratch((arena) => {
      const labelPtr = arena.writeUtf8(label);
      const buf = arena.writeFloat64Array(samples);
      const status = this.runtime.exports._CpWasmViolinAddGroup(
        this.rawHandle,
        labelPtr,
        buf.ptr,
        buf.count,
        color ? 1 : 0,
        packRgba(color)
      );
      this.runtime.checkStatus(status, "CpWasmViolinAddGroup");
    });
    return this;
  }
};
var BubbleChart = class extends ChartBase {
  constructor(runtime, config, minRadiusPx = 4.5, maxRadiusPx = 30) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartBubbleCreate(cfgPtr, minRadiusPx, maxRadiusPx, outPtr),
        "CpChartBubbleCreate"
      )
    );
  }
  addSeries(name, points, color) {
    const stride = this.runtime.layout[LayoutIdx.SIZE_BUBBLE_POINT];
    return this.runtime.withScratch((arena) => {
      const namePtr = arena.writeUtf8(name);
      const ptsPtr = arena.alloc(Math.max(points.length * stride, 8), 8);
      const outIdxPtr = arena.alloc(4, 4);
      const f64 = this.runtime.exports.HEAPF64;
      for (let i = 0; i < points.length; ++i) {
        const pt = points[i];
        const fIdx = ptsPtr + i * stride >> 3;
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
        outIdxPtr
      );
      this.runtime.checkStatus(status, "CpWasmBubbleAddSeries");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
};
var ContourChart = class extends ChartBase {
  constructor(runtime, config, levelCount = 10, renderMode = 0 /* FILLED_AND_LINES */) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartContourCreate(cfgPtr, levelCount, renderMode, outPtr),
        "CpChartContourCreate"
      )
    );
  }
  setUniformGrid(rows, cols, xMin, xMax, yMin, yMax, rowMajorValues) {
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
        buf.count
      );
      this.runtime.checkStatus(status, "CpChartContourSetUniformGrid");
    });
    return this;
  }
};
var ErrorBarChart = class extends ChartBase {
  constructor(runtime, config) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartErrorBarCreate(cfgPtr, outPtr),
        "CpChartErrorBarCreate"
      )
    );
  }
  addSeries(name, points, options) {
    const stride = this.runtime.layout[LayoutIdx.SIZE_ERROR_BAR_POINT];
    return this.runtime.withScratch((arena) => {
      const namePtr = arena.writeUtf8(name);
      const ptsPtr = arena.alloc(Math.max(points.length * stride, 8), 8);
      const outIdxPtr = arena.alloc(4, 4);
      const f64 = this.runtime.exports.HEAPF64;
      for (let i = 0; i < points.length; ++i) {
        const pt = points[i];
        const fIdx = ptsPtr + i * stride >> 3;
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
        outIdxPtr
      );
      this.runtime.checkStatus(status, "CpWasmErrorBarAddSeries");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
};
var HorizonChart = class extends ChartBase {
  constructor(runtime, config, bandCount = 3, baseline = 0) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartHorizonCreate(cfgPtr, bandCount, baseline, outPtr),
        "CpChartHorizonCreate"
      )
    );
  }
  addSeries(name, points) {
    return this.runtime.withScratch((arena) => {
      const namePtr = arena.writeUtf8(name);
      const pts = arena.writePoints2D(points);
      const outIdxPtr = arena.alloc(4, 4);
      const status = this.runtime.exports._CpChartHorizonAddSeries(
        this.rawHandle,
        namePtr,
        pts.ptr,
        pts.count,
        outIdxPtr
      );
      this.runtime.checkStatus(status, "CpChartHorizonAddSeries");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
};
var RadarChart = class extends ChartBase {
  constructor(runtime, config, circleGrid = false, ringCount = 5) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartRadarCreate(
          cfgPtr,
          circleGrid ? 1 : 0,
          ringCount,
          outPtr
        ),
        "CpChartRadarCreate"
      )
    );
  }
  setAxes(axes) {
    this.runtime.withScratch((arena) => {
      const labelsPtr = arena.writeStringArray(axes.map((a) => a.label));
      const mins = arena.writeFloat64Array(axes.map((a) => a.minValue ?? 0));
      const maxs = arena.writeFloat64Array(axes.map((a) => a.maxValue ?? 100));
      const status = this.runtime.exports._CpChartRadarSetAxes(
        this.rawHandle,
        labelsPtr,
        mins.ptr,
        maxs.ptr,
        axes.length
      );
      this.runtime.checkStatus(status, "CpChartRadarSetAxes");
    });
    return this;
  }
  addSeries(name, values, options) {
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
        outIdxPtr
      );
      this.runtime.checkStatus(status, "CpWasmRadarAddSeries");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
  setSeriesVisible(seriesIdx, visible) {
    return this.setLegendItemVisible(seriesIdx, visible);
  }
};
var GanttChart = class extends ChartBase {
  constructor(runtime, config, showProgressFill = true) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartGanttCreate(cfgPtr, showProgressFill ? 1 : 0, outPtr),
        "CpChartGanttCreate"
      )
    );
  }
  addTask(task) {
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
        outIdxPtr
      );
      this.runtime.checkStatus(status, "CpWasmGanttAddTask");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
};
var WaterfallChart = class extends ChartBase {
  constructor(runtime, config, showConnectors = true) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartWaterfallCreate(cfgPtr, showConnectors ? 1 : 0, outPtr),
        "CpChartWaterfallCreate"
      )
    );
  }
  addStep(step) {
    this.runtime.withScratch((arena) => {
      const labelPtr = arena.writeUtf8(step.label);
      const status = this.runtime.exports._CpWasmWaterfallAddStep(
        this.rawHandle,
        labelPtr,
        step.value,
        step.kind ?? 0 /* DELTA */,
        step.color ? 1 : 0,
        packRgba(step.color)
      );
      this.runtime.checkStatus(status, "CpWasmWaterfallAddStep");
    });
    return this;
  }
};
var PolarChart = class extends ChartBase {
  constructor(runtime, config, useRadians = false, clockwise = false) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartPolarCreate(
          cfgPtr,
          useRadians ? 1 : 0,
          clockwise ? 1 : 0,
          outPtr
        ),
        "CpChartPolarCreate"
      )
    );
  }
  addSeries(name, points, options) {
    const stride = this.runtime.layout[LayoutIdx.SIZE_POLAR_POINT];
    return this.runtime.withScratch((arena) => {
      const namePtr = arena.writeUtf8(name);
      const ptsPtr = arena.alloc(Math.max(points.length * stride, 8), 8);
      const outIdxPtr = arena.alloc(4, 4);
      const f64 = this.runtime.exports.HEAPF64;
      for (let i = 0; i < points.length; ++i) {
        const pt = points[i];
        const fIdx = ptsPtr + i * stride >> 3;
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
        outIdxPtr
      );
      this.runtime.checkStatus(status, "CpWasmPolarAddSeries");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
  setSeriesVisible(seriesIdx, visible) {
    return this.setLegendItemVisible(seriesIdx, visible);
  }
};
var SmithChart = class extends ChartBase {
  constructor(runtime, config) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartSmithCreate(cfgPtr, outPtr),
        "CpChartSmithCreate"
      )
    );
  }
  addTrace(name, points, options) {
    const stride = this.runtime.layout[LayoutIdx.SIZE_SMITH_POINT];
    return this.runtime.withScratch((arena) => {
      const namePtr = arena.writeUtf8(name);
      const ptsPtr = arena.alloc(Math.max(points.length * stride, 8), 8);
      const outIdxPtr = arena.alloc(4, 4);
      const f64 = this.runtime.exports.HEAPF64;
      for (let i = 0; i < points.length; ++i) {
        const pt = points[i];
        const fIdx = ptsPtr + i * stride >> 3;
        f64[fIdx] = pt.realPart;
        f64[fIdx + 1] = pt.imagPart;
      }
      const status = this.runtime.exports._CpWasmSmithAddTrace(
        this.rawHandle,
        namePtr,
        options?.inputMode ?? 0 /* NORMALIZED_IMPEDANCE */,
        ptsPtr,
        points.length,
        options?.showMarkers === false ? 0 : 1,
        options?.color ? 1 : 0,
        packRgba(options?.color),
        outIdxPtr
      );
      this.runtime.checkStatus(status, "CpWasmSmithAddTrace");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
  setTraceVisible(traceIdx, visible) {
    return this.setLegendItemVisible(traceIdx, visible);
  }
};
var FunnelChart = class extends ChartBase {
  constructor(runtime, config, stepped = false) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartFunnelCreate(cfgPtr, stepped ? 1 : 0, outPtr),
        "CpChartFunnelCreate"
      )
    );
  }
  addStage(stage) {
    this.runtime.withScratch((arena) => {
      const labelPtr = arena.writeUtf8(stage.label);
      const status = this.runtime.exports._CpWasmFunnelAddStage(
        this.rawHandle,
        labelPtr,
        stage.value,
        stage.color ? 1 : 0,
        packRgba(stage.color)
      );
      this.runtime.checkStatus(status, "CpWasmFunnelAddStage");
    });
    return this;
  }
  setStageVisible(stageIdx, visible) {
    return this.setLegendItemVisible(stageIdx, visible);
  }
};
var CompositeChart = class extends ChartBase {
  constructor(runtime, config) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartCompositeCreate(cfgPtr, outPtr),
        "CpChartCompositeCreate"
      )
    );
  }
  addLayer(layerChart, yAxis = 0 /* PRIMARY */) {
    return this.runtime.withScratch((arena) => {
      const outIdxPtr = arena.alloc(4, 4);
      const status = this.runtime.exports._CpChartCompositeAddLayer(
        this.rawHandle,
        layerChart.rawHandle,
        yAxis,
        outIdxPtr
      );
      this.runtime.checkStatus(status, "CpChartCompositeAddLayer");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
  setLayerVisible(layerIdx, visible) {
    const status = this.runtime.exports._CpChartCompositeSetLayerVisible(
      this.rawHandle,
      layerIdx,
      visible ? 1 : 0
    );
    this.runtime.checkStatus(status, "CpChartCompositeSetLayerVisible");
    return this;
  }
  clearLayers() {
    const status = this.runtime.exports._CpChartCompositeClearLayers(this.rawHandle);
    this.runtime.checkStatus(status, "CpChartCompositeClearLayers");
    return this;
  }
};
var WindRoseChart = class extends ChartBase {
  constructor(runtime, config, sectorCount = 16, calmRadiusRatio = 0.08) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartWindRoseCreate(
          cfgPtr,
          sectorCount,
          calmRadiusRatio,
          outPtr
        ),
        "CpChartWindRoseCreate"
      )
    );
  }
  addBand(name, sectorValues, color) {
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
        outIdxPtr
      );
      this.runtime.checkStatus(status, "CpWasmWindRoseAddBand");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
  setBandVisible(bandIdx, visible) {
    return this.setLegendItemVisible(bandIdx, visible);
  }
};
var SunburstChart = class extends ChartBase {
  constructor(runtime, config, innerRadiusRatio = 0.22, showLabels = true) {
    super(
      runtime,
      createExtChartHandle(
        runtime,
        config,
        (cfgPtr, outPtr) => runtime.exports._CpChartSunburstCreate(
          cfgPtr,
          innerRadiusRatio,
          showLabels ? 1 : 0,
          outPtr
        ),
        "CpChartSunburstCreate"
      )
    );
  }
  addNode(node) {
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
        outIdxPtr
      );
      this.runtime.checkStatus(status, "CpWasmSunburstAddNode");
      return this.runtime.exports.HEAPU32[outIdxPtr >> 2];
    });
  }
  setNodeVisible(nodeIdx, visible) {
    const status = this.runtime.exports._CpChartSunburstSetNodeVisible(
      this.rawHandle,
      nodeIdx,
      visible ? 1 : 0
    );
    this.runtime.checkStatus(status, "CpChartSunburstSetNodeVisible");
    return this;
  }
  setBranchVisible(branchIdx, visible) {
    return this.setLegendItemVisible(branchIdx, visible);
  }
};
// Annotate the CommonJS export names for ESM import in node:
0 && (module.exports = {
  BarChart,
  BoxWhiskerChart,
  BubbleChart,
  CandlestickChart,
  Canvas2DRenderer,
  ChartBase,
  ChartplusError,
  ChartplusRuntime,
  ColumnChart,
  ComboChart,
  CompositeChart,
  ContourChart,
  CpCandleStyle,
  CpCategoricalStackMode,
  CpChartScaleMode,
  CpChartType,
  CpCompositeYAxis,
  CpContourRenderMode,
  CpDecimationAlgorithm,
  CpDeflateLevel,
  CpDrawCommandType,
  CpExportFormat,
  CpFillMode,
  CpHeatmapPalette,
  CpHistogramBinRule,
  CpHistogramNormalization,
  CpLineDashStyle,
  CpLineSeriesMode,
  CpLiveWindowMode,
  CpOverflowPolicy,
  CpPdfOrientation,
  CpPdfPageSize,
  CpRenderDimension,
  CpScaleType,
  CpSmithInputMode,
  CpStatus,
  CpSvgTextMode,
  CpTextAlign,
  CpTextBaseline,
  CpThemePreset,
  CpWaterfallStepKind,
  ErrorBarChart,
  FontFace,
  FrameList,
  FunnelChart,
  GanttChart,
  HeatmapChart,
  HeikinAshiChart,
  HistogramChart,
  HorizonChart,
  KagiChart,
  LayoutIdx,
  LineChart,
  LiveTelemetryChart,
  PdfDocument,
  PieChart,
  PolarChart,
  RadarChart,
  RenkoChart,
  RingBuffer,
  ScatterChart,
  ScratchArena,
  SmithChart,
  SpscTelemetryQueue,
  SunburstChart,
  TelemetryRingBuffer,
  ViolinChart,
  VolumeProfileChart,
  WaterfallChart,
  WindRoseChart,
  computeSeriesStats,
  copyChartToClipboard,
  decimateLttb,
  decimateMinMax,
  downloadPdf,
  downloadPng,
  downloadSvg,
  exportFrameToPdf,
  exportFrameToPng,
  exportFrameToSvg,
  hexToRgba,
  initChartplus,
  packRgba,
  resolveSafeViewport,
  rgba
});
//# sourceMappingURL=index.cjs.map