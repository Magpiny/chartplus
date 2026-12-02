// SPDX-License-Identifier: Apache-2.0
import {
    CpDrawCommandType,
    CpFillMode,
    CpLineDashStyle,
    CpTextAlign,
    CpTextBaseline,
} from "./enums.js";
import type { FrameList } from "./frame_list.js";
import type { ChartplusRuntime } from "./wasm_loader.js";

/**
 * wasm32 C ABI byte offset of `CpDrawCommand::m_payload` (after 4-byte `m_type` + 4-byte padding).
 */
const CMD_PAYLOAD_OFFSET = 8;

export class Canvas2DRenderer {
    public readonly runtime: ChartplusRuntime;
    private readonly textDecoder = new TextDecoder("utf-8");

    public constructor(runtime: ChartplusRuntime) {
        this.runtime = runtime;
    }

    public syncCanvasSize(canvas: HTMLCanvasElement): { width: number; height: number } {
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

    public renderFrameList(
        canvas: HTMLCanvasElement,
        frameList: FrameList,
        cssWidth?: number,
        cssHeight?: number,
    ): void {
        const ctx = canvas.getContext("2d");
        if (!ctx) {
            throw new Error("Failed to acquire 2D rendering context from <canvas>.");
        }

        const measured =
            cssWidth !== undefined && cssHeight !== undefined
                ? { width: cssWidth, height: cssHeight }
                : this.syncCanvasSize(canvas);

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
            const type = view.getInt32(cmdPtr, true) as CpDrawCommandType;
            const p = cmdPtr + CMD_PAYLOAD_OFFSET;

            switch (type) {
                case CpDrawCommandType.CLEAR: {
                    ctx.fillStyle = this.readRgba(view, p);
                    ctx.fillRect(0, 0, measured.width, measured.height);
                    break;
                }

                case CpDrawCommandType.SET_CLIP: {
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

                case CpDrawCommandType.RESET_CLIP: {
                    ctx.restore();
                    break;
                }

                case CpDrawCommandType.DRAW_LINE: {
                    const x1 = view.getFloat64(p, true);
                    const y1 = view.getFloat64(p + 8, true);
                    const x2 = view.getFloat64(p + 16, true);
                    const y2 = view.getFloat64(p + 24, true);
                    // CpStrokeStyle at p + 32 (color@+32, 4B pad@+36, width@+40, dash@+48)
                    if (this.applyStroke(ctx, view, p + 32)) {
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
                    // CpFillStyle at p + 32; CpStrokeStyle at p + 40
                    if (this.applyFill(ctx, view, p + 32)) {
                        ctx.fillRect(left, top, width, height);
                    }
                    if (this.applyStroke(ctx, view, p + 40)) {
                        ctx.strokeRect(left, top, width, height);
                    }
                    break;
                }

                case CpDrawCommandType.DRAW_CIRCLE: {
                    const cx = view.getFloat64(p, true);
                    const cy = view.getFloat64(p + 8, true);
                    const radius = view.getFloat64(p + 16, true);
                    // CpFillStyle at p + 24; CpStrokeStyle at p + 32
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

                case CpDrawCommandType.DRAW_POLYLINE: {
                    const ptOffset = view.getUint32(p, true);
                    const ptCount = view.getUint32(p + 4, true);
                    // CpStrokeStyle at p + 8
                    if (ptCount >= 2 && this.applyStroke(ctx, view, p + 8)) {
                        this.traceVertices(ctx, view, buf.pointArenaPtr, ptOffset, ptCount, false);
                        ctx.stroke();
                    }
                    break;
                }

                case CpDrawCommandType.DRAW_POLYGON: {
                    const ptOffset = view.getUint32(p, true);
                    const ptCount = view.getUint32(p + 4, true);
                    // CpFillStyle at p + 8; CpStrokeStyle at p + 16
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

                case CpDrawCommandType.DRAW_ARC_SECTOR: {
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

                    // CpFillStyle at p + 48; CpStrokeStyle at p + 56
                    if (this.applyFill(ctx, view, p + 48)) {
                        ctx.fill();
                    }
                    if (this.applyStroke(ctx, view, p + 56)) {
                        ctx.stroke();
                    }
                    break;
                }

                case CpDrawCommandType.DRAW_TEXT: {
                    const ax = view.getFloat64(p, true);
                    const ay = view.getFloat64(p + 8, true);
                    const textOffset = view.getUint32(p + 16, true);
                    const textLength = view.getUint32(p + 20, true);
                    const fontSizePt = view.getFloat64(p + 24, true);
                    const colorCss = this.readRgba(view, p + 32);
                    const align = view.getInt32(p + 36, true) as CpTextAlign;
                    const baseline = view.getInt32(p + 40, true) as CpTextBaseline;
                    // 4 bytes alignment padding at p + 44..47 before double m_rotation_deg
                    const rotationDeg = view.getFloat64(p + 48, true);

                    if (textLength === 0 || buf.textArenaPtr === 0) {
                        break;
                    }

                    const textBytes = heapU8.subarray(
                        buf.textArenaPtr + textOffset,
                        buf.textArenaPtr + textOffset + textLength,
                    );
                    const label = this.textDecoder.decode(textBytes);

                    ctx.save();
                    ctx.translate(ax, ay);
                    if (rotationDeg !== 0) {
                        ctx.rotate((rotationDeg * Math.PI) / 180);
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

    private traceVertices(
        ctx: CanvasRenderingContext2D,
        view: DataView,
        pointArenaPtr: number,
        pointOffset: number,
        pointCount: number,
        closePath: boolean,
    ): void {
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

    private applyFill(ctx: CanvasRenderingContext2D, view: DataView, fillPtr: number): boolean {
        const alpha = view.getUint8(fillPtr + 3);
        const mode = view.getInt32(fillPtr + 4, true) as CpFillMode;
        if (mode === CpFillMode.NONE || alpha === 0) {
            return false;
        }
        ctx.fillStyle = this.readRgba(view, fillPtr);
        return true;
    }

    private applyStroke(ctx: CanvasRenderingContext2D, view: DataView, strokePtr: number): boolean {
        const alpha = view.getUint8(strokePtr + 3);
        // 4 bytes alignment padding at strokePtr + 4..7 before double m_width
        const width = view.getFloat64(strokePtr + 8, true);
        const dash = view.getInt32(strokePtr + 16, true) as CpLineDashStyle;
        if (width <= 0 || alpha === 0) {
            return false;
        }
        ctx.strokeStyle = this.readRgba(view, strokePtr);
        ctx.lineWidth = width;
        if (dash === CpLineDashStyle.DASHED) {
            ctx.setLineDash([6, 4]);
        } else if (dash === CpLineDashStyle.DOTTED) {
            ctx.setLineDash([2, 3]);
        } else {
            ctx.setLineDash([]);
        }
        return true;
    }

    private readRgba(view: DataView, ptr: number): string {
        const r = view.getUint8(ptr);
        const g = view.getUint8(ptr + 1);
        const b = view.getUint8(ptr + 2);
        const a = view.getUint8(ptr + 3) / 255;
        return `rgba(${r}, ${g}, ${b}, ${a.toFixed(4)})`;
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
