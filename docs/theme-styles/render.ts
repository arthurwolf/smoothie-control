// Renders real interface screens in the retro, roobot, roobot-dark, botify, verre and vector-defense themes (and light for reference) for docs/theme-styles.html,
// then rebuilds that page from every image present in docs/theme-styles/shots/.
//
//   bun docs/theme-styles/render.ts --bundle /path/to/screen-review-bundle/capture.js   (render, then build the page)
//   bun docs/theme-styles/render.ts --page-only                                          (rebuild the page only)
//
// The bundle comes from web/scripts/build-screen-review-capture.sh run through ni-build (see
// docs/research/kilo-screen-review/full-review.ts for the include list). Screens render with the production browser
// SceneRenderer in headless Chromium; nothing is mocked except the synthetic idle machine below.
import { parseArgs } from "node:util";
import { join, resolve, sep } from "node:path";
import { mkdir } from "node:fs/promises";
import { chromium } from "playwright-core";
import type { MachineSnapshot, RenderFrame, Viewport } from "@smoothie-control/contracts";
import type { CaptureRequest } from "../../web/scripts/screen-review-capture";

const { values } = parseArgs({ args: Bun.argv.slice(2), strict: true, options: {
    bundle: { type: "string" }, chromium: { type: "string" }, "page-only": { type: "boolean" }, only: { type: "string" },
} });
const project = resolve(import.meta.dir, "../..");
const here = import.meta.dir;
const shots = join(here, "shots");

const THEMES = [
    { id: "light", label: "Light (existing, for reference)" },
    { id: "retro", label: "Retro" },
    { id: "roobot", label: "Roobot" },
    { id: "roobot-dark", label: "Roobot dark" },
    { id: "botify", label: "Botify" },
    { id: "verre", label: "Verre" },
    { id: "vector-defense", label: "Vector Defense" },
] as const;

interface Case { id: string; title: string; group: string; package: string; path: string; width: number; height: number; shape: "rect" | "round"; press?: boolean }
const GROUPS: Record<string, string> = { cnc: "CNC mill and router", printer: "3D printer", laser: "Laser cutter", lathe: "Lathe", plotter: "Plotter and cutter", universal: "Universal (any machine)", round: "Round 360 px panel" };
const pretty = (name: string) => name.replace(/-/g, " ").replace(/^./, c => c.toUpperCase());
const panel = (set: string, names: string[]): Case[] => names.map(name => ({ id: `${set}-${name}`, title: pretty(name), group: set,
    package: `examples/interface-sets/${set}`, path: `${name}.yaml`, width: 800, height: 480, shape: "rect" as const }));
const round = (set: string, names: string[]): Case[] => names.map(name => ({ id: `round-${set}-${name}`, title: `${pretty(name)} (${set})`, group: "round",
    package: `examples/interface-sets/${set}`, path: `${name}.yaml`, width: 360, height: 360, shape: "round" as const }));
/** Screens shown in chapter 1 (the full gallery is chapter 2). */
const HIGHLIGHTS = ["cnc-home", "cnc-home-pressed", "cnc-motion", "printer-home", "round-cnc-home", "laser-home"];
const CASES: Case[] = [
    ...panel("cnc", ["home", "motion", "jog-axis", "job", "jobs", "job-center", "spindle", "tools", "work-offset", "zero-work-origin", "probe",
        "override-overview", "alarms", "cancel-confirm", "console", "settings", "preferences", "diagnostics", "connection", "status"]),
    { id: "cnc-home-pressed", title: "Home with a button held down (touch, not released)", group: "cnc", package: "examples/interface-sets/cnc", path: "home.yaml", width: 800, height: 480, shape: "rect", press: true },
    ...panel("printer", ["home", "temperature", "filament", "leveling", "babystep", "fan", "job", "print-preflight"]),
    ...panel("laser", ["home", "laser-setup", "laser-focus", "laser-material", "laser-preflight"]),
    ...panel("lathe", ["home", "turning", "turning-preflight", "spindle"]),
    ...panel("plotter", ["home", "pen", "media", "drawing-preflight"]),
    ...panel("universal", ["home", "operation-center", "health-center", "peripherals", "status", "console"]),
    ...round("cnc", ["home", "motion", "jog-axis", "spindle"]),
    ...round("printer", ["home", "temperature"]),
];

