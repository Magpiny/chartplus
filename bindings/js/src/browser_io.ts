// bindings/js/src/browser_io.ts
// SPDX-License-Identifier: Apache-2.0
import type { ChartBase } from "./chart_base.js";
import type { ExportOptions, Viewport } from "./types.js";

function toArrayBuffer(bytes: Uint8Array): ArrayBuffer {
    const copy = new Uint8Array(bytes.byteLength);
    copy.set(bytes);
    return copy.buffer;
}

function triggerBrowserDownload(blob: Blob, filename: string): void {
    if (typeof document === "undefined" || typeof URL === "undefined") {
        throw new Error("Browser download helpers require a DOM environment.");
    }
    const objectUrl = URL.createObjectURL(blob);
    const link = document.createElement("a");
    link.href = objectUrl;
    link.download = filename;
    link.rel = "noopener";
    link.style.display = "none";
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);
    // Delay revocation slightly for Safari and Firefox download reliability
    setTimeout(() => {
        URL.revokeObjectURL(objectUrl);
    }, 1000);
}

export function downloadSvg(
    chart: ChartBase,
    viewport: Viewport,
    filename = "chart.svg",
    options?: ExportOptions,
): void {
    const svg = chart.exportSvg(viewport, options);
    const blob = new Blob([svg], { type: "image/svg+xml;charset=utf-8" });
    triggerBrowserDownload(blob, filename);
}

export function downloadPdf(
    chart: ChartBase,
    viewport: Viewport,
    filename = "chart.pdf",
    options?: ExportOptions,
): void {
    const pdfBytes = chart.exportPdf(viewport, options);
    const blob = new Blob([toArrayBuffer(pdfBytes)], { type: "application/pdf" });
    triggerBrowserDownload(blob, filename);
}

export function downloadPng(
    chart: ChartBase,
    viewport: Viewport,
    filename = "chart.png",
    options?: ExportOptions,
): void {
    const pngBytes = chart.exportPng(viewport, options);
    const blob = new Blob([toArrayBuffer(pngBytes)], { type: "image/png" });
    triggerBrowserDownload(blob, filename);
}

/**
 * Copies a rendered chart PNG to the system clipboard using Safari-safe
 * synchronous `ClipboardItem` construction (passing a `Promise<Blob>` inside
 * the user gesture). Falls back to copying SVG markup as text if image
 * clipboard writes are unavailable.
 */
export async function copyChartToClipboard(
    chart: ChartBase,
    viewport: Viewport,
    options?: ExportOptions,
): Promise<"png" | "svg"> {
    if (typeof navigator === "undefined" || !navigator.clipboard) {
        throw new Error("Clipboard API is unavailable in this environment.");
    }

    if (
        typeof ClipboardItem !== "undefined" &&
        typeof navigator.clipboard.write === "function"
    ) {
        const pngBlobPromise = Promise.resolve().then(() => {
            const pngBytes = chart.exportPng(viewport, options);
            return new Blob([toArrayBuffer(pngBytes)], { type: "image/png" });
        });
        try {
            const item = new ClipboardItem({ "image/png": pngBlobPromise });
            await navigator.clipboard.write([item]);
            return "png";
        } catch {
            // Fall through to SVG text copy if image/png clipboard permission is unsupported
        }
    }

    if (typeof navigator.clipboard.writeText === "function") {
        const svg = chart.exportSvg(viewport, options);
        await navigator.clipboard.writeText(svg);
        return "svg";
    }

    throw new Error("Neither ClipboardItem.write nor clipboard.writeText is supported.");
}
