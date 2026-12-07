// bindings/js/src/errors.ts
// SPDX-License-Identifier: Apache-2.0
import type { CpStatus } from "./enums.js";

export class ChartplusError extends Error {
    public readonly status: CpStatus;
    public readonly statusName: string;
    public readonly nativeDetail: string;

    public constructor(
        status: CpStatus,
        statusName: string,
        nativeDetail: string,
        context?: string,
    ) {
        const prefix = context ? `${context}: ` : "";
        const suffix = nativeDetail ? ` — ${nativeDetail}` : "";
        super(`${prefix}${statusName} (${status})${suffix}`);
        this.name = "ChartplusError";
        this.status = status;
        this.statusName = statusName;
        this.nativeDetail = nativeDetail;
    }
}
