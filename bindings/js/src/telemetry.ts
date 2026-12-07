// bindings/js/src/telemetry.ts
// SPDX-License-Identifier: Apache-2.0
import { LineChart } from "./charts.js";
import { CpDecimationAlgorithm, CpLineSeriesMode, CpOverflowPolicy, CpStatus } from "./enums.js";
import type { ChartConfig, DataPoint2D, LineSeriesSpec } from "./types.js";
import {
    type ChartplusRuntime,
    registerNativeFinalizer,
    unregisterNativeFinalizer,
} from "./wasm_loader.js";

export class SpscTelemetryQueue {
    public readonly runtime: ChartplusRuntime;
    private handle: number;

    public constructor(runtime: ChartplusRuntime, capacity: number) {
        this.runtime = runtime;
        this.handle = runtime.withScratch((arena) => {
            const outPtr = arena.alloc(4, 4);
            const status = runtime.exports._CpSpscQueueCreate(capacity, outPtr);
            runtime.checkStatus(status, "CpSpscQueueCreate");
            return runtime.exports.HEAPU32[outPtr >> 2]!;
        });
        const capturedHandle = this.handle;
        registerNativeFinalizer(this, () => {
            runtime.exports._CpSpscQueueDestroy(capturedHandle);
        });
    }

    public get rawHandle(): number {
        if (this.handle === 0) {
            throw new Error("SpscTelemetryQueue has already been destroyed.");
        }
        return this.handle;
    }

    public tryPush(x: number, y: number): boolean {
        const h = this.rawHandle;
        return this.runtime.withScratch((arena) => {
            const ptPtr = arena.writePoint2D(x, y);
            const status = this.runtime.exports._CpSpscQueueTryPush(h, ptPtr) as CpStatus;
            if (status === CpStatus.OK) {
                return true;
            }
            if (status === CpStatus.BUFFER_FULL) {
                return false;
            }
            this.runtime.checkStatus(status, "CpSpscQueueTryPush");
            return false;
        });
    }

    public tryPop(): DataPoint2D | null {
        const h = this.rawHandle;
        return this.runtime.withScratch((arena) => {
            const outPtr = arena.alloc(16, 8);
            const status = this.runtime.exports._CpSpscQueueTryPop(h, outPtr) as CpStatus;
            if (status === CpStatus.OK) {
                const base = outPtr >> 3;
                const f64 = this.runtime.exports.HEAPF64;
                return { x: f64[base]!, y: f64[base + 1]! };
            }
            if (status === CpStatus.BUFFER_EMPTY) {
                return null;
            }
            this.runtime.checkStatus(status, "CpSpscQueueTryPop");
            return null;
        });
    }

    public drainInto(target: Float64Array, maxCount: number = target.length >> 1): number {
        const h = this.rawHandle;
        const capacityPairs = Math.min(maxCount, target.length >> 1);
        if (capacityPairs <= 0) {
            return 0;
        }
        return this.runtime.withScratch((arena) => {
            const bufPtr = arena.alloc(capacityPairs * 16, 8);
            const countPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpSpscQueueDrainTo(
                h,
                bufPtr,
                capacityPairs,
                countPtr,
            );
            this.runtime.checkStatus(status, "CpSpscQueueDrainTo");

            const drained = this.runtime.exports.HEAPU32[countPtr >> 2]!;
            if (drained > 0) {
                const srcBase = bufPtr >> 3;
                target.set(this.runtime.exports.HEAPF64.subarray(srcBase, srcBase + drained * 2));
            }
            return drained;
        });
    }

    public get readAvailable(): number {
        return this.runtime.exports._CpSpscQueueReadAvailable(this.rawHandle);
    }

    public get writeAvailable(): number {
        return this.runtime.exports._CpSpscQueueWriteAvailable(this.rawHandle);
    }

    public reset(): void {
        this.runtime.exports._CpSpscQueueReset(this.rawHandle);
    }

    public destroy(): void {
        if (this.handle !== 0) {
            unregisterNativeFinalizer(this);
            this.runtime.exports._CpSpscQueueDestroy(this.handle);
            this.handle = 0;
        }
    }

    public [Symbol.dispose](): void {
        this.destroy();
    }
}

export class RingBuffer {
    public readonly runtime: ChartplusRuntime;
    private handle: number;

