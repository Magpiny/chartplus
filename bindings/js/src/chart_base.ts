// bindings/js/src/chart_base.ts
// SPDX-License-Identifier: Apache-2.0
import { Canvas2DRenderer } from "./canvas_renderer.js";
import { type CpChartType, CpStatus } from "./enums.js";
import { exportFrameToPdf, exportFrameToPng, exportFrameToSvg } from "./exporter.js";
import { FrameList, resolveSafeViewport } from "./frame_list.js";
import type {
    ChartConfig,
    DataBounds,
    ExportOptions,
    HoverOverlay,
    LegendItemInfo,
    RadialChartConfig,
    ScreenPoint,
    Viewport,
} from "./types.js";
import {
    type ChartplusRuntime,
    LayoutIdx,
    registerNativeFinalizer,
    unregisterNativeFinalizer,
} from "./wasm_loader.js";

export interface InteractiveCanvasOptions {
    readonly enableHover?: boolean;
    readonly enableLegendToggle?: boolean;
    readonly formatHoverReadout?: (cursor: ScreenPoint) => string | undefined;
    readonly onLegendClick?: (seriesIdx: number, nextVisible: boolean) => void;
    readonly onAfterRender?: () => void;
}

export interface InteractiveCanvasHandle {
    rerender(): void;
    dispose(): void;
}

export abstract class ChartBase {
    public readonly runtime: ChartplusRuntime;
    protected handle: number;
    private ownedFrameList: FrameList | null = null;
    private ownedRenderer: Canvas2DRenderer | null = null;

    protected constructor(runtime: ChartplusRuntime, handle: number) {
        this.runtime = runtime;
        this.handle = handle;
        const capturedHandle = handle;
        registerNativeFinalizer(this, () => {
            runtime.exports._CpChartDestroy(capturedHandle);
        });
    }

    public get rawHandle(): number {
        if (this.handle === 0) {
            throw new Error("Chart instance has already been destroyed.");
        }
        return this.handle;
    }

    public getType(): CpChartType {
        return this.runtime.withScratch((arena) => {
            const outPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpChartGetType(this.rawHandle, outPtr);
            this.runtime.checkStatus(status, "CpChartGetType");
            return this.runtime.exports.HEAPU32[outPtr >> 2] as CpChartType;
        });
    }

    public hasCartesianAxes(): boolean {
        return this.runtime.withScratch((arena) => {
            const outPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpChartHasCartesianAxes(this.rawHandle, outPtr);
            this.runtime.checkStatus(status, "CpChartHasCartesianAxes");
            return this.runtime.exports.HEAPU8[outPtr] !== 0;
        });
    }

    public setLegendItemVisible(itemIdx: number, visible: boolean): this {
        const status = this.runtime.exports._CpChartSetLegendItemVisible(
            this.rawHandle,
            itemIdx,
            visible ? 1 : 0,
        );
        this.runtime.checkStatus(status, "CpChartSetLegendItemVisible");
        return this;
    }

    public setConfig(config: ChartConfig | RadialChartConfig): this {
        this.runtime.withScratch((arena) => {
            const cfgPtr = this.runtime.writeChartConfig(arena, config);
            const status = this.runtime.exports._CpChartSetConfig(this.rawHandle, cfgPtr);
            this.runtime.checkStatus(status, "CpChartSetConfig");
        });
        return this;
    }

    public setHoverOverlay(overlay: HoverOverlay): this {
        const L = this.runtime.layout;
        this.runtime.withScratch((arena) => {
            const ovPtr = arena.zero(L[LayoutIdx.SIZE_HOVER_OVERLAY]!, 8);
            // Allocate string BEFORE acquiring HEAP* views so memory.grow cannot detach them
            const textPtr =
                overlay.readoutText !== undefined ? arena.writeUtf8(overlay.readoutText) : 0;

            const u8 = this.runtime.exports.HEAPU8;
            const u32 = this.runtime.exports.HEAPU32;
            const f64 = this.runtime.exports.HEAPF64;

            u8[ovPtr + L[LayoutIdx.OFF_HOVER_ACTIVE]!] = overlay.active ? 1 : 0;
            const cursorIdx = (ovPtr + L[LayoutIdx.OFF_HOVER_CURSOR]!) >> 3;
            f64[cursorIdx] = overlay.cursorPos.x;
            f64[cursorIdx + 1] = overlay.cursorPos.y;
            u32[(ovPtr + L[LayoutIdx.OFF_HOVER_TEXT]!) >> 2] = textPtr;

            const status = this.runtime.exports._CpChartSetHoverOverlay(this.rawHandle, ovPtr);
            this.runtime.checkStatus(status, "CpChartSetHoverOverlay");
        });
        return this;
    }