const measure = (value: number, unit: string) => ({ value, unit, observed_at: 0, validity: "known" as const });
const axes = { x: measure(10, "mm"), y: measure(20, "mm"), z: measure(30, "mm"), a: measure(40, "degree") };
/** Synthetic idle machine (same fixture as the screen review): not a real machine reading. */
const machine: MachineSnapshot = {
    session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 0,
    axes, work_axes: axes, machine_axes: axes, alarms: [],
    outputs: { fan: measure(0, "pwm"), spindle: measure(0, "normalized") },
    temperatures: { hotend: measure(24, "celsius"), bed: measure(22, "celsius") },
    targets: { hotend: measure(0, "celsius"), bed: measure(0, "celsius") },
    capabilities: { jog: true, home: true, set_output: true, override: true, "override.feed": true, "override.speed": true,
        "override.flow": true, "query.status": true, "query.position": true, "query.temperature": true, "query.modal_state": true },
    job: { state: "idle" },
    interface_profile: { status: "ready", source: "synthetic", printer: true, cnc: true, laser: true, plotter: true, lathe: true,
        extruder: true, heated_bed: true, spindle: true, probe: true, fan: true, hotend_output: "hotend", bed_output: "bed",
        fan_output: "fan", spindle_output: "spindle", hotend_unit: "celsius", bed_unit: "celsius", fan_unit: "pwm", spindle_unit: "normalized" },
} as MachineSnapshot;

const document_html = `<!doctype html><html><head><meta charset="utf-8"><link rel="stylesheet" href="/scene.css">
<style>html,body{margin:0;background:#000}*,*::before,*::after{box-sizing:border-box}</style></head>
<body><main id="review-scene" class="runtime-scene"></main><script type="module" src="/capture.js"></script></body></html>`;

async function render(bundle: string) {
    await mkdir(shots, { recursive: true });
    const script = await Bun.file(bundle).bytes();
    const styles = (await Promise.all(["web/src/styles/tokens.css", "web/src/styles/shell.css"].map(p => Bun.file(join(project, p)).text()))).join("\n");
    let directory = "";
    const server = Bun.serve({ hostname: "127.0.0.1", port: 0, async fetch(request) {
        const url = new URL(request.url);
        if (url.pathname === "/") return new Response(document_html, { headers: { "Content-Type": "text/html" } });
        if (url.pathname === "/capture.js") return new Response(script, { headers: { "Content-Type": "text/javascript" } });
        if (url.pathname === "/scene.css") return new Response(styles, { headers: { "Content-Type": "text/css" } });
        if (/^\/[a-zA-Z0-9_.-]+\.js$/.test(url.pathname)) {
            const chunk = Bun.file(join(resolve(bundle, ".."), url.pathname.slice(1)));
            if (await chunk.exists()) return new Response(chunk, { headers: { "Content-Type": "text/javascript" } });
        }
        const path = url.searchParams.get("path");
        if (url.pathname !== "/content" || !path) return new Response(null, { status: 404 });
        const shared = path.startsWith("shared/");
        const root = shared ? join(project, "examples/shared-screens") : directory;
        const target = resolve(root, shared ? path.slice(7) : path);
        if (!target.startsWith(root + sep)) return new Response(null, { status: 400 });
        const file = Bun.file(target);
        return await file.exists() ? new Response(file) : new Response(null, { status: 404 });
    } });
    const browser = await chromium.launch({ executablePath: values.chromium ?? "/snap/bin/chromium", headless: true, args: ["--disable-dev-shm-usage"] });
    try {
        const page = await browser.newPage({ deviceScaleFactor: 1 });
        await page.goto(`http://127.0.0.1:${server.port}/`);
        await page.waitForFunction(() => typeof Reflect.get(window, "captureSmoothieControlReviewFrame") === "function", undefined, { timeout: 15000 });
        for (const item of CASES) {
            if (values.only && !item.id.includes(values.only)) continue;
            directory = join(project, item.package);
            // A route alias (smoothie-control:route-alias) is a stub the app follows to a shared screen; follow it here too.
            let path = item.path;
            let source = await Bun.file(join(directory, item.path)).text();
            const alias = /smoothie-control:route-alias:\s*\n\s*kind:\s*"navigate"\s*\n\s*target:\s*"([^"]+)"/.exec(source)?.[1];
            if (alias) {
                if (!alias.startsWith("shared/")) throw Error(`Unsupported alias target ${alias} in ${item.path}`);
                path = alias;
                source = await Bun.file(join(project, "examples/shared-screens", alias.slice(7))).text();
            }
            // Same layering as the app: the set's own theme (package.yaml `theme:`), the picked theme over it.
            const theme_path = /^theme:\s*"?([^"\n]+)"?/m.exec(await Bun.file(join(directory, "package.yaml")).text().catch(() => ""))?.[1];
            const package_theme = theme_path ? await Bun.file(join(directory, theme_path)).text() : undefined;
            const viewport: Viewport = { width: item.width, height: item.height, shape: item.shape, scale: 1, density: 1,
                orientation: item.width >= item.height ? "landscape" : "portrait", safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } } as Viewport;
            for (const theme of THEMES.filter(t => !Bun.env.ONLY_THEME || t.id === Bun.env.ONLY_THEME)) {
                const base: CaptureRequest = { path, source, parameters: {}, viewport, controls: "none" as CaptureRequest["controls"], machine,
                    theme: await Bun.file(join(project, "themes", theme.id + ".yaml")).text(), package_theme };
                let request = base;
                await page.setViewportSize({ width: item.width, height: item.height });
                const capture = (r: CaptureRequest) => page.evaluate(async r => {
                    const run = Reflect.get(window, "captureSmoothieControlReviewFrame") as (v: unknown) => Promise<RenderFrame>;
                    return await run(r);
                }, r);
                try {
                if (item.press) {
                    const plain = await capture(base);
                    const target = plain.nodes.find(node => node.kind === "button" && node.interaction.enabled && node.text &&
                        node.bounds.width >= 60 && node.bounds.height >= 30 && node.clip.width >= node.bounds.width);
                    if (!target) throw Error(`No pressable button on ${item.path}`);
                    request = { ...base, press_replay: { node_id: target.id } };
                }
                const frame = await capture(request);
                if (!frame.nodes.length) throw Error(`Empty frame for ${item.id} in ${theme.id}`);
                const png = await page.locator("#review-scene").screenshot({ type: "png", animations: "disabled", scale: "css" });
                await Bun.write(join(shots, `${item.id}--${theme.id}.png`), png);
                console.log(JSON.stringify({ type: "artifact", case: item.id, theme: theme.id, path: join(shots, `${item.id}--${theme.id}.png`) }));
                } catch (error) {
                    failures.set(`${item.id}--${theme.id}`, String(error instanceof Error ? error.message : error));
                    console.log(JSON.stringify({ type: "error", case: item.id, theme: theme.id, message: String(error) }));
                }
                await build_page(); // republish after every image so an interrupted run still shows its results
            }
        }
    } finally {
        await browser.close();
        server.stop(true);
    }
}

