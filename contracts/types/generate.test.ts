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

import {intent_declarations, machine_outputs} from './machine_catalog.ts';
import catalogue from './machine_catalog.json';

it('keeps native and browser machine profiles and plugin grants current', () => {
 const abi = Bun.YAML.parse(readFileSync(resolve(import.meta.dir, "plugin_abi.yaml"), "utf8")) as {operations: string[]};
 for (const [path, text] of machine_outputs(abi.operations)) expect(readFileSync(resolve(root,path),'utf8')).toBe(text);
 expect(() => machine_outputs([...abi.operations,'unknown'])).toThrow();
});

it('rejects duplicate or unknown intent fields and keeps every operation in both declarations', () => {
 const {cpp,ts} = intent_declarations();
 for (const {kind} of catalogue.intents) {
  expect(cpp).toContain(kind);
  expect(ts).toContain('kind:"'+kind+'"');
 }
 for (const fields of [['axis','axis?'],['missing']]) {
  expect(() => intent_declarations([...catalogue.intents,{kind:'example',grant:'machine.observe',fields}])).toThrow();
 }
});
