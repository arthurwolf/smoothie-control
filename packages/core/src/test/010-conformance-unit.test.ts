// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, success, type JsonValue, type Result } from "@smoothie-control/contracts";
import { decode_screen, decode_theme, normalize_content_path, read_restricted_yaml } from "../index.ts";
import { decode_package_metadata } from "../engine/content_operations.ts";
import { render_nodes } from "./components_helpers.ts";
import { run_settings_flow } from "./settings_flow.ts";

interface Fixture {id:string;op:string;input:string;want?:JsonValue;error?:string}
const root = new URL("../../../../", import.meta.url);
const fixtures = (await Bun.file(new URL("contracts/fixtures/runtime-v0.1.jsonl", root)).text()).trim().split("\n").map(line => JSON.parse(line) as Fixture);
const encode = (text:string):Uint8Array => new TextEncoder().encode(text);
/** Exercise independent literal cases through real content APIs and pure domain services. */
async function execute(fixture:Fixture):Promise<Result<JsonValue>> {
  switch (fixture.op) {
    case "yaml": return read_restricted_yaml(encode(fixture.input), DEFAULT_LIMITS, fixture.id);
    case "path": return normalize_content_path(fixture.input);
    case "screen": {const screen=decode_screen(encode(fixture.input),DEFAULT_LIMITS,fixture.id);return screen.ok?success(screen.value.id):screen;}
    case "screen_nodes": {
      // The decoder hands hosts the source tree; the copies exist in the engine, so read them from a rendered frame.
      const screen=read_restricted_yaml(encode(fixture.input),DEFAULT_LIMITS,fixture.id);
      if(!screen.ok)return screen;
      const source=screen.value as unknown as {root:{children:never[]};state_defaults:Record<string,unknown>};
      const nodes=render_nodes(source.root.children,{state_defaults:source.state_defaults}).frame.nodes;
      return success(nodes.filter(node=>node.id.startsWith("row_")).map(node=>`${node.id}=${node.text??""} `).join(""));
    }
    case "theme": {const theme=decode_theme(new Uint8Array(await Bun.file(new URL(fixture.input,root)).arrayBuffer()),DEFAULT_LIMITS,fixture.input);return theme.ok?success(theme.value.id):theme;}
    case "settings_flow": return run_settings_flow(fixture.input);
    case "package_metadata": {const m=decode_package_metadata(encode(fixture.input),DEFAULT_LIMITS);return m.ok?success(`${m.value.package_id}|${m.value.entry_screen}|${m.value.plugins.length}|${m.value.warnings.length}`):m;}
    // binding, number and sha256 exercise engine internals the shipped module does not export (exporting them would
    // only grow the download). The same C++ cases run compiled to WebAssembly in native/wasm/conformance.sh and
    // natively in native/core/qualification/run.sh, so they are skipped here.
    default: throw new Error(`Unknown fixture operation ${fixture.op}`);
  }
}
describe("literal shared content conformance", () => {
  for (const fixture of fixtures.filter(f => !["binding", "number", "sha256"].includes(f.op))) {
    it(`should obey ${fixture.id} when decoding the shared contract fixture`, async () => {
      const result = await execute(fixture);
      if (fixture.error !== undefined) {
        expect(result.ok).toBe(false);
        if (!result.ok && fixture.error !== "invalid") expect(result.error.code).toBe(fixture.error);
        if (!result.ok && fixture.op === "yaml") expect(result.error.source_line).toBeGreaterThanOrEqual(1);
      } else {
        if (fixture.want === undefined) throw new Error(`Missing literal expectation for ${fixture.id}`);
        expect(result.ok).toBe(true);
        if (result.ok) expect(result.value).toEqual(fixture.want);
      }
    });
  }
});
