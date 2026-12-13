// bindings/js/src/wasm_loader.ts
// SPDX-License-Identifier: Apache-2.0
import { CpStatus } from "./enums.js";
import { ChartplusError } from "./errors.js";
import type {
    AbiCapabilities,
    AbiVersion,
    ChartConfig,
    ColorRgba,
    ExportOptions,
    Point2DInput,
    Viewport,
} from "./types.js";

const DEFAULT_SCRATCH_BYTES = 64 * 1024;
const MAX_RETAINED_SCRATCH_BYTES = 256 * 1024;
const MAX_SINGLE_SCRATCH_BYTES = 256 * 1024 * 1024;

export interface ChartplusWasmExports {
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
    _CpChartComputeLegendItems(
        chart: number,
        viewportPtr: number,
        outItemsPtr: number,
        itemCap: number,
        outCountPtr: number,
    ): number;

    _CpDecimateLttb(
        srcPtr: number,
        srcCount: number,
        dstPtr: number,
        dstCap: number,
        targetCount: number,
        outWrittenPtr: number,
    ): number;
    _CpDecimateMinMax(
        srcPtr: number,
        srcCount: number,
        dstPtr: number,
        dstCap: number,
        bucketCount: number,
        outWrittenPtr: number,
    ): number;
    _CpComputeSeriesStats(srcPtr: number, srcCount: number, outStatsPtr: number): number;

    _CpChartLineCreate(configPtr: number, outChartPtr: number): number;
    _CpChartLineAddSeries(
        chart: number,
        specPtr: number,
        ptsPtr: number,
        ptCount: number,
        outSeriesIdxPtr: number,
    ): number;
    _CpChartLineUpdateSeriesData(chart: number, seriesIdx: number, ptsPtr: number, ptCount: number): number;
    _CpChartLinePushLiveSample(chart: number, seriesIdx: number, pointPtr: number): number;
    _CpChartLinePushLiveSamples(chart: number, seriesIdx: number, ptsPtr: number, ptCount: number): number;
    _CpChartLineResetLiveSessionYBounds(chart: number): number;
    _CpChartLineSetSeriesVisible(chart: number, seriesIdx: number, visible: number): number;
    _CpChartLineClearSeries(chart: number): number;
    _CpChartLineFindNearestPoint(
        chart: number,
        viewportPtr: number,
        cursorPtr: number,
        maxRadiusPx: number,
        outFoundPtr: number,
        outHitPtr: number,
    ): number;

    _CpChartScatterCreate(configPtr: number, outChartPtr: number): number;
    _CpChartScatterAddSeries(
        chart: number,
        specPtr: number,
        ptsPtr: number,
        ptCount: number,
        outSeriesIdxPtr: number,
    ): number;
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
    _CpChartHeatmapSetMatrix(
        chart: number,
        rows: number,
        cols: number,
        valuesPtr: number,
        valueCount: number,
    ): number;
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

    // Export & TrueType Font C FFI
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

