// bindings/js/src/exporter.ts
// SPDX-License-Identifier: Apache-2.0
import type { FrameList } from "./frame_list.js";
import type { ExportOptions } from "./types.js";
import {
    type ChartplusRuntime,
    registerNativeFinalizer,
    unregisterNativeFinalizer,
} from "./wasm_loader.js";

const utf8Decoder = new TextDecoder("utf-8");

function readAndDestroyExportBuffer(runtime: ChartplusRuntime, bufHandle: number): Uint8Array {
    try {
        const ptr = runtime.exports._CpExportBufferGetData(bufHandle);
        const size = runtime.exports._CpExportBufferGetSize(bufHandle);
        if (ptr === 0 || size === 0) {
            return new Uint8Array(0);
        }
        // Copy out of WASM heap so the native buffer can be freed immediately
        return runtime.exports.HEAPU8.slice(ptr, ptr + size);
    } finally {
        runtime.exports._CpExportBufferDestroy(bufHandle);
    }
}

export class FontFace {
    public readonly runtime: ChartplusRuntime;
    private handle: number;

    private constructor(runtime: ChartplusRuntime, handle: number) {
        this.runtime = runtime;
        this.handle = handle;
        const capturedHandle = handle;
        registerNativeFinalizer(this, () => {
            runtime.exports._CpFontFaceDestroy(capturedHandle);
        });
    }

    public static fromBytes(runtime: ChartplusRuntime, ttfBytes: Uint8Array): FontFace {
        const handle = runtime.withScratch((arena) => {
            const bytesPtr = arena.alloc(Math.max(ttfBytes.byteLength, 1), 8);
            if (ttfBytes.byteLength > 0) {
                runtime.exports.HEAPU8.set(ttfBytes, bytesPtr);
            }
            const outPtr = arena.alloc(4, 4);
            const status = runtime.exports._CpFontFaceCreateFromMemory(
                bytesPtr,
                ttfBytes.byteLength,
                outPtr,
            );
            runtime.checkStatus(status, "CpFontFaceCreateFromMemory");
            return runtime.exports.HEAPU32[outPtr >> 2]!;
        });
        return new FontFace(runtime, handle);
    }

    public get rawHandle(): number {
        if (this.handle === 0) {
            throw new Error("FontFace has already been destroyed.");
        }
        return this.handle;
    }

    public destroy(): void {
        if (this.handle !== 0) {
            unregisterNativeFinalizer(this);
            this.runtime.exports._CpFontFaceDestroy(this.handle);
            this.handle = 0;
        }
    }

    public [Symbol.dispose](): void {
        this.destroy();
    }
}

export function exportFrameToSvg(frame: FrameList, options?: ExportOptions): string {
    const rt = frame.runtime;
    const bufHandle = rt.withScratch((arena) => {
        const optPtr = options ? rt.writeExportOptions(arena, options) : 0;
        const outPtr = arena.alloc(4, 4);
        const status = rt.exports._CpExportFrameToSvg(frame.rawHandle, optPtr, outPtr);
        rt.checkStatus(status, "CpExportFrameToSvg");
        return rt.exports.HEAPU32[outPtr >> 2]!;
    });
    const bytes = readAndDestroyExportBuffer(rt, bufHandle);
    return utf8Decoder.decode(bytes);
}

export function exportFrameToPdf(frame: FrameList, options?: ExportOptions): Uint8Array {
    const rt = frame.runtime;
    const bufHandle = rt.withScratch((arena) => {
        const optPtr = options ? rt.writeExportOptions(arena, options) : 0;
        const outPtr = arena.alloc(4, 4);
        const status = rt.exports._CpExportFrameToPdf(frame.rawHandle, optPtr, outPtr);
        rt.checkStatus(status, "CpExportFrameToPdf");
        return rt.exports.HEAPU32[outPtr >> 2]!;
    });
    return readAndDestroyExportBuffer(rt, bufHandle);
}

export function exportFrameToPng(frame: FrameList, options?: ExportOptions): Uint8Array {
    const rt = frame.runtime;
    const bufHandle = rt.withScratch((arena) => {
        const optPtr = options ? rt.writeExportOptions(arena, options) : 0;
        const outPtr = arena.alloc(4, 4);
        const status = rt.exports._CpExportFrameToPng(frame.rawHandle, optPtr, outPtr);
        rt.checkStatus(status, "CpExportFrameToPng");
        return rt.exports.HEAPU32[outPtr >> 2]!;
    });
    return readAndDestroyExportBuffer(rt, bufHandle);
}

export class PdfDocument {
    public readonly runtime: ChartplusRuntime;
    private handle: number;

    public constructor(runtime: ChartplusRuntime, options?: ExportOptions) {
        this.runtime = runtime;
        this.handle = runtime.withScratch((arena) => {
            const optPtr = options ? runtime.writeExportOptions(arena, options) : 0;
            const outPtr = arena.alloc(4, 4);
            const status = runtime.exports._CpPdfDocumentCreate(optPtr, outPtr);
            runtime.checkStatus(status, "CpPdfDocumentCreate");
            return runtime.exports.HEAPU32[outPtr >> 2]!;
        });
        const capturedHandle = this.handle;
        registerNativeFinalizer(this, () => {
            runtime.exports._CpPdfDocumentDestroy(capturedHandle);
        });
    }

    public get rawHandle(): number {
        if (this.handle === 0) {
            throw new Error("PdfDocument has already been destroyed.");
        }
        return this.handle;
    }

    public addFrame(frame: FrameList): this {
        const status = this.runtime.exports._CpPdfDocumentAddFrame(this.rawHandle, frame.rawHandle);
        this.runtime.checkStatus(status, "CpPdfDocumentAddFrame");
        return this;
    }

    public finalize(): Uint8Array {
        const bufHandle = this.runtime.withScratch((arena) => {
            const outPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpPdfDocumentFinalize(this.rawHandle, outPtr);
            this.runtime.checkStatus(status, "CpPdfDocumentFinalize");
            return this.runtime.exports.HEAPU32[outPtr >> 2]!;
        });
        return readAndDestroyExportBuffer(this.runtime, bufHandle);
    }

    public destroy(): void {
        if (this.handle !== 0) {
            unregisterNativeFinalizer(this);
            this.runtime.exports._CpPdfDocumentDestroy(this.handle);
            this.handle = 0;
        }
    }

    public [Symbol.dispose](): void {
        this.destroy();
    }
}
