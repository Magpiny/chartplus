// bindings/js/tests/smoke.test.ts
// SPDX-License-Identifier: Apache-2.0

import { createRequire } from "node:module";
import { describe, expect, it } from "vitest";
import {
    BarChart,
    CandlestickChart,
    ColumnChart,
    ComboChart,
    CpCandleStyle,
    CpCategoricalStackMode,
    CpChartType,
    CpHeatmapPalette,
    CpHistogramBinRule,
    CpHistogramNormalization,
    CpLineSeriesMode,
    CpRenderDimension,
    CpThemePreset,
    FrameList,
    HeatmapChart,
    HistogramChart,
    LineChart,
    LiveTelemetryChart,
    PieChart,
    RingBuffer,
    ScatterChart,
    SpscTelemetryQueue,
    computeSeriesStats,
    decimateLttb,
    decimateMinMax,
    initChartplus,
} from "../src/index.js";

describe("chartplusjs (bindings/js) build & wasm ABI integration suite", () => {
    it("loads both ESM (dist/index.js) and CJS (dist/index.cjs) bundles", async () => {
        const esm = await import("../dist/index.js");
        expect(Object.keys(esm).length).toBeGreaterThan(0);

        const require = createRequire(import.meta.url);
        const cjs = require("../dist/index.cjs") as Record<string, unknown>;
        expect(Object.keys(cjs).length).toBeGreaterThan(0);
    });

    it("initializes runtime natively in Node and reads ABI version + 190-slot layout table", async () => {
        const rt = await initChartplus();
        const abi = rt.getAbiVersion();
        expect(abi.major).toBe(0);
        expect(abi.minor).toBe(1);
        expect(abi.patch).toBe(0);
        expect(abi.structAbi).toBeGreaterThanOrEqual(1);
        expect(rt.layout.length).toBe(190);
    });

    it("builds LineChart frames, hover overlays, legend items, and nearest-point hit-tests", async () => {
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

        // Hit-test should execute without ABI corruption (whether hit or miss)
        const hit = chart.findNearestPoint({ width: 800, height: 450 }, { x: 400, y: 225 }, 500);
        expect(hit).not.toBeNull();
        expect(hit!.seriesIdx).toBe(0);

        chart.clearHoverOverlay();
        frame.destroy();
        chart.destroy();
    });

    it("streams samples through SpscTelemetryQueue, RingBuffer, and LiveTelemetryChart", async () => {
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

        const live = new LiveTelemetryChart(rt, { title: "ECG" }, { name: "Lead II" }, 256);
        for (let i = 0; i < 32; ++i) {
            expect(live.pushSample(i * 0.01, Math.sin(i * 0.2))).toBe(true);
        }
        expect(live.flushQueue(64)).toBe(32);
        const frame = live.buildFrame({ width: 640, height: 360 });
        expect(frame.getBufferView().commandCount).toBeGreaterThan(5);
        live.destroy();
    });

    it("renders all remaining chart families and decimation/stats helpers", async () => {
        const rt = await initChartplus();
        const vp = { width: 800, height: 450 };

        const scatter = new ScatterChart(rt);
        scatter.addSeries({ name: "S1", pointRadius: 4 }, new Float64Array([1, 2, 3, 4, 5, 6]));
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
        expect(pie.buildFrame(vp).getBufferView().commandCount).toBeGreaterThan(3);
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
});
