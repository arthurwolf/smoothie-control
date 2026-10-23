// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type JsonValue, type PackageEffect, type PackageEvent, type ScreenFileEntry, type Viewport } from "@smoothie-control/contracts";
import { create_package_coordinator, decode_manifest, decode_screen_value, select_screen_file } from "../index.ts";
import { sha256 } from "../content/sha256.ts";
import { parse_binding } from "../state/binding_parser.ts";
import { evaluate_binding } from "../state/binding_evaluator.ts";
import { Driver, config, encode, required } from "./runtime_helpers.ts";

interface SelectionCase { readonly name: string; readonly set: string | null; readonly candidates?: readonly ScreenFileEntry[]; readonly viewport: Pick<Viewport, "shape" | "width" | "height">; readonly expect: string | { readonly error: string } }
const fixture = await Bun.file(new URL("../../../../contracts/fixtures/screen-selection-v0.1.json", import.meta.url)).json() as { candidate_sets: Record<string, readonly ScreenFileEntry[]>; cases: readonly SelectionCase[] };
const rect = (width: number, height: number): Pick<Viewport, "shape" | "width" | "height"> => ({ shape: "rect", width, height });
const sized = (path: string, w: number, h: number): ScreenFileEntry => ({ path, shape: "rect", size: [w, h] });

describe("screen file selection (per-size-screens-v0.1 section 3)", () => {
 it("should have the conformance fixture cover every named case", () => { expect(fixture.cases.length).toBeGreaterThanOrEqual(20); });
 for (const c of fixture.cases) it(`should satisfy shared case ${c.name}`, () => {
  const candidates = c.set === null ? (c.candidates ?? []) : (fixture.candidate_sets[c.set] ?? []);
  expect(c.set === null || fixture.candidate_sets[c.set] !== undefined).toBe(true);
  const result = select_screen_file(candidates, c.viewport);
  if (typeof c.expect === "string") expect(result.ok && result.value).toBe(c.expect);
  else expect(!result.ok && result.error.code).toBe(c.expect.error);
 });
 it("should break equal-area equal-aspect ties by manifest order, in both orders", () => {
  const a = sized("t.rect-8x2.yaml", 8, 2), b = sized("t.rect-2x8.yaml", 2, 8);
  expect(select_screen_file([a, b], rect(17, 8))).toEqual({ ok: true, value: a.path });
  expect(select_screen_file([b, a], rect(17, 8))).toEqual({ ok: true, value: b.path });
 });
 it("should treat equal sizes of different shapes as separate candidates", () => {
  const set: ScreenFileEntry[] = [sized("m.rect-240x240.yaml", 240, 240), { path: "m.round-240.yaml", shape: "round", size: [240] }];
  expect(select_screen_file(set, { shape: "round", width: 300, height: 300 })).toEqual({ ok: true, value: "m.round-240.yaml" });
  expect(select_screen_file(set, rect(300, 300))).toEqual({ ok: true, value: "m.rect-240x240.yaml" });
 });
 it("should use the smaller axis as a round diameter and never fit a larger candidate", () => {
  const set = fixture.candidate_sets.full ?? [];
  expect(select_screen_file(set, { shape: "round", width: 330, height: 300 })).toEqual({ ok: true, value: "wifi.round-240.yaml" });
  expect(select_screen_file(set, { shape: "round", width: 320, height: 466 })).toEqual({ ok: true, value: "wifi.round-320.yaml" });
 });
 it("should keep area exact beyond 2^26 per side", () => {
  const big = 65535, set = [sized("e.rect-65535x65534.yaml", big, big - 1), sized("e.rect-65534x65535.yaml", big - 1, big)];
  expect(select_screen_file(set, rect(big, big))).toEqual({ ok: true, value: "e.rect-65534x65535.yaml" });
 });
});

