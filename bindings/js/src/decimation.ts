// SPDX-License-Identifier: Apache-2.0
import type { Point2DInput, SeriesSummaryStats } from "./types.js";
import { type ChartplusRuntime, LayoutIdx } from "./wasm_loader.js";

export function decimateLttb(
    runtime: ChartplusRuntime,
    points: Point2DInput,
    targetCount: number,
): Float64Array {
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
            writtenPtr,
        );
        runtime.checkStatus(status, "CpDecimateLttb");
        const written = runtime.exports.HEAPU32[writtenPtr >> 2]!;
        const out = new Float64Array(written * 2);
        out.set(runtime.exports.HEAPF64.subarray(dstPtr >> 3, (dstPtr >> 3) + written * 2));
        return out;
    });
}

export function decimateMinMax(
    runtime: ChartplusRuntime,
    points: Point2DInput,
    bucketCount: number,
): Float64Array {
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
            writtenPtr,
        );
        runtime.checkStatus(status, "CpDecimateMinMax");
        const written = runtime.exports.HEAPU32[writtenPtr >> 2]!;
        const out = new Float64Array(written * 2);
        out.set(runtime.exports.HEAPF64.subarray(dstPtr >> 3, (dstPtr >> 3) + written * 2));
        return out;
    });
}

export function computeSeriesStats(
    runtime: ChartplusRuntime,
    points: Point2DInput,
): SeriesSummaryStats {
    return runtime.withScratch((arena) => {
        const src = arena.writePoints2D(points);
        const statsPtr = arena.alloc(runtime.layout[LayoutIdx.SIZE_SUMMARY_STATS]!, 8);
        const status = runtime.exports._CpComputeSeriesStats(src.ptr, src.count, statsPtr);
        runtime.checkStatus(status, "CpComputeSeriesStats");
        const u32 = runtime.exports.HEAPU32;
        const f64 = runtime.exports.HEAPF64;
        const fIdx = (statsPtr + 8) >> 3;
        return {
            count: u32[statsPtr >> 2]!,
            minY: f64[fIdx]!,
            maxY: f64[fIdx + 1]!,
            meanY: f64[fIdx + 2]!,
            varianceY: f64[fIdx + 3]!,
            stdDevY: f64[fIdx + 4]!,
        };
    });
}