    // Extended 17 Charts & ChartComposite C FFI
    _CpChartHeikinAshiCreate(configPtr: number, outChartPtr: number): number;
    _CpChartHeikinAshiSetSamples(chart: number, samplesPtr: number, count: number): number;
    _CpChartRenkoCreate(configPtr: number, brickSize: number, outChartPtr: number): number;
    _CpChartRenkoSetPrices(chart: number, pricesPtr: number, count: number): number;
    _CpChartKagiCreate(configPtr: number, usePercentage: number, reversalValue: number, outChartPtr: number): number;
    _CpChartKagiSetPrices(chart: number, pricesPtr: number, count: number): number;
    _CpChartVolumeProfileCreate(configPtr: number, rowCount: number, valueAreaRatio: number, outChartPtr: number): number;
    _CpChartVolumeProfileSetBars(chart: number, barsPtr: number, count: number): number;
    _CpChartBoxWhiskerCreate(configPtr: number, notched: number, showOutliers: number, outChartPtr: number): number;
    _CpWasmBoxWhiskerAddGroup(
        chart: number,
        labelPtr: number,
        samplesPtr: number,
        count: number,
        hasColor: number,
        packedRgba: number,
    ): number;
    _CpChartViolinCreate(configPtr: number, showInnerBox: number, outChartPtr: number): number;
    _CpWasmViolinAddGroup(
        chart: number,
        labelPtr: number,
        samplesPtr: number,
        count: number,
        hasColor: number,
        packedRgba: number,
    ): number;
    _CpChartBubbleCreate(configPtr: number, minRadiusPx: number, maxRadiusPx: number, outChartPtr: number): number;
    _CpWasmBubbleAddSeries(
        chart: number,
        namePtr: number,
        pointsPtr: number,
        count: number,
        hasColor: number,
        packedRgba: number,
        outSeriesIdxPtr: number,
    ): number;
    _CpChartContourCreate(configPtr: number, levelCount: number, renderMode: number, outChartPtr: number): number;
    _CpChartContourSetUniformGrid(
        chart: number,
        rows: number,
        cols: number,
        xMin: number,
        xMax: number,
        yMin: number,
        yMax: number,
        valuesPtr: number,
        valueCount: number,
    ): number;
    _CpChartErrorBarCreate(configPtr: number, outChartPtr: number): number;
    _CpWasmErrorBarAddSeries(
        chart: number,
        namePtr: number,
        pointsPtr: number,
        count: number,
        connectLine: number,
        showConfidenceBand: number,
        hasColor: number,
        packedRgba: number,
        outSeriesIdxPtr: number,
    ): number;
    _CpChartHorizonCreate(configPtr: number, bandCount: number, baseline: number, outChartPtr: number): number;
    _CpChartHorizonAddSeries(
        chart: number,
        namePtr: number,
        pointsPtr: number,
        count: number,
        outLaneIdxPtr: number,
    ): number;
    _CpChartRadarCreate(configPtr: number, circleGrid: number, ringCount: number, outChartPtr: number): number;
    _CpChartRadarSetAxes(
        chart: number,
        labelsPtr: number,
        minValsPtr: number,
        maxValsPtr: number,
        count: number,
    ): number;
    _CpWasmRadarAddSeries(
        chart: number,
        namePtr: number,
        valuesPtr: number,
        count: number,
        fillArea: number,
        hasColor: number,
        packedRgba: number,
        outSeriesIdxPtr: number,
    ): number;
    _CpChartGanttCreate(configPtr: number, showProgressFill: number, outChartPtr: number): number;
    _CpWasmGanttAddTask(
        chart: number,
        labelPtr: number,
        groupPtr: number,
        startVal: number,
        endVal: number,
        progress: number,
        isMilestone: number,
        hasColor: number,
        packedRgba: number,
        outTaskIdxPtr: number,
    ): number;
    _CpChartWaterfallCreate(configPtr: number, showConnectors: number, outChartPtr: number): number;
    _CpWasmWaterfallAddStep(
        chart: number,
        labelPtr: number,
        value: number,
        kind: number,
        hasColor: number,
        packedRgba: number,
    ): number;
    _CpChartPolarCreate(configPtr: number, useRadians: number, clockwise: number, outChartPtr: number): number;
    _CpWasmPolarAddSeries(
        chart: number,
        namePtr: number,
        pointsPtr: number,
        count: number,
        closeLoop: number,
        fillArea: number,
        hasColor: number,
        packedRgba: number,
        outSeriesIdxPtr: number,
    ): number;
    _CpChartSmithCreate(configPtr: number, outChartPtr: number): number;
    _CpWasmSmithAddTrace(
        chart: number,
        namePtr: number,
        inputMode: number,
        pointsPtr: number,
        count: number,
        showMarkers: number,
        hasColor: number,
        packedRgba: number,
        outTraceIdxPtr: number,
    ): number;
    _CpChartFunnelCreate(configPtr: number, stepped: number, outChartPtr: number): number;
    _CpWasmFunnelAddStage(
        chart: number,
        labelPtr: number,
        value: number,
        hasColor: number,
        packedRgba: number,
    ): number;
    _CpChartCompositeCreate(configPtr: number, outChartPtr: number): number;
    _CpChartCompositeAddLayer(
        composite: number,
        layerChart: number,
        yAxis: number,
        outLayerIdxPtr: number,
    ): number;
    _CpChartCompositeSetLayerVisible(composite: number, layerIdx: number, visible: number): number;
    _CpChartCompositeClearLayers(composite: number): number;
    _CpChartWindRoseCreate(
        configPtr: number,
        sectorCount: number,
        calmRadiusRatio: number,
        outChartPtr: number,
    ): number;
    _CpWasmWindRoseAddBand(
        chart: number,
        namePtr: number,
        sectorValuesPtr: number,
        count: number,
        hasColor: number,
        packedRgba: number,
        outBandIdxPtr: number,
    ): number;
    _CpChartSunburstCreate(
        configPtr: number,
        innerRadiusRatio: number,
        showLabels: number,
        outChartPtr: number,
    ): number;
    _CpWasmSunburstAddNode(
        chart: number,
        nodeIdPtr: number,
        parentIdPtr: number,
        labelPtr: number,
        value: number,
        hasColor: number,
        packedRgba: number,
        outNodeIdxPtr: number,
    ): number;
    _CpChartSunburstSetNodeVisible(chart: number, nodeIdx: number, visible: number): number;
    _CpCheckAbiCompatibility(
        expectedMajor: number,
        expectedMinor: number,
        expectedStructAbi: number,
    ): number;
    _CpGetAbiCapabilities(outCapsPtr: number): number;
    _CpWasmSankeyCreate(
        configPtr: number,
        nodeWidthPx: number,
        nodePaddingPx: number,
        linkOpacity: number,
        curvature: number,
        layoutIterations: number,
        colorMode: number,
        showLabels: number,
        showValues: number,
        outChartPtr: number,
    ): number;
    _CpWasmSankeyAddNode(
        chart: number,
        idPtr: number,
        labelPtr: number,
        hasLayer: number,
        layer: number,
        hasColor: number,
        packedRgba: number,
        visible: number,
        outNodeIdxPtr: number,
    ): number;
    _CpWasmSankeyAddLink(
        chart: number,
        srcIdPtr: number,
        dstIdPtr: number,
        labelPtr: number,
        value: number,
        hasColor: number,
        packedRgba: number,
        visible: number,
        outLinkIdxPtr: number,
    ): number;
    _CpChartSankeySetNodeVisible(chart: number, nodeIdx: number, visible: number): number;
    _CpWasmTreemapCreate(
        configPtr: number,
        outerPaddingPx: number,
        innerPaddingPx: number,
        headerHeightPx: number,
        borderWidthPx: number,
        showGroupHeaders: number,
        showLabels: number,
        showValues: number,
        outChartPtr: number,
    ): number;
    _CpWasmTreemapAddNode(
        chart: number,
        idPtr: number,
        parentIdPtr: number,
        labelPtr: number,
        value: number,
        hasColor: number,
        packedRgba: number,
        visible: number,
        outNodeIdxPtr: number,
    ): number;
    _CpChartTreemapSetNodeVisible(chart: number, nodeIdx: number, visible: number): number;
    _CpWasmCalendarHeatmapCreate(
        configPtr: number,
        colorRamp: number,
        cellGapPx: number,
        weekStartsMonday: number,
        showMonthLabels: number,
        showWeekdayLabels: number,
        showEmptyDays: number,
        hasMinOverride: number,
        minOverride: number,
        hasMaxOverride: number,
        maxOverride: number,
        outChartPtr: number,
    ): number;
    _CpWasmCalendarHeatmapAddSample(
        chart: number,
        year: number,
        month: number,
        day: number,
        value: number,
    ): number;
    _CpWasmCalendarHeatmapSetSamples(
        chart: number,
        ymdTriplesPtr: number,
        valuesPtr: number,
        count: number,
    ): number;

