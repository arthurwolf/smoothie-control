import { createHash } from "node:crypto";
import { dirname, join, resolve, sep } from "node:path";
import { chromium } from "playwright-core";
import type { MachineSnapshot, RenderFrame } from "@smoothie-control/contracts";
import type { CaptureRequest } from "../../../web/scripts/screen-review-capture";
import { read_case_source } from "./case-source";
import { frame_hints } from "./frame-hints";
import { build_review_request, type ScreenReviewContext } from "./request-context";
import type { MatrixCase } from "./run-cases";

const css = ["web/src/styles/tokens.css", "web/src/styles/shell.css"];
const fixture = "synthetic-connected-idle-v1";
const controls = "cross";
const measure = (value: number, unit: string) => ({ value, unit, observed_at: 0, validity: "known" as const });
const axes = { x: measure(10, "mm"), y: measure(20, "mm"), z: measure(30, "mm"), a: measure(40, "degree") };
const machine: MachineSnapshot = {
    session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 0,
    axes, work_axes: axes, machine_axes: axes, alarms: [],
    outputs: { fan: measure(0, "pwm"), spindle: measure(0, "normalized") },
    temperatures: { hotend: measure(24, "celsius"), bed: measure(22, "celsius") },
    targets: { hotend: measure(0, "celsius"), bed: measure(0, "celsius") },
    capabilities: {
        jog: true, home: true, set_output: true, override: true,
        "override.feed": true, "override.speed": true, "override.flow": true,
        "query.status": true, "query.position": true, "query.temperature": true, "query.modal_state": true,
    },
    job: { state: "idle" },
    interface_profile: {
        status: "ready", source: "synthetic", printer: true, cnc: true, laser: true, plotter: true, lathe: true,
        extruder: true, heated_bed: true, spindle: true, probe: true, fan: true,
        hotend_output: "hotend", bed_output: "bed", fan_output: "fan", spindle_output: "spindle",
        hotend_unit: "celsius", bed_unit: "celsius", fan_unit: "pwm", spindle_unit: "normalized",
    },
};

const document_html = `<!doctype html><html><head><meta charset="utf-8">
<link rel="stylesheet" href="/scene.css">
<style>html,body{margin:0;background:#000}*,*::before,*::after{box-sizing:border-box}</style>
</head><body><main id="review-scene" class="runtime-scene"></main>
<script type="module" src="/capture.js"></script></body></html>`;

