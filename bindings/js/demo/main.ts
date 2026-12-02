// SPDX-License-Identifier: Apache-2.0
import wasmUrl from "../wasm-dist/chartplus_wasm.wasm?url";
import {
    BarChart,
    CandlestickChart,
    type ChartBase,
    type ChartConfig,
    ColumnChart,
    ComboChart,
    CpCandleStyle,
    CpCategoricalStackMode,
    CpDecimationAlgorithm,
    CpHeatmapPalette,
    CpHistogramBinRule,
    CpHistogramNormalization,
    CpLineSeriesMode,
    CpLiveWindowMode,
    CpRenderDimension,
    CpThemePreset,
    HeatmapChart,
    HistogramChart,
    type InteractiveCanvasHandle,
    LineChart,
    LiveTelemetryChart,
    PieChart,
    ScatterChart,
    hexToRgba,
    initChartplus,
} from "../src/index.js";

function measureCanvasViewport(canvas: HTMLCanvasElement) {
    const rect = canvas.getBoundingClientRect();
    const parentRect = canvas.parentElement?.getBoundingClientRect();
    const width = Math.max(
        320,
        Math.floor(rect.width || parentRect?.width || canvas.clientWidth || 800),
    );
    const height = Math.max(
        240,
        Math.floor(rect.height || parentRect?.height || canvas.clientHeight || 500),
    );
    return {
        totalWidth: width,
        totalHeight: height,
        margins: { left: 56, right: 20, top: 24, bottom: 40 },
    };
}

function ensureCanvasReady(canvas: HTMLCanvasElement): void {
    const rect = canvas.getBoundingClientRect();
    const vp = measureCanvasViewport(canvas);

    canvas.style.display = "block";
    if (rect.width < 80) {
        canvas.style.width = "100%";
        canvas.style.minWidth = `${vp.totalWidth}px`;
    }
    if (rect.height < 80) {
        canvas.style.height = `${vp.totalHeight}px`;
        canvas.style.minHeight = `${vp.totalHeight}px`;
    }

    const dpr = Math.max(1, window.devicePixelRatio || 1);
    if (canvas.width === 0 || canvas.height === 0) {
        canvas.width = Math.round(vp.totalWidth * dpr);
        canvas.height = Math.round(vp.totalHeight * dpr);
    }
}

function evaluateEcgMv(sec: number): number {
    const phase = sec % 0.8;
    const p = 0.14 * Math.exp(-Math.pow((phase - 0.16) / 0.03, 2));
    const q = -0.18 * Math.exp(-Math.pow((phase - 0.27) / 0.012, 2));
    const r = 1.25 * Math.exp(-Math.pow((phase - 0.30) / 0.014, 2));
    const s = -0.32 * Math.exp(-Math.pow((phase - 0.33) / 0.014, 2));
    const tw = 0.28 * Math.exp(-Math.pow((phase - 0.52) / 0.055, 2));
    return p + q + r + s + tw + (Math.random() - 0.5) * 0.025;
}

let wasmInitialized = false;

function reportError(err: unknown): void {
    const badge = document.getElementById("abi-badge");
    if (badge) {
        badge.textContent = wasmInitialized ? "Render Error" : "WASM Load Error";
    }
    const readout = document.getElementById("perf-readout");
    if (readout) {
        readout.textContent = String(err);
    }
    console.error(err);
}

