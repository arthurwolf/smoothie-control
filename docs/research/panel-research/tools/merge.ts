// Merge worker outputs and verify integrity. Usage: bun tools/merge.ts [--explorer-only]
// --explorer-only refreshes graph consumers while preserving the source inventory ledger.
import { readdirSync, readFileSync, writeFileSync, existsSync, statSync, mkdirSync } from "node:fs";
import { createHash } from "node:crypto";
import { join } from "node:path";

const root = new URL("..", import.meta.url).pathname;
const explorer_only = process.argv.includes("--explorer-only");
const read_json = (p: string) => JSON.parse(readFileSync(join(root, p), "utf8"));
const list = (d: string) => (existsSync(join(root, d)) ? readdirSync(join(root, d)) : []);
const reserved = new Set(["index.json", "bundle.js"]);

const problems: string[] = [];
const problem = (m: string) => problems.push(m);

const graphs: any[] = [];
for (const f of list("data").filter((x) => x.endsWith(".json") && !reserved.has(x))) {
  try { graphs.push(read_json(`data/${f}`)); } catch (e) { problem(`data/${f}: invalid JSON`); }
}

const inventory: any[] = [];
for (const f of list("fragments/inventory").filter((x) => x.endsWith(".json"))) {
  try { inventory.push(...read_json(`fragments/inventory/${f}`)); } catch { problem(`inventory fragment ${f}: invalid JSON`); }
}
const coverage: any[] = [];
for (const f of list("fragments/coverage").filter((x) => x.endsWith(".json"))) {
  try { coverage.push(read_json(`fragments/coverage/${f}`)); } catch { problem(`coverage fragment ${f}: invalid JSON`); }
}

// Inventory: file existence, bytes, checksum
for (const r of inventory) {
  if (r.status !== "downloaded") continue;
  const p = join(root, r.local ?? "");
  if (!r.local || !existsSync(p)) { problem(`inventory ${r.interface}: missing local file ${r.local}`); continue; }
  const buf = readFileSync(p);
  if (r.bytes !== buf.length) problem(`inventory ${r.local}: bytes ${r.bytes} != ${buf.length}`);
  if (r.sha256 !== createHash("sha256").update(buf).digest("hex")) problem(`inventory ${r.local}: sha256 mismatch`);
}

// Graph checks
for (const g of graphs) {
  const ids = new Set<string>(g.screens.map((s: any) => s.id));
  const src_ids = new Set<string>((g.sources ?? []).map((s: any) => s.id));
  if (!ids.has(g.initial_screen)) problem(`${g.id}: initial_screen ${g.initial_screen} not a screen`);
  if (g.thumb && !existsSync(join(root, g.thumb))) problem(`${g.id}: thumb missing ${g.thumb}`);
  for (const s of g.sources ?? []) if (s.local && !existsSync(join(root, s.local))) problem(`${g.id}: source file missing ${s.local}`);
  const check_ev = (where: string, ev: any[]) => {
    if (!ev?.length) problem(`${g.id} ${where}: no evidence`);
    for (const e of ev ?? []) {
      if (!src_ids.has(e.source)) problem(`${g.id} ${where}: unknown source ${e.source}`);
      if (!e.locator) problem(`${g.id} ${where}: evidence without locator`);
    }
  };
  for (const s of g.screens) {
    check_ev(`screen ${s.id}`, s.evidence);
    if (s.image?.type !== "missing") {
      if (!s.image?.src || !existsSync(join(root, s.image.src))) problem(`${g.id} screen ${s.id}: image missing ${s.image?.src}`);
    }
  }
  for (const t of g.transitions) {
    if (!ids.has(t.from) || !ids.has(t.to)) problem(`${g.id} transition ${t.id}: dangling endpoint`);
    check_ev(`transition ${t.id}`, t.evidence);
  }
  const cov = coverage.find((c) => c.id === g.id);
  if (!cov) {
    // A graph is not a coverage review: retain the missing-review boundary explicitly.
    coverage.push({ id: g.id, dedup_key: g.id, machine_type: g.machine_type, form: g.form,
      era: g.identity?.era ?? "unknown", year: g.identity?.year ?? null, status: "discovered",
      depth_status: "Coverage not reviewed; no authored coverage fragment",
      visual_status: g.screens.every((s: any) => s.image?.src && s.image?.type !== "missing") ? "all-nodes" : "some-missing",
      screens: g.screens.length, transitions: g.transitions.length,
      blockers: ["No authored coverage fragment; graph presence does not establish completeness"],
      next_steps: ["Review documented depth, visuals and version provenance before assigning coverage status"] });
  }
  else if (cov.status === "complete") {
    const missing = g.screens.filter((s: any) => s.image?.type === "missing").length;
    if (missing) problem(`${g.id}: marked complete but ${missing} node(s) lack images`);
    if (g.identity?.version === undefined || /unknown/i.test(String(g.identity?.version))) problem(`${g.id}: marked complete with unknown version`);
  }
}

// Pull coverage counts from graphs so the ledger cannot drift
for (const c of coverage) {
  const g = graphs.find((x) => x.id === c.id);
  if (g) { c.screens = g.screens.length; c.transitions = g.transitions.length; }
}

const counts = { interfaces: coverage.length, complete: 0, partial: 0, blocked: 0, discovered: 0 } as Record<string, number>;
for (const c of coverage) counts[c.status] = (counts[c.status] ?? 0) + 1;

if (!explorer_only) writeFileSync(join(root, "inventory.json"), JSON.stringify(inventory, null, 1));
writeFileSync(join(root, "coverage.json"), JSON.stringify({ generated: new Date().toISOString(), counts, interfaces: coverage }, null, 1));
const index = graphs.map((g) => ({ id: g.id, title: g.title, machine_type: g.machine_type, form: g.form, era: g.identity?.era, thumb: g.thumb,
  status: coverage.find((c) => c.id === g.id)?.status ?? "discovered" }));
writeFileSync(join(root, "data/index.json"), JSON.stringify(index, null, 1));
// bundle.js lets index.html work from file:// (fetch of local JSON is blocked there)
writeFileSync(join(root, "data/bundle.js"), `window.PANEL_DATA=${JSON.stringify({ index, graphs, counts })};\n`);

mkdirSync(join(root, "verification"), { recursive: true });
writeFileSync(join(root, "verification/merge-report.json"), JSON.stringify({ generated: new Date().toISOString(), counts, problem_count: problems.length, problems }, null, 1));
console.log(JSON.stringify({ type: "summary", counts, problem_count: problems.length, problems: problems.slice(0, 40) }));
process.exit(problems.length ? 1 : 0);
