// Prints the effect kinds the engine produces while opening one screen (harness debugging aid).
import { existsSync, readFileSync } from "node:fs";
import { Driver } from "../../packages/core/src/test/runtime_helpers.ts";
const [set, path] = process.argv.slice(2);
const root = new URL("../../examples/", import.meta.url).pathname;
const driver = new Driver();
const read = (id: string, p: string) => { const f = p.startsWith("shared/") ? `${root}shared-screens/${p.slice(7)}` : `${root}interface-sets/${id}/${p}`; return existsSync(f) ? new Uint8Array(readFileSync(f)) : undefined; };
let effects: readonly any[] = driver.send({ kind: "start", interface_id: set!, entry_screen: path! });
for (let step = 0; step < 6; step++) {
    console.log(step, effects.map(e => e.kind + (e.path ? `:${e.path}` : "") + (e.screen_arguments ? JSON.stringify(e.screen_arguments) : "") + (e.error ? `:${e.error.code}:${e.error.message}` : "")).join(" | "));
    const request = effects.find(e => e.kind === "read_content"); if (!request) break;
    const data = read(request.interface_id, request.path); if (!data) { console.log("missing", request.path); break; }
    effects = driver.send({ kind: "content_loaded", key: request.key, path: request.path, bytes: data });
}
