// bindings/js/eslint.config.mjs
// SPDX-License-Identifier: Apache-2.0
import eslint from "@eslint/js";
import tseslint from "typescript-eslint";

export default tseslint.config(
    {
        ignores: [
            "dist/**",
            "wasm-dist/**",
            "node_modules/**",
            "demo/**",
            "*.config.mjs",
            "*.config.ts",
        ],
    },
    eslint.configs.recommended,
    ...tseslint.configs.recommendedTypeChecked,
    {
        languageOptions: {
            parserOptions: {
                projectService: true,
                tsconfigRootDir: import.meta.dirname,
            },
        },
        rules: {
            // Microsoft TypeScript Coding Guidelines
            "@typescript-eslint/no-explicit-any": "error",
            "@typescript-eslint/explicit-member-accessibility": [
                "error",
                { accessibility: "explicit" },
            ],
            "@typescript-eslint/explicit-module-boundary-types": "error",
            "@typescript-eslint/consistent-type-imports": [
                "error",
                { prefer: "type-imports", fixStyle: "inline-type-imports" },
            ],
            "@typescript-eslint/no-unused-vars": [
                "error",
                { argsIgnorePattern: "^_", varsIgnorePattern: "^_" },
            ],
            "@typescript-eslint/naming-convention": [
                "error",
                {
                    selector: "interface",
                    format: ["PascalCase"],
                    custom: { regex: "^I[A-Z]", match: false },
                },
                {
                    selector: "typeLike",
                    format: ["PascalCase"],
                },
            ],
            "no-restricted-syntax": [
                "error",
                {
                    selector: "TSEnumDeclaration[const=true]",
                    message: "Do not use 'const enum' (incompatible with isolatedModules/esbuild).",
                },
            ],
            "eqeqeq": ["error", "always"],
            "no-var": "error",
            "prefer-const": "error",
        },
    },
);
