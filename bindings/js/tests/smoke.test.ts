// bindings/js/tests/smoke.test.ts
// SPDX-License-Identifier: Apache-2.0

import { createRequire } from "node:module";
import { describe, expect, it } from "vitest";
import {
    BarChart,
    BoxWhiskerChart,
    BubbleChart,
    CalendarHeatmapChart,
    CandlestickChart,
    ColumnChart,
    ComboChart,
    CompositeChart,
    ContourChart,
    CpAbiFeatureFlag,
    CpCalendarColorRamp,
    CpCandleStyle,
    CpCategoricalStackMode,
    CpChartScaleMode,
    CpChartType,
    CpCompositeYAxis,
    CpContourRenderMode,
    CpHeatmapPalette,
    CpHistogramBinRule,
    CpHistogramNormalization,
    CpLineSeriesMode,
    CpLiveWindowMode,
    CpPdfPageSize,
    CpRenderDimension,
    CpSankeyLinkColorMode,
    CpSmithInputMode,
    CpThemePreset,
    CpWaterfallStepKind,
    ErrorBarChart,
    FrameList,
    FunnelChart,
    GanttChart,
    HeatmapChart,
    HeikinAshiChart,
    HistogramChart,
    HorizonChart,
    KagiChart,
    LineChart,
    LiveTelemetryChart,
    PdfDocument,
    PieChart,
    PolarChart,
    RadarChart,
    RenkoChart,
    RingBuffer,
    SankeyChart,
    ScatterChart,
    SmithChart,
    SpscTelemetryQueue,
    SunburstChart,
    TreemapChart,
    ViolinChart,
    VolumeProfileChart,
    WaterfallChart,
    WindRoseChart,
    computeSeriesStats,
    decimateLttb,
    decimateMinMax,
    exportFrameToPdf,
    exportFrameToPng,
    exportFrameToSvg,
    initChartplus,
    rgba,
} from "../src/index.js";