/** Captures that failed in this run, by image name, shown in place of the image. */
const failures = new Map<string, string>();
const escape = (text: string) => text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;");

async function build_page() {
    const prompt_1 = await Bun.file(join(here, "prompt-1.txt")).text();
    const prompt_2 = await Bun.file(join(here, "prompt-2.txt")).text();
    const prompt_3 = await Bun.file(join(here, "prompt-3.txt")).text();
    const prompt_4 = await Bun.file(join(here, "prompt-4.txt")).text();
    const transcript = (await Bun.file(join(here, "transcript.txt")).text()).trim();
    const sections: string[] = []; const contents: string[] = [];
    let rendered = 0;
    const case_html = async (item: Case, prefix: string) => {
            const cells: string[] = [];
            for (const theme of THEMES.filter(t => !Bun.env.ONLY_THEME || t.id === Bun.env.ONLY_THEME)) {
                const name = `${item.id}--${theme.id}.png`;
                const exists = await Bun.file(join(shots, name)).exists();
                if (exists && !prefix) rendered++;
                const failed = failures.get(`${item.id}--${theme.id}`);
                cells.push(exists
                    ? `<figure data-theme="${theme.id}"><button class="shot${item.shape === "round" ? " round" : ""}" type="button" aria-label="Open ${escape(item.title)} in ${escape(theme.label)} full size"><img src="theme-styles/shots/${name}" width="${item.width}" height="${item.height}" alt="${escape(item.title)}, ${escape(theme.label)} theme" loading="lazy"></button><figcaption>${escape(theme.label)}</figcaption></figure>`
                    : `<figure data-theme="${theme.id}" class="missing"><div style="aspect-ratio:${item.width}/${item.height}">${failed ? "Render failed: " + escape(failed.slice(0, 160)) : "Not rendered yet"}</div><figcaption>${escape(theme.label)}</figcaption></figure>`);
            }
            return `<section class="case" id="${prefix}${item.id}"><h4>${escape(GROUPS[item.group] ?? "")}: ${escape(item.title)} <code>${escape(item.package.replace("examples/", "") + "/" + item.path)}</code></h4><div class="row">${cells.join("")}</div></section>`;
    };
    const highlights: string[] = [];
    for (const id of HIGHLIGHTS) highlights.push(await case_html(CASES.find(item => item.id === id)!, "c1-"));
    for (const [group, label] of Object.entries(GROUPS)) {
        const items = CASES.filter(item => item.group === group);
        if (!items.length) continue;
        contents.push(`<a href="#group-${group}">${escape(label)} <span>${items.length}</span></a>`);
        const cases: string[] = [];
        for (const item of items) cases.push(await case_html(item, ""));
        sections.push(`<section class="group" id="group-${group}"><h3>${escape(label)}</h3>${cases.join("\n")}</section>`);
    }
    const total = CASES.length * THEMES.length;
    const prompt_5 = await Bun.file(join(here, "prompt-5.txt")).text();
    const latest: string[] = [];
    for (const id of ["cnc-home", "cnc-home-pressed", "cnc-motion", "cnc-settings", "printer-home", "printer-temperature", "universal-console", "round-cnc-home"]) {
        const item = CASES.find(item => item.id === id)!;
        const cells = ["roobot", "roobot-dark", "botify", "verre", "vector-defense"].map(theme => {
            const label = THEMES.find(entry => entry.id === theme)!.label;
            return `<figure><button class="shot${item.shape === "round" ? " round" : ""}" type="button" aria-label="Open ${escape(item.title)} in ${escape(label)} full size"><img src="theme-styles/shots/${id}--${theme}.png" width="${item.width}" height="${item.height}" alt="${escape(item.title)}, ${escape(label)} theme" loading="lazy"></button><figcaption>${escape(label)}</figcaption></figure>`;
        });
        latest.push(`<section class="case"><h4>${escape(GROUPS[item.group] ?? "")}: ${escape(item.title)}</h4><div class="row">${cells.join("")}</div></section>`);
    }
    const html = `<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Theme styles: retro, roobot, botify, verre, vector defense</title>
<style>
:root{color-scheme:light;font-family:system-ui,sans-serif;--ink:#1b2230;--muted:#5a6477;--line:#d9dee7;background:#f5f6f8;color:var(--ink)}
body{margin:0 auto;max-width:1500px;padding:24px 20px 60px;line-height:1.5}
h1{margin:0 0 4px;font-size:1.7rem}h2{font-size:1.25rem;margin:0}h3{margin:28px 0 4px;font-size:1.05rem}
details.chapter{background:#fff;border:1px solid var(--line);border-radius:10px;margin:18px 0;padding:0 18px 18px}
details.chapter>summary{cursor:pointer;padding:16px 0;list-style-position:outside}
summary .meta{display:block;color:var(--muted);font-size:.9rem;font-weight:400}
blockquote{overflow-wrap:anywhere;margin:12px 0 4px;padding:10px 14px;background:#f1f3f7;border-left:4px solid #8b95a8;white-space:pre-wrap;font-family:ui-monospace,monospace;font-size:.88rem}
.transcript{font-family:ui-monospace,monospace;font-size:.8rem;color:var(--muted);overflow-wrap:anywhere}
table{border-collapse:collapse;margin:10px 0;font-size:.92rem}td,th{border:1px solid var(--line);padding:6px 10px;text-align:left;vertical-align:top}
.row{display:grid;grid-template-columns:repeat(auto-fill,minmax(270px,1fr));gap:14px}
@media (min-width:1420px){.row{grid-template-columns:repeat(4,minmax(0,1fr))}}
@media (max-width:820px){.row{grid-template-columns:1fr}}
#screens:not([data-show="all"]) .row{grid-template-columns:repeat(2,minmax(0,1fr))}
#screens:not([data-show="all"]) .case{display:inline-block;width:calc(50% - 10px);margin-right:10px;vertical-align:top}
@media (max-width:820px){#screens:not([data-show="all"]) .case{width:100%}}
#screens:not([data-show="all"]) .row{display:block}
${THEMES.map(theme => `#screens[data-show="${theme.id}"] figure:not([data-theme="${theme.id}"])`).join(",")}{display:none}
.group>h3{margin-top:34px;padding-bottom:6px;border-bottom:2px solid var(--line)}
h4{margin:20px 0 6px;font-size:.98rem}h4 code{font-weight:400;color:var(--muted);font-size:.8rem;margin-left:6px}
.shot.round{background:#fff}
.contents{display:flex;flex-wrap:wrap;gap:8px;margin:10px 0}
.contents a{padding:4px 10px;border:1px solid var(--line);border-radius:999px;background:#fff;color:var(--ink);text-decoration:none;font-size:.88rem}
.contents span{color:var(--muted)}
.filter{position:sticky;top:0;z-index:2;display:flex;flex-wrap:wrap;gap:6px;align-items:center;padding:8px 0;background:#fff}
.filter button{padding:5px 12px;border:1px solid var(--line);border-radius:6px;background:#fff;font:inherit;font-size:.88rem;cursor:pointer}
.filter button[aria-pressed="true"]{background:var(--ink);color:#fff;border-color:var(--ink)}
.count{color:var(--muted)}
figure{margin:0}figcaption{font-size:.85rem;color:var(--muted);margin-top:4px}
.shot{display:block;width:100%;padding:0;border:1px solid var(--line);background:#000;cursor:zoom-in}
.shot img{display:block;width:100%;height:auto}
.missing div{display:grid;place-items:center;padding:8px;text-align:center;font-size:.85rem;border:1px dashed var(--line);color:var(--muted)}
.source{margin:0 0 8px;color:var(--muted);font-size:.85rem}
dialog{padding:0;border:0;background:transparent;max-width:100vw;max-height:100vh}
dialog::backdrop{background:rgb(0 0 0/.85)}
dialog img{display:block;max-width:96vw;max-height:94vh;object-fit:contain;cursor:zoom-out}
code{font-size:.9em}
</style></head><body>
<h1>Theme styles: retro, roobot, roobot dark, botify, verre and vector defense</h1>
<p>Real interface screens rendered by the shared engine and the production browser painter in the new themes, with the existing light theme beside them for comparison. Click any image to open it full size.</p>

<details class="chapter" open id="chapter-1">
<summary><h2>Chapter 1: retro and roobot themes, theme corners</h2><span class="meta">2026-12-10 · bevelled retro look, rounded Android-like look, rendered screens</span></summary>
<blockquote>${escape(prompt_1)}</blockquote>
<blockquote>${escape(prompt_2)}</blockquote>
<p class="transcript">${escape(transcript)}</p>

<h3>What changed</h3>
<table>
<tr><th>Theme</th><th>Look</th><th>Theme features it uses</th></tr>
<tr><td><code>retro</code></td><td>Grey faces, two-pixel bevels: buttons raised and sinking when pressed, sunken white fields and lists, one-pixel raised rim on panels, navy accent, black ink, square corners.</td><td><code>edges</code> on <code>primitives.button</code>, <code>text_input</code>, <code>number_input</code>, <code>list</code>, <code>toggle</code>, <code>progress</code>, <code>container</code>; a <code>pressed</code> state; <code>corners: {mode: square}</code>.</td></tr>
<tr><td><code>roobot</code></td><td>Recent Android-style light look: tonal surfaces, deep violet key colour, fully rounded buttons and fields (28 px corners on tall tiles), panels rounded to at least 16 px, lighter weights, thick focus ring, pressed buttons one tone darker.</td><td>Tonal fills in <code>primitives</code>, a <code>pressed</code> state, <code>corners: {mode: rounded, radius: 16, controls: 28}</code>.</td></tr>
</table>
<p>Both themes are selectable in the browser and desktop theme pickers. A theme the user picks merges over the interface set's own theme, so either look applies to every interface set. The corner option is available to any theme: <code>authored</code> (default, unchanged), <code>square</code>, or <code>rounded</code> with a minimum radius and pill or fixed-radius controls.</p>

<h3>A few rendered screens</h3>
<p>The full gallery of ${CASES.length} screens is in <a href="#chapter-2">chapter 2</a>.</p>
<div class="highlights">${highlights.join("\n")}</div>

<details><summary>How these images were made, and limits</summary>
<p>Each screen was loaded from the repository's example interface sets, laid out by the C++ engine compiled to WebAssembly, and painted by the production browser <code>SceneRenderer</code> in headless Chromium at device scale 1, with a synthetic idle, connected machine (positions 10/20/30 mm). The pressed image holds a touch pointer down on the first enabled labelled button without releasing it. Generator: <code>docs/theme-styles/render.ts</code>.</p>
<ul>
<li>Fonts are the host's (system sans-serif): a theme sets sizes and weights, not a typeface, so retro does not use a 1990s bitmap font.</li>
<li>Host-drawn widget details (checkbox ticks, slider thumbs, toggle knobs) keep their usual shapes; the themes change their colours, rings and corners.</li>
<li>Pressed buttons change their rings and tone; content does not shift by a pixel as on old desktops.</li>
<li>The ESP32 painter draws the same rings with LVGL border sides; it compiles in the ESP32-S3 firmware (built on 2026-12-10) but has not been checked on a panel.</li>
</ul></details>
</details>

<details class="chapter" open id="chapter-2">
<summary><h2>Chapter 2: gallery of ${CASES.length} screens in the new styles</h2><span class="meta">2026-12-10 · every machine type, rectangular and round panels, all new themes beside light</span></summary>
<blockquote>${escape(prompt_3)}</blockquote>
<p class="transcript">${escape(transcript)}</p>
<p>Real screens from six example interface sets (CNC, 3D printer, laser, lathe, plotter, universal), mostly on an 800 × 480 panel, plus a 360 px round panel. Each screen appears in the light theme (for reference), retro, roobot, roobot dark and botify (added over <a href="#chapter-1">chapters 1</a>, <a href="#chapter-3">3</a> and <a href="#chapter-4">4</a>; roobot and botify are shown as revised in chapter 4). The buttons below the contents switch between all themes side by side and one theme at a time; click an image to open it full size. Rendering method and limits: see the end of chapter 1.</p>
<p class="count">${CASES.length} screens × ${THEMES.length} themes: ${rendered} of ${total} images rendered.</p>
<nav class="contents">${contents.join("")}</nav>
<div class="filter" role="group" aria-label="Themes shown"><span>Show:</span>
<button type="button" data-show="all" aria-pressed="true">All ${THEMES.length} side by side</button>
${THEMES.map(theme => `<button type="button" data-show="${theme.id}" aria-pressed="false">${escape(theme.label.replace(/ \(.*\)$/, ""))} only</button>`).join("\n")}</div>
<div id="screens" data-show="all">
${sections.join("\n")}
</div>

</details>

<details class="chapter" open id="chapter-3">
<summary><h2>Chapter 3: roobot dark and botify, theme drop shadows</h2><span class="meta">2026-12-10 · a dark roobot, a Vuetify-like look with real shadows</span></summary>
<blockquote>${escape(prompt_4)}</blockquote>
<p class="transcript">${escape(transcript)}</p>
<p>Both were possible. Botify needed something no theme could express before, a shadow cast outside the box, so drop shadows are now a theme feature of the shared engine (rendered here by the browser painter; the ESP32 painter has the matching code).</p>
<table>
<tr><th>Theme</th><th>Look</th><th>Theme features it uses</th></tr>
<tr><td><code>roobot-dark</code></td><td>Roobot's shapes, type and rules with the Material 3 dark tonal scheme: near-black surfaces (<code>#141218</code>) that lighten with depth, light violet key colour (<code>#d0bcff</code>), dark tonal containers; pressed buttons one tone lighter.</td><td>Same as roobot: tonal fills in <code>primitives</code>, a <code>pressed</code> state, <code>corners: {mode: rounded, radius: 16, controls: 28}</code>.</td></tr>
<tr><td><code>botify</code></td><td>The default look of Vuetify 3: its light palette (primary <code>#1867C0</code>, error <code>#B00020</code>), white page and surfaces, 4 px corners, Roboto-like weights, filled grey fields. Buttons are raised cards (white unless the interface set gives them its own fill, as the example sets do), rise higher while pressed and lie flat when disabled; filled panels are raised too. Chapter 4 deepened these shadows.</td><td>New <code>shadows</code> (three layers, as in Material Design 2) on <code>primitives.button</code> and <code>container</code>, <code>pressed</code> and <code>disabled</code> states, <code>corners: {mode: rounded, radius: 4, controls: 4}</code>.</td></tr>
</table>
<h3>Drop shadows, the new theme feature</h3>
<p>Any theme part or primitive can now list up to four <code>shadows</code>, each <code>{x, y, blur, spread, color}</code> with the CSS <code>box-shadow</code> meaning; the colour is a theme token or <code>#rrggbbaa</code>, whose alpha sets the strength. Only painted boxes cast shadows. The engine computes each shadowed node's paint area beyond its own box (like CSS, a shadow spills past its parents' boxes and is cut only by the nearest scrolling container, list or the screen edge), includes it in redraw regions, and restyles shadows on press without a new layout pass. The browser paints them as CSS box-shadows; the ESP32 painter uses LVGL's shadow drawing.</p>
<h3>Where botify differs from real Vuetify</h3>
<ul>
<li>Vuetify uses the Roboto typeface; hosts use their own system font, so only sizes and weights match.</li>
<li>Botify follows the familiar Vuetify Material Design 2 look, with shadows a third deeper than Vuetify's own. Vuetify 4 moves to Material Design 3 shadows and drops the capitals.</li>
<li>No ripple animation on touch and no hover states; the press shows as the deeper shadow.</li>
<li>The ESP32 shadow drawing compiles in the ESP32-S3 firmware but has not been checked on a panel.</li>
</ul>
</details>

<details class="chapter" open id="chapter-4">
<summary><h2>Chapter 4: Material 3 roobot, deeper botify, verre and vector defense</h2><span class="meta">2026-12-11 · frosted glass, a sci-fi head-up display, new theme features</span></summary>
<blockquote>${escape(prompt_5)}</blockquote>
<table>
<tr><th>Theme</th><th>What it looks like now</th></tr>
<tr><td><code>roobot</code>, <code>roobot-dark</code></td><td>Material 3 baseline palette and type scale with its letter spacing, 12 px cards, full-pill buttons, 14 px medium button labels, a 12 % state layer while pressed, filled text fields with 4 px corners and an active indicator line (thicker and coloured when focused), Material switch and slider track colours.</td></tr>
<tr><td><code>botify</code></td><td>Elevation shadows a third deeper than Vuetify's own on buttons, pressed buttons and panels; uppercase, letter-spaced button labels as Vuetify writes them.</td></tr>
<tr><td><code>verre</code></td><td>Frosted glass: translucent white panels and buttons with a bright rim and soft shadow, blurring a blue, violet and magenta gradient with colour blobs; white text with a faint shadow.</td></tr>
<tr><td><code>vector-defense</code></td><td>Head-up display: cyan on deep navy with a faint grid, uppercase fixed-width labels, square thin frames, corner brackets on panels, glowing readouts; a pressed key turns solid cyan.</td></tr>
</table>
<p>New theme features, usable by any theme: text roles take <code>letter_spacing</code>, <code>uppercase</code> and <code>mono</code>; parts and primitives take <code>backdrop_blur</code>, <code>text_shadows</code> and <code>brackets</code>; <code>corners</code> takes a separate <code>fields</code> radius; a theme may define a <code>backdrop</code> (gradient, soft discs, grid) behind the whole screen.</p>
${latest.join("\n")}
<h3>Limits</h3>
<ul>
<li>These images come from the browser painter. The ESP32 painter has no blur, glow or text shadow and keeps its own font (no fixed width); it draws the same translucency, gradient (in bands), discs, grid and corner brackets. It has not been checked on a panel.</li>
<li>No ripple or hover animation. Switch, checkbox and slider shapes stay as the component library draws them; the themes change their colours and borders.</li>
</ul>
</details>

<dialog id="viewer"><img alt=""></dialog>
<script>
const viewer=document.getElementById('viewer');const big=viewer.querySelector('img');
document.addEventListener('click',event=>{const shot=event.target.closest('.shot');if(!shot)return;const img=shot.querySelector('img');big.src=img.src;big.alt=img.alt;viewer.showModal();});
viewer.addEventListener('click',()=>viewer.close());
const screens=document.getElementById('screens');
document.querySelectorAll('.filter button').forEach(button=>button.addEventListener('click',()=>{screens.dataset.show=button.dataset.show;document.querySelectorAll('.filter button').forEach(other=>other.setAttribute('aria-pressed',String(other===button)));}));
</script>
</body></html>
`;
    await Bun.write(join(here, "..", "theme-styles.html"), html);
}

if (values["page-only"]) await build_page();
else {
    if (!values.bundle) throw Error("Supply --bundle PATH (screen-review-bundle/capture.js) or --page-only");
    await render(values.bundle);
    await build_page();
}