    public clearHoverOverlay(): this {
        const status = this.runtime.exports._CpChartClearHoverOverlay(this.rawHandle);
        this.runtime.checkStatus(status, "CpChartClearHoverOverlay");
        return this;
    }

    public getPrimaryDataBounds(): DataBounds | null {
        const L = this.runtime.layout;
        return this.runtime.withScratch((arena) => {
            const hasPtr = arena.alloc(4, 4);
            const boundsPtr = arena.alloc(L[LayoutIdx.SIZE_DATA_BOUNDS]!, 8);
            const status = this.runtime.exports._CpChartGetPrimaryDataBounds(
                this.rawHandle,
                hasPtr,
                boundsPtr,
            );
            this.runtime.checkStatus(status, "CpChartGetPrimaryDataBounds");
            if (this.runtime.exports.HEAPU8[hasPtr] === 0) {
                return null;
            }
            const f64 = this.runtime.exports.HEAPF64;
            const idx = boundsPtr >> 3;
            return {
                minX: f64[idx]!,
                maxX: f64[idx + 1]!,
                minY: f64[idx + 2]!,
                maxY: f64[idx + 3]!,
            };
        });
    }

    public clearData(): this {
        const status = this.runtime.exports._CpChartClearData(this.rawHandle);
        this.runtime.checkStatus(status, "CpChartClearData");
        return this;
    }

    protected ensureOwnedFrameList(viewport: Viewport): FrameList {
        if (this.ownedFrameList === null) {
            // Lean initial reservation to keep idle memory footprint low
            this.ownedFrameList = new FrameList(this.runtime, viewport).reserve(128, 512, 1024);
        }
        return this.ownedFrameList;
    }

    protected ensureOwnedRenderer(): Canvas2DRenderer {
        if (this.ownedRenderer === null) {
            this.ownedRenderer = new Canvas2DRenderer(this.runtime);
        }
        return this.ownedRenderer;
    }

    public buildFrame(viewport: Viewport, targetFrameList?: FrameList): FrameList {
        const frameList = targetFrameList ?? this.ensureOwnedFrameList(viewport);
        const vp = resolveSafeViewport(this.runtime, viewport);
        this.runtime.withScratch((arena) => {
            const vpPtr = arena.writeViewport(vp);
            const status = this.runtime.exports._CpChartBuildFrame(
                this.rawHandle,
                vpPtr,
                frameList.rawHandle,
            );
            this.runtime.checkStatus(status, "CpChartBuildFrame");
        });
        return frameList;
    }

    public exportSvg(viewport: Viewport, options?: ExportOptions): string {
        const frame = this.buildFrame(viewport);
        return exportFrameToSvg(frame, options);
    }

    public exportPdf(viewport: Viewport, options?: ExportOptions): Uint8Array {
        const frame = this.buildFrame(viewport);
        return exportFrameToPdf(frame, options);
    }

    public exportPng(viewport: Viewport, options?: ExportOptions): Uint8Array {
        const frame = this.buildFrame(viewport);
        return exportFrameToPng(frame, options);
    }

    public computeLegendItems(viewport: Viewport): LegendItemInfo[] {
        const L = this.runtime.layout;
        const itemSize = L[LayoutIdx.SIZE_LEGEND_ITEM]!;
        const vp = resolveSafeViewport(this.runtime, viewport);

        return this.runtime.withScratch((arena) => {
            const vpPtr = arena.writeViewport(vp);
            const countPtr = arena.alloc(4, 4);

            const qStatus = this.runtime.exports._CpChartComputeLegendItems(
                this.rawHandle,
                vpPtr,
                0,
                0,
                countPtr,
            ) as CpStatus;
            if (qStatus !== CpStatus.OK && qStatus !== CpStatus.BUFFER_TOO_SMALL) {
                this.runtime.checkStatus(qStatus, "CpChartComputeLegendItems");
            }

            const count = this.runtime.exports.HEAPU32[countPtr >> 2]!;
            if (count === 0) {
                return [];
            }

            const itemsPtr = arena.alloc(count * itemSize, 8);
            const fStatus = this.runtime.exports._CpChartComputeLegendItems(
                this.rawHandle,
                vpPtr,
                itemsPtr,
                count,
                countPtr,
            );
            this.runtime.checkStatus(fStatus, "CpChartComputeLegendItems");

            // Fresh HEAP views after allocation and native call
            const u8 = this.runtime.exports.HEAPU8;
            const u32 = this.runtime.exports.HEAPU32;
            const f64 = this.runtime.exports.HEAPF64;
            const result: LegendItemInfo[] = [];

            for (let i = 0; i < count; ++i) {
                const base = itemsPtr + i * itemSize;
                const swIdx = (base + L[LayoutIdx.OFF_LEGEND_SWATCH]!) >> 3;
                const hitIdx = (base + L[LayoutIdx.OFF_LEGEND_HIT]!) >> 3;
                const cPtr = base + L[LayoutIdx.OFF_LEGEND_COLOR]!;
                result.push({
                    seriesIdx: u32[(base + L[LayoutIdx.OFF_LEGEND_IDX]!) >> 2]!,
                    swatchRect: {
                        left: f64[swIdx]!,
                        top: f64[swIdx + 1]!,
                        width: f64[swIdx + 2]!,
                        height: f64[swIdx + 3]!,
                    },
                    hitRect: {
                        left: f64[hitIdx]!,
                        top: f64[hitIdx + 1]!,
                        width: f64[hitIdx + 2]!,
                        height: f64[hitIdx + 3]!,
                    },
                    color: {
                        r: u8[cPtr]!,
                        g: u8[cPtr + 1]!,
                        b: u8[cPtr + 2]!,
                        a: u8[cPtr + 3]!,
                    },
                    visible: u8[base + L[LayoutIdx.OFF_LEGEND_VISIBLE]!] !== 0,
                });
            }
            return result;
        });
    }

