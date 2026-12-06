/* ChartPlus Documentation Portal — Light/Dark Mode, Copyable Code & Syntax Highlighting */
/* SPDX-License-Identifier: Apache-2.0 */

(function () {
    "use strict";

    const STORAGE_KEY = "chartplus-doc-theme";
    const ROOT = document.documentElement;

    function getPreferredTheme() {
        try {
            const saved = localStorage.getItem(STORAGE_KEY);
            if (saved === "dark" || saved === "light") {
                return saved;
            }
        } catch (_) {
            /* ignore storage errors in restricted contexts */
        }
        return window.matchMedia && window.matchMedia("(prefers-color-scheme: dark)").matches
            ? "dark"
            : "light";
    }

    function applyTheme(theme) {
        ROOT.setAttribute("data-theme", theme);
        const btn = document.getElementById("theme-toggle-btn");
        if (!btn) {
            return;
        }
        const isDark = theme === "dark";
        btn.setAttribute("aria-pressed", String(isDark));
        btn.setAttribute("title", isDark ? "Switch to Light Mode" : "Switch to Dark Mode");
        btn.innerHTML = isDark
            ? '<svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.93 4.93l1.41 1.41M17.66 17.66l1.41 1.41M2 12h2M20 12h2M6.34 17.66l-1.41 1.41M19.07 4.93l-1.41 1.41"/></svg><span>Light</span>'
            : '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"/></svg><span>Dark</span>';
    }

    function detectLanguage(codeText) {
        const text = codeText.trim();
        if (/^#include\b|\bstd::|\bchartplus::|\bwxChartPlusCtrl\b/.test(text)) {
            return "C++";
        }
        if (/^\s*(cmake_minimum_required|find_package|target_link_libraries|FetchContent_Declare|add_executable)\b/m.test(text)) {
            return "CMake";
        }
        if (/^\s*(import |from |def |class |ctypes\.|cdll\.)/m.test(text)) {
            return "Python";
        }
        if (/^\s*(use |fn |extern "C"|pub struct|let mut )/m.test(text)) {
            return "Rust";
        }
        if (/^\s*(package |func |import "C")/m.test(text)) {
            return "Go";
        }
        if (/\[DllImport\b|using System|namespace /.test(text)) {
            return "C#";
        }
        if (/<\?xml|<object class=|<!DOCTYPE|<html/.test(text)) {
            return "XML / XRC";
        }
        if (/^\s*(cmake |ctest |ninja |git |tar |sha256sum |curl |brew |sudo |conan |meson |\.\/)/m.test(text)) {
            return "Shell";
        }
        return "Code";
    }

    function escapeHtml(str) {
        return str
            .replace(/&/g, "&amp;")
            .replace(/</g, "&lt;")
            .replace(/>/g, "&gt;");
    }

    const KEYWORDS = new Set([
        "auto", "bool", "break", "case", "catch", "char", "class", "const", "constexpr",
        "continue", "default", "delete", "do", "double", "else", "enum", "explicit",
        "extern", "false", "float", "for", "if", "inline", "int", "long", "mutable",
        "namespace", "new", "noexcept", "nullptr", "override", "private", "protected",
        "public", "return", "short", "signed", "sizeof", "static", "struct", "switch",
        "template", "this", "throw", "true", "try", "typedef", "typename", "unsigned",
        "using", "virtual", "void", "while", "def", "from", "import", "as", "in", "not",
        "and", "or", "fn", "let", "mut", "pub", "unsafe", "func", "package", "defer",
        "cmake_minimum_required", "find_package", "target_link_libraries",
        "add_executable", "set", "option", "include", "FetchContent_Declare",
        "FetchContent_MakeAvailable"
    ]);

    const TYPES = new Set([
        "std", "chartplus", "kernel", "geometry", "render", "exporter", "ds", "ui", "wx",
        "size_t", "uint8_t", "uint16_t", "uint32_t", "uint64_t", "int32_t", "int64_t",
        "string", "string_view", "vector", "array", "span", "shared_ptr", "unique_ptr",
        "expected", "optional", "wxChartPlusCtrl", "wxChartPlusEvent", "WxChartSyncGroup",
        "WxChartPrintout", "wxChartPlusXmlHandler", "WxRenderer", "WxFontResolver",
        "IRenderer", "FrameList", "Viewport", "ChartConfig", "ChartBase", "ChartComposite",
        "ChartLine", "ChartScatter", "ChartColumnGraph", "ChartBarGraph", "ChartCombo",
        "ChartCandlestick", "ChartPie", "ChartHeatmap", "ChartHistogram", "ChartBoxWhisker",
        "ChartViolin", "ChartBubble", "ChartContour", "ChartRadar", "ChartGantt",
        "ChartErrorBar", "ChartHorizon", "ChartWaterfall", "ChartPolar", "ChartSmith",
        "ChartFunnel", "LiveWindowMode", "ThemePreset", "wxWindow", "wxFrame", "wxPanel",
        "wxApp", "wxString", "wxColour", "wxDC", "wxGraphicsContext"
    ]);

    /**
     * Single-pass tokenizer over raw (unescaped) source text.
     * Each matched span is HTML-escaped and wrapped once — zero placeholder collisions
     * and zero nested HTML corruption.
     */
    function highlightCode(rawText, lang) {
        if (lang === "XML / XRC") {
            const xmlToken = /<!--[\s\S]*?-->|<\/?[a-zA-Z_][\w:-]*|\/?>|"(?:\\.|[^"\\])*"|\b[a-zA-Z_][\w:-]*(?==)/g;
            let result = "";
            let lastIdx = 0;
            let match;
            while ((match = xmlToken.exec(rawText)) !== null) {
                if (match.index > lastIdx) {
                    result += escapeHtml(rawText.slice(lastIdx, match.index));
                }
                const tok = match[0];
                const esc = escapeHtml(tok);
                if (tok.startsWith("<!--")) {
                    result += `<span class="tok-cmt">${esc}</span>`;
                } else if (tok.startsWith('"')) {
                    result += `<span class="tok-str">${esc}</span>`;
                } else if (tok.startsWith("<") || tok.endsWith(">")) {
                    result += `<span class="tok-kw">${esc}</span>`;
                } else {
                    result += `<span class="tok-type">${esc}</span>`;
                }
                lastIdx = xmlToken.lastIndex;
            }
            result += escapeHtml(rawText.slice(lastIdx));
            return result;
        }

        const isHashComment = lang === "Shell" || lang === "CMake" || lang === "Python";
        const tokenRegex = isHashComment
            ? /\/\*[\s\S]*?\*\/|\/\/[^\n]*|#[^\n]*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\b0x[0-9a-fA-F]+\b|\b\d+(?:\.\d+)?(?:[uUlLfF]+)?\b|\b[a-zA-Z_]\w*\b/g
            : /\/\*[\s\S]*?\*\/|\/\/[^\n]*|^[ \t]*#[a-zA-Z_]+[^\n]*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\b0x[0-9a-fA-F]+\b|\b\d+(?:\.\d+)?(?:[uUlLfF]+)?\b|\b[a-zA-Z_]\w*\b/gm;

        let result = "";
        let lastIdx = 0;
        let match;
        while ((match = tokenRegex.exec(rawText)) !== null) {
            if (match.index > lastIdx) {
                result += escapeHtml(rawText.slice(lastIdx, match.index));
            }
            const tok = match[0];
            const esc = escapeHtml(tok);
            if (tok.startsWith("/*") || tok.startsWith("//") || (isHashComment && tok.startsWith("#"))) {
                result += `<span class="tok-cmt">${esc}</span>`;
            } else if (!isHashComment && /^\s*#/.test(tok)) {
                result += `<span class="tok-pp">${esc}</span>`;
            } else if (tok.startsWith('"') || tok.startsWith("'")) {
                result += `<span class="tok-str">${esc}</span>`;
            } else if (/^(?:0x|\d)/.test(tok)) {
                result += `<span class="tok-num">${esc}</span>`;
            } else if (KEYWORDS.has(tok)) {
                result += `<span class="tok-kw">${esc}</span>`;
            } else if (TYPES.has(tok)) {
                result += `<span class="tok-type">${esc}</span>`;
            } else {
                result += esc;
            }
            lastIdx = tokenRegex.lastIndex;
        }
        result += escapeHtml(rawText.slice(lastIdx));
        return result;
    }

    function enhanceCodeBlocks() {
        const preBlocks = document.querySelectorAll("pre");
        preBlocks.forEach((pre) => {
            if (pre.closest(".code-block")) {
                return;
            }
            const codeEl = pre.querySelector("code");
            const rawText = (codeEl ? codeEl.textContent : pre.textContent) || "";
            const lang = detectLanguage(rawText);

            const wrapper = document.createElement("div");
            wrapper.className = "code-block";

            const toolbar = document.createElement("div");
            toolbar.className = "code-toolbar";

            const langLabel = document.createElement("span");
            langLabel.className = "code-lang";
            langLabel.textContent = lang;

            const copyBtn = document.createElement("button");
            copyBtn.type = "button";
            copyBtn.className = "copy-btn";
            copyBtn.setAttribute("aria-label", "Copy code to clipboard");
            copyBtn.textContent = "Copy";

            copyBtn.addEventListener("click", async () => {
                try {
                    if (navigator.clipboard && navigator.clipboard.writeText) {
                        await navigator.clipboard.writeText(rawText);
                    } else {
                        const ta = document.createElement("textarea");
                        ta.value = rawText;
                        ta.style.position = "fixed";
                        ta.style.opacity = "0";
                        document.body.appendChild(ta);
                        ta.select();
                        document.execCommand("copy");
                        document.body.removeChild(ta);
                    }
                    copyBtn.textContent = "Copied!";
                    copyBtn.classList.add("copied");
                    setTimeout(() => {
                        copyBtn.textContent = "Copy";
                        copyBtn.classList.remove("copied");
                    }, 1800);
                } catch (_) {
                    copyBtn.textContent = "Failed";
                    setTimeout(() => {
                        copyBtn.textContent = "Copy";
                    }, 1500);
                }
            });

            toolbar.appendChild(langLabel);
            toolbar.appendChild(copyBtn);

            if (codeEl) {
                codeEl.innerHTML = highlightCode(rawText, lang);
            } else {
                pre.innerHTML = highlightCode(rawText, lang);
            }

            pre.parentNode.insertBefore(wrapper, pre);
            wrapper.appendChild(toolbar);
            wrapper.appendChild(pre);
        });
    }

    // Apply saved/OS theme immediately
    applyTheme(getPreferredTheme());

    document.addEventListener("DOMContentLoaded", () => {
        applyTheme(getPreferredTheme());

        const btn = document.getElementById("theme-toggle-btn");
        if (btn) {
            btn.addEventListener("click", () => {
                const next = ROOT.getAttribute("data-theme") === "dark" ? "light" : "dark";
                try {
                    localStorage.setItem(STORAGE_KEY, next);
                } catch (_) {
                    /* ignore */
                }
                applyTheme(next);
            });
        }

        enhanceCodeBlocks();
        enhanceTables();
        setupMobileNav();
    });

    function enhanceTables() {
        document.querySelectorAll("table").forEach((table) => {
            if (table.closest(".table-scroll")) {
                return;
            }
            const wrapper = document.createElement("div");
            wrapper.className = "table-scroll";
            table.parentNode.insertBefore(wrapper, table);
            wrapper.appendChild(table);
        });
    }

    function setupMobileNav() {
        const topbar = document.querySelector(".topbar");
        const inner = document.querySelector(".topbar-inner");
        const nav = document.querySelector(".nav-links");
        if (!topbar || !inner || !nav || inner.querySelector(".nav-menu-toggle")) {
            return;
        }
        const menuBtn = document.createElement("button");
        menuBtn.type = "button";
        menuBtn.className = "nav-menu-toggle";
        menuBtn.setAttribute("aria-label", "Toggle navigation menu");
        menuBtn.setAttribute("aria-expanded", "false");
        menuBtn.innerHTML =
            '<svg viewBox="0 0 24 24" aria-hidden="true"><line x1="3" y1="6" x2="21" y2="6"/><line x1="3" y1="12" x2="21" y2="12"/><line x1="3" y1="18" x2="21" y2="18"/></svg>';

        const setOpen = (open) => {
            topbar.classList.toggle("nav-open", open);
            menuBtn.setAttribute("aria-expanded", String(open));
        };

        menuBtn.addEventListener("click", () => {
            setOpen(!topbar.classList.contains("nav-open"));
        });

        nav.querySelectorAll("a").forEach((link) => {
            link.addEventListener("click", () => setOpen(false));
        });

        document.addEventListener("keydown", (ev) => {
            if (ev.key === "Escape") {
                setOpen(false);
            }
        });

        inner.insertBefore(menuBtn, nav);
    }
})();