describe("manifest screens (per-size-screens-v0.1 section 2)", () => {
 const record = (path: string) => `  - {path: "${path}", byte_length: 1, sha256: "${"0".repeat(64)}", media_type: "application/vnd.smoothie-control.screen+yaml"}\n`;
 const manifest = (screens: string, paths: readonly string[], entry = "wifi.yaml") => encode(`schema_version: "0.1"\npackage_id: p\npackage_version: "1"\nentry_screen: "${entry}"\nfiles:\n${paths.map(record).join("")}${screens}`);
 const valid_paths = ["wifi.yaml", "wifi.rect-480x320.yaml", "wifi.round-320.yaml"];
 const valid_screens = 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.round-320.yaml", shape: "round", size: [320]}\n      - {path: "wifi.rect-480x320.yaml", shape: "rect", size: [480, 320]}\n      - {path: "wifi.yaml", fallback: true}\n';
 const code = (bytes: Uint8Array) => { const r = decode_manifest(bytes, DEFAULT_LIMITS); return r.ok ? "ok" : r.error.code; };
 it("should decode the specification example in manifest order", () => {
  const m = required(decode_manifest(manifest(valid_screens, valid_paths), DEFAULT_LIMITS));
  expect(m.screens).toEqual([{ logical: "wifi.yaml", files: [{ path: "wifi.round-320.yaml", shape: "round", size: [320] }, { path: "wifi.rect-480x320.yaml", shape: "rect", size: [480, 320] }, { path: "wifi.yaml", fallback: true }] }]);
 });
 it("should accept a manifest without screens and a sized-only logical screen as entry", () => {
  expect(required(decode_manifest(manifest("", ["wifi.yaml"]), DEFAULT_LIMITS)).screens).toBeUndefined();
  const only = 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.rect-480x320.yaml", shape: "rect", size: [480, 320]}\n';
  expect(code(manifest(only, ["wifi.rect-480x320.yaml"], "wifi.yaml"))).toBe("ok");
 });
 const bad: readonly [string, string, readonly string[], string][] = [
  ["a sized path that does not match its size", 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.rect-480x321.yaml", shape: "rect", size: [480, 320]}\n', ["wifi.rect-480x321.yaml", "wifi.yaml"], "invalid_content"],
  ["a fallback whose path differs from logical", 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "other.yaml", fallback: true}\n', ["other.yaml", "wifi.yaml"], "invalid_content"],
  ["two fallbacks", 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.yaml", fallback: true}\n      - {path: "wifi.yaml", fallback: true}\n', ["wifi.yaml"], "invalid_content"],
  ["a duplicate shape and size", 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.round-320.yaml", shape: "round", size: [320]}\n      - {path: "wifi.round-320.yaml", shape: "round", size: [320]}\n', ["wifi.round-320.yaml", "wifi.yaml"], "invalid_content"],
  ["an unlisted candidate", valid_screens, ["wifi.yaml", "wifi.round-320.yaml"], "missing_file"],
  ["a size with leading zeros in the path", 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.round-0320.yaml", shape: "round", size: [320]}\n', ["wifi.round-0320.yaml", "wifi.yaml"], "invalid_content"],
  ["a zero size", 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.round-0.yaml", shape: "round", size: [0]}\n', ["wifi.round-0.yaml", "wifi.yaml"], "invalid_content"],
  ["a fractional size", 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.round-3.5.yaml", shape: "round", size: [3.5]}\n', ["wifi.round-3.5.yaml", "wifi.yaml"], "invalid_content"],
  ["a rect with one dimension", 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.rect-480.yaml", shape: "rect", size: [480]}\n', ["wifi.rect-480.yaml", "wifi.yaml"], "invalid_content"],
  ["an unknown shape", 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.oval-3.yaml", shape: "oval", size: [3]}\n', ["wifi.oval-3.yaml", "wifi.yaml"], "invalid_content"],
  ["an unknown entry field", 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.yaml", fallback: true, density: 2}\n', ["wifi.yaml"], "unknown_field"],
  ["a fallback carrying a size", 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.yaml", fallback: true, size: [1]}\n', ["wifi.yaml"], "invalid_content"],
  ["a duplicate logical screen", 'screens:\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.yaml", fallback: true}\n  - logical: "wifi.yaml"\n    files:\n      - {path: "wifi.yaml", fallback: true}\n', ["wifi.yaml"], "invalid_content"],
  ["a logical path without the yaml extension", 'screens:\n  - logical: "wifi"\n    files:\n      - {path: "wifi", fallback: true}\n', ["wifi", "wifi.yaml"], "invalid_content"],
  ["an empty files list", 'screens:\n  - logical: "wifi.yaml"\n    files: []\n', ["wifi.yaml"], "invalid_content"],
 ];
 for (const [name, screens, paths, expected] of bad) it(`should reject ${name}`, () => { expect(code(manifest(screens, paths))).toBe(expected); });
 it("should reject an entry_screen that is a sized candidate of a logical screen", () => {
  expect(code(manifest(valid_screens, valid_paths, "wifi.round-320.yaml"))).toBe("invalid_content");
 });
 it("should reject a sized file claimed by two logical screens", () => {
  const twice = 'screens:\n  - logical: "a.yaml"\n    files:\n      - {path: "a.rect-1x1.yaml", shape: "rect", size: [1, 1]}\n  - logical: "a.rect-1x1.yaml"\n    files:\n      - {path: "a.rect-1x1.yaml", fallback: true}\n';
  expect(code(manifest(twice, ["a.rect-1x1.yaml"], "a.yaml"))).toBe("invalid_content");
 });
});

describe("screen documents no longer carry variants", () => {
 const root = { id: "root", kind: "container", children: [{ id: "value", kind: "value", bindings: { value: "0" } }] };
 it("should reject a screen that contains variants as an unknown field", () => {
  const result = decode_screen_value({ schema_version: "0.1", id: "retired", root, variants: [{ min_width: 400, root }] } as unknown as JsonValue, DEFAULT_LIMITS);
  expect(!result.ok && result.error.code).toBe("unknown_field");
 });
 it("should accept the same screen without variants", () => { expect(decode_screen_value({ schema_version: "0.1", id: "plain", root } as unknown as JsonValue, DEFAULT_LIMITS).ok).toBe(true); });
 it("should bound the change-trigger total of the single root at 32", () => {
  const trigger = (id: string) => ({ id, watch: "screen.v", then: [] });
  const many = { ...root, children: [{ id: "owner", kind: "text", on_change: Array.from({ length: 33 }, (_, i) => trigger(`t${i}`)) }] };
  const result = decode_screen_value({ schema_version: "0.1", id: "triggers", root: many } as unknown as JsonValue, DEFAULT_LIMITS);
  expect(!result.ok && result.error.code).toBe("limit_exceeded");
 });
});

describe("binding mapping lookup", () => {
 it("mapping lookup preserves dotted keys and missing values remain unknown", () => {
  const snapshot = { screen: { key: "job.pause", map: { "job.pause": true, "job.resume": false } }, session: {}, machine: null, capabilities: {} };
  for (const [text, known, value] of [["at(screen.map, screen.key)", true, true], ["at(screen.map, 'job.resume')", true, false], ["at(screen.map, 'missing')", false, undefined]] as const) { const result = evaluate_binding(required(parse_binding(text, DEFAULT_LIMITS)), snapshot, DEFAULT_LIMITS); expect(result.known).toBe(known); if (result.known && value !== undefined) expect(result.value).toBe(value); }
 });
});

describe("runtime resolves logical navigation targets with the viewport", () => {
 const screens = [{ logical: "wifi.yaml", files: [sized("wifi.rect-480x320.yaml", 480, 320), sized("wifi.rect-320x200.yaml", 320, 200), { path: "wifi.yaml", fallback: true } as ScreenFileEntry] }, { logical: "only-round.yaml", files: [{ path: "only-round.round-240.yaml", shape: "round", size: [240] } as ScreenFileEntry] }];
 const document = (id: string): JsonValue => ({ schema_version: "0.1", id, root: { id: "root", kind: "container", children: [] } });
 const reads = (effects: readonly { kind: string }[]) => effects.filter(e => e.kind === "read_content") as unknown as readonly { kind: "read_content"; key: { session_id: number; request_id: number }; path: string }[];
 function started(viewport: Partial<Viewport> = {}) {
  const driver = new Driver(config({ viewport: { ...config().viewport, ...viewport } }));
  const read = reads(driver.send({ kind: "start", package_revision: "r", entry_screen: "wifi.yaml", screens }))[0]!;
  return { driver, read };
 }
 it("should read the concrete file chosen for the start viewport and keep the logical path", () => {
  const { driver, read } = started();
  expect(read.path).toBe("wifi.rect-320x200.yaml");
  driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes: encode(JSON.stringify(document("wifi"))) });
  const snap = driver.runtime.get_snapshot();
  expect(snap.screen_path).toBe("wifi.yaml");
  expect(snap.screen_file).toBe("wifi.rect-320x200.yaml");
 });
 it("should select the larger file on a larger viewport and reject a reply naming another file", () => {
  const { driver, read } = started({ width: 800, height: 480 });
  expect(read.path).toBe("wifi.rect-480x320.yaml");
  const wrong = required(driver.runtime.dispatch({ kind: "content_loaded", key: read.key, path: "wifi.yaml", bytes: encode("{}"), now_ms: driver.now + 1 }));
  const diagnostic = wrong.find(e => e.kind === "diagnostic");
  expect(diagnostic?.kind === "diagnostic" && diagnostic.error.code).toBe("invalid_content");
  expect(driver.runtime.get_snapshot().stack_depth).toBe(0);
 });
 it("should resolve navigate targets the same way and fail with missing_file when no file qualifies", () => {
  const { driver, read } = started();
  driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes: encode(JSON.stringify(document("wifi"))) });
  const missing = driver.send({ kind: "navigate", target: "only-round.yaml", mode: "push", key: { session_id: 1, request_id: 99 } });
  const completed = missing.find(e => e.kind === "request_completed");
  expect(completed?.kind === "request_completed" && !completed.result.ok && completed.result.error.code).toBe("missing_file");
  expect(reads(missing)).toHaveLength(0);
  const plain = reads(driver.send({ kind: "navigate", target: "other.yaml", mode: "push" }));
  expect(plain[0]?.path).toBe("other.yaml");
 });
 it("should refuse sized candidate files as navigation targets", () => {
  const { driver, read } = started();
  driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes: encode(JSON.stringify(document("wifi"))) });
  const refused = driver.send({ kind: "navigate", target: "wifi.rect-480x320.yaml", mode: "push", key: { session_id: 1, request_id: 98 } });
  const completed = refused.find(e => e.kind === "request_completed");
  expect(completed?.kind === "request_completed" && !completed.result.ok && completed.result.error.code).toBe("invalid_content");
 });
 it("should not swap files on a viewport change but lay the loaded document out at the new viewport", () => {
  const { driver, read } = started();
  driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes: encode(JSON.stringify(document("wifi"))) });
  const effects = driver.send({ kind: "viewport_changed", viewport: { ...config().viewport, width: 800, height: 480 } });
  expect(reads(effects)).toHaveLength(0);
  expect(driver.runtime.get_snapshot().screen_file).toBe("wifi.rect-320x200.yaml");
  const render = effects.find(e => e.kind === "render");
  expect(render?.kind === "render" && render.frame.viewport.width).toBe(800);
 });
 it("should select with the viewport of the next load after a viewport change", () => {
  const { driver, read } = started();
  driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes: encode(JSON.stringify(document("wifi"))) });
  driver.send({ kind: "viewport_changed", viewport: { ...config().viewport, width: 800, height: 480 } });
  expect(reads(driver.send({ kind: "navigate", target: "wifi.yaml", mode: "replace" }))[0]?.path).toBe("wifi.rect-480x320.yaml");
 });
 it("should discard the screens list when a failed start leaves the previous package active", () => {
  const { driver, read } = started();
  driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes: encode(JSON.stringify(document("wifi"))) });
  const failed = driver.runtime.dispatch({ kind: "start", package_revision: "", entry_screen: "other.yaml", screens: [], now_ms: driver.now + 1 });
  expect(failed.ok).toBe(false);
  expect(reads(driver.send({ kind: "navigate", target: "wifi.yaml", mode: "replace" }))[0]?.path).toBe("wifi.rect-320x200.yaml");
 });
});

