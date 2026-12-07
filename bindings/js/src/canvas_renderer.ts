// bindings/js/src/canvas_renderer.ts
// SPDX-License-Identifier: Apache-2.0
import {
    CpDrawCommandType,
    CpFillMode,
    CpLineDashStyle,
    CpTextAlign,
    CpTextBaseline,
} from "./enums.js";
import type { FrameList } from "./frame_list.js";
import { type ChartplusRuntime, LayoutIdx } from "./wasm_loader.js";

export type RenderableCanvas = HTMLCanvasElement | OffscreenCanvas;
export type Canvas2DContext = CanvasRenderingContext2D | OffscreenCanvasRenderingContext2D;

const MAX_COLOR_CACHE_SIZE = 512;
const DASH_SOLID: readonly number[] = [];
const DASH_DASHED: readonly number[] = [6, 4];
const DASH_DOTTED: readonly number[] = [2, 3];

function getDevicePixelRatio(): number {
    const raw = (globalThis as { devicePixelRatio?: number }).devicePixelRatio;
    return typeof raw === "number" && Number.isFinite(raw) && raw > 0 ? raw : 1;
}

function isHtmlCanvas(canvas: RenderableCanvas): canvas is HTMLCanvasElement {
    return typeof HTMLCanvasElement !== "undefined" && canvas instanceof HTMLCanvasElement;
}

export class Canvas2DRenderer {
    public readonly runtime: ChartplusRuntime;
    private readonly textDecoder = new TextDecoder("utf-8");
    private readonly colorCache = new Map<number, string>();
    private cachedBuffer: ArrayBufferLike | null = null;
    private cachedView: DataView | null = null;

    // Layout offsets cached once from the authoritative wasm32 runtime layout table
    private readonly offCmdPayload: number;
    private readonly offLineStroke: number;
    private readonly offRectFill: number;
    private readonly offRectStroke: number;
    private readonly offCircleRadius: number;
    private readonly offCircleFill: number;
    private readonly offCircleStroke: number;
    private readonly offPolyCount: number;
    private readonly offPolyStroke: number;
    private readonly offPolygonCount: number;
    private readonly offPolygonFill: number;
    private readonly offPolygonStroke: number;
    private readonly offArcInnerR: number;
    private readonly offArcOuterR: number;
    private readonly offArcStartRad: number;
    private readonly offArcSweepRad: number;
    private readonly offArcFill: number;
    private readonly offArcStroke: number;
    private readonly offTextOffset: number;
    private readonly offTextLength: number;
    private readonly offTextFontPt: number;
    private readonly offTextColor: number;
    private readonly offTextAlign: number;
    private readonly offTextBaseline: number;
    private readonly offTextRotation: number;
    private readonly offStrokeWidth: number;
    private readonly offStrokeDash: number;

    public constructor(runtime: ChartplusRuntime) {
        this.runtime = runtime;
        const L = runtime.layout;
        this.offCmdPayload = L[LayoutIdx.OFF_CMD_PAYLOAD]!;
        this.offLineStroke = L[LayoutIdx.OFF_LINE_STROKE]!;
        this.offRectFill = L[LayoutIdx.OFF_RECT_FILL]!;
        this.offRectStroke = L[LayoutIdx.OFF_RECT_STROKE]!;
        this.offCircleRadius = L[LayoutIdx.OFF_CIRCLE_RADIUS]!;
        this.offCircleFill = L[LayoutIdx.OFF_CIRCLE_FILL]!;
        this.offCircleStroke = L[LayoutIdx.OFF_CIRCLE_STROKE]!;
        this.offPolyCount = L[LayoutIdx.OFF_POLYLINE_COUNT]!;
        this.offPolyStroke = L[LayoutIdx.OFF_POLYLINE_STROKE]!;
        this.offPolygonCount = L[LayoutIdx.OFF_POLYGON_COUNT]!;
        this.offPolygonFill = L[LayoutIdx.OFF_POLYGON_FILL]!;
        this.offPolygonStroke = L[LayoutIdx.OFF_POLYGON_STROKE]!;
        this.offArcInnerR = L[LayoutIdx.OFF_ARC_INNER_R]!;
        this.offArcOuterR = L[LayoutIdx.OFF_ARC_OUTER_R]!;
        this.offArcStartRad = L[LayoutIdx.OFF_ARC_START_RAD]!;
        this.offArcSweepRad = L[LayoutIdx.OFF_ARC_SWEEP_RAD]!;
        this.offArcFill = L[LayoutIdx.OFF_ARC_FILL]!;
        this.offArcStroke = L[LayoutIdx.OFF_ARC_STROKE]!;
        this.offTextOffset = L[LayoutIdx.OFF_TEXT_OFFSET]!;
        this.offTextLength = L[LayoutIdx.OFF_TEXT_LENGTH]!;
        this.offTextFontPt = L[LayoutIdx.OFF_TEXT_FONT_PT]!;
        this.offTextColor = L[LayoutIdx.OFF_TEXT_COLOR]!;
        this.offTextAlign = L[LayoutIdx.OFF_TEXT_ALIGN]!;
        this.offTextBaseline = L[LayoutIdx.OFF_TEXT_BASELINE]!;
        this.offTextRotation = L[LayoutIdx.OFF_TEXT_ROTATION]!;
        this.offStrokeWidth = L[LayoutIdx.OFF_STROKE_WIDTH]!;
        this.offStrokeDash = L[LayoutIdx.OFF_STROKE_DASH]!;
    }