describe("chartplusjs (bindings/js) full 28-chart, export & WASM ABI suite", () => {
    it("loads both ESM (dist/index.js) and CJS (dist/index.cjs) bundles", async () => {
        const esm = (await import("../dist/index.js")) as Record<string, unknown>;
        expect(Object.keys(esm).length).toBeGreaterThan(20);

        const require = createRequire(import.meta.url);
        const cjs = require("../dist/index.cjs") as Record<string, unknown>;
        expect(Object.keys(cjs).length).toBeGreaterThan(20);
    });

    it("initializes runtime natively in Node and reads ABI version + 220-slot layout table", async () => {
        const rt = await initChartplus();
        const abi = rt.getAbiVersion();
        expect(abi.major).toBe(0);
        expect(abi.minor).toBe(2);
        expect(abi.patch).toBe(3);
        expect(rt.checkAbiCompatibility(0, 2, 1)).toBe(true);
        expect(rt.checkAbiCompatibility(0, 1, 1)).toBe(true);
        expect(rt.checkAbiCompatibility(0, 99, 1)).toBe(false);
        expect(rt.checkAbiCompatibility(99, 0, 1)).toBe(false);

        const caps = rt.getAbiCapabilities();
        expect(caps.chartTypeCount).toBe(31);
        expect(caps.pointerWidthBytes).toBe(4);
        expect((caps.featureFlags & CpAbiFeatureFlag.LEGEND_TOGGLE) !== 0).toBe(true);
        expect(() => rt.allocScratch(-1)).toThrow(RangeError);
        expect(() => rt.allocScratch(Number.NaN)).toThrow(RangeError);
        expect(abi.structAbi).toBeGreaterThanOrEqual(1);
        expect(rt.layout.length).toBe(220);
    });

    it("builds LineChart frames, primary data bounds, hover overlays, legend items & hit-tests", async () => {
        const rt = await initChartplus();
        const chart = new LineChart(rt, {
            title: "Voltage",
            themePreset: CpThemePreset.MIDNIGHT_PRO,
            showLegend: true,
        });
        expect(chart.getType()).toBe(CpChartType.LINE);

        const idx = chart.addSeries(
            { name: "Bus A", mode: CpLineSeriesMode.AREA_FILLED, showMarkers: true },
            new Float64Array([0, 10, 1, 20, 2, 15, 3, 25]),
        );
        expect(idx).toBe(0);

        chart.pushLiveSample(idx, 4, 30);
        const bounds = chart.getPrimaryDataBounds();
        expect(bounds).not.toBeNull();
        expect(bounds!.minX).toBeLessThanOrEqual(0);
        expect(bounds!.maxX).toBeGreaterThanOrEqual(4);

        chart.setHoverOverlay({
            active: true,
            cursorPos: { x: 200, y: 150 },
            readoutText: "Bus A: 20.0 V",
        });

        const frame = new FrameList(rt, { width: 800, height: 450 });
        chart.buildFrame({ width: 800, height: 450 }, frame);
        const view = frame.getBufferView();
        expect(view.commandCount).toBeGreaterThan(10);
        expect(view.pointCount).toBeGreaterThan(0);
        expect(view.textByteLength).toBeGreaterThan(0);

        const legend = chart.computeLegendItems({ width: 800, height: 450 });
        expect(legend).toHaveLength(1);
        expect(legend[0]!.seriesIdx).toBe(0);
        expect(legend[0]!.visible).toBe(true);

        const hit = chart.findNearestPoint({ width: 800, height: 450 }, { x: 400, y: 225 }, 500);
        expect(hit).not.toBeNull();
        expect(hit!.seriesIdx).toBe(0);
        expect(chart.hasCartesianAxes()).toBe(true);
        expect(chart.getPrimaryDataBounds()).not.toBeNull();

        chart.clearHoverOverlay();
        frame.destroy();
        chart.destroy();
    });

    it("streams samples through SpscTelemetryQueue, RingBuffer, and PAGED_SWEEP LiveTelemetryChart", async () => {
        const rt = await initChartplus();

        const queue = new SpscTelemetryQueue(rt, 128);
        expect(queue.tryPush(1.0, 2.5)).toBe(true);
        expect(queue.tryPush(2.0, 3.5)).toBe(true);
        expect(queue.readAvailable).toBe(2);
        expect(queue.tryPop()).toEqual({ x: 1.0, y: 2.5 });

        const out = new Float64Array(8);
        expect(queue.drainInto(out, 4)).toBe(1);
        expect(out[0]).toBe(2.0);
        expect(out[1]).toBe(3.5);
        queue.destroy();

        const ring = new RingBuffer(rt, 4);
        for (let i = 0; i < 6; ++i) {
            expect(ring.tryPush(i, i * 10)).toBe(true);
        }
        expect(ring.size).toBe(4);
        const snap = ring.copySnapshot();
        expect(Array.from(snap)).toEqual([2, 20, 3, 30, 4, 40, 5, 50]);
        ring.destroy();

        const live = new LiveTelemetryChart(
            rt,
            {
                title: "ECG Paged Sweep",
                scaleMode: CpChartScaleMode.LIVE_SLIDING,
                liveStreamConfig: {
                    windowMode: CpLiveWindowMode.PAGED_SWEEP,
                    windowDuration: 10.0,
                    pageAdvanceRatio: 0.5,
                    adaptiveGridDensity: false,
                },
            },
            { name: "Lead II" },
            256,
        );
        for (let i = 0; i < 40; ++i) {
            expect(live.pushSample(i * 0.4, Math.sin(i * 0.25))).toBe(true);
        }
        expect(live.flushQueue(64)).toBe(40);
        const frame = live.buildFrame({ width: 640, height: 360 });
        expect(frame.getBufferView().commandCount).toBeGreaterThan(5);
        live.destroy();
    });

    it("renders all 10 foundational chart families and decimation/stats helpers", async () => {
        const rt = await initChartplus();
        const vp = { width: 800, height: 450 };

        const scatter = new ScatterChart(rt);
        scatter.addSeries({ name: "S1", pointRadius: 4 }, new Float64Array([1, 2, 3, 4, 5, 6]));
        expect(scatter.hasCartesianAxes()).toBe(true);
        expect(scatter.getPrimaryDataBounds()).not.toBeNull();
        expect(scatter.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        scatter.destroy();

        const col = new ColumnChart(rt, {}, { stackMode: CpCategoricalStackMode.GROUPED });
        col.setCategories(["Q1", "Q2"]).addSeries({ name: "Rev", values: [10, 20] });
        expect(col.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        col.destroy();

        const bar = new BarChart(rt, {}, { stackMode: CpCategoricalStackMode.STACKED });
        bar.setCategories(["A", "B"]).addSeries({ name: "Ops", values: [15, 25] });
        expect(bar.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        bar.destroy();

        const combo = new ComboChart(rt, { hasSecondaryYAxis: true });
        combo.setCategories(["Jan", "Feb"]);
        combo.addColumnSeries({ name: "Vol", values: [100, 150] });
        combo.addLineSeries({ name: "Rate", useSecondaryYAxis: true, values: [2.5, 3.1] });
        expect(combo.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        combo.destroy();

        const candle = new CandlestickChart(
            rt,
            { projection3d: { dimension: CpRenderDimension.DIM_3D } },
            { style: CpCandleStyle.CANDLESTICK },
        );
        candle.setSamples([
            { open: 100, high: 110, low: 95, close: 105, label: "D1" },
            { open: 105, high: 112, low: 101, close: 103, label: "D2" },
        ]);
        expect(candle.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        candle.destroy();

        const pie = new PieChart(rt, {}, { innerRadiusRatio: 0.4 });
        pie.setSlices([
            { label: "A", value: 60, exploded: true },
            { label: "B", value: 40 },
        ]);
        expect(pie.hasCartesianAxes()).toBe(false);
        expect(pie.getPrimaryDataBounds()).toBeNull();
        expect(pie.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(3);
        const pieSvg = pie.exportSvg(vp);
        expect(pieSvg).not.toContain(">-1.5</text>");
        expect(pieSvg).not.toContain(">1.5</text>");
        pie.destroy();

        const cLow = HeatmapChart.samplePalette(rt, CpHeatmapPalette.VIRIDIS, 0);
        const cHigh = HeatmapChart.samplePalette(rt, CpHeatmapPalette.VIRIDIS, 1);
        expect(cLow.a).toBe(255);
        expect(cHigh.r).toBeGreaterThan(cLow.r);

        const hm = new HeatmapChart(rt);
        hm.setMatrix(2, 2, [1, 2, 3, 4]).setCellValue(0, 1, 2.5);
        expect(hm.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(4);
        hm.destroy();

        const hist = new HistogramChart(
            rt,
            {},
            {
                binRule: CpHistogramBinRule.FIXED_COUNT,
                fixedBinCount: 4,
                normalization: CpHistogramNormalization.PROBABILITY,
            },
        );
        hist.setSamples([1, 2, 3, 4, 5, 6, 7, 8]);
        const bins = hist.getBins();
        expect(bins).toHaveLength(4);
        expect(bins.reduce((acc, b) => acc + b.normalizedValue, 0)).toBeCloseTo(1.0, 6);
        expect(hist.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        hist.destroy();

        const dense = new Float64Array(200);
        for (let i = 0; i < 100; ++i) {
            dense[i * 2] = i;
            dense[i * 2 + 1] = Math.sin(i * 0.1) * 10;
        }
        expect(decimateLttb(rt, dense, 20).length).toBe(40);
        expect(decimateMinMax(rt, dense, 10).length).toBeGreaterThan(0);
        const stats = computeSeriesStats(rt, dense);
        expect(stats.count).toBe(100);
        expect(stats.maxY).toBeGreaterThan(stats.minY);
    });

    it("renders all 17 extended chart families plus multi-layer CompositeChart", async () => {
        const rt = await initChartplus();
        const vp = { width: 800, height: 450 };

        const ha = new HeikinAshiChart(rt, { title: "Heikin-Ashi" });
        ha.setSamples([
            { open: 100, high: 108, low: 98, close: 106, label: "D1" },
            { open: 106, high: 112, low: 102, close: 110, label: "D2" },
        ]);
        expect(ha.getType()).toBe(CpChartType.HEIKIN_ASHI);
        expect(ha.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        ha.destroy();

        const renko = new RenkoChart(rt, { title: "Renko" }, 2.0);
        renko.setPrices([100, 103, 106, 104, 101, 105, 109]);
        expect(renko.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        renko.destroy();

        const kagi = new KagiChart(rt, { title: "Kagi" }, true, 3.0);
        kagi.setPrices([100, 104, 108, 103, 99, 106, 112]);
        expect(kagi.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        kagi.destroy();

        const volProf = new VolumeProfileChart(rt, { title: "Volume Profile" }, 12, 0.7);
        volProf.setBars([
            { open: 100, high: 105, low: 99, close: 104, volume: 1200 },
            { open: 104, high: 109, low: 102, close: 103, volume: 2100 },
            { open: 103, high: 107, low: 100, close: 106, volume: 1650 },
        ]);
        expect(volProf.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        volProf.destroy();

        const box = new BoxWhiskerChart(rt, { title: "Box" }, true, true);
        box.addGroup("A", [10, 12, 15, 18, 22, 25, 42], rgba(56, 189, 248));
        box.addGroup("B", [14, 16, 19, 21, 24, 28, 30]);
        expect(box.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        box.destroy();

        const violin = new ViolinChart(rt, { title: "Violin" }, true);
        violin.addGroup("Control", [1, 2, 2.5, 3, 3.2, 4, 4.5, 5, 5.5, 6]);
        expect(violin.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        violin.destroy();

        const bubble = new BubbleChart(rt, { title: "Bubble" }, 4, 28);
        bubble.addSeries("Clusters", [
            { x: 1, y: 2, size: 10 },
            { x: 3, y: 5, size: 40 },
            { x: 6, y: 4, size: 25 },
        ]);
        expect(bubble.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        bubble.destroy();

        const contour = new ContourChart(
            rt,
            { title: "Contour" },
            6,
            CpContourRenderMode.FILLED_AND_LINES,
        );
        contour.setUniformGrid(3, 3, 0, 2, 0, 2, [0, 1, 2, 1, 4, 1, 2, 1, 0]);
        expect(contour.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        contour.destroy();

        const errBar = new ErrorBarChart(rt, { title: "Error Bar" });
        errBar.addSeries(
            "Trial 1",
            [
                { x: 1, y: 10, yErrLow: 1.2, yErrHigh: 1.5 },
                { x: 2, y: 14, yErrLow: 0.8, yErrHigh: 1.1 },
            ],
            { connectLine: true, showConfidenceBand: true },
        );
        expect(errBar.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        errBar.destroy();

        const horizon = new HorizonChart(rt, { title: "Horizon" }, 3, 0);
        horizon.addSeries("CPU 0", new Float64Array([0, -2, 1, 4, 2, -1, 3, 6]));
        expect(horizon.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        horizon.destroy();

        const radar = new RadarChart(rt, { title: "Radar" }, false, 4);
        radar.setAxes([
            { label: "Speed", minValue: 0, maxValue: 100 },
            { label: "Memory", minValue: 0, maxValue: 100 },
            { label: "Safety", minValue: 0, maxValue: 100 },
            { label: "UX", minValue: 0, maxValue: 100 },
        ]);
        radar.addSeries("ChartPlus", [96, 94, 98, 92]);
        expect(radar.hasCartesianAxes()).toBe(false);
        expect(radar.getPrimaryDataBounds()).toBeNull();
        expect(radar.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        radar.destroy();

        const gantt = new GanttChart(rt, { title: "Roadmap" }, true);
        gantt.addTask({ label: "Core", group: "Phase 1", start: 0, end: 5, progress: 1.0 });
        gantt.addTask({ label: "Release", group: "Phase 2", start: 5, end: 5, isMilestone: true });
        expect(gantt.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        gantt.destroy();

        const waterfall = new WaterfallChart(rt, { title: "P&L" }, true);
        waterfall
            .addStep({ label: "Revenue", value: 120, kind: CpWaterfallStepKind.DELTA })
            .addStep({ label: "COGS", value: -45, kind: CpWaterfallStepKind.DELTA })
            .addStep({ label: "Net", value: 0, kind: CpWaterfallStepKind.TOTAL });
        expect(waterfall.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        waterfall.destroy();

        const polar = new PolarChart(rt, { title: "Antenna" }, false, false);
        polar.addSeries(
            "Gain",
            [
                { angle: 0, radius: 10 },
                { angle: 90, radius: 6 },
                { angle: 180, radius: 9 },
                { angle: 270, radius: 5 },
            ],
            { closeLoop: true, fillArea: true },
        );
        expect(polar.hasCartesianAxes()).toBe(false);
        expect(polar.getPrimaryDataBounds()).toBeNull();
        expect(polar.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        polar.destroy();

        const smith = new SmithChart(rt, { title: "S11" });
        smith.addTrace(
            "50 Ohm Match",
            [
                { realPart: 0.5, imagPart: -0.4 },
                { realPart: 1.0, imagPart: 0.0 },
                { realPart: 1.8, imagPart: 0.6 },
            ],
            { inputMode: CpSmithInputMode.NORMALIZED_IMPEDANCE },
        );
        expect(smith.hasCartesianAxes()).toBe(false);
        expect(smith.getPrimaryDataBounds()).toBeNull();
        expect(smith.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        smith.destroy();

        const funnel = new FunnelChart(rt, { title: "Conversion" }, false);
        funnel
            .addStage({ label: "Visits", value: 1000 })
            .addStage({ label: "Signups", value: 320 })
            .addStage({ label: "Paid", value: 85 });
        expect(funnel.hasCartesianAxes()).toBe(false);
        expect(funnel.getPrimaryDataBounds()).toBeNull();
        expect(funnel.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        funnel.setStageVisible(1, false);
        expect(funnel.computeLegendItems(vp)[1]!.visible).toBe(false);
        funnel.destroy();

        const windRose = new WindRoseChart(rt, { title: "Wind Rose" }, 8, 0.08);
        windRose.addBand("0-10 kt", [4, 3, 2, 1.5, 3.5, 5, 6, 4.5], rgba(56, 189, 248));
        windRose.addBand("10-20 kt", [2, 1, 0.5, 0.5, 1.5, 3, 4, 2]);
        expect(windRose.getType()).toBe(CpChartType.WIND_ROSE);
        expect(windRose.hasCartesianAxes()).toBe(false);
        expect(windRose.getPrimaryDataBounds()).toBeNull();
        expect(windRose.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(15);
        windRose.setBandVisible(1, false);
        expect(windRose.computeLegendItems(vp)[1]!.visible).toBe(false);
        windRose.setBandVisible(1, true);
        expect(windRose.exportSvg(vp)).toContain("<svg");
        expect(() => windRose.addBand("Bad", [1, -2, 3, 4, 5, 6, 7, 8])).toThrow();
        windRose.destroy();

        const sunburst = new SunburstChart(rt, { title: "Sunburst" }, 0.22, true);
        sunburst.addNode({ id: "compute", label: "Compute", color: rgba(14, 165, 233) });
        sunburst.addNode({ id: "k8s", parentId: "compute", label: "K8s", value: 45 });
        sunburst.addNode({ id: "gpu", parentId: "compute", label: "GPU", value: 30 });
        sunburst.addNode({ id: "storage", label: "Storage", value: 35 });
        expect(sunburst.getType()).toBe(CpChartType.SUNBURST);
        expect(sunburst.hasCartesianAxes()).toBe(false);
        expect(sunburst.getPrimaryDataBounds()).toBeNull();
        expect(sunburst.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(6);
        sunburst.setBranchVisible(1, false);
        expect(sunburst.computeLegendItems(vp)[1]!.visible).toBe(false);
        sunburst.setNodeVisible(3, true);
        expect(sunburst.computeLegendItems(vp)[1]!.visible).toBe(true);
        expect(sunburst.exportSvg(vp)).toContain("<svg");
        expect(() => sunburst.addNode({ id: "k8s", value: 10 })).toThrow();
        sunburst.destroy();

        const sankey = new SankeyChart(
            rt,
            { title: "Energy Sankey" },
            { colorMode: CpSankeyLinkColorMode.GRADIENT_MIDPOINT },
        );
        sankey.setGraph(
            [
                { id: "solar", label: "Solar", color: rgba(56, 189, 248) },
                { id: "grid", label: "Grid" },
                { id: "homes", label: "Homes" },
            ],
            [
                { sourceId: "solar", targetId: "grid", value: 42 },
                { sourceId: "grid", targetId: "homes", value: 42 },
            ],
        );
        expect(sankey.getType()).toBe(CpChartType.SANKEY);
        expect(sankey.hasCartesianAxes()).toBe(false);
        expect(sankey.getPrimaryDataBounds()).toBeNull();
        expect(sankey.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        sankey.setNodeVisible(0, false);
        expect(sankey.computeLegendItems(vp)[0]!.visible).toBe(false);
        sankey.setNodeVisible(0, true);
        expect(sankey.exportSvg(vp)).toContain("<svg");
        expect(() =>
            sankey.addLink({ sourceId: "solar", targetId: "solar", value: 10 }),
        ).toThrow();
        sankey.destroy();

        const treemap = new TreemapChart(rt, { title: "Spend Treemap" });
        treemap.setNodes([
            { id: "compute", label: "Compute", color: rgba(14, 165, 233) },
            { id: "k8s", parentId: "compute", label: "K8s", value: 48 },
            { id: "gpu", parentId: "compute", label: "GPU", value: 32 },
            { id: "storage", label: "Storage", value: 24 },
        ]);
        expect(treemap.getType()).toBe(CpChartType.TREEMAP);
        expect(treemap.hasCartesianAxes()).toBe(false);
        expect(treemap.getPrimaryDataBounds()).toBeNull();
        expect(treemap.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(5);
        treemap.setBranchVisible(1, false);
        expect(treemap.computeLegendItems(vp)[1]!.visible).toBe(false);
        treemap.setNodeVisible(3, true);
        expect(treemap.exportSvg(vp)).toContain("<svg");
        expect(() => treemap.addNode({ id: "neg", value: -5 })).toThrow();
        treemap.destroy();

        const cal = new CalendarHeatmapChart(
            rt,
            { title: "2024 Activity" },
            { colorRamp: CpCalendarColorRamp.VIRIDIS, weekStartsMonday: true },
        );
        cal.setSamples([
            { year: 2024, month: 2, day: 28, value: 3 },
            { year: 2024, month: 2, day: 29, value: 9 },
            { year: 2024, month: 3, day: 1, value: 5 },
        ]);
        expect(cal.getType()).toBe(CpChartType.CALENDAR_HEATMAP);
        expect(cal.hasCartesianAxes()).toBe(false);
        expect(cal.getPrimaryDataBounds()).toBeNull();
        expect(cal.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(4);
        expect(cal.exportSvg(vp)).toContain("<svg");
        expect(() => cal.addSample({ year: 2025, month: 2, day: 29, value: 1 })).toThrow();
        cal.destroy();

        // Multi-layer ChartComposite overlay
        const baseLayer = new LineChart(rt);
        baseLayer.addSeries({ name: "Primary" }, new Float64Array([0, 10, 1, 20, 2, 18]));
        const overlayLayer = new ScatterChart(rt);
        overlayLayer.addSeries({ name: "Events" }, new Float64Array([0, 11, 1, 19, 2, 21]));
        const composite = new CompositeChart(rt, {
            title: "Composite Overlay",
            hasSecondaryYAxis: true,
        });
        const l0 = composite.addLayer(baseLayer, CpCompositeYAxis.PRIMARY);
        const l1 = composite.addLayer(overlayLayer, CpCompositeYAxis.SECONDARY);
        expect(l0).toBe(0);
        expect(l1).toBe(1);
        expect(composite.hasCartesianAxes()).toBe(true);
        expect(composite.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(10);
        composite.setLayerVisible(l1, false);
        expect(composite.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(8);
        composite.destroy();
        baseLayer.destroy();
        overlayLayer.destroy();
    });

    it("exports SVG (with XSS escaping), PDF 1.7, multi-page PdfDocument, and PNG via WASM C FFI", async () => {
        const rt = await initChartplus();
        const chart = new LineChart(rt, {
            title: "Export <script>alert(1)</script> & Safety",
            themePreset: CpThemePreset.CLINICAL_LIGHT,
        });
        chart.addSeries({ name: "Signal" }, new Float64Array([0, 5, 1, 12, 2, 8, 3, 19]));
        const vp = { width: 480, height: 270 };

        const svg = chart.exportSvg(vp, { deterministic: true, svgResponsive: true });
        expect(svg).toContain("<svg");
        expect(svg).toContain("</svg>");
        expect(svg).not.toContain("<script>");
        expect(svg).toContain("&lt;script&gt;");

        const pdf = chart.exportPdf(vp, {
            deterministic: true,
            pdfPageSize: CpPdfPageSize.LETTER,
        });
        const pdfHeader = new TextDecoder().decode(pdf.subarray(0, 5));
        expect(pdfHeader).toBe("%PDF-");
        expect(pdf.byteLength).toBeGreaterThan(200);

        const png = chart.exportPng(vp, { scale: 1.0, deterministic: true });
        // PNG magic bytes: 89 50 4E 47 0D 0A 1A 0A
        expect(Array.from(png.subarray(0, 8))).toEqual([137, 80, 78, 71, 13, 10, 26, 10]);
        expect(png.byteLength).toBeGreaterThan(100);

        // Multi-page PDF & direct FrameList exporters
        const frame = chart.buildFrame(vp);
        expect(exportFrameToSvg(frame).length).toBeGreaterThan(50);
        expect(exportFrameToPdf(frame).byteLength).toBeGreaterThan(100);
        expect(exportFrameToPng(frame).byteLength).toBeGreaterThan(64);

        const doc = new PdfDocument(rt, { deterministic: true, title: "Multi-Page Report" });
        doc.addFrame(frame).addFrame(frame);
        const multiPdf = doc.finalize();
        expect(multiPdf.byteLength).toBeGreaterThan(pdf.byteLength);
        doc.destroy();
        chart.destroy();
    });

    it("handles 200k-point bulk upload under WASM memory growth without heap detachment", async () => {
        const rt = await initChartplus();
        const count = 200_000;
        const pts = new Float64Array(count * 2);
        for (let i = 0; i < count; ++i) {
            pts[i * 2] = i * 0.001;
            pts[i * 2 + 1] = Math.sin(i * 0.01) * 50.0;
        }
        const chart = new LineChart(rt, { title: "200k Stress" });
        chart.addSeries({ name: "Dense", maxRenderPoints: 1500 }, pts);
        const frame = chart.buildFrame({ width: 960, height: 540 });
        expect(frame.getBufferView().commandCount).toBeGreaterThan(5);
        expect(frame.getBufferView().pointCount).toBeLessThanOrEqual(4000);
        chart.destroy();
    });
});
