// Validates documentation shot files without a browser: shape, then the real screen decoder with the generated
// registry, then a headless runtime load so binding and expansion diagnostics surface. Usage:
//   bun docs/ui-manual/tools/shots/check.ts [kind ...]      (no kind = every file in docs/ui-manual/shots)
// Prints one JSON line per shot ({kind,id,ok,problems}) and a final summary line; exit 1 when any shot has problems.
import { readdirSync } from "node:fs";
import { DEFAULT_LIMITS, type ComponentRegistry, type ThemeTokens } from "../../../../packages/contracts/src/index.ts";
import { decode_screen, decode_theme, validate_registry } from "../../../../packages/core/src/index.ts";
import { Driver, required } from "../../../../packages/core/src/test/runtime_helpers.ts";
import { COMPONENT_REGISTRY } from "../../../../packages/contracts/src/index.ts";
import { SHOT_DIR, load_shot_file, shot_screen } from "../../../../contracts/components/lib/shots_docs.ts";

const ROOT = new URL("../../../../", import.meta.url).pathname;
const registry: ComponentRegistry = COMPONENT_REGISTRY;
void validate_registry;
const theme_cache = new Map<string, ThemeTokens>();
async function theme_for(name: string): Promise<ThemeTokens> {
  if (!theme_cache.has(name)) theme_cache.set(name, required(decode_theme(new Uint8Array(await Bun.file(`${ROOT}themes/${name}.yaml`).arrayBuffer()), DEFAULT_LIMITS)) as ThemeTokens);
  return theme_cache.get(name)!;
}

const wanted = process.argv.slice(2);
const kinds = wanted.length > 0 ? wanted : readdirSync(SHOT_DIR).filter(f => f.endsWith(".yaml")).map(f => f.replace(/\.yaml$/, "")).sort();
let bad = 0, total = 0;
for (const kind of kinds) {
  const file = load_shot_file(kind);
  if (!file) { console.log(JSON.stringify({ kind, id: "*", ok: false, problems: ["no shot file"] })); bad++; continue; }
  for (const issue of file.issues) { console.log(JSON.stringify({ kind, id: "*", ok: false, problems: [issue] })); bad++; }
  for (const shot of file.shots) {
    total++;
    const problems: string[] = [];
    const screen = shot_screen(shot);
    const decoded = decode_screen(new TextEncoder().encode(JSON.stringify(screen)), DEFAULT_LIMITS, `${kind}/${shot.id}`, { registry });
    if (!decoded.ok) problems.push(`decode ${decoded.error.code}: ${decoded.error.message}`);
    else {
      const used = JSON.stringify(shot.content);
      if (!used.includes(`"kind":"${kind}"`) && !used.includes(`"kind": "${kind}"`)) problems.push(`no node of kind ${kind} appears in content`);
      try {
        const driver = new Driver({ registry, theme: await theme_for(shot.theme), viewport: { width: shot.viewport.width, height: shot.viewport.height, scale: 1, shape: shot.viewport.shape, density: 1, orientation: shot.viewport.width >= shot.viewport.height ? "landscape" : "portrait", safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } } } as never);
        const effects = driver.load(screen as never) as readonly { kind: string; error?: { code: string; message: string } }[];
        for (const effect of effects) if (effect.kind === "diagnostic" && effect.error) problems.push(`runtime ${effect.error.code}: ${effect.error.message}`);
      } catch (error) { problems.push(`runtime threw: ${(error as Error).message}`); }
    }
    if (problems.length > 0) bad++;
    console.log(JSON.stringify({ kind, id: shot.id, ok: problems.length === 0, problems }));
  }
}
console.log(JSON.stringify({ summary: true, kinds: kinds.length, shots: total, with_problems: bad }));
process.exit(bad > 0 ? 1 : 0);