    public syncCanvasSize(
        canvas: RenderableCanvas,
        dprOverride?: number,
    ): { width: number; height: number } {
        const dpr = Math.max(1, dprOverride ?? getDevicePixelRatio());
        let cssWidth: number;
        let cssHeight: number;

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

    public renderFrameList(
        canvas: RenderableCanvas,
        frameList: FrameList,
        cssWidth?: number,
        cssHeight?: number,
        dprOverride?: number,
    ): void {
        const ctx = canvas.getContext("2d");
        if (!ctx) {
            throw new Error("Failed to acquire 2D rendering context from canvas.");
        }

        const dpr = Math.max(1, dprOverride ?? getDevicePixelRatio());
        const measured =
            cssWidth !== undefined && cssHeight !== undefined
                ? { width: cssWidth, height: cssHeight }
                : this.syncCanvasSize(canvas, dpr);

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
        let lastDash: CpLineDashStyle = CpLineDashStyle.SOLID;
        let lastFont = "";

        const setFill = (css: string): void => {
            if (css !== lastFill) {
                ctx.fillStyle = css;
                lastFill = css;
            }
        };

        const applyFill = (fillPtr: number): boolean => {
            const alpha = view.getUint8(fillPtr + 3);
            const mode = view.getInt32(fillPtr + 4, true) as CpFillMode;
            if (mode === CpFillMode.NONE || alpha === 0) {
                return false;
            }
            setFill(this.readRgba(view, fillPtr));
            return true;
        };

        const applyStroke = (strokePtr: number): boolean => {
            const alpha = view.getUint8(strokePtr + 3);
            const width = view.getFloat64(strokePtr + this.offStrokeWidth, true);
            const dash = view.getInt32(strokePtr + this.offStrokeDash, true) as CpLineDashStyle;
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
                    dash === CpLineDashStyle.DASHED
                        ? (DASH_DASHED as number[])
                        : dash === CpLineDashStyle.DOTTED
                          ? (DASH_DOTTED as number[])
                          : (DASH_SOLID as number[]),
                );
                lastDash = dash;
            }
            return true;
        };