describe("package activation validates every per-size candidate", () => {
 const key = { session_id: 1, request_id: 1 };
 const screen = (id: string, target?: string) => JSON.stringify({ schema_version: "0.1", id, root: { id: "root", kind: "container", children: target ? [{ id: "go", kind: "button", text: "Go", events: { activate: [{ kind: "navigate", target, mode: "push" }] } }] : [] } });
 function activate(entry_documents: Record<string, string>, screens: string, entry = "home.yaml") {
  const files = Object.entries(entry_documents).map(([path, text]) => ({ path, text, bytes: encode(text) }));
  const manifest = encode(`schema_version: "0.1"\npackage_id: p\npackage_version: "1"\nentry_screen: "${entry}"\nfiles:\n${files.map(f => `  - {path: "${f.path}", byte_length: ${f.bytes.length}, sha256: "${sha256(f.bytes)}", media_type: "application/vnd.smoothie-control.screen+yaml"}\n`).join("")}${screens}`);
  const service = required(create_package_coordinator({ limits: DEFAULT_LIMITS, available_capabilities: [] }));
  let now = 0; const send = (event: Omit<PackageEvent, "now_ms">) => required(service.dispatch({ ...event, now_ms: ++now } as PackageEvent));
  let effects: readonly PackageEffect[] = send({ kind: "begin", key, revision: "r1", manifest_bytes: manifest });
  const all: PackageEffect[] = [];
  for (let guard = 0; guard < 40; guard++) {
   const inspect = effects.filter(e => e.kind === "inspect_file");
   all.push(...effects);
   if (!inspect.length) break;
   effects = inspect.flatMap(e => e.kind === "inspect_file" ? send({ kind: "file_inspected", key, path: e.path, byte_length: files.find(f => f.path === e.path)!.bytes.length, sha256: sha256(files.find(f => f.path === e.path)!.bytes), document_bytes: files.find(f => f.path === e.path)!.bytes }) : []);
  }
  return all;
 }
 const set = (logical: string, ...entries: string[]) => `  - logical: "${logical}"\n    files:\n${entries.map(e => `      - ${e}\n`).join("")}`;
 const screens = "screens:\n" + set("home.yaml", '{path: "home.rect-480x320.yaml", shape: "rect", size: [480, 320]}', '{path: "home.yaml", fallback: true}') + set("next.yaml", '{path: "next.rect-200x100.yaml", shape: "rect", size: [200, 100]}');
 it("should publish when every candidate decodes and navigation names a logical sized-only screen", () => {
  const effects = activate({ "home.yaml": screen("home", "next.yaml"), "home.rect-480x320.yaml": screen("home-wide", "next.yaml"), "next.rect-200x100.yaml": screen("next") }, screens);
  expect(effects.some(e => e.kind === "publish")).toBe(true);
 });
 it("should fail when a non-selected candidate navigates to an unknown target", () => {
  const effects = activate({ "home.yaml": screen("home", "next.yaml"), "home.rect-480x320.yaml": screen("home-wide", "ghost.yaml"), "next.rect-200x100.yaml": screen("next") }, screens);
  const done = effects.find(e => e.kind === "activation_completed");
  expect(done?.kind === "activation_completed" && !done.result.ok && done.result.error.code).toBe("missing_file");
 });
 it("should fail when navigation targets a sized candidate file", () => {
  const effects = activate({ "home.yaml": screen("home", "home.rect-480x320.yaml"), "home.rect-480x320.yaml": screen("home-wide"), "next.rect-200x100.yaml": screen("next") }, screens);
  const done = effects.find(e => e.kind === "activation_completed");
  expect(done?.kind === "activation_completed" && !done.result.ok && done.result.error.code).toBe("missing_file");
 });
 it("should fail when a candidate file is not a valid screen", () => {
  const effects = activate({ "home.yaml": screen("home"), "home.rect-480x320.yaml": JSON.stringify({ schema_version: "0.1", id: "bad", root: { id: "root", kind: "container" }, variants: [] }), "next.rect-200x100.yaml": screen("next") }, screens);
  const done = effects.find(e => e.kind === "activation_completed");
  expect(done?.kind === "activation_completed" && !done.result.ok && done.result.error.code).toBe("unknown_field");
 });
 describe("installed interfaces keep the selector button in every geometry", () => {
  const selector = "shared/device-v1/responsive/interfaces.yaml";
  const with_button = (id: string, target: string) => screen(id, target);
  const installed = (settings_wide: string) => ({
   "interface.yaml": 'schema_version: "0.1"\nid: demo\ntitle: Demo\ndescription: Demo interface\n',
   "home.yaml": with_button("home", "settings.yaml"),
   "settings.yaml": with_button("settings", selector),
   "settings.rect-480x320.yaml": settings_wide,
   [selector]: screen("interfaces"),
  });
  const sets = "screens:\n" + set("settings.yaml", '{path: "settings.rect-480x320.yaml", shape: "rect", size: [480, 320]}', '{path: "settings.yaml", fallback: true}');
  it("should publish when the fallback and every sized Settings candidate reach the selector", () => {
   expect(activate(installed(with_button("settings-wide", selector)), sets).some(e => e.kind === "publish")).toBe(true);
  });
  it("should fail when only a sized Settings candidate lacks the selector button although the fallback has it", () => {
   const effects = activate(installed(screen("settings-wide")), sets);
   const done = effects.find(e => e.kind === "activation_completed");
   expect(effects.some(e => e.kind === "publish")).toBe(false);
   expect(done?.kind === "activation_completed" && !done.result.ok && done.result.error.code).toBe("interface_settings_invalid");
  });
 });
 it("should keep a package without screens working", () => {
  const effects = activate({ "home.yaml": screen("home", "next.yaml"), "next.yaml": screen("next") }, "");
  expect(effects.some(e => e.kind === "publish")).toBe(true);
 });
});
