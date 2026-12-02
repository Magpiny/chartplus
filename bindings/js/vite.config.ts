// SPDX-License-Identifier: Apache-2.0
import { defineConfig } from "vite";
import { resolve } from "node:path";

export default defineConfig({
    root: resolve(__dirname, "demo"),
    server: {
        port: 5173,
        fs: {
            allow: [resolve(__dirname)],
        },
    },
    optimizeDeps: {
        exclude: ["chartplus_wasm"],
    },
});
