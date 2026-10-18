// Remote step: turns docs/ui-manual/shots/*.yaml into the harness inputs (screens/<kind>__<id>.json and manifest.json).
// Usage: bun prepare.ts <public-dir> [kind,kind,...]
import { mkdirSync, readdirSync } from "node:fs";
import { SHOT_DIR, load_shot_file, shot_screen } from "../../../../contracts/components/lib/shots_docs.ts";
const out = process.argv[2];
if (!out) throw new Error("usage: bun prepare.ts <public-dir> [kinds]");
const only = (process.argv[3] ?? "").split(",").filter(Boolean);
mkdirSync(`${out}/screens`, { recursive: true });
const kinds = readdirSync(SHOT_DIR).filter(f => f.endsWith(".yaml")).map(f => f.replace(/\.yaml$/, "")).filter(k => only.length === 0 || only.includes(k)).sort();
const manifest: unknown[] = [];
for (const kind of kinds) {
  const file = load_shot_file(kind);
  if (!file) continue;
  for (const shot of file.shots) {
    const name = `${kind}__${shot.id}`;
    await Bun.write(`${out}/screens/${name}.json`, JSON.stringify(shot_screen(shot)));
    manifest.push({ name, kind, id: shot.id, theme: shot.theme, width: shot.viewport.width, height: shot.viewport.height, shape: shot.viewport.shape, after: shot.after });
  }
}
await Bun.write(`${out}/manifest.json`, JSON.stringify(manifest));
console.log(JSON.stringify({ prepared: manifest.length, kinds: kinds.length }));