async function bootstrap(): Promise<void> {
    // const runtime = await initChartplus();
    const runtime = await initChartplus({
        wasmUrl,
        locateFile: (path: string) => (path.endsWith(".wasm") ? wasmUrl : path),
    });
    wasmInitialized = true;
    const abi = runtime.getAbiVersion();
    const abiLabel = `C++23 WASM ABI v${abi.major}.${abi.minor}.${abi.patch}`;

    const abiBadge = document.getElementById("abi-badge")!;
    const perfReadout = document.getElementById("perf-readout")!;
    const chartSelect = document.getElementById("chart-select") as HTMLSelectElement;
    const themeSelect = document.getElementById("theme-select") as HTMLSelectElement;
    const dimToggle = document.getElementById("dim-toggle") as HTMLButtonElement;
    const canvas = document.getElementById("chart-canvas") as HTMLCanvasElement;

    abiBadge.textContent = abiLabel;

    let currentTheme = CpThemePreset.MIDNIGHT_PRO;
    let is3D = false;
    let activeChart: ChartBase | null = null;
    let activeBinding: InteractiveCanvasHandle | null = null;
    let animFrameId = 0;

    const baseConfig = (
        title: string,
        subtitle: string,
        xAxisTitle: string,
        yAxisTitle: string,
    ): ChartConfig => ({
        title,
        subtitle,
        xAxisTitle,
        yAxisTitle,
        themePreset: currentTheme,
        showGrid: true,
        showLegend: true,
        projection3d: {
            dimension: is3D ? CpRenderDimension.DIM_3D : CpRenderDimension.DIM_2D,
            depthPixels: 22,
            angleDeg: 32,
        },
    });

    const teardown = () => {
        if (animFrameId !== 0) {
            cancelAnimationFrame(animFrameId);
            animFrameId = 0;
        }
        activeBinding?.dispose();
        activeBinding = null;
        activeChart?.destroy();
        activeChart = null;
    };

    const mountSelectedChart = () => {
        teardown();
        abiBadge.textContent = abiLabel;
        ensureCanvasReady(canvas);
        const kind = chartSelect.value;

        switch (kind) {
            case "live": {
                const live = new LiveTelemetryChart(
                    runtime,
                    {
                        ...baseConfig(
                            "ICU Bed 04 — Live ECG Lead II",
                            "1,000 Hz Simulated Waveform via Boost Lock-Free SPSC Queue",
                            "Elapsed Time (s)",
                            "Potential (mV)",
                        ),
                        highlightZeroOrigin: true,
                        liveStreamConfig: {
                            windowMode: CpLiveWindowMode.SLIDING_DURATION,
                            windowDuration: 4.0,
                            yHeadroomRatio: 0.14,
                            includeZeroOrigin: true,
                        },
                    },
                    {
                        name: "Lead II (mV)",
                        color: hexToRgba("#22d3ee"),
                        lineWidth: 2.2,
                    },
                    32768,
                );

                // Seed 1.0s (1,000 samples) before initial canvas render so the plot is never empty
                let t = 0.0;
                const initialBatch = 1000;
                for (let i = 0; i < initialBatch; ++i) {
                    t += 0.001;
                    live.pushSample(t, evaluateEcgMv(t));
                }
                live.flushQueue(4096);

                const tInit = performance.now();
                activeChart = live;
                activeBinding = live.attachInteractiveCanvas(canvas);
                const initElapsed = performance.now() - tInit;
                perfReadout.textContent = `Live Stream: seeded ${initialBatch.toLocaleString()} samples • C++ build + canvas paint: ${initElapsed.toFixed(2)} ms`;

                let lastTime = performance.now();
                const tick = (now: number) => {
                    try {
                        const dt = Math.min(0.05, (now - lastTime) / 1000);
                        lastTime = now;
                        const steps = Math.max(1, Math.round(dt * 1000));
                        for (let i = 0; i < steps; ++i) {
                            t += 0.001;
                            live.pushSample(t, evaluateEcgMv(t));
                        }
                        const t0 = performance.now();
                        const drained = live.flushQueue(4096);
                        if (drained > 0) {
                            activeBinding?.rerender();
                        }
                        const elapsed = performance.now() - t0;
                        perfReadout.textContent = `Live Stream: +${drained} samples/frame • C++ build + canvas paint: ${elapsed.toFixed(2)} ms`;
                        animFrameId = requestAnimationFrame(tick);
                    } catch (err) {
                        animFrameId = 0;
                        reportError(err);
                    }
                };
                animFrameId = requestAnimationFrame(tick);
                return;
            }

            case "line": {
                const chart = new LineChart(
                    runtime,
                    baseConfig(
                        "Multi-Series Spectral & Area Response",
                        "25,000 samples decimated in C++23 via LTTB",
                        "Frequency (Hz)",
                        "Amplitude (dB)",
                    ),
                );
                const n = 25000;
                const s1 = new Float64Array(n * 2);
                const s2 = new Float64Array(n * 2);
                for (let i = 0; i < n; ++i) {
                    const x = (i / (n - 1)) * 100;
                    s1[i * 2] = x;
                    s1[i * 2 + 1] = Math.sin(x * 0.25) * 35 + Math.cos(x * 1.1) * 12 + 50;
                    s2[i * 2] = x;
                    s2[i * 2 + 1] = Math.cos(x * 0.18) * 28 + 38;
                }
                chart.addSeries(
                    {
                        name: "Channel A (Area)",
                        mode: CpLineSeriesMode.AREA_FILLED,
                        decimation: CpDecimationAlgorithm.LTTB,
                        maxRenderPoints: 1800,
                        lineWidth: 2.2,
                    },
                    s1,
                );
                chart.addSeries(
                    {
                        name: "Channel B (Line)",
                        mode: CpLineSeriesMode.LINE_ONLY,
                        decimation: CpDecimationAlgorithm.LTTB,
                        maxRenderPoints: 1800,
                        lineWidth: 2.0,
                    },
                    s2,
                );
                activeChart = chart;
                break;
            }

            case "scatter": {
                const chart = new ScatterChart(
                    runtime,
                    baseConfig(
                        "Cluster Separation Telemetry",
                        "2D Point Cloud & 3D Drop-Stem Projection",
                        "Feature X",
                        "Feature Y",
                    ),
                );
                const makeCluster = (cx: number, cy: number, spread: number, count: number) => {
                    const pts = new Float64Array(count * 2);
                    for (let i = 0; i < count; ++i) {
                        pts[i * 2] = cx + (Math.random() - 0.5) * spread * 2;
                        pts[i * 2 + 1] = cy + (Math.random() - 0.5) * spread * 2;
                    }
                    return pts;
                };
                chart.addSeries({ name: "Cluster Alpha", pointRadius: 4.5 }, makeCluster(28, 64, 14, 220));
                chart.addSeries({ name: "Cluster Beta", pointRadius: 4.5 }, makeCluster(72, 34, 16, 220));
                activeChart = chart;
                break;
            }

            case "column": {
                const chart = new ColumnChart(
                    runtime,
                    baseConfig("Quarterly Regional Revenue", "Grouped 2D / 3D Columns", "Quarter", "USD (Millions)"),
                    { stackMode: CpCategoricalStackMode.GROUPED, showValueLabels: true },
                );
                chart.setCategories(["Q1", "Q2", "Q3", "Q4"]);
                chart.addSeries({ name: "East Africa", values: [14.2, 18.6, 22.1, 27.4] });
                chart.addSeries({ name: "EMEA", values: [19.5, 21.0, 20.4, 25.8] });
                chart.addSeries({ name: "North America", values: [24.0, 26.2, 29.5, 33.1] });
                activeChart = chart;
                break;
            }

            case "bar": {
                const chart = new BarChart(
                    runtime,
                    baseConfig("Engine Throughput Benchmarks", "Stacked Horizontal Bars", "Ops / sec (M)", "Kernel"),
                    { stackMode: CpCategoricalStackMode.STACKED, showValueLabels: true },
                );
                chart.setCategories(["LTTB", "SPSC Queue", "2D Render", "3D Extrude"]);
                chart.addSeries({ name: "Core Compute", values: [42, 68, 54, 39] });
                chart.addSeries({ name: "Arena Emit", values: [18, 24, 21, 19] });
                activeChart = chart;
                break;
            }

            case "combo": {
                const chart = new ComboChart(
                    runtime,
                    {
                        ...baseConfig(
                            "Monthly Volume vs. Conversion Yield",
                            "Primary Columns + Secondary Y-Axis Curve",
                            "Month",
                            "Active Users (k)",
                        ),
                        hasSecondaryYAxis: true,
                        secondaryYAxisTitle: "Yield (%)",
                    },
                    CpCategoricalStackMode.GROUPED,
                );
                chart.setCategories(["Jan", "Feb", "Mar", "Apr", "May", "Jun"]);
                chart.addColumnSeries({ name: "Sessions (k)", values: [120, 145, 162, 190, 215, 248] });
                chart.addLineSeries({
                    name: "Conversion (%)",
                    useSecondaryYAxis: true,
                    showMarkers: true,
                    lineWidth: 2.5,
                    values: [3.2, 3.8, 4.1, 4.6, 4.9, 5.4],
                });
                activeChart = chart;
                break;
            }

            case "candlestick": {
                const chart = new CandlestickChart(
                    runtime,
                    baseConfig("NSE / Equities Intraday OHLC", "Validated Price Invariants & 3D Prisms", "Session", "Price"),
                    { style: CpCandleStyle.CANDLESTICK, hollowBullish: false },
                );
                const samples = [];
                let price = 142.0;
                for (let i = 0; i < 36; ++i) {
                    const open = price;
                    const delta = (Math.random() - 0.47) * 4.5;
                    const close = Number((open + delta).toFixed(2));
                    const high = Number((Math.max(open, close) + Math.random() * 2.2).toFixed(2));
                    const low = Number((Math.min(open, close) - Math.random() * 2.2).toFixed(2));
                    samples.push({ open, high, low, close, label: `D${i + 1}` });
                    price = close;
                }
                chart.setSamples(samples);
                activeChart = chart;
                break;
            }

            case "pie": {
                const chart = new PieChart(
                    runtime,
                    baseConfig("Portfolio Asset Allocation", "Annular Doughnut & 3D Extruded Cylinder", "", ""),
                    { innerRadiusRatio: 0.48, showSliceLabels: true, showPercentages: true },
                );
                chart.setSlices([
                    { label: "Equities", value: 44, exploded: true },
                    { label: "Fixed Income", value: 26 },
                    { label: "Infrastructure", value: 18 },
                    { label: "Liquidity", value: 12 },
                ]);
                activeChart = chart;
                break;
            }

            case "heatmap": {
                const chart = new HeatmapChart(
                    runtime,
                    baseConfig("Latency Correlation Matrix", "Viridis Ramp & 3D Extruded Prism Surface", "Service", "Node"),
                    { palette: CpHeatmapPalette.VIRIDIS, showCellValues: true, valuePrecision: 2 },
                );
                const rows = 6;
                const cols = 6;
                const matrix = new Float64Array(rows * cols);
                for (let r = 0; r < rows; ++r) {
                    for (let c = 0; c < cols; ++c) {
                        matrix[r * cols + c] = Number(
                            (Math.exp(-Math.abs(r - c) * 0.45) * 0.85 + Math.random() * 0.15).toFixed(2),
                        );
                    }
                }
                chart.setRowLabels(["N1", "N2", "N3", "N4", "N5", "N6"]);
                chart.setColumnLabels(["Auth", "Ingest", "Kernel", "Render", "Cache", "Edge"]);
                chart.setMatrix(rows, cols, matrix);
                activeChart = chart;
                break;
            }

            case "histogram": {
                const chart = new HistogramChart(
                    runtime,
                    baseConfig(
                        "Frame Build Latency Distribution",
                        "Freedman-Diaconis Optimal Binning (N = 5,000)",
                        "Latency (ms)",
                        "Density",
                    ),
                    {
                        seriesName: "Build Latency",
                        binRule: CpHistogramBinRule.FREEDMAN_DIACONIS,
                        normalization: CpHistogramNormalization.DENSITY,
                        showBinLabels: true,
                    },
                );
                const samples = new Float64Array(5000);
                for (let i = 0; i < samples.length; ++i) {
                    const u1 = Math.max(1e-7, Math.random());
                    const u2 = Math.random();
                    const z = Math.sqrt(-2 * Math.log(u1)) * Math.cos(2 * Math.PI * u2);
                    samples[i] = 1.45 + z * 0.32;
                }
                chart.setSamples(samples);
                activeChart = chart;
                break;
            }
        }

        if (activeChart) {
            const t0 = performance.now();
            activeBinding = activeChart.attachInteractiveCanvas(canvas);
            const elapsed = performance.now() - t0;
            perfReadout.textContent = `Rendered "${chartSelect.options[chartSelect.selectedIndex]?.text}" in ${elapsed.toFixed(2)} ms`;
        }
    };

    const safeMount = () => {
        try {
            mountSelectedChart();
        } catch (err) {
            reportError(err);
        }
    };

    chartSelect.addEventListener("change", safeMount);
    themeSelect.addEventListener("change", () => {
        currentTheme = Number(themeSelect.value) as CpThemePreset;
        safeMount();
    });
    dimToggle.addEventListener("click", () => {
        is3D = !is3D;
        dimToggle.textContent = is3D ? "Projection: 3D" : "Projection: 2D";
        dimToggle.classList.toggle("active", is3D);
        safeMount();
    });

    await new Promise<void>((resolve) => requestAnimationFrame(() => resolve()));
    safeMount();
}

bootstrap().catch(reportError);