    // WASM struct-return wrappers
    _CpWasmGetAbiVersion(outVersionPtr: number): void;
    _CpWasmDefaultMargins(outMarginsPtr: number): void;
    _CpWasmMakeViewport(w: number, h: number, outViewportPtr: number): void;
    _CpWasmDefaultChartConfig(outConfigPtr: number): void;
    _CpWasmDefaultExportOptions(outOptionsPtr: number): void;
    _CpWasmHeatmapSamplePalette(palette: number, normalizedT: number, outColorPtr: number): void;
    _CpWasmGetLayoutTableLength(): number;
    _CpWasmGetLayoutTable(outEntriesPtr: number, entryCap: number): number;
}

export const LayoutIdx = {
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
    SIZE_SMITH_POINT: 219,
} as const;

export function packRgba(color?: ColorRgba): number {
    if (!color) {
        return 0;
    }
    const r = color.r & 0xff;
    const g = color.g & 0xff;
    const b = color.b & 0xff;
    const a = (color.a ?? 255) & 0xff;
    return (r | (g << 8) | (b << 16) | (a << 24)) >>> 0;
}

interface NativeFinalizerToken {
    readonly disposeFn: () => void;
}

const nativeHandleRegistry: FinalizationRegistry<NativeFinalizerToken> | null =
    typeof FinalizationRegistry === "function"
        ? new FinalizationRegistry<NativeFinalizerToken>((held) => {
              held.disposeFn();
          })
        : null;

export function registerNativeFinalizer(target: object, disposeFn: () => void): void {
    nativeHandleRegistry?.register(target, { disposeFn }, target);
}

export function unregisterNativeFinalizer(target: object): void {
    nativeHandleRegistry?.unregister(target);
}

export class ChartplusRuntime {
    public readonly exports: ChartplusWasmExports;
    public readonly layout: Uint32Array;
    private scratchPtr: number;
    private scratchCap: number;
    private scratchOffset = 0;
    private readonly retiredScratchPtrs: number[] = [];