    public constructor(
        runtime: ChartplusRuntime,
        capacity: number,
        policy: CpOverflowPolicy = CpOverflowPolicy.OVERWRITE_OLDEST,
    ) {
        this.runtime = runtime;
        this.handle = runtime.withScratch((arena) => {
            const outPtr = arena.alloc(4, 4);
            const status = runtime.exports._CpRingBufferCreate(capacity, policy, outPtr);
            runtime.checkStatus(status, "CpRingBufferCreate");
            return runtime.exports.HEAPU32[outPtr >> 2]!;
        });
        const capturedHandle = this.handle;
        registerNativeFinalizer(this, () => {
            runtime.exports._CpRingBufferDestroy(capturedHandle);
        });
    }

    public get rawHandle(): number {
        if (this.handle === 0) {
            throw new Error("RingBuffer has already been destroyed.");
        }
        return this.handle;
    }

    public tryPush(x: number, y: number): boolean {
        const h = this.rawHandle;
        return this.runtime.withScratch((arena) => {
            const ptPtr = arena.writePoint2D(x, y);
            const status = this.runtime.exports._CpRingBufferTryPush(h, ptPtr) as CpStatus;
            if (status === CpStatus.OK) {
                return true;
            }
            if (status === CpStatus.BUFFER_FULL) {
                return false;
            }
            this.runtime.checkStatus(status, "CpRingBufferTryPush");
            return false;
        });
    }

    public copySnapshot(): Float64Array {
        const h = this.rawHandle;
        const count = this.size;
        if (count === 0) {
            return new Float64Array(0);
        }
        return this.runtime.withScratch((arena) => {
            const destPtr = arena.alloc(count * 16, 8);
            const writtenPtr = arena.alloc(4, 4);
            const status = this.runtime.exports._CpRingBufferCopySnapshotTo(
                h,
                destPtr,
                count,
                writtenPtr,
            );
            this.runtime.checkStatus(status, "CpRingBufferCopySnapshotTo");
            const written = this.runtime.exports.HEAPU32[writtenPtr >> 2]!;
            const base = destPtr >> 3;
            return this.runtime.exports.HEAPF64.slice(base, base + written * 2);
        });
    }

    public get size(): number {
        return this.runtime.exports._CpRingBufferSize(this.rawHandle);
    }

    public get capacity(): number {
        return this.runtime.exports._CpRingBufferCapacity(this.rawHandle);
    }

    public clear(): void {
        this.runtime.exports._CpRingBufferClear(this.rawHandle);
    }

    public destroy(): void {
        if (this.handle !== 0) {
            unregisterNativeFinalizer(this);
            this.runtime.exports._CpRingBufferDestroy(this.handle);
            this.handle = 0;
        }
    }

    public [Symbol.dispose](): void {
        this.destroy();
    }
}

export class LiveTelemetryChart extends LineChart {
    private readonly queue: SpscTelemetryQueue;
    private readonly seriesIdx: number;
    private drainScratch: Float64Array;

    public constructor(
        runtime: ChartplusRuntime,
        config: ChartConfig,
        seriesSpec: LineSeriesSpec = {},
        queueCapacity = 16384,
    ) {
        super(runtime, config);
        this.queue = new SpscTelemetryQueue(runtime, queueCapacity);
        this.drainScratch = new Float64Array(2048 * 2);
        this.seriesIdx = this.addSeries(
            {
                name: seriesSpec.name ?? "Live Stream",
                mode: seriesSpec.mode ?? CpLineSeriesMode.LINE_ONLY,
                decimation: seriesSpec.decimation ?? CpDecimationAlgorithm.LTTB,
                maxRenderPoints: seriesSpec.maxRenderPoints ?? 2000,
                maxRetainedSamples: seriesSpec.maxRetainedSamples ?? 65536,
                ...seriesSpec,
            },
            new Float64Array(0),
        );
    }

    public pushSample(x: number, y: number): boolean {
        return this.queue.tryPush(x, y);
    }

    public flushQueue(maxBatch = 2048): number {
        if (this.drainScratch.length < maxBatch * 2) {
            this.drainScratch = new Float64Array(maxBatch * 2);
        }
        const drained = this.queue.drainInto(this.drainScratch, maxBatch);
        if (drained > 0) {
            this.pushLiveSamples(this.seriesIdx, this.drainScratch.subarray(0, drained * 2));
        }
        return drained;
    }

    public override destroy(): void {
        this.queue.destroy();
        this.drainScratch = new Float64Array(0);
        super.destroy();
    }
}

export { RingBuffer as TelemetryRingBuffer };