/** Serve one case's package to an isolated Chromium. The page has no machine or plugin transport. */
export async function open_capture(project: string, bundle: string, executable_path: string) {
    const [script, prompt, registry, styles] = await Promise.all([
        Bun.file(bundle).bytes(), Bun.file(join(import.meta.dir, "review-prompt.txt")).text(),
        Bun.file(join(project, "contracts/components/registry.json")).json() as Promise<{ components: Record<string, unknown> }>,
        Promise.all(css.map(path => Bun.file(join(project, path)).text())).then(entries => entries.join("\n")),
    ]);
    const renderer_revision = createHash("sha256").update(script).update(styles).digest("hex");
    const bundle_directory = dirname(bundle);
    let directory: string | undefined;
    const server = Bun.serve({
        hostname: "127.0.0.1", port: 0,
        async fetch(request) {
            const url = new URL(request.url);
            if (url.pathname === "/") return new Response(document_html, { headers: { "Content-Type": "text/html" } });
            if (url.pathname === "/capture.js") return new Response(script, { headers: { "Content-Type": "text/javascript" } });
            if (url.pathname === "/scene.css") return new Response(styles, { headers: { "Content-Type": "text/css" } });
            if (/^\/[a-zA-Z0-9_.-]+\.js$/.test(url.pathname)) {
                const chunk = Bun.file(join(bundle_directory, url.pathname.slice(1)));
                if (await chunk.exists()) return new Response(chunk, { headers: { "Content-Type": "text/javascript" } });
            }
            const path = url.searchParams.get("path");
            if (url.pathname !== "/content" || !directory || !path) return new Response(null, { status: 404 });
            const shared = path.startsWith("shared/");
            const root = shared ? join(project, "examples/shared-screens") : directory;
            const target = resolve(root, shared ? path.slice("shared/".length) : path);
            if (!target.startsWith(root + sep)) return new Response(null, { status: 400 });
            const file = Bun.file(target);
            return await file.exists() ? new Response(file, { headers: { "Cache-Control": "no-store" } }) :
                new Response(null, { status: 404 });
        },
    });
    try {
        const browser = await chromium.launch({ executablePath: executable_path, headless: true, args: ["--disable-dev-shm-usage"] });
        try {
            const page = await browser.newPage({ deviceScaleFactor: 1 });
            await page.goto(`http://127.0.0.1:${server.port}/`);
            await page.waitForFunction(() => typeof Reflect.get(window, "captureSmoothieControlReviewFrame") === "function", undefined, { timeout: 15000 });
            let crashed = false;
            page.once("crash", () => { crashed = true; });
            return {
                available: () => !crashed && browser.isConnected() && !page.isClosed(),
                async capture(item: MatrixCase, draft?: { source: string; machine: MachineSnapshot; fixture: string }) {
                    const source = await read_case_source(project, item);
                    if (draft) source.source = draft.source;
                    directory = source.package_directory;
                    const metadata_path = join(directory, "package.yaml");
                    const metadata_file = Bun.file(metadata_path);
                    const metadata = await metadata_file.exists() ? Bun.YAML.parse(await metadata_file.text()) as { theme?: string } : {};
                    const theme_path = metadata.theme ? resolve(directory, metadata.theme) : join(project, "themes/material-dark.yaml");
                    if (metadata.theme && !theme_path.startsWith(directory + sep)) throw Error("Invalid package theme path");
                    const { width, height, shape } = item.viewport;
                    const orientation = width >= height ? "landscape" : "portrait";
                    const shared = item.interface === "shared";
                    const request: CaptureRequest = {
                        path: shared ? "shared/" + source.resolved_route : source.resolved_route,
                        source: source.source, parameters: source.parameters,
                        theme: await Bun.file(theme_path).text(), controls, machine: draft?.machine ?? machine,
                        viewport: { width, height, shape, orientation, density: 1, scale: 1,
                            safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } },
                    };
                    await page.setViewportSize({ width, height });
                    const frame = await page.evaluate(async request => {
                        const capture = Reflect.get(window, "captureSmoothieControlReviewFrame") as
                            (value: CaptureRequest) => Promise<RenderFrame>;
                        return await capture(request);
                    }, request);
                    if (frame.viewport.width !== width || frame.viewport.height !== height || frame.viewport.shape !== shape || !frame.nodes.length) {
                        throw Error("Rendered frame does not match the review case viewport");
                    }
                    const png = await page.locator("#review-scene").screenshot({ type: "png", animations: "disabled", scale: "css" });
                    if (png.readUInt32BE(16) !== width || png.readUInt32BE(20) !== height) throw Error("Incorrect screenshot dimensions");
                    const arguments_ = Object.entries(source.parameters).sort(([a], [b]) => a.localeCompare(b));
                    const identity = JSON.stringify([item.interface, item.route, item.viewport.preset, arguments_]);
                    const case_id = "screen-" + createHash("sha256").update(identity).digest("hex").slice(0, 24);
                    const context: ScreenReviewContext = {
                        case_id, interface: item.interface, requested_route: item.route, resolved_route: source.resolved_route,
                        title: item.title, viewport: { width, height, shape, density: 1, orientation },
                        fixture: draft?.fixture ?? fixture, theme: frame.theme_tokens?.id ?? "material-dark", parameters: source.parameters,
                        control_scheme: controls, focused_node: frame.focus_id ?? null, hints: frame_hints(frame, controls),
                    };
                    const component_docs = source.component_kinds.flatMap(name => {
                        const component = registry.components[name];
                        return component ? [{ name, text: JSON.stringify(component) }] : [];
                    });
                    const request_context = build_review_request({
                        context, source: source.source, alias_source: source.alias_source,
                        component_docs, available_doc_bytes: 12000,
                    });
                    return { ...(draft ? { frame } : {}), context, png, prompt, source: source.source, request_context, renderer_revision };
                },
                async close() {
                    try { await browser.close(); } finally { server.stop(true); }
                },
            };
        } catch (error) {
            await browser.close();
            throw error;
        }
    } catch (error) {
        server.stop(true);
        throw error;
    }
}