    public constructor(exports: ChartplusWasmExports) {
        this.exports = exports;

        const len = exports._CpWasmGetLayoutTableLength();
        const tablePtr = exports._malloc(len * 4);
        if (tablePtr === 0) {
            throw new Error("ChartplusRuntime: failed to allocate WASM layout table.");
        }
        exports._CpWasmGetLayoutTable(tablePtr, len);
        this.layout = new Uint32Array(
            exports.HEAPU32.subarray(tablePtr >> 2, (tablePtr >> 2) + len),
        );
        exports._free(tablePtr);

        this.scratchCap = DEFAULT_SCRATCH_BYTES;
        this.scratchPtr = exports._malloc(this.scratchCap);
        if (this.scratchPtr === 0) {
            throw new Error("ChartplusRuntime: failed to allocate initial scratch arena.");
        }
    }

    private cachedDefaultMargins:
        | { readonly left: number; readonly right: number; readonly top: number; readonly bottom: number }
        | null = null;

    public destroy(): void {
        for (let i = 0; i < this.retiredScratchPtrs.length; ++i) {
            this.exports._free(this.retiredScratchPtrs[i]!);
        }
        this.retiredScratchPtrs.length = 0;

        if (this.scratchPtr !== 0) {
            this.exports._free(this.scratchPtr);
            this.scratchPtr = 0;
            this.scratchCap = 0;
        }
    }

    public [Symbol.dispose](): void {
        this.destroy();
    }

    public withScratch<T>(fn: (arena: ScratchArena) => T): T {
        const savedOffset = this.scratchOffset;
        const arena = new ScratchArena(this);
        try {
            return fn(arena);
        } finally {
            this.scratchOffset = savedOffset;
            if (savedOffset === 0) {
                if (this.retiredScratchPtrs.length > 0) {
                    for (let i = 0; i < this.retiredScratchPtrs.length; ++i) {
                        this.exports._free(this.retiredScratchPtrs[i]!);
                    }
                    this.retiredScratchPtrs.length = 0;
                }
                // Shrink oversized scratch buffer back to baseline so 1M-point uploads don't stay resident
                if (this.scratchCap > MAX_RETAINED_SCRATCH_BYTES && this.scratchPtr !== 0) {
                    this.exports._free(this.scratchPtr);
                    this.scratchCap = DEFAULT_SCRATCH_BYTES;
                    this.scratchPtr = this.exports._malloc(this.scratchCap);
                }
            }
        }
    }