        for (let i = 0; i < buf.commandCount; ++i) {
            const cmdPtr = buf.commandsPtr + i * stride;
            const type = view.getInt32(cmdPtr, true) as CpDrawCommandType;
            const p = cmdPtr + this.offCmdPayload;

            switch (type) {
                case CpDrawCommandType.CLEAR: {
                    setFill(this.readRgba(view, p));
                    ctx.fillRect(0, 0, measured.width, measured.height);
                    break;
                }

                case CpDrawCommandType.SET_CLIP: {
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

                case CpDrawCommandType.RESET_CLIP: {
                    if (clipDepth > 0) {
                        ctx.restore();
                        --clipDepth;
                        // Reset cached canvas state after restore()
                        lastFill = "";
                        lastStroke = "";
                        lastLineWidth = -1;
                        lastDash = CpLineDashStyle.SOLID;
                        lastFont = "";
                    }
                    break;
                }

                case CpDrawCommandType.DRAW_LINE: {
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

                case CpDrawCommandType.DRAW_RECT: {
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

                case CpDrawCommandType.DRAW_CIRCLE: {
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

                case CpDrawCommandType.DRAW_POLYLINE: {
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
                            false,
                        );
                        ctx.stroke();
                    }
                    break;
                }

                case CpDrawCommandType.DRAW_POLYGON: {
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
                            true,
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

                case CpDrawCommandType.DRAW_ARC_SECTOR: {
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

                case CpDrawCommandType.DRAW_TEXT: {
                    const ax = view.getFloat64(p, true);
                    const ay = view.getFloat64(p + 8, true);
                    const textOffset = view.getUint32(p + this.offTextOffset, true);
                    const textLength = view.getUint32(p + this.offTextLength, true);
                    const fontSizePt = view.getFloat64(p + this.offTextFontPt, true);
                    const colorCss = this.readRgba(view, p + this.offTextColor);
                    const align = view.getInt32(p + this.offTextAlign, true) as CpTextAlign;
                    const baseline = view.getInt32(
                        p + this.offTextBaseline,
                        true,
                    ) as CpTextBaseline;
                    const rotationDeg = view.getFloat64(p + this.offTextRotation, true);

                    if (textLength === 0 || buf.textArenaPtr === 0) {
                        break;
                    }

                    const startByte = buf.textArenaPtr + textOffset;
                    const slice = heapU8.subarray(startByte, startByte + textLength);
                    // Guard against SharedArrayBuffer-backed WASM memory in Firefox/Safari
                    const textBytes =
                        typeof SharedArrayBuffer !== "undefined" &&
                        heapU8.buffer instanceof SharedArrayBuffer
                            ? new Uint8Array(slice)
                            : slice;
                    const label = this.textDecoder.decode(textBytes);

                    const fontSizePx = fontSizePt * (96 / 72);
                    const fontSpec = `500 ${fontSizePx.toFixed(2)}px system-ui, -apple-system, sans-serif`;

                    if (rotationDeg !== 0) {
                        ctx.save();
                        ctx.translate(ax, ay);
                        ctx.rotate((rotationDeg * Math.PI) / 180);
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

        // Unwind any unbalanced clips defensively
        while (clipDepth > 0) {
            ctx.restore();
            --clipDepth;
        }
        ctx.restore();
    }

    private getDataView(heapU8: Uint8Array): DataView {
        if (this.cachedBuffer !== heapU8.buffer || this.cachedView === null) {
            this.cachedBuffer = heapU8.buffer;
            this.cachedView = new DataView(heapU8.buffer, heapU8.byteOffset, heapU8.byteLength);
        }
        return this.cachedView;
    }

    private traceVertices(
        ctx: Canvas2DContext,
        heapF64: Float64Array,
        pointArenaBaseF64: number,
        pointArenaPtr: number,
        pointOffset: number,
        pointCount: number,
        closePath: boolean,
    ): void {
        if (pointArenaPtr === 0 || pointCount === 0) {
            return;
        }
        ctx.beginPath();
        const startIdx = pointArenaBaseF64 + pointOffset * 2;
        ctx.moveTo(heapF64[startIdx]!, heapF64[startIdx + 1]!);
        for (let i = 1; i < pointCount; ++i) {
            const idx = startIdx + i * 2;
            ctx.lineTo(heapF64[idx]!, heapF64[idx + 1]!);
        }
        if (closePath) {
            ctx.closePath();
        }
    }

    private readRgba(view: DataView, ptr: number): string {
        const packed = view.getUint32(ptr, true);
        const cached = this.colorCache.get(packed);
        if (cached !== undefined) {
            return cached;
        }
        const r = packed & 0xff;
        const g = (packed >>> 8) & 0xff;
        const b = (packed >>> 16) & 0xff;
        const aByte = (packed >>> 24) & 0xff;
        const css =
            aByte === 255
                ? `rgb(${r},${g},${b})`
                : `rgba(${r},${g},${b},${(aByte / 255).toFixed(4)})`;

        if (this.colorCache.size >= MAX_COLOR_CACHE_SIZE) {
            this.colorCache.clear();
        }
        this.colorCache.set(packed, css);
        return css;
    }

    private mapTextAlign(align: CpTextAlign): CanvasTextAlign {
        switch (align) {
            case CpTextAlign.CENTER:
                return "center";
            case CpTextAlign.RIGHT:
                return "right";
            case CpTextAlign.LEFT:
            default:
                return "left";
        }
    }

    private mapTextBaseline(baseline: CpTextBaseline): CanvasTextBaseline {
        switch (baseline) {
            case CpTextBaseline.TOP:
                return "top";
            case CpTextBaseline.BOTTOM:
                return "bottom";
            case CpTextBaseline.MIDDLE:
            default:
                return "middle";
        }
    }
}
