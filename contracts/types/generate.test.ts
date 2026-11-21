import {expect, it} from "bun:test";
import {readFileSync} from "node:fs";
import {resolve} from "node:path";
import {abi_outputs, generate, load} from "./generate.ts";

const root = resolve(import.meta.dir, "..", "..");
// Staleness check: every generated file equals what contracts/types/*.yaml produces now.
it("keeps every generated contract file identical to its contracts/types definition", () => {
 const {config, modules} = load();
 const outputs = generate(config, modules);
 for (const [path, text] of abi_outputs(Bun.YAML.parse(readFileSync(resolve(import.meta.dir, "plugin_abi.yaml"), "utf8")) as never)) outputs.set(path, text);
 const stale = [...outputs].filter(([path, text]) => { try { return readFileSync(resolve(root, path), "utf8") !== text; } catch { return true; } }).map(([path]) => path);
 expect(stale).toEqual([]);
});