    public allocScratch(bytes: number, align = 8): number {
        if (this.scratchPtr === 0) {
            throw new Error("ChartplusRuntime: cannot allocate from a destroyed runtime.");
        }
        if (!Number.isFinite(bytes) || bytes < 0 || bytes > MAX_SINGLE_SCRATCH_BYTES) {
            throw new RangeError(
                `ChartplusRuntime: invalid scratch allocation size (${String(bytes)} bytes).`,
            );
        }
        let aligned = (this.scratchOffset + (align - 1)) & ~(align - 1);
        let next = aligned + Math.max(bytes, 8);
        if (next > this.scratchCap) {
            let newCap = Math.max(this.scratchCap, DEFAULT_SCRATCH_BYTES) * 2;
            while (newCap < next) {
                newCap *= 2;
            }
            const newPtr = this.exports._malloc(newCap);
            if (newPtr === 0) {
                throw new Error(
                    `ChartplusRuntime: failed to allocate ${newCap} bytes for scratch arena.`,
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

    public checkStatus(status: number, context?: string): void {
        const code = status as CpStatus;
        if (code === CpStatus.OK) {
            return;
        }
        const statusPtr = this.exports._CpStatusToString(status);
        const statusName = statusPtr ? this.exports.UTF8ToString(statusPtr) : "UNKNOWN";
        const errPtr = this.exports._CpGetLastErrorMessage();
        const nativeDetail = errPtr ? this.exports.UTF8ToString(errPtr) : "";
        throw new ChartplusError(code, statusName, nativeDetail, context);
    }

    public getAbiVersion(): AbiVersion {
        return this.withScratch((arena) => {
            const ptr = arena.alloc(this.layout[LayoutIdx.SIZE_ABI_VERSION]!, 4);
            this.exports._CpWasmGetAbiVersion(ptr);
            const u32 = this.exports.HEAPU32;
            const idx = ptr >> 2;
            return {
                major: u32[idx]!,
                minor: u32[idx + 1]!,
                patch: u32[idx + 2]!,
                structAbi: u32[idx + 3]!,
            };
        });
    }

    public checkAbiCompatibility(
        expectedMajor: number,
        expectedMinor: number,
        expectedStructAbi = 1,
    ): boolean {
        return (
            this.exports._CpCheckAbiCompatibility(
                expectedMajor,
                expectedMinor,
                expectedStructAbi,
            ) === (CpStatus.OK as number)
        );
    }

    public getAbiCapabilities(): AbiCapabilities {
        return this.withScratch((arena) => {
            const CAPS_SIZE = 48;
            const ptr = arena.alloc(CAPS_SIZE, 8);
            this.exports.HEAPU32[ptr >> 2] = CAPS_SIZE;
            const status = this.exports._CpGetAbiCapabilities(ptr);
            this.checkStatus(status, "CpGetAbiCapabilities");
            const u32 = this.exports.HEAPU32;
            const i32 = ptr >> 2;
            const maxStrLo = u32[i32 + 4]!;
            const maxStrHi = u32[i32 + 5]!;
            const maxElemLo = u32[i32 + 6]!;
            const maxElemHi = u32[i32 + 7]!;
            return {
                structSize: u32[i32]!,
                chartTypeCount: u32[i32 + 1]!,
                pointerWidthBytes: u32[i32 + 2]!,
                featureFlags: u32[i32 + 3]!,
                maxStringBytes: maxStrLo + maxStrHi * 0x1_0000_0000,
                maxElementCount: maxElemLo + maxElemHi * 0x1_0000_0000,
            };
        });
    }

    public resolveViewport(vp: Viewport): {
        width: number;
        height: number;
        left: number;
        right: number;
        top: number;
        bottom: number;
    } {
        if (this.cachedDefaultMargins === null) {
            this.cachedDefaultMargins = this.withScratch((arena) => {
                const mPtr = arena.alloc(this.layout[LayoutIdx.SIZE_MARGINS]!, 8);
                this.exports._CpWasmDefaultMargins(mPtr);
                const f64 = this.exports.HEAPF64;
                const idx = mPtr >> 3;
                return {
                    left: f64[idx]!,
                    right: f64[idx + 1]!,
                    top: f64[idx + 2]!,
                    bottom: f64[idx + 3]!,
                };
            });
        }
        const defaults = this.cachedDefaultMargins;
        return {
            width: vp.width,
            height: vp.height,
            left: vp.margins?.left ?? defaults.left,
            right: vp.margins?.right ?? defaults.right,
            top: vp.margins?.top ?? defaults.top,
            bottom: vp.margins?.bottom ?? defaults.bottom,
        };
    }

    public writeRgba(ptr: number, color: ColorRgba): void {
        const u8 = this.exports.HEAPU8;
        u8[ptr] = color.r & 0xff;
        u8[ptr + 1] = color.g & 0xff;
        u8[ptr + 2] = color.b & 0xff;
        u8[ptr + 3] = (color.a ?? 255) & 0xff;
    }

    public writeChartConfig(arena: ScratchArena, config?: ChartConfig): number {
        const L = this.layout;
        const cfgPtr = arena.alloc(L[LayoutIdx.SIZE_CHART_CONFIG]!, 8);
        this.exports._CpWasmDefaultChartConfig(cfgPtr);
        if (!config) {
            return cfgPtr;
        }

        // Allocate all UTF-8 strings FIRST so no subsequent alloc can detach HEAP* views
        const titlePtr = config.title !== undefined ? arena.writeUtf8(config.title) : -1;
        const subtitlePtr = config.subtitle !== undefined ? arena.writeUtf8(config.subtitle) : -1;
        const xTitlePtr = config.xAxisTitle !== undefined ? arena.writeUtf8(config.xAxisTitle) : -1;
        const yTitlePtr = config.yAxisTitle !== undefined ? arena.writeUtf8(config.yAxisTitle) : -1;
        const secYTitlePtr =
            config.secondaryYAxisTitle !== undefined
                ? arena.writeUtf8(config.secondaryYAxisTitle)
                : -1;

        // Fresh HEAP views acquired strictly AFTER all allocations
        const u8 = this.exports.HEAPU8;
        const i32 = this.exports.HEAP32;
        const u32 = this.exports.HEAPU32;
        const f64 = this.exports.HEAPF64;

        if (titlePtr >= 0) u32[(cfgPtr + L[LayoutIdx.OFF_CFG_TITLE]!) >> 2] = titlePtr;
        if (subtitlePtr >= 0) u32[(cfgPtr + L[LayoutIdx.OFF_CFG_SUBTITLE]!) >> 2] = subtitlePtr;
        if (xTitlePtr >= 0) u32[(cfgPtr + L[LayoutIdx.OFF_CFG_X_TITLE]!) >> 2] = xTitlePtr;
        if (yTitlePtr >= 0) u32[(cfgPtr + L[LayoutIdx.OFF_CFG_Y_TITLE]!) >> 2] = yTitlePtr;
        if (secYTitlePtr >= 0) u32[(cfgPtr + L[LayoutIdx.OFF_CFG_SEC_Y_TITLE]!) >> 2] = secYTitlePtr;

        if (config.hasSecondaryYAxis !== undefined) {
            u8[cfgPtr + L[LayoutIdx.OFF_CFG_HAS_SEC_Y]!] = config.hasSecondaryYAxis ? 1 : 0;
        }
        if (config.showGrid !== undefined) {
            u8[cfgPtr + L[LayoutIdx.OFF_CFG_SHOW_GRID]!] = config.showGrid ? 1 : 0;
        }
        if (config.showLegend !== undefined) {
            u8[cfgPtr + L[LayoutIdx.OFF_CFG_SHOW_LEGEND]!] = config.showLegend ? 1 : 0;
        }
        if (config.highlightZeroOrigin !== undefined) {
            u8[cfgPtr + L[LayoutIdx.OFF_CFG_HIGHLIGHT_ZERO]!] = config.highlightZeroOrigin ? 1 : 0;
        }
        if (config.scaleMode !== undefined) {
            i32[(cfgPtr + L[LayoutIdx.OFF_CFG_SCALE_MODE]!) >> 2] = config.scaleMode;
        }
        if (config.themePreset !== undefined) {
            i32[(cfgPtr + L[LayoutIdx.OFF_CFG_THEME]!) >> 2] = config.themePreset;
        }

        if (config.liveStreamConfig) {
            const base = cfgPtr + L[LayoutIdx.OFF_CFG_LIVE_STREAM]!;
            const ls = config.liveStreamConfig;
            if (ls.windowMode !== undefined) {
                i32[(base + L[LayoutIdx.OFF_LIVE_MODE]!) >> 2] = ls.windowMode;
            }
            if (ls.windowDuration !== undefined) {
                f64[(base + L[LayoutIdx.OFF_LIVE_DURATION]!) >> 3] = ls.windowDuration;
            }
            if (ls.windowSampleCount !== undefined) {
                u32[(base + L[LayoutIdx.OFF_LIVE_SAMPLES]!) >> 2] = ls.windowSampleCount;
            }
            if (ls.yHeadroomRatio !== undefined) {
                f64[(base + L[LayoutIdx.OFF_LIVE_HEADROOM]!) >> 3] = ls.yHeadroomRatio;
            }
            if (ls.includeZeroOrigin !== undefined) {
                u8[base + L[LayoutIdx.OFF_LIVE_ZERO]!] = ls.includeZeroOrigin ? 1 : 0;
            }
            if (ls.adaptiveGridDensity !== undefined) {
                u8[base + L[LayoutIdx.OFF_LIVE_ADAPTIVE]!] = ls.adaptiveGridDensity ? 1 : 0;
            }
            if (ls.minLabelFontPt !== undefined) {
                f64[(base + L[LayoutIdx.OFF_LIVE_MIN_FONT]!) >> 3] = ls.minLabelFontPt;
            }
            if (ls.pageAdvanceRatio !== undefined && L.length > LayoutIdx.OFF_LIVE_PAGE_ADVANCE) {
                f64[(base + L[LayoutIdx.OFF_LIVE_PAGE_ADVANCE]!) >> 3] = ls.pageAdvanceRatio;
            }
        }

        if (config.projection3d) {
            const base = cfgPtr + L[LayoutIdx.OFF_CFG_PROJ_3D]!;
            const p3 = config.projection3d;
            if (p3.dimension !== undefined) {
                i32[(base + L[LayoutIdx.OFF_3D_DIM]!) >> 2] = p3.dimension;
            }
            if (p3.depthPixels !== undefined) {
                f64[(base + L[LayoutIdx.OFF_3D_DEPTH]!) >> 3] = p3.depthPixels;
            }
            if (p3.angleDeg !== undefined) {
                f64[(base + L[LayoutIdx.OFF_3D_ANGLE]!) >> 3] = p3.angleDeg;
            }
            if (p3.topLightFactor !== undefined) {
                f64[(base + L[LayoutIdx.OFF_3D_TOP_LIGHT]!) >> 3] = p3.topLightFactor;
            }
            if (p3.sideShadeFactor !== undefined) {
                f64[(base + L[LayoutIdx.OFF_3D_SIDE_SHADE]!) >> 3] = p3.sideShadeFactor;
            }
        }

        const writeAxis = (baseOffset: number, ax?: ChartConfig["xAxisConfig"]): void => {
            if (!ax) {
                return;
            }
            const base = cfgPtr + baseOffset;
            if (ax.scaleType !== undefined) {
                i32[(base + L[LayoutIdx.OFF_AXIS_TYPE]!) >> 2] = ax.scaleType;
            }
            if (ax.targetTickCount !== undefined) {
                u32[(base + L[LayoutIdx.OFF_AXIS_TICKS]!) >> 2] = ax.targetTickCount;
            }
            if (ax.snapBoundsToTicks !== undefined) {
                u8[base + L[LayoutIdx.OFF_AXIS_SNAP]!] = ax.snapBoundsToTicks ? 1 : 0;
            }
            if (ax.anchorZero !== undefined) {
                u8[base + L[LayoutIdx.OFF_AXIS_ANCHOR_ZERO]!] = ax.anchorZero ? 1 : 0;
            }
        };

        writeAxis(L[LayoutIdx.OFF_CFG_X_AXIS]!, config.xAxisConfig);
        writeAxis(L[LayoutIdx.OFF_CFG_Y_AXIS]!, config.yAxisConfig);
        writeAxis(L[LayoutIdx.OFF_CFG_SEC_Y_AXIS]!, config.secondaryYAxisConfig);

        return cfgPtr;
    }

    public writeExportOptions(arena: ScratchArena, options?: ExportOptions): number {
        const L = this.layout;
        const optPtr = arena.alloc(L[LayoutIdx.SIZE_EXPORT_OPTIONS]!, 8);
        this.exports._CpWasmDefaultExportOptions(optPtr);
        if (!options) {
            return optPtr;
        }

        // Allocate all strings BEFORE grabbing HEAP views
        const fontFamilyPtr =
            options.fontFamily !== undefined ? arena.writeUtf8(options.fontFamily) : -1;
        const titlePtr = options.title !== undefined ? arena.writeUtf8(options.title) : -1;
        const descPtr =
            options.description !== undefined ? arena.writeUtf8(options.description) : -1;
        const authorPtr = options.author !== undefined ? arena.writeUtf8(options.author) : -1;

        const u8 = this.exports.HEAPU8;
        const i32 = this.exports.HEAP32;
        const u32 = this.exports.HEAPU32;
        const f64 = this.exports.HEAPF64;

        if (options.scale !== undefined) {
            f64[(optPtr + L[LayoutIdx.OFF_EXP_SCALE]!) >> 3] = options.scale;
        }
        if (options.dpi !== undefined) {
            f64[(optPtr + L[LayoutIdx.OFF_EXP_DPI]!) >> 3] = options.dpi;
        }
        if (options.transparentBackground !== undefined) {
            u8[optPtr + L[LayoutIdx.OFF_EXP_TRANSPARENT]!] = options.transparentBackground ? 1 : 0;
        }
        if (options.deterministic !== undefined) {
            u8[optPtr + L[LayoutIdx.OFF_EXP_DETERMINISTIC]!] = options.deterministic ? 1 : 0;
        }
        if (options.compressPdf !== undefined) {
            u8[optPtr + L[LayoutIdx.OFF_EXP_COMPRESS_PDF]!] = options.compressPdf ? 1 : 0;
        }
        if (options.svgResponsive !== undefined) {
            u8[optPtr + L[LayoutIdx.OFF_EXP_SVG_RESPONSIVE]!] = options.svgResponsive ? 1 : 0;
        }
        if (options.linearAlphaBlend !== undefined) {
            u8[optPtr + L[LayoutIdx.OFF_EXP_LINEAR_ALPHA]!] = options.linearAlphaBlend ? 1 : 0;
        }
        if (options.floatPrecision !== undefined) {
            u8[optPtr + L[LayoutIdx.OFF_EXP_PRECISION]!] = options.floatPrecision & 0xff;
        }
        if (options.compression !== undefined) {
            i32[(optPtr + L[LayoutIdx.OFF_EXP_COMPRESSION]!) >> 2] = options.compression;
        }
        if (options.svgTextMode !== undefined) {
            i32[(optPtr + L[LayoutIdx.OFF_EXP_SVG_TEXT_MODE]!) >> 2] = options.svgTextMode;
        }
        if (options.pdfPageSize !== undefined) {
            i32[(optPtr + L[LayoutIdx.OFF_EXP_PDF_PAGE_SIZE]!) >> 2] = options.pdfPageSize;
        }
        if (options.pdfOrientation !== undefined) {
            i32[(optPtr + L[LayoutIdx.OFF_EXP_PDF_ORIENT]!) >> 2] = options.pdfOrientation;
        }
        if (options.pdfMarginMm !== undefined) {
            f64[(optPtr + L[LayoutIdx.OFF_EXP_PDF_MARGIN_MM]!) >> 3] = options.pdfMarginMm;
        }
        if (options.pdfCustomWidthMm !== undefined) {
            f64[(optPtr + L[LayoutIdx.OFF_EXP_PDF_CUSTOM_W]!) >> 3] = options.pdfCustomWidthMm;
        }
        if (options.pdfCustomHeightMm !== undefined) {
            f64[(optPtr + L[LayoutIdx.OFF_EXP_PDF_CUSTOM_H]!) >> 3] = options.pdfCustomHeightMm;
        }
        if (options.maxPixelDim !== undefined) {
            u32[(optPtr + L[LayoutIdx.OFF_EXP_MAX_PIXEL_DIM]!) >> 2] = options.maxPixelDim;
        }
        if (options.maxOutputBytes !== undefined) {
            u32[(optPtr + L[LayoutIdx.OFF_EXP_MAX_OUTPUT_BYTES]!) >> 2] = options.maxOutputBytes;
        }
        if (options.fontHandle !== undefined) {
            u32[(optPtr + L[LayoutIdx.OFF_EXP_FONT]!) >> 2] = options.fontHandle;
        }
        if (fontFamilyPtr >= 0) {
            u32[(optPtr + L[LayoutIdx.OFF_EXP_FONT_FAMILY]!) >> 2] = fontFamilyPtr;
        }
        if (titlePtr >= 0) u32[(optPtr + L[LayoutIdx.OFF_EXP_TITLE]!) >> 2] = titlePtr;
        if (descPtr >= 0) u32[(optPtr + L[LayoutIdx.OFF_EXP_DESCRIPTION]!) >> 2] = descPtr;
        if (authorPtr >= 0) u32[(optPtr + L[LayoutIdx.OFF_EXP_AUTHOR]!) >> 2] = authorPtr;

        return optPtr;
    }
}

export class ScratchArena {
    public constructor(private readonly rt: ChartplusRuntime) {}

    public alloc(bytes: number, align = 8): number {
        return this.rt.allocScratch(bytes, align);
    }

    public zero(bytes: number, align = 8): number {
        const ptr = this.alloc(bytes, align);
        this.rt.exports.HEAPU8.fill(0, ptr, ptr + bytes);
        return ptr;
    }

    public writeUtf8(str: string): number {
        const byteLen = this.rt.exports.lengthBytesUTF8(str) + 1;
        const ptr = this.alloc(byteLen, 1);
        this.rt.exports.stringToUTF8(str, ptr, byteLen);
        return ptr;
    }

    public writeStringArray(strings: readonly string[]): number {
        const ptrArray = this.alloc(Math.max(strings.length * 4, 4), 4);
        const sPtrs: number[] = new Array<number>(strings.length);
        for (let i = 0; i < strings.length; ++i) {
            sPtrs[i] = this.writeUtf8(strings[i]!);
        }
        // Acquire HEAPU32 AFTER all writeUtf8 allocations so memory.grow cannot detach it
        const u32 = this.rt.exports.HEAPU32;
        const baseIdx = ptrArray >> 2;
        for (let i = 0; i < strings.length; ++i) {
            u32[baseIdx + i] = sPtrs[i]!;
        }
        return ptrArray;
    }

    public writeFloat64Array(values: readonly number[] | Float64Array): {
        ptr: number;
        count: number;
    } {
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
                f64[base + i] = values[i]!;
            }
        }
        return { ptr, count };
    }

    public writePoints2D(points: Point2DInput): { ptr: number; count: number } {
        if (points instanceof Float64Array) {
            const count = Math.floor(points.length / 2);
            if (count === 0) {
                return { ptr: 0, count: 0 };
            }
            const ptr = this.alloc(count * 16, 8);
            this.rt.exports.HEAPF64.set(points.subarray(0, count * 2), ptr >> 3);
            return { ptr, count };
        }
        const count = points.length;
        if (count === 0) {
            return { ptr: 0, count: 0 };
        }
        const ptr = this.alloc(count * 16, 8);
        const f64 = this.rt.exports.HEAPF64;
        const base = ptr >> 3;
        for (let i = 0; i < count; ++i) {
            const pt = points[i]!;
            f64[base + i * 2] = pt.x;
            f64[base + i * 2 + 1] = pt.y;
        }
        return { ptr, count };
    }

    public writePoint2D(x: number, y: number): number {
        const ptr = this.alloc(16, 8);
        const f64 = this.rt.exports.HEAPF64;
        const base = ptr >> 3;
        f64[base] = x;
        f64[base + 1] = y;
        return ptr;
    }

    public writeViewport(vp: {
        width: number;
        height: number;
        left: number;
        right: number;
        top: number;
        bottom: number;
    }): number {
        const ptr = this.alloc(this.rt.layout[LayoutIdx.SIZE_VIEWPORT]!, 8);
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
}

export type WasmModuleFactory = (
    moduleOverrides?: Record<string, unknown>,
) => Promise<ChartplusWasmExports>;

let defaultRuntimePromise: Promise<ChartplusRuntime> | null = null;

export async function initChartplus(
    options?: WasmModuleFactory | Record<string, unknown>,
): Promise<ChartplusRuntime> {
    if (typeof options === "function") {
        const exports = await options();
        return new ChartplusRuntime(exports);
    }
    if (!defaultRuntimePromise) {
        defaultRuntimePromise = (async () => {
            const mod = await import("../wasm-dist/chartplus_wasm.js");
            const factory: WasmModuleFactory = mod.default;
            const exports = await factory(options);
            return new ChartplusRuntime(exports);
        })().catch((err: unknown) => {
            // Reset cached promise on failure so callers can retry cleanly
            defaultRuntimePromise = null;
            throw err;
        });
    }
    return defaultRuntimePromise;
}
