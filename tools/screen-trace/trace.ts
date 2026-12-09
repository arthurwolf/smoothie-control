// Scene-trace equivalence harness: renders every screen of the given interface sets at review display sizes and machine
// states through the real engine and writes one hash per case, so a refactor can be compared before and after.
// Usage: bun --preload ./tools/screen-trace/preload.ts tools/screen-trace/trace.ts OUT.json [--sets a,b] [--dump set/path.yaml@preset@state]
import { createHash } from "node:crypto";
import { readdirSync, readFileSync, writeFileSync, existsSync } from "node:fs";
import type { CoreEffect, MachineSnapshot, RenderFrame, RenderNode } from "@smoothie-control/contracts";
import { COMPONENT_REGISTRY } from "../../packages/contracts/src/index.ts";
import { Driver } from "../../packages/core/src/test/runtime_helpers.ts";
import { createReviewSample } from "../../ui/src/review_samples.ts";
import { reviewConfigs } from "../../ui/src/review_configs.ts";

const root = process.env.TRACE_EXAMPLES ?? new URL("../../examples/", import.meta.url).pathname;
const args = process.argv.slice(2);
const out = args[0]!;
const option = (name: string): string | undefined => { const i = args.indexOf(name); return i < 0 ? undefined : args[i + 1]; };
const only = option("--sets")?.split(",");
const dump = option("--dump");
/** `--aliases FILE`: JSON map `set/old.yaml` -> shared path; each old screen that no longer exists as a file is rendered through its shared route, under its old key. */
const aliases: Record<string, string> = option("--aliases") ? JSON.parse(readFileSync(option("--aliases")!, "utf8")) : {};
const keyOf = (k: string) => k;
/** `--ignore-ids`: compare what is drawn and where, not node ids (a frame renames header and footer nodes) or an icon's label text. */
const ignoreIds = args.includes("--ignore-ids");

const PRESETS = [
    { id: "round-360", width: 360, height: 360, shape: "round" }, { id: "round-240", width: 240, height: 240, shape: "round" },
    { id: "micro-256x144", width: 256, height: 144, shape: "rect" }, { id: "narrow-319x320", width: 319, height: 320, shape: "rect" },
    { id: "short-480x220", width: 480, height: 220, shape: "rect" }, { id: "bar-640x172", width: 640, height: 172, shape: "rect" },
    { id: "panel-480", width: 480, height: 480, shape: "rect" }, { id: "workspace-1024x600", width: 1024, height: 600, shape: "rect" },
    { id: "wide-800x480", width: 800, height: 480, shape: "rect" }, { id: "mid-600x450", width: 600, height: 450, shape: "rect" }, { id: "tall-172x640", width: 172, height: 640, shape: "rect" },
] as const;
/** Machine configuration used per interface set; the universal sets are rendered with several machines so every `when:` branch is exercised. */
const SET_PROFILES: Record<string, readonly string[]> = {
    cnc: ["cnc-mill"], laser: ["co2-laser"], lathe: ["cnc-lathe"], plotter: ["pen-plotter"], printer: ["cartesian-printer"], prusa: ["cartesian-printer"],
    marlin: ["cartesian-printer"], "smoothie-glcd": ["cnc-mill"],
    universal: ["cnc-mill", "cartesian-printer", "co2-laser", "cnc-lathe", "pen-plotter"], "universal-large": ["cnc-mill", "cartesian-printer", "co2-laser", "cnc-lathe", "pen-plotter"],
    "universal-small": ["cnc-mill", "cartesian-printer", "co2-laser", "cnc-lathe", "pen-plotter"],
};
const STATES = ["connected", "disconnected", "profile-error"] as const;

const sets = readdirSync(`${root}interface-sets`, { withFileTypes: true }).filter(entry => entry.isDirectory() && existsSync(`${root}interface-sets/${entry.name}/package.yaml`))
    .map(entry => entry.name).filter(name => !only || only.includes(name)).sort();

function screens(set: string): string[] {
    const found: string[] = [];
    const walk = (dir: string): void => {
        for (const entry of readdirSync(`${root}interface-sets/${set}/${dir}`, { withFileTypes: true })) {
            const relative = dir ? `${dir}/${entry.name}` : entry.name;
            if (entry.isDirectory()) { if (!["icons", "node_modules"].includes(entry.name)) walk(relative); }
            else if (/\.yaml$/.test(entry.name) && !/^(package|theme.*|frame)\.yaml$/.test(entry.name)) found.push(relative);
        }
    };
    walk("");
    return found.sort();
}

function bytes(interface_id: string, path: string): Uint8Array | undefined {
    const file = path.startsWith("shared/") ? `${root}shared-screens/${path.slice(7)}` : `${root}interface-sets/${interface_id}/${path}`;
    return existsSync(file) ? new Uint8Array(readFileSync(file)) : undefined;
}

