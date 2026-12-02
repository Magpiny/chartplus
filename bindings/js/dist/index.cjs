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
  CandlestickChart: () => CandlestickChart,
  Canvas2DRenderer: () => Canvas2DRenderer,
  ChartBase: () => ChartBase,
  ChartplusError: () => ChartplusError,
  ChartplusRuntime: () => ChartplusRuntime,
  ColumnChart: () => ColumnChart,
  ComboChart: () => ComboChart,
  CpCandleStyle: () => CpCandleStyle,
  CpCategoricalStackMode: () => CpCategoricalStackMode,
  CpChartScaleMode: () => CpChartScaleMode,
  CpChartType: () => CpChartType,
  CpDecimationAlgorithm: () => CpDecimationAlgorithm,
  CpDrawCommandType: () => CpDrawCommandType,
  CpFillMode: () => CpFillMode,
  CpHeatmapPalette: () => CpHeatmapPalette,
  CpHistogramBinRule: () => CpHistogramBinRule,
  CpHistogramNormalization: () => CpHistogramNormalization,
  CpLineDashStyle: () => CpLineDashStyle,
  CpLineSeriesMode: () => CpLineSeriesMode,
  CpLiveWindowMode: () => CpLiveWindowMode,
  CpOverflowPolicy: () => CpOverflowPolicy,
  CpRenderDimension: () => CpRenderDimension,
  CpScaleType: () => CpScaleType,
  CpStatus: () => CpStatus,
  CpTextAlign: () => CpTextAlign,
  CpTextBaseline: () => CpTextBaseline,
  CpThemePreset: () => CpThemePreset,
  FrameList: () => FrameList,
  HeatmapChart: () => HeatmapChart,
  HistogramChart: () => HistogramChart,
  LineChart: () => LineChart,
  LiveTelemetryChart: () => LiveTelemetryChart,
  PieChart: () => PieChart,
  RingBuffer: () => RingBuffer,
  ScatterChart: () => ScatterChart,
  ScratchArena: () => ScratchArena,
  SpscTelemetryQueue: () => SpscTelemetryQueue,
  TelemetryRingBuffer: () => RingBuffer,
  computeSeriesStats: () => computeSeriesStats,
  decimateLttb: () => decimateLttb,
  decimateMinMax: () => decimateMinMax,
  hexToRgba: () => hexToRgba,
  initChartplus: () => initChartplus,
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
  return CpLiveWindowMode2;
})(CpLiveWindowMode || {});
var CpChartType = /* @__PURE__ */ ((CpChartType3) => {
  CpChartType3[CpChartType3["LINE"] = 0] = "LINE";
  CpChartType3[CpChartType3["SCATTER"] = 1] = "SCATTER";
  CpChartType3[CpChartType3["COLUMN"] = 2] = "COLUMN";
  CpChartType3[CpChartType3["BAR"] = 3] = "BAR";
  CpChartType3[CpChartType3["COMBO"] = 4] = "COMBO";
  CpChartType3[CpChartType3["CANDLESTICK"] = 5] = "CANDLESTICK";
  CpChartType3[CpChartType3["PIE"] = 6] = "PIE";
  CpChartType3[CpChartType3["HEATMAP"] = 7] = "HEATMAP";
  CpChartType3[CpChartType3["HISTOGRAM"] = 8] = "HISTOGRAM";
  return CpChartType3;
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

// src/types.ts
function rgba(r, g, b, a = 255) {
  return { r: r & 255, g: g & 255, b: b & 255, a: a & 255 };
}
function hexToRgba(hex, alpha = 255) {
  const clean = hex.replace(/^#/, "");
  const full = clean.length === 3 ? clean.split("").map((c) => c + c).join("") : clean;
  const num = Number.parseInt(full.slice(0, 6), 16);
  const a = full.length >= 8 ? Number.parseInt(full.slice(6, 8), 16) : alpha;
  return rgba(num >> 16 & 255, num >> 8 & 255, num & 255, a);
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
    this.layout = new Uint32Array(exports2.HEAPU32.subarray(tablePtr >> 2, (tablePtr >> 2) + len));
    exports2._free(tablePtr);
    this.scratchCap = 256 * 1024;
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
    }
  }
  withScratch(fn) {
    const savedOffset = this.scratchOffset;
    const arena = new ScratchArena(this);
    try {
      return fn(arena);
    } finally {
      this.scratchOffset = savedOffset;
      if (savedOffset === 0 && this.retiredScratchPtrs.length > 0) {
        for (let i = 0; i < this.retiredScratchPtrs.length; ++i) {
          this.exports._free(this.retiredScratchPtrs[i]);
        }
        this.retiredScratchPtrs.length = 0;
      }
    }
  }
  allocScratch(bytes, align = 8) {
    let aligned = this.scratchOffset + (align - 1) & ~(align - 1);
    let next = aligned + Math.max(bytes, 8);
    if (next > this.scratchCap) {
      let newCap = this.scratchCap * 2;
      while (newCap < next) newCap *= 2;
      const newPtr = this.exports._malloc(newCap);
      if (newPtr === 0) {
        throw new Error(`ChartplusRuntime: failed to allocate ${newCap} bytes for scratch arena.`);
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
    if (status === 0 /* OK */) return;
    const statusPtr = this.exports._CpStatusToString(status);
    const statusName = statusPtr ? this.exports.UTF8ToString(statusPtr) : "UNKNOWN";
    const errPtr = this.exports._CpGetLastErrorMessage();
    const nativeDetail = errPtr ? this.exports.UTF8ToString(errPtr) : "";
    throw new ChartplusError(status, statusName, nativeDetail, context);
  }
  getAbiVersion() {
    return this.withScratch((arena) => {
      const ptr = arena.alloc(this.layout[2 /* SIZE_ABI_VERSION */], 4);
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
      const mPtr = arena.alloc(this.layout[7 /* SIZE_MARGINS */], 8);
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
    const cfgPtr = arena.alloc(L[52 /* SIZE_CHART_CONFIG */], 8);
    this.exports._CpWasmDefaultChartConfig(cfgPtr);
    if (!config) return cfgPtr;
    if (config.title !== void 0) {
      const sPtr = arena.writeUtf8(config.title);
      this.exports.HEAPU32[cfgPtr + L[53 /* OFF_CFG_TITLE */] >> 2] = sPtr;
    }
    if (config.subtitle !== void 0) {
      const sPtr = arena.writeUtf8(config.subtitle);
      this.exports.HEAPU32[cfgPtr + L[54 /* OFF_CFG_SUBTITLE */] >> 2] = sPtr;
    }
    if (config.xAxisTitle !== void 0) {
      const sPtr = arena.writeUtf8(config.xAxisTitle);
      this.exports.HEAPU32[cfgPtr + L[55 /* OFF_CFG_X_TITLE */] >> 2] = sPtr;
    }
    if (config.yAxisTitle !== void 0) {
      const sPtr = arena.writeUtf8(config.yAxisTitle);
      this.exports.HEAPU32[cfgPtr + L[56 /* OFF_CFG_Y_TITLE */] >> 2] = sPtr;
    }
    if (config.secondaryYAxisTitle !== void 0) {
      const sPtr = arena.writeUtf8(config.secondaryYAxisTitle);
      this.exports.HEAPU32[cfgPtr + L[57 /* OFF_CFG_SEC_Y_TITLE */] >> 2] = sPtr;
    }
    const u8 = this.exports.HEAPU8;
    const i32 = this.exports.HEAP32;
    const u32 = this.exports.HEAPU32;
    const f64 = this.exports.HEAPF64;
    if (config.hasSecondaryYAxis !== void 0) {
      u8[cfgPtr + L[58 /* OFF_CFG_HAS_SEC_Y */]] = config.hasSecondaryYAxis ? 1 : 0;
    }
    if (config.showGrid !== void 0) {
      u8[cfgPtr + L[59 /* OFF_CFG_SHOW_GRID */]] = config.showGrid ? 1 : 0;
    }
    if (config.showLegend !== void 0) {
      u8[cfgPtr + L[60 /* OFF_CFG_SHOW_LEGEND */]] = config.showLegend ? 1 : 0;
    }
    if (config.highlightZeroOrigin !== void 0) {
      u8[cfgPtr + L[61 /* OFF_CFG_HIGHLIGHT_ZERO */]] = config.highlightZeroOrigin ? 1 : 0;
    }
    if (config.scaleMode !== void 0) {
      i32[cfgPtr + L[62 /* OFF_CFG_SCALE_MODE */] >> 2] = config.scaleMode;
    }
    if (config.themePreset !== void 0) {
      i32[cfgPtr + L[64 /* OFF_CFG_THEME */] >> 2] = config.themePreset;
    }
    if (config.liveStreamConfig) {
      const base = cfgPtr + L[63 /* OFF_CFG_LIVE_STREAM */];
      const ls = config.liveStreamConfig;
      if (ls.windowMode !== void 0) i32[base + L[72 /* OFF_LIVE_MODE */] >> 2] = ls.windowMode;
      if (ls.windowDuration !== void 0) f64[base + L[73 /* OFF_LIVE_DURATION */] >> 3] = ls.windowDuration;
      if (ls.windowSampleCount !== void 0) u32[base + L[74 /* OFF_LIVE_SAMPLES */] >> 2] = ls.windowSampleCount;
      if (ls.yHeadroomRatio !== void 0) f64[base + L[75 /* OFF_LIVE_HEADROOM */] >> 3] = ls.yHeadroomRatio;
      if (ls.includeZeroOrigin !== void 0) u8[base + L[76 /* OFF_LIVE_ZERO */]] = ls.includeZeroOrigin ? 1 : 0;
      if (ls.adaptiveGridDensity !== void 0) u8[base + L[77 /* OFF_LIVE_ADAPTIVE */]] = ls.adaptiveGridDensity ? 1 : 0;
      if (ls.minLabelFontPt !== void 0) f64[base + L[78 /* OFF_LIVE_MIN_FONT */] >> 3] = ls.minLabelFontPt;
    }
    if (config.projection3d) {
      const base = cfgPtr + L[65 /* OFF_CFG_PROJ_3D */];
      const p3 = config.projection3d;
      if (p3.dimension !== void 0) i32[base + L[79 /* OFF_3D_DIM */] >> 2] = p3.dimension;
      if (p3.depthPixels !== void 0) f64[base + L[80 /* OFF_3D_DEPTH */] >> 3] = p3.depthPixels;
      if (p3.angleDeg !== void 0) f64[base + L[81 /* OFF_3D_ANGLE */] >> 3] = p3.angleDeg;
      if (p3.topLightFactor !== void 0) f64[base + L[82 /* OFF_3D_TOP_LIGHT */] >> 3] = p3.topLightFactor;
      if (p3.sideShadeFactor !== void 0) f64[base + L[83 /* OFF_3D_SIDE_SHADE */] >> 3] = p3.sideShadeFactor;
    }
    const writeAxis = (baseOffset, ax) => {
      if (!ax) return;
      const base = cfgPtr + baseOffset;
      if (ax.scaleType !== void 0) i32[base + L[84 /* OFF_AXIS_TYPE */] >> 2] = ax.scaleType;
      if (ax.targetTickCount !== void 0) u32[base + L[85 /* OFF_AXIS_TICKS */] >> 2] = ax.targetTickCount;
      if (ax.snapBoundsToTicks !== void 0) u8[base + L[86 /* OFF_AXIS_SNAP */]] = ax.snapBoundsToTicks ? 1 : 0;
      if (ax.anchorZero !== void 0) u8[base + L[87 /* OFF_AXIS_ANCHOR_ZERO */]] = ax.anchorZero ? 1 : 0;
    };
    writeAxis(L[66 /* OFF_CFG_X_AXIS */], config.xAxisConfig);
    writeAxis(L[67 /* OFF_CFG_Y_AXIS */], config.yAxisConfig);
    writeAxis(L[68 /* OFF_CFG_SEC_Y_AXIS */], config.secondaryYAxisConfig);
    return cfgPtr;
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
    const baseIdx = ptrArray >> 2;
    for (let i = 0; i < strings.length; ++i) {
      const sPtr = this.writeUtf8(strings[i]);
      this.rt.exports.HEAPU32[baseIdx + i] = sPtr;
    }
    return ptrArray;
  }
  writeFloat64Array(values) {
    const count = values.length;
    if (count === 0) return { ptr: 0, count: 0 };
    const ptr = this.alloc(count * 8, 8);
    if (values instanceof Float64Array) {
      this.rt.exports.HEAPF64.set(values, ptr >> 3);
    } else {
      const f64 = this.rt.exports.HEAPF64;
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
      if (count2 === 0) return { ptr: 0, count: 0 };
      const ptr2 = this.alloc(count2 * 16, 8);
      this.rt.exports.HEAPF64.set(points.subarray(0, count2 * 2), ptr2 >> 3);
      return { ptr: ptr2, count: count2 };
    }
    const count = points.length;
    if (count === 0) return { ptr: 0, count: 0 };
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
    const ptr = this.alloc(this.rt.layout[8 /* SIZE_VIEWPORT */], 8);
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
    })();
  }
  return defaultRuntimePromise;
}

// src/frame_list.ts
function resolveSafeViewport(runtime, viewport) {
  const vp = runtime.resolveViewport(viewport);
  const left = typeof vp.left === "number" && Number.isFinite(vp.left) && vp.left >= 0 ? vp.left : 56;
  const right = typeof vp.right === "number" && Number.isFinite(vp.right) && vp.right >= 0 ? vp.right : 20;
  const top = typeof vp.top === "number" && Number.isFinite(vp.top) && vp.top >= 0 ? vp.top : 24;
  const bottom = typeof vp.bottom === "number" && Number.isFinite(vp.bottom) && vp.bottom >= 0 ? vp.bottom : 40;
  const rawW = vp.width ?? vp.totalWidth ?? 800;
  const rawH = vp.height ?? vp.totalHeight ?? 450;
  return {
    width: Math.max(left + right + 16, Number.isFinite(rawW) && rawW > 0 ? rawW : 800),
    height: Math.max(top + bottom + 16, Number.isFinite(rawH) && rawH > 0 ? rawH : 450),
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
      const u32 = rt.exports.HEAPU32;
      const base = slots >> 2;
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
    return this.runtime.layout[15 /* SIZE_DRAW_COMMAND */];
  }
  destroy() {
    if (this.handle !== 0) {
      this.runtime.exports._CpFrameListDestroy(this.handle);
      this.handle = 0;
    }
  }
};

// src/canvas_renderer.ts
var CMD_PAYLOAD_OFFSET = 8;
var Canvas2DRenderer = class {
  runtime;
  textDecoder = new TextDecoder("utf-8");
  constructor(runtime) {
    this.runtime = runtime;
  }
  syncCanvasSize(canvas) {
    const rect = canvas.getBoundingClientRect();
    const dpr = Math.max(1, window.devicePixelRatio || 1);
    const cssWidth = Math.max(1, Math.floor(rect.width || canvas.clientWidth || 800));
    const cssHeight = Math.max(1, Math.floor(rect.height || canvas.clientHeight || 450));
    const targetW = Math.round(cssWidth * dpr);
    const targetH = Math.round(cssHeight * dpr);
    if (canvas.width !== targetW || canvas.height !== targetH) {
      canvas.width = targetW;
      canvas.height = targetH;
    }
    return { width: cssWidth, height: cssHeight };
  }
  renderFrameList(canvas, frameList, cssWidth, cssHeight) {
    const ctx = canvas.getContext("2d");
    if (!ctx) {
      throw new Error("Failed to acquire 2D rendering context from <canvas>.");
    }
    const measured = cssWidth !== void 0 && cssHeight !== void 0 ? { width: cssWidth, height: cssHeight } : this.syncCanvasSize(canvas);
    const dpr = Math.max(1, window.devicePixelRatio || 1);
    ctx.save();
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    const buf = frameList.getBufferView();
    if (buf.commandCount === 0 || buf.commandsPtr === 0) {
      ctx.restore();
      return;
    }
    const stride = frameList.commandStrideBytes;
    const heapU8 = this.runtime.exports.HEAPU8;
    const view = new DataView(heapU8.buffer, heapU8.byteOffset, heapU8.byteLength);
    for (let i = 0; i < buf.commandCount; ++i) {
      const cmdPtr = buf.commandsPtr + i * stride;
      const type = view.getInt32(cmdPtr, true);
      const p = cmdPtr + CMD_PAYLOAD_OFFSET;
      switch (type) {
        case 0 /* CLEAR */: {
          ctx.fillStyle = this.readRgba(view, p);
          ctx.fillRect(0, 0, measured.width, measured.height);
          break;
        }
        case 1 /* SET_CLIP */: {
          const left = view.getFloat64(p, true);
          const top = view.getFloat64(p + 8, true);
          const width = view.getFloat64(p + 16, true);
          const height = view.getFloat64(p + 24, true);
          ctx.save();
          ctx.beginPath();
          ctx.rect(left, top, width, height);
          ctx.clip();
          break;
        }
        case 2 /* RESET_CLIP */: {
          ctx.restore();
          break;
        }
        case 3 /* DRAW_LINE */: {
          const x1 = view.getFloat64(p, true);
          const y1 = view.getFloat64(p + 8, true);
          const x2 = view.getFloat64(p + 16, true);
          const y2 = view.getFloat64(p + 24, true);
          if (this.applyStroke(ctx, view, p + 32)) {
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
          if (this.applyFill(ctx, view, p + 32)) {
            ctx.fillRect(left, top, width, height);
          }
          if (this.applyStroke(ctx, view, p + 40)) {
            ctx.strokeRect(left, top, width, height);
          }
          break;
        }
        case 5 /* DRAW_CIRCLE */: {
          const cx = view.getFloat64(p, true);
          const cy = view.getFloat64(p + 8, true);
          const radius = view.getFloat64(p + 16, true);
          ctx.beginPath();
          ctx.arc(cx, cy, Math.max(0, radius), 0, Math.PI * 2);
          if (this.applyFill(ctx, view, p + 24)) {
            ctx.fill();
          }
          if (this.applyStroke(ctx, view, p + 32)) {
            ctx.stroke();
          }
          break;
        }
        case 6 /* DRAW_POLYLINE */: {
          const ptOffset = view.getUint32(p, true);
          const ptCount = view.getUint32(p + 4, true);
          if (ptCount >= 2 && this.applyStroke(ctx, view, p + 8)) {
            this.traceVertices(ctx, view, buf.pointArenaPtr, ptOffset, ptCount, false);
            ctx.stroke();
          }
          break;
        }
        case 7 /* DRAW_POLYGON */: {
          const ptOffset = view.getUint32(p, true);
          const ptCount = view.getUint32(p + 4, true);
          if (ptCount >= 3) {
            this.traceVertices(ctx, view, buf.pointArenaPtr, ptOffset, ptCount, true);
            if (this.applyFill(ctx, view, p + 8)) {
              ctx.fill();
            }
            if (this.applyStroke(ctx, view, p + 16)) {
              ctx.stroke();
            }
          }
          break;
        }
        case 8 /* DRAW_ARC_SECTOR */: {
          const cx = view.getFloat64(p, true);
          const cy = view.getFloat64(p + 8, true);
          const innerR = view.getFloat64(p + 16, true);
          const outerR = view.getFloat64(p + 24, true);
          const startRad = view.getFloat64(p + 32, true);
          const sweepRad = view.getFloat64(p + 40, true);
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
          if (this.applyFill(ctx, view, p + 48)) {
            ctx.fill();
          }
          if (this.applyStroke(ctx, view, p + 56)) {
            ctx.stroke();
          }
          break;
        }
        case 9 /* DRAW_TEXT */: {
          const ax = view.getFloat64(p, true);
          const ay = view.getFloat64(p + 8, true);
          const textOffset = view.getUint32(p + 16, true);
          const textLength = view.getUint32(p + 20, true);
          const fontSizePt = view.getFloat64(p + 24, true);
          const colorCss = this.readRgba(view, p + 32);
          const align = view.getInt32(p + 36, true);
          const baseline = view.getInt32(p + 40, true);
          const rotationDeg = view.getFloat64(p + 48, true);
          if (textLength === 0 || buf.textArenaPtr === 0) {
            break;
          }
          const textBytes = heapU8.subarray(
            buf.textArenaPtr + textOffset,
            buf.textArenaPtr + textOffset + textLength
          );
          const label = this.textDecoder.decode(textBytes);
          ctx.save();
          ctx.translate(ax, ay);
          if (rotationDeg !== 0) {
            ctx.rotate(rotationDeg * Math.PI / 180);
          }
          const fontSizePx = fontSizePt * (96 / 72);
          ctx.font = `500 ${fontSizePx.toFixed(2)}px system-ui, -apple-system, sans-serif`;
          ctx.fillStyle = colorCss;
          ctx.textAlign = this.mapTextAlign(align);
          ctx.textBaseline = this.mapTextBaseline(baseline);
          ctx.fillText(label, 0, 0);
          ctx.restore();
          break;
        }
        default:
          break;
      }
    }
    ctx.restore();
  }
  traceVertices(ctx, view, pointArenaPtr, pointOffset, pointCount, closePath) {
    if (pointArenaPtr === 0 || pointCount === 0) {
      return;
    }
    ctx.beginPath();
    for (let i = 0; i < pointCount; ++i) {
      const ptPtr = pointArenaPtr + (pointOffset + i) * 16;
      const x = view.getFloat64(ptPtr, true);
      const y = view.getFloat64(ptPtr + 8, true);
      if (i === 0) {
        ctx.moveTo(x, y);
      } else {
        ctx.lineTo(x, y);
      }
    }
    if (closePath) {
      ctx.closePath();
    }
  }
  applyFill(ctx, view, fillPtr) {
    const alpha = view.getUint8(fillPtr + 3);
    const mode = view.getInt32(fillPtr + 4, true);
    if (mode === 0 /* NONE */ || alpha === 0) {
      return false;
    }
    ctx.fillStyle = this.readRgba(view, fillPtr);
    return true;
  }
  applyStroke(ctx, view, strokePtr) {
    const alpha = view.getUint8(strokePtr + 3);
    const width = view.getFloat64(strokePtr + 8, true);
    const dash = view.getInt32(strokePtr + 16, true);
    if (width <= 0 || alpha === 0) {
      return false;
    }
    ctx.strokeStyle = this.readRgba(view, strokePtr);
    ctx.lineWidth = width;
    if (dash === 1 /* DASHED */) {
      ctx.setLineDash([6, 4]);
    } else if (dash === 2 /* DOTTED */) {
      ctx.setLineDash([2, 3]);
    } else {
      ctx.setLineDash([]);
    }
    return true;
  }
  readRgba(view, ptr) {
    const r = view.getUint8(ptr);
    const g = view.getUint8(ptr + 1);
    const b = view.getUint8(ptr + 2);
    const a = view.getUint8(ptr + 3) / 255;
    return `rgba(${r}, ${g}, ${b}, ${a.toFixed(4)})`;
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

// src/chart_base.ts
function writeUtf8CString(rt, arena, text) {
  const byteLen = rt.exports.lengthBytesUTF8(text) + 1;
  const ptr = arena.alloc(byteLen, 1);
  rt.exports.stringToUTF8(text, ptr, byteLen);
  return ptr;
}
var ChartBase = class {
  runtime;
  handle;
  ownedFrameList = null;
  ownedRenderer = null;
  constructor(runtime, handle) {
    this.runtime = runtime;
    this.handle = handle;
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
      const ovPtr = arena.zero(L[88 /* SIZE_HOVER_OVERLAY */], 8);
      const u8 = this.runtime.exports.HEAPU8;
      const u32 = this.runtime.exports.HEAPU32;
      const f64 = this.runtime.exports.HEAPF64;
      u8[ovPtr + L[89 /* OFF_HOVER_ACTIVE */]] = overlay.active ? 1 : 0;
      const cursorIdx = ovPtr + L[90 /* OFF_HOVER_CURSOR */] >> 3;
      f64[cursorIdx] = overlay.cursorPos.x;
      f64[cursorIdx + 1] = overlay.cursorPos.y;
      u32[ovPtr + L[91 /* OFF_HOVER_TEXT */] >> 2] = overlay.readoutText !== void 0 ? writeUtf8CString(this.runtime, arena, overlay.readoutText) : 0;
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
  clearData() {
    const status = this.runtime.exports._CpChartClearData(this.rawHandle);
    this.runtime.checkStatus(status, "CpChartClearData");
    return this;
  }
  ensureOwnedFrameList(viewport) {
    if (this.ownedFrameList === null) {
      this.ownedFrameList = new FrameList(this.runtime, viewport).reserve(512, 4096, 4096);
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
  computeLegendItems(viewport) {
    const L = this.runtime.layout;
    const itemSize = L[92 /* SIZE_LEGEND_ITEM */];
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
        const swIdx = base + L[94 /* OFF_LEGEND_SWATCH */] >> 3;
        const hitIdx = base + L[95 /* OFF_LEGEND_HIT */] >> 3;
        const cPtr = base + L[96 /* OFF_LEGEND_COLOR */];
        result.push({
          seriesIdx: u32[base + L[93 /* OFF_LEGEND_IDX */] >> 2],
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
          visible: u8[base + L[97 /* OFF_LEGEND_VISIBLE */]] !== 0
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
    const rerender = () => {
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
      this.setHoverOverlay({
        active: true,
        cursorPos: cursor,
        readoutText
      });
      rerender();
    };
    const onPointerLeave = () => {
      if (!enableHover || disposed || this.handle === 0) {
        return;
      }
      this.clearHoverOverlay();
      rerender();
    };
    const onClick = (evt) => {
      if (!enableLegendToggle || !options.onLegendClick || disposed || this.handle === 0) {
        return;
      }
      const rect = canvas.getBoundingClientRect();
      const px = evt.clientX - rect.left;
      const py = evt.clientY - rect.top;
      const items = this.computeLegendItems(currentViewport);
      for (const item of items) {
        const hr = item.hitRect;
        if (px >= hr.left && px <= hr.left + hr.width && py >= hr.top && py <= hr.top + hr.height) {
          options.onLegendClick(item.seriesIdx, !item.visible);
          rerender();
          break;
        }
      }
    };
    const observer = new ResizeObserver(() => {
      rerender();
    });
    observer.observe(canvas);
    if (enableHover) {
      canvas.addEventListener("pointermove", onPointerMove);
      canvas.addEventListener("pointerleave", onPointerLeave);
    }
    if (enableLegendToggle && options.onLegendClick) {
      canvas.addEventListener("click", onClick);
    }
    rerender();
    return {
      rerender,
      dispose: () => {
        if (disposed) {
          return;
        }
        disposed = true;
        observer.disconnect();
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
      this.runtime.exports._CpChartDestroy(this.handle);
      this.handle = 0;
    }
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
  const ptr = arena.zero(L[99 /* SIZE_LINE_SPEC */], 8);
  const namePtr = spec.name !== void 0 ? arena.writeUtf8(spec.name) : 0;
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const u32 = rt.exports.HEAPU32;
  const f64 = rt.exports.HEAPF64;
  u32[ptr >> 2] = namePtr;
  if (spec.color !== void 0) {
    u8[ptr + L[112 /* OFF_LINE_HAS_COLOR */]] = 1;
    rt.writeRgba(ptr + L[113 /* OFF_LINE_COLOR */], spec.color);
  }
  i32[ptr + L[114 /* OFF_LINE_MODE */] >> 2] = spec.mode ?? 0 /* LINE_ONLY */;
  i32[ptr + L[115 /* OFF_LINE_DASH */] >> 2] = spec.dashStyle ?? 0 /* SOLID */;
  f64[ptr + L[116 /* OFF_LINE_WIDTH */] >> 3] = spec.lineWidth ?? 0;
  u8[ptr + L[117 /* OFF_LINE_MARKERS */]] = spec.showMarkers ? 1 : 0;
  u8[ptr + L[118 /* OFF_LINE_VISIBLE */]] = spec.visible ?? true ? 1 : 0;
  i32[ptr + L[119 /* OFF_LINE_DECIM */] >> 2] = spec.decimation ?? 1 /* LTTB */;
  u32[ptr + L[120 /* OFF_LINE_MAX_PTS */] >> 2] = spec.maxRenderPoints ?? 4e3;
  u32[ptr + L[111 /* OFF_LINE_MAX_RETAINED */] >> 2] = spec.maxRetainedSamples ?? 65536;
  return ptr;
}
function writeScatterSeriesSpec(arena, rt, spec) {
  const L = rt.layout;
  const ptr = arena.zero(L[101 /* SIZE_SCATTER_SPEC */], 8);
  const namePtr = spec.name !== void 0 ? arena.writeUtf8(spec.name) : 0;
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const u32 = rt.exports.HEAPU32;
  const f64 = rt.exports.HEAPF64;
  u32[ptr >> 2] = namePtr;
  if (spec.color !== void 0) {
    u8[ptr + L[121 /* OFF_SCAT_HAS_COLOR */]] = 1;
    rt.writeRgba(ptr + L[122 /* OFF_SCAT_COLOR */], spec.color);
  }
  f64[ptr + L[123 /* OFF_SCAT_RADIUS */] >> 3] = spec.pointRadius ?? 4;
  u8[ptr + L[124 /* OFF_SCAT_ALPHA */]] = (spec.fillAlpha ?? 210) & 255;
  u8[ptr + L[125 /* OFF_SCAT_STEMS */]] = spec.showDropStemsIn3d ?? true ? 1 : 0;
  u8[ptr + L[126 /* OFF_SCAT_VISIBLE */]] = spec.visible ?? true ? 1 : 0;
  i32[ptr + L[127 /* OFF_SCAT_DECIM */] >> 2] = spec.decimation ?? 0 /* NONE */;
  u32[ptr + L[128 /* OFF_SCAT_MAX_PTS */] >> 2] = spec.maxRenderPoints ?? 1e4;
  return ptr;
}
function writeBarColumnOptions(arena, rt, options) {
  const L = rt.layout;
  const ptr = arena.zero(L[103 /* SIZE_BAR_COL_OPTS */], 8);
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const f64 = rt.exports.HEAPF64;
  i32[ptr + L[134 /* OFF_BC_STACK */] >> 2] = options?.stackMode ?? 0 /* GROUPED */;
  f64[ptr + L[135 /* OFF_BC_FILL_RATIO */] >> 3] = options?.categoryFillRatio ?? 0.72;
  f64[ptr + L[136 /* OFF_BC_GAP_RATIO */] >> 3] = options?.groupGapRatio ?? 0.14;
  u8[ptr + L[137 /* OFF_BC_SHOW_CAT */]] = options?.showCategoryLabels ?? true ? 1 : 0;
  u8[ptr + L[138 /* OFF_BC_SHOW_VAL */]] = options?.showValueLabels ? 1 : 0;
  return ptr;
}
function writeCategoricalSeriesSpec(arena, rt, spec) {
  const L = rt.layout;
  const ptr = arena.zero(L[102 /* SIZE_CAT_SPEC */], 8);
  const namePtr = spec.name !== void 0 ? arena.writeUtf8(spec.name) : 0;
  const vals = arena.writeFloat64Array(spec.values);
  const u8 = rt.exports.HEAPU8;
  const u32 = rt.exports.HEAPU32;
  u32[ptr >> 2] = namePtr;
  if (spec.color !== void 0) {
    u8[ptr + L[129 /* OFF_CAT_HAS_COLOR */]] = 1;
    rt.writeRgba(ptr + L[130 /* OFF_CAT_COLOR */], spec.color);
  }
  u8[ptr + L[131 /* OFF_CAT_VISIBLE */]] = spec.visible ?? true ? 1 : 0;
  u32[ptr + L[132 /* OFF_CAT_VALUES */] >> 2] = vals.ptr;
  u32[ptr + L[133 /* OFF_CAT_COUNT */] >> 2] = vals.count;
  return ptr;
}
function writeComboLineSeriesSpec(arena, rt, spec) {
  const L = rt.layout;
  const ptr = arena.zero(L[104 /* SIZE_COMBO_LINE_SPEC */], 8);
  const namePtr = spec.name !== void 0 ? arena.writeUtf8(spec.name) : 0;
  const vals = arena.writeFloat64Array(spec.values);
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const u32 = rt.exports.HEAPU32;
  const f64 = rt.exports.HEAPF64;
  u32[ptr >> 2] = namePtr;
  if (spec.color !== void 0) {
    u8[ptr + L[139 /* OFF_COMBO_HAS_COLOR */]] = 1;
    rt.writeRgba(ptr + L[140 /* OFF_COMBO_COLOR */], spec.color);
  }
  i32[ptr + L[141 /* OFF_COMBO_MODE */] >> 2] = spec.mode ?? 0 /* LINE_ONLY */;
  i32[ptr + L[142 /* OFF_COMBO_DASH */] >> 2] = spec.dashStyle ?? 0 /* SOLID */;
  f64[ptr + L[143 /* OFF_COMBO_WIDTH */] >> 3] = spec.lineWidth ?? 0;
  u8[ptr + L[144 /* OFF_COMBO_MARKERS */]] = spec.showMarkers ? 1 : 0;
  u8[ptr + L[145 /* OFF_COMBO_SEC_Y */]] = spec.useSecondaryYAxis ? 1 : 0;
  u8[ptr + L[146 /* OFF_COMBO_VISIBLE */]] = spec.visible ?? true ? 1 : 0;
  u32[ptr + L[147 /* OFF_COMBO_VALUES */] >> 2] = vals.ptr;
  u32[ptr + L[148 /* OFF_COMBO_COUNT */] >> 2] = vals.count;
  return ptr;
}
function writeCandlestickOptions(arena, rt, options) {
  const L = rt.layout;
  const ptr = arena.zero(L[105 /* SIZE_CANDLE_OPTS */], 8);
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const f64 = rt.exports.HEAPF64;
  i32[ptr + L[149 /* OFF_CND_STYLE */] >> 2] = options?.style ?? 0 /* CANDLESTICK */;
  f64[ptr + L[150 /* OFF_CND_BODY_RATIO */] >> 3] = options?.bodyWidthRatio ?? 0.64;
  f64[ptr + L[151 /* OFF_CND_WICK_PX */] >> 3] = options?.wickWidthPx ?? 1.5;
  u8[ptr + L[152 /* OFF_CND_HOLLOW */]] = options?.hollowBullish ? 1 : 0;
  u8[ptr + L[153 /* OFF_CND_SHOW_CAT */]] = options?.showCategoryLabels ?? true ? 1 : 0;
  if (options?.bullishColor !== void 0) {
    u8[ptr + L[154 /* OFF_CND_HAS_BULL */]] = 1;
    rt.writeRgba(ptr + L[155 /* OFF_CND_BULL_COLOR */], options.bullishColor);
  }
  if (options?.bearishColor !== void 0) {
    u8[ptr + L[156 /* OFF_CND_HAS_BEAR */]] = 1;
    rt.writeRgba(ptr + L[157 /* OFF_CND_BEAR_COLOR */], options.bearishColor);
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
  u32[ptr + L[14 /* OFF_OHLC_LABEL */] >> 2] = labelPtr;
}
function writePieChartOptions(arena, rt, options) {
  const L = rt.layout;
  const ptr = arena.zero(L[107 /* SIZE_PIE_OPTS */], 8);
  const u8 = rt.exports.HEAPU8;
  const f64 = rt.exports.HEAPF64;
  f64[ptr + L[163 /* OFF_PIE_INNER_RATIO */] >> 3] = options?.innerRadiusRatio ?? 0;
  f64[ptr + L[164 /* OFF_PIE_START_DEG */] >> 3] = options?.startAngleDeg ?? -90;
  f64[ptr + L[165 /* OFF_PIE_EXPLODE_PX */] >> 3] = options?.explodeOffsetPx ?? 12;
  f64[ptr + L[166 /* OFF_PIE_EXTRUDE_PX */] >> 3] = options?.extrudeDepthPx ?? 18;
  u8[ptr + L[167 /* OFF_PIE_SHOW_LABELS */]] = options?.showSliceLabels ?? true ? 1 : 0;
  u8[ptr + L[168 /* OFF_PIE_SHOW_PCT */]] = options?.showPercentages ?? true ? 1 : 0;
  return ptr;
}
function writePieSliceAt(arena, rt, ptr, slice) {
  const L = rt.layout;
  const labelPtr = slice.label !== void 0 ? arena.writeUtf8(slice.label) : 0;
  const u8 = rt.exports.HEAPU8;
  const u32 = rt.exports.HEAPU32;
  const f64 = rt.exports.HEAPF64;
  u32[ptr >> 2] = labelPtr;
  f64[ptr + L[158 /* OFF_PIE_VALUE */] >> 3] = slice.value;
  if (slice.color !== void 0) {
    u8[ptr + L[159 /* OFF_PIE_HAS_COLOR */]] = 1;
    rt.writeRgba(ptr + L[160 /* OFF_PIE_COLOR */], slice.color);
  }
  u8[ptr + L[161 /* OFF_PIE_EXPLODED */]] = slice.exploded ? 1 : 0;
  u8[ptr + L[162 /* OFF_PIE_VISIBLE */]] = slice.visible ?? true ? 1 : 0;
}
function writeHeatmapOptions(arena, rt, options) {
  const L = rt.layout;
  const ptr = arena.zero(L[108 /* SIZE_HEATMAP_OPTS */], 8);
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const f64 = rt.exports.HEAPF64;
  i32[ptr + L[169 /* OFF_HM_PALETTE */] >> 2] = options?.palette ?? 0 /* VIRIDIS */;
  if (options?.minValue !== void 0) {
    u8[ptr + L[170 /* OFF_HM_HAS_MIN */]] = 1;
    f64[ptr + L[171 /* OFF_HM_MIN_VAL */] >> 3] = options.minValue;
  }
  if (options?.maxValue !== void 0) {
    u8[ptr + L[172 /* OFF_HM_HAS_MAX */]] = 1;
    f64[ptr + L[173 /* OFF_HM_MAX_VAL */] >> 3] = options.maxValue;
  }
  f64[ptr + L[174 /* OFF_HM_GAP_PX */] >> 3] = options?.cellGapPx ?? 1;
  u8[ptr + L[175 /* OFF_HM_SHOW_AXIS */]] = options?.showAxisLabels ?? true ? 1 : 0;
  u8[ptr + L[176 /* OFF_HM_SHOW_CELL */]] = options?.showCellValues ? 1 : 0;
  u8[ptr + L[177 /* OFF_HM_PRECISION */]] = (options?.valuePrecision ?? 2) & 255;
  return ptr;
}
function writeHistogramOptions(arena, rt, options) {
  const L = rt.layout;
  const ptr = arena.zero(L[110 /* SIZE_HIST_OPTS */], 8);
  const namePtr = options?.seriesName !== void 0 ? arena.writeUtf8(options.seriesName) : 0;
  const u8 = rt.exports.HEAPU8;
  const i32 = rt.exports.HEAP32;
  const u32 = rt.exports.HEAPU32;
  const f64 = rt.exports.HEAPF64;
  if (options?.seriesName !== void 0) {
    u32[ptr + L[178 /* OFF_HIST_NAME */] >> 2] = namePtr;
  }
  i32[ptr + L[179 /* OFF_HIST_RULE */] >> 2] = options?.binRule ?? 2 /* FREEDMAN_DIACONIS */;
  i32[ptr + L[180 /* OFF_HIST_NORM */] >> 2] = options?.normalization ?? 0 /* COUNT */;
  u32[ptr + L[181 /* OFF_HIST_FIXED_CNT */] >> 2] = options?.fixedBinCount ?? 10;
  u32[ptr + L[182 /* OFF_HIST_MAX_CNT */] >> 2] = options?.maxBinCount ?? 128;
  f64[ptr + L[183 /* OFF_HIST_GAP_PX */] >> 3] = options?.binGapPx ?? 1.5;
  if (options?.color !== void 0) {
    u8[ptr + L[184 /* OFF_HIST_HAS_COLOR */]] = 1;
    rt.writeRgba(ptr + L[185 /* OFF_HIST_COLOR */], options.color);
  }
  u8[ptr + L[186 /* OFF_HIST_SHOW_LABELS */]] = options?.showBinLabels ? 1 : 0;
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
      const hitPtr = arena.zero(L[100 /* SIZE_LINE_HIT */], 8);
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
    const sampleSize = this.runtime.layout[10 /* SIZE_OHLC_SAMPLE */];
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
    const sampleSize = this.runtime.layout[10 /* SIZE_OHLC_SAMPLE */];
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
    const sampleSize = this.runtime.layout[10 /* SIZE_OHLC_SAMPLE */];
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
    const sliceSize = this.runtime.layout[106 /* SIZE_PIE_SLICE_SPEC */];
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
    const sliceSize = this.runtime.layout[106 /* SIZE_PIE_SLICE_SPEC */];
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
      const colorPtr = arena.alloc(runtime.layout[3 /* SIZE_COLOR_RGBA */], 4);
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
    const binSize = L[109 /* SIZE_HIST_BIN */];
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
          upper: f64[ptr + L[187 /* OFF_BIN_UPPER */] >> 3],
          count: u32[ptr + L[188 /* OFF_BIN_COUNT */] >> 2],
          normalizedValue: f64[ptr + L[189 /* OFF_BIN_NORM_VAL */] >> 3]
        });
      }
      return result;
    });
  }
};
var LiveTelemetryChart = class extends LineChart {
  queue;
  seriesIdx;
  drainScratch;
  constructor(runtime, config = {}, seriesSpec = {}, queueCapacity = 16384) {
    super(runtime, {
      ...config,
      scaleMode: config.scaleMode ?? 1 /* LIVE_SLIDING */
    });
    this.queue = new SpscTelemetryQueue(runtime, queueCapacity);
    this.drainScratch = new Float64Array(4096 * 2);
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
  get telemetryQueue() {
    return this.queue;
  }
  get streamSeriesIndex() {
    return this.seriesIdx;
  }
  pushSample(x, y) {
    return this.queue.tryPush(x, y);
  }
  flushQueue(maxBatch = 4096) {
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
    super.destroy();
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
        target.set(
          this.runtime.exports.HEAPF64.subarray(srcBase, srcBase + drained * 2)
        );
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
      this.runtime.exports._CpSpscQueueDestroy(this.handle);
      this.handle = 0;
    }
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
      this.runtime.exports._CpRingBufferDestroy(this.handle);
      this.handle = 0;
    }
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
    const statsPtr = arena.alloc(runtime.layout[98 /* SIZE_SUMMARY_STATS */], 8);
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
// Annotate the CommonJS export names for ESM import in node:
0 && (module.exports = {
  BarChart,
  CandlestickChart,
  Canvas2DRenderer,
  ChartBase,
  ChartplusError,
  ChartplusRuntime,
  ColumnChart,
  ComboChart,
  CpCandleStyle,
  CpCategoricalStackMode,
  CpChartScaleMode,
  CpChartType,
  CpDecimationAlgorithm,
  CpDrawCommandType,
  CpFillMode,
  CpHeatmapPalette,
  CpHistogramBinRule,
  CpHistogramNormalization,
  CpLineDashStyle,
  CpLineSeriesMode,
  CpLiveWindowMode,
  CpOverflowPolicy,
  CpRenderDimension,
  CpScaleType,
  CpStatus,
  CpTextAlign,
  CpTextBaseline,
  CpThemePreset,
  FrameList,
  HeatmapChart,
  HistogramChart,
  LineChart,
  LiveTelemetryChart,
  PieChart,
  RingBuffer,
  ScatterChart,
  ScratchArena,
  SpscTelemetryQueue,
  TelemetryRingBuffer,
  computeSeriesStats,
  decimateLttb,
  decimateMinMax,
  hexToRgba,
  initChartplus,
  rgba
});
//# sourceMappingURL=index.cjs.map