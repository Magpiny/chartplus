import { resolve } from "node:path";
import { defineConfig } from "vite";

export default defineConfig({
    server: {
        fs: {
            // Allow Vite dev server to serve ../src and ../wasm-dist
            allow: [resolve(__dirname, "..")],
        },
    },
    optimizeDeps: {
        // Prevent esbuild pre-bundling from breaking import.meta.url in Emscripten glue
        exclude: ["chartplusjs"],
    },
    assetsInclude: ["**/*.wasm"],
});