/** Keep only what the user can see or act on; ids and geometry included, theme tokens and revisions excluded. */
function reduce(node: RenderNode): unknown {
    return [ignoreIds ? null : node.id, node.kind, node.bounds, ignoreIds && node.kind === "icon" ? null : node.text ?? null, node.asset ?? null, node.interaction.enabled, node.interaction.disabled_reason ?? null,
        ignoreIds && node.a11y.label === node.id ? null : node.a11y.label, node.a11y.role ?? null, node.style, node.list_items ?? null, node.value ?? null];
}

function run(set: string, path: string, entry: string, preset: typeof PRESETS[number], state: typeof STATES[number], profile: string): { hash: string; hash_nr: string; nodes: number; trace?: unknown } {
    const viewport = { width: preset.width, height: preset.height, scale: 1, shape: preset.shape, density: 1, orientation: preset.width >= preset.height ? "landscape" : "portrait", safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } } as const;
    const driver = new Driver({ viewport, registry: COMPONENT_REGISTRY } as never);
    const config = reviewConfigs.find(candidate => candidate.id === profile) ?? (() => { throw new Error(`no review config ${profile}`); })();
    const sample = createReviewSample({ id: "trace", label: "trace", width: preset.width, height: preset.height, shape: preset.shape, group: "trace" } as never, state === "disconnected" ? "disconnected" : "connected", 1000, config);
    const snapshot: MachineSnapshot = state === "profile-error" ? { ...sample.snapshot, interface_profile: { ...sample.snapshot.interface_profile, status: "error" } as never } : sample.snapshot;
    let frame: RenderFrame | undefined;
    const take = (effects: readonly CoreEffect[], depth = 0): void => {
        for (const effect of effects) {
            if (effect.kind === "render") frame = effect.frame;
            else if (effect.kind === "read_content" && depth < 8) {
                const data = bytes(effect.interface_id, effect.path);
                if (data) take(driver.send({ kind: "content_loaded", key: effect.key, path: effect.path, bytes: data }), depth + 1);
            }
        }
    };
    for (const [root_name, value] of Object.entries(sample.roots)) driver.send({ kind: "host_root_changed", root: root_name as never, value: value as never });
    const packageText = readFileSync(`${root}interface-sets/${set}/package.yaml`, "utf8");
    const packageFrame = /^frame:\s*"?([^"\n]+)"?\s*$/m.exec(packageText)?.[1];
    take(driver.send({ kind: "start", interface_id: set, entry_screen: entry, ...(packageFrame ? { frame: packageFrame } : {}) } as never));
    take(driver.send({ kind: "machine_snapshot", snapshot }));
    driver.runtime.dispose();
    const reduced = (frame?.nodes ?? []).map(reduce);
    const hash_of = (rows: unknown[]): string => createHash("sha256").update(JSON.stringify(rows).replaceAll("shared/icons/", "icons/")).digest("hex").slice(0, 16);
    // hash_nr ignores the disabled-reason text (index 6), which the engine fills in with a default when a screen omits it.
    const no_reason = (reduced as unknown[][]).map(row => row.map((value, index) => (index === 6 ? null : value)));
    return { hash: hash_of(reduced), hash_nr: hash_of(no_reason), nodes: reduced.length, trace: dump ? reduced : undefined };
}

const result: Record<string, { hash: string; hash_nr: string; nodes: number }> = {};
const failures: Record<string, string> = {};
for (const set of sets) for (const path of [...new Set([...screens(set), ...Object.keys(aliases).filter(k => k.startsWith(`${set}/`)).map(k => k.slice(set.length + 1))])].sort()) for (const preset of PRESETS) for (const state of STATES) for (const profile of SET_PROFILES[set] ?? ["cnc-mill"]) {
    // Extra machines are rendered only while connected; the first machine covers the other states.
    if (state !== "connected" && profile !== (SET_PROFILES[set] ?? ["cnc-mill"])[0]) continue;
    const multi = (SET_PROFILES[set] ?? [""]).length > 1;
    const key = `${set}/${path}@${preset.id}@${state}${multi ? `@${profile}` : ""}`;
    if (dump && key !== dump) continue;
    try {
        const one = run(set, path, aliases[`${set}/${path}`] ?? path, preset, state, profile);
        if (dump) console.log(JSON.stringify(one.trace, null, 1));
        result[key] = { hash: one.hash, hash_nr: one.hash_nr, nodes: one.nodes };
    } catch (error) { failures[key] = String(error).slice(0, 160); }
}
if (!dump) writeFileSync(out, JSON.stringify({ cases: result, failures }, null, 0));
console.log(JSON.stringify({ type: "summary", cases: Object.keys(result).length, empty: Object.values(result).filter(r => r.nodes === 0).length, failures: Object.keys(failures).length, out }));
