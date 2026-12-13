// SPDX-License-Identifier: Apache-2.0
import { defineConfig } from "tsup";

export default defineConfig({
    entry: ["src/index.ts"],
    format: ["esm", "cjs"],
    dts: true,
    minify: true,
    treeshake: true,
    sourcemap: false,
    clean: true,
    target: "es2022",
    external: [/\.\.\/wasm-dist\/chartplus_wasm\.js$/],
});