    public attachInteractiveCanvas(
        canvas: HTMLCanvasElement,
        options: InteractiveCanvasOptions = {},
    ): InteractiveCanvasHandle {
        const renderer = this.ensureOwnedRenderer();
        const enableHover = options.enableHover ?? true;
        const enableLegendToggle = options.enableLegendToggle ?? true;
        let currentViewport: Viewport = { width: 800, height: 450 };
        let disposed = false;
        let pendingRafId: number | null = null;

        const renderNow = (): void => {
            pendingRafId = null;
            if (disposed || this.handle === 0) {
                return;
            }
            const { width, height } = renderer.syncCanvasSize(canvas);
            currentViewport = { width, height };
            try {
                const frameList = this.buildFrame(currentViewport);
                renderer.renderFrameList(canvas, frameList, width, height);
            } catch (err: unknown) {
                if ((err as { status?: CpStatus } | null)?.status === CpStatus.EMPTY_DATA) {
                    const ctx = canvas.getContext("2d");
                    ctx?.clearRect(0, 0, canvas.width, canvas.height);
                } else {
                    throw err;
                }
            }
            options.onAfterRender?.();
        };

        const scheduleRender = (): void => {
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

        const onPointerMove = (evt: PointerEvent): void => {
            if (!enableHover || disposed || this.handle === 0) {
                return;
            }
            const rect = canvas.getBoundingClientRect();
            const cursor: ScreenPoint = {
                x: evt.clientX - rect.left,
                y: evt.clientY - rect.top,
            };
            const readoutText = options.formatHoverReadout?.(cursor);
            if (!this.hasCartesianAxes() && readoutText === undefined) {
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
                ...(readoutText !== undefined ? { readoutText } : {}),
            });
            scheduleRender();
        };

        const onPointerLeave = (): void => {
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

        const onClick = (evt: MouseEvent): void => {
            if (!enableLegendToggle || disposed || this.handle === 0) {
                return;
            }
            const rect = canvas.getBoundingClientRect();
            const px = evt.clientX - rect.left;
            const py = evt.clientY - rect.top;
            const items = this.computeLegendItems(currentViewport);
            for (const item of items) {
                const hr = item.hitRect;
                if (
                    px >= hr.left &&
                    px <= hr.left + hr.width &&
                    py >= hr.top &&
                    py <= hr.top + hr.height
                ) {
                    const nextVisible = !item.visible;
                    if (options.onLegendClick) {
                        options.onLegendClick(item.seriesIdx, nextVisible);
                    } else {
                        const st = this.runtime.exports._CpChartSetLegendItemVisible(
                            this.rawHandle,
                            item.seriesIdx,
                            nextVisible ? 1 : 0,
                        ) as CpStatus;
                        if (st !== CpStatus.OK && st !== CpStatus.INVALID_ARGUMENT) {
                            this.runtime.checkStatus(st, "CpChartSetLegendItemVisible");
                        }
                    }
                    scheduleRender();
                    break;
                }
            }
        };

        const observer =
            typeof ResizeObserver !== "undefined"
                ? new ResizeObserver(() => {
                      scheduleRender();
                  })
                : null;
        observer?.observe(canvas);

        // Listen for Retina / multi-monitor DPR changes across Chrome, Firefox & Safari
        let dprMedia: MediaQueryList | null = null;
        const bindDprListener = (): void => {
            if (typeof matchMedia !== "function") {
                return;
            }
            const dpr = (globalThis as { devicePixelRatio?: number }).devicePixelRatio ?? 1;
            dprMedia = matchMedia(`(resolution: ${dpr}dppx)`);
            const onDprChange = (): void => {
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
            dispose: (): void => {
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
            },
        };
    }

    public destroy(): void {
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

    public [Symbol.dispose](): void {
        this.destroy();
    }
}
