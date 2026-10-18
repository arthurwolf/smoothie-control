// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, success, type JsonValue, type Result } from "@smoothie-control/contracts";
import { decode_screen, decode_theme, normalize_content_path, parse_binding, read_restricted_yaml } from "../index.ts";
import { evaluate_binding } from "../state/binding_evaluator.ts";
import { commit_number } from "../input/number_editing.ts";
import { sha256 } from "../content/sha256.ts";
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
    case "binding": {
      const parsed = parse_binding(fixture.input, DEFAULT_LIMITS);
      if (!parsed.ok) return parsed;
      const value = evaluate_binding(parsed.value, {screen:{x:3,first:{a:1},second:{a:1}},session:{y:4},machine:{},capabilities:{motion:true}}, DEFAULT_LIMITS);
      return value.known ? success(value.value) : {ok:false,error:{...value.reason,code:"unknown"}};
    }
    case "number": return commit_number(fixture.input, {id:"number",kind:"number_input",min:-10,max:10,step:0.5});
    case "screen": {const screen=decode_screen(encode(fixture.input),DEFAULT_LIMITS,fixture.id);return screen.ok?success(screen.value.id):screen;}
    case "theme": {const theme=decode_theme(new Uint8Array(await Bun.file(new URL(fixture.input,root)).arrayBuffer()),DEFAULT_LIMITS,fixture.input);return theme.ok?success(theme.value.id):theme;}
    case "settings_flow": return run_settings_flow(fixture.input);
    case "sha256": return success(sha256(encode(fixture.input)));
    default: throw new Error(`Unknown fixture operation ${fixture.op}`);
  }
}
describe("literal shared content conformance", () => {
  for (const fixture of fixtures) {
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
