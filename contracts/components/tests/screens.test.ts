import {describe, expect, test} from "bun:test";
import {Glob} from "bun";
import {COMPONENT_REGISTRY, DEFAULT_LIMITS} from "../../../packages/contracts/src/index.ts";
import {decode_screen} from "../../../packages/core/src/index.ts";
import {validate_schema} from "../lib/json_schema.ts";

const root = new URL("../../../", import.meta.url).pathname;
const schema = JSON.parse(await Bun.file(`${root}contracts/schema/screen.schema.json`).text());
const globs = ["demos/3d-printer/**/*.yaml", "docs/ui-manual/examples/**/*.yaml", "contracts/fixtures/canvas-lab/*.yaml"];
const screens = globs.flatMap(pattern => [...new Glob(pattern).scanSync({cwd: root})]).filter(path => !path.endsWith("package.yaml") && path !== "demos/3d-printer/interface.yaml").sort();

/** The hand-maintained schema and the TypeScript decoder must agree on every authored screen in the repository. */
describe("authored screens", () => {
 test("the inventory covers the 34 printer demo screens and the canvas lab", () => {
  expect(screens.filter(path => path.startsWith("demos/3d-printer/")).length).toBeGreaterThanOrEqual(34);
  expect(screens).not.toContain("demos/3d-printer/interface.yaml");
  expect(screens).toContain("contracts/fixtures/canvas-lab/canvas-lab.yaml");
 });
 for (const path of screens) test(`${path} decodes with the component registry and satisfies the screen schema`, async () => {
  const bytes = new Uint8Array(await Bun.file(`${root}${path}`).arrayBuffer());
  const decoded = decode_screen(bytes, DEFAULT_LIMITS, path, {registry: COMPONENT_REGISTRY});
  expect(decoded.ok ? "ok" : JSON.stringify(decoded.error)).toBe("ok");
  expect(validate_schema(schema, Bun.YAML.parse(new TextDecoder().decode(bytes)))).toEqual([]);
 });
 test("the schema rejects unknown draw kinds, mixed svg sources and events the node cannot take", () => {
  const wrap = (node: object) => ({schema_version: "0.1", id: "x", root: {id: "r", kind: "container", children: [node]}});
  const rejected = [
   {id: "c", kind: "canvas", draw: [{kind: "blob"}]},
   {id: "c", kind: "canvas", draw: [{kind: "rect", x: 0, y: 0, height: 3}]},
   {id: "c", kind: "svg", markup: "<svg/>", draw: []},
   {id: "c", kind: "text", text: "a", events: {press: []}},
   {id: "c", kind: "text", text: "a", layout: {position: "fixed"}},
  ];
  for (const node of rejected) expect(validate_schema(schema, wrap(node)).length).toBeGreaterThan(0);
  expect(validate_schema(schema, wrap({id: "c", kind: "canvas", a11y: {label: "a", role: "slider"}, events: {press: [{kind: "set_state", scope: "screen", key: "a", value: {expr: "pointer.x"}}]}}))).toEqual([]);
 });
});
