// frame_list.ts
// SPDX-License-Identifier: Apache-2.0
import type { Viewport } from "./types.js";
import { type ChartplusRuntime, LayoutIdx } from "./wasm_loader.js";

export interface FrameBufferView {
    commandsPtr: number;
    commandCount: number;
    pointArenaPtr: number;
    pointCount: number;
    textArenaPtr: number;
    textByteLength: number;
    frameIndex: number;
}

export interface SafeViewport {
    width: number;
    height: number;
    left: number;
    right: number;
    top: number;
    bottom: number;
}

export function resolveSafeViewport(
    runtime: ChartplusRuntime,
    viewport: Viewport,
): SafeViewport {
    const vp = runtime.resolveViewport(viewport) as {
        width?: number;
        height?: number;
        totalWidth?: number;
        totalHeight?: number;
        left?: number;
        right?: number;
        top?: number;
        bottom?: number;
    };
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
        bottom,
    };
}

export class FrameList {
    public readonly runtime: ChartplusRuntime;
    private handle: number;

    constructor(runtime: ChartplusRuntime, initialViewport: Viewport = { width: 800, height: 450 }) {
        this.runtime = runtime;
        const vp = resolveSafeViewport(runtime, initialViewport);
        this.handle = runtime.withScratch((arena) => {
            const vpPtr = arena.writeViewport(vp);
            const outPtr = arena.alloc(4, 4);
            const status = runtime.exports._CpFrameListCreate(vpPtr, outPtr);
            runtime.checkStatus(status, "CpFrameListCreate");
            return runtime.exports.HEAPU32[outPtr >> 2]!;
        });
    }

    public get rawHandle(): number {
        if (this.handle === 0) {
            throw new Error("FrameList has already been destroyed.");
        }
        return this.handle;
    }

    public reserve(commandCapacity: number, pointCapacity: number, textCapacity: number): this {
        const status = this.runtime.exports._CpFrameListReserve(
            this.rawHandle,
            commandCapacity,
            pointCapacity,
            textCapacity,
        );
        this.runtime.checkStatus(status, "CpFrameListReserve");
        return this;
    }

    public reset(viewport: Viewport): this {
        const vp = resolveSafeViewport(this.runtime, viewport);
        this.runtime.withScratch((arena) => {
            const vpPtr = arena.writeViewport(vp);
            const status = this.runtime.exports._CpFrameListReset(this.rawHandle, vpPtr);
            this.runtime.checkStatus(status, "CpFrameListReset");
        });
        return this;
    }

    public getBufferView(): FrameBufferView {
        const rt = this.runtime;
        const h = this.rawHandle;
        return rt.withScratch((arena) => {
            const slots = arena.alloc(24, 4);
            const u32 = rt.exports.HEAPU32;
            const base = slots >> 2;

            rt.checkStatus(
                rt.exports._CpFrameListGetCommands(h, slots, slots + 4),
                "CpFrameListGetCommands",
            );
            rt.checkStatus(
                rt.exports._CpFrameListGetPointArena(h, slots + 8, slots + 12),
                "CpFrameListGetPointArena",
            );
            rt.checkStatus(
                rt.exports._CpFrameListGetTextArena(h, slots + 16, slots + 20),
                "CpFrameListGetTextArena",
            );

            const rawIdx = rt.exports._CpFrameListGetFrameIndex(h);
            return {
                commandsPtr: u32[base]!,
                commandCount: u32[base + 1]!,
                pointArenaPtr: u32[base + 2]!,
                pointCount: u32[base + 3]!,
                textArenaPtr: u32[base + 4]!,
                textByteLength: u32[base + 5]!,
                frameIndex: typeof rawIdx === "bigint" ? Number(rawIdx) : rawIdx,
            };
        });
    }

    public get commandStrideBytes(): number {
        return this.runtime.layout[LayoutIdx.SIZE_DRAW_COMMAND]!;
    }

    public destroy(): void {
        if (this.handle !== 0) {
            this.runtime.exports._CpFrameListDestroy(this.handle);
            this.handle = 0;
        }
    }
}
