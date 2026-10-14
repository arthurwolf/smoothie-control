// Quote audit: checks evidence quotes, transition action labels and source hashes. Read-only on corpus.
// Run: bun tools/audit-quotes.ts   (from panel-research/)
import { readdirSync, readFileSync, existsSync, mkdirSync, writeFileSync, statSync } from "node:fs";
import { createHash } from "node:crypto";
import { join, extname, resolve } from "node:path";

const ROOT = resolve(import.meta.dir, "..");
const SCRATCH = "/media/arthur/tmp/auditq";
mkdirSync(SCRATCH, { recursive: true });

type Ev = { source?: string; locator?: string; quote?: string };
const sha_cache = new Map<string, string>();
function sha256_of(path: string): string {
  const hit = sha_cache.get(path);
  if (hit) return hit;
  const h = createHash("sha256").update(readFileSync(path)).digest("hex");
  sha_cache.set(path, h);
  return h;
}

// ---------- normalization ----------
function norm(s: string): string {
  return s.normalize("NFKD").replace(/[̀-ͯ­]/g, "")
    .replace(/[‘’‚′`]/g, "'").replace(/[“”„″]/g, '"')
    .replace(/[‐-―]/g, "-").replace(/-\s*\n\s*/g, "").toLowerCase().replace(/\s+/g, " ").trim();
}
const squash = (s: string) => norm(s).replace(/[^\p{L}\p{N}]+/gu, "");
const tokens = (s: string) => norm(s).split(/[^\p{L}\p{N}]+/u).filter(Boolean);

// ---------- text extraction ----------
async function run(cmd: string[]): Promise<string> {
  const p = Bun.spawn(["nice", "-n", "19", "ionice", "-c", "3", ...cmd], { stdout: "pipe", stderr: "ignore" });
  const out = await new Response(p.stdout).text();
  await p.exited;
  return out;
}
const pdf_pages_cache = new Map<string, string[] | null>();
const pool = { active: 0, waiters: [] as (() => void)[] };
async function acquire() { if (pool.active >= 2) await new Promise<void>(r => pool.waiters.push(r)); pool.active++; }
function release() { pool.active--; pool.waiters.shift()?.(); }
async function pdf_pages(path: string, mode: "layout" | "raw"): Promise<string[] | null> {
  const key = mode + ":" + path;
  if (pdf_pages_cache.has(key)) return pdf_pages_cache.get(key)!;
  const cache_file = join(SCRATCH, `${sha256_of(path)}.${mode}.txt`);
  let text: string;
  if (existsSync(cache_file)) text = readFileSync(cache_file, "utf8");
  else {
    await acquire();
    try { text = await run(["pdftotext", mode === "layout" ? "-layout" : "-raw", path, "-"]); } finally { release(); }
    writeFileSync(cache_file, text);
  }
  const pages = text.split("\f");
  if (pages.length && pages[pages.length - 1].trim() === "") pages.pop();
  const res = pages.length ? pages : null;
  pdf_pages_cache.set(key, res);
  return res;
}
function strip_html(h: string): string {
  return h.replace(/<(script|style)[\s\S]*?<\/\1>/gi, " ").replace(/<[^>]+>/g, " ")
    .replace(/&nbsp;/g, " ").replace(/&amp;/g, "&").replace(/&lt;/g, "<").replace(/&gt;/g, ">")
    .replace(/&quot;/g, '"').replace(/&#0?39;|&apos;/g, "'").replace(/&#(\d+);/g, (_, n) => String.fromCodePoint(+n));
}
const flat_cache = new Map<string, string[] | null>();
function text_lines(path: string): string[] | null {
  if (flat_cache.has(path)) return flat_cache.get(path)!;
  let res: string[] | null = null;
  try {
    const raw = readFileSync(path, "utf8");
    res = (extname(path).toLowerCase().startsWith(".htm") ? strip_html(raw) : raw).split("\n");
  } catch { res = null; }
  flat_cache.set(path, res);
  return res;
}

// ---------- locator parsing ----------
type Loc = { pdf: number[]; printed: number[]; lines: [number, number] | null; time: boolean };
function expand(a: string, b?: string): number[] {
  const x = +a, y = b ? +b : x;
  if (!(y >= x) || y - x > 60) return [x];
  return Array.from({ length: y - x + 1 }, (_, i) => x + i);
}
function parse_locator(loc: string): Loc {
  const out: Loc = { pdf: [], printed: [], lines: null, time: /\bt\s*=\s*\d/.test(loc) };
  const s = loc.replace(/–|—/g, "-");
  const lm = s.match(/\blines?\s+(\d+)(?:\s*-\s*(\d+))?/i) || s.match(/:(\d+)(?:-(\d+))?\b/);
  if (lm) out.lines = [+lm[1], +(lm[2] ?? lm[1])];
  const re = /(pdf\/printed|pdf|printed|manual)?\s*(?:pp?\.?|pages?)\s*(\d+)(?:\s*-\s*(\d+))?/gi;
  for (const m of s.matchAll(re)) {
    const tag = (m[1] ?? "").toLowerCase();
    const pages = expand(m[2], m[3]);
    if (tag === "pdf" || tag === "pdf/printed") out.pdf.push(...pages);
    if (tag === "printed" || tag === "pdf/printed" || tag === "manual") out.printed.push(...pages);
    if (!tag) (out.pdf.length ? out.printed : out.pdf).push(...pages);
  }
  for (const m of s.matchAll(/printed\s+(\d+)(?!\s*-)/gi)) out.printed.push(+m[1]);
  return out;
}

// ---------- matching ----------
function fragments(q: string): string[] {
  return q.split(/…|\.{3}|\s\/\s|\s\|\s|\[\.\.\.\]/).map(x => x.trim()).filter(x => squash(x).length >= 8);
}
function fuzzy_hit(qt: string[], page: string): boolean {
  if (qt.length < 4) return false;
  const pt = tokens(page);
  const need = new Map<string, number>();
  for (const t of qt) need.set(t, (need.get(t) ?? 0) + 1);
  const pset = new Set(pt);
  let present = 0; for (const t of qt) if (pset.has(t)) present++;
  if (present / qt.length < 0.85) return false;
  const W = Math.ceil(qt.length * 1.3);
  const have = new Map<string, number>(); let ov = 0;
  const add = (t: string, d: number) => {
    if (!need.has(t)) return;
    const c = have.get(t) ?? 0, n = c + d;
    have.set(t, n);
    if (d > 0 && c < need.get(t)!) ov++;
    if (d < 0 && n < need.get(t)!) ov--;
  };
  for (let i = 0; i < pt.length; i++) {
    add(pt[i], 1); if (i >= W) add(pt[i - W], -1);
    if (ov / qt.length >= 0.85) return true;
  }
  return false;
}
type Hit = { exact: number[]; fuzzy: number[] };
const sq_cache = new WeakMap<string[], string[]>();
function find_in_units(frag: string, units: string[]): Hit {
  const q = squash(frag), qt = tokens(frag), exact: number[] = [], fz: number[] = [];
  let sq = sq_cache.get(units);
  if (!sq) { sq = units.map(u => squash(u)); sq_cache.set(units, sq); }
  for (let i = 0; i < units.length; i++) if (sq[i].includes(q)) exact.push(i + 1);
  if (!exact.length)
    for (let i = 0; i + 1 < units.length; i++) if ((sq[i].slice(-q.length) + sq[i + 1].slice(0, q.length)).includes(q)) exact.push(i + 1);
  if (!exact.length) for (let i = 0; i < units.length; i++) if (fuzzy_hit(qt, units[i])) fz.push(i + 1);
  return { exact, fuzzy: fz };
}

type Status = "found-on-cited" | "found-on-other" | "not-found" | "unverifiable";
type Res = { status: Status; fuzzy: boolean; found?: number[]; why?: string };
const RANK = { "found-on-cited": 0, unverifiable: 1, "found-on-other": 2, "not-found": 3 } as const;

async function check_quote(local: string, quote: string, locator: string, offsets: number[]): Promise<Res> {
  const ext = extname(local).toLowerCase();
  if ([".png", ".jpg", ".jpeg", ".gif", ".webp", ".mp4", ".webm", ".svg"].includes(ext)) return { status: "unverifiable", fuzzy: false, why: "image/video source" };
  const frs = fragments(quote);
  if (!frs.length) return { status: "unverifiable", fuzzy: false, why: "quote too short" };
  const loc = parse_locator(locator);
  if (ext === ".pdf") {
    const layout = await pdf_pages(local, "layout");
    if (!layout) return { status: "unverifiable", fuzzy: false, why: "pdftotext empty (scanned?)" };
    let worst: Res = { status: "found-on-cited", fuzzy: false };
    for (const fr of frs) {
      let hit = find_in_units(fr, layout);
      if (!hit.exact.length) {
        const raw = await pdf_pages(local, "raw");
        if (raw) { const h2 = find_in_units(fr, raw); if (h2.exact.length || (!hit.fuzzy.length && h2.fuzzy.length)) hit = h2; }
      }
      const pages = hit.exact.length ? hit.exact : hit.fuzzy;
      const fuzzy = !hit.exact.length && !!hit.fuzzy.length;
      let r: Res;
      if (!pages.length) r = { status: "not-found", fuzzy: false };
      else {
        const all_cited = loc.pdf.concat(loc.printed.flatMap(p => offsets.map(o => p + o)));
        if (!all_cited.length) r = { status: "unverifiable", fuzzy, found: pages.slice(0, 5), why: "no page in locator" };
        else if (pages.some(p => all_cited.includes(p))) r = { status: "found-on-cited", fuzzy, found: pages.slice(0, 5) };
        else r = { status: "found-on-other", fuzzy, found: pages.slice(0, 5) };
      }
      if (RANK[r.status] > RANK[worst.status] || (r.status === worst.status && r.fuzzy && !worst.fuzzy)) worst = r;
    }
    return worst;
  }
  if (loc.time && !loc.lines) return { status: "unverifiable", fuzzy: false, why: "timestamp locator" };
  const lines = text_lines(local);
  if (!lines) return { status: "unverifiable", fuzzy: false, why: "unreadable text" };
  const whole_sq = squash(lines.join("\n"));
  const whole = lines.join("\n");
  const sq_lines = lines.map(l => squash(l));
  let worst: Res = { status: "found-on-cited", fuzzy: false };
  for (const fr of frs) {
    const q = squash(fr);
    const found_lines: number[] = [];
    for (let i = 0; i < lines.length; i++) if (sq_lines[i].includes(q)) found_lines.push(i + 1);
    let in_whole = whole_sq.includes(q), fuzzy = false;
    if (!found_lines.length && !in_whole && fuzzy_hit(tokens(fr), whole)) { fuzzy = true; in_whole = true; }
    let r: Res;
    if (!in_whole) r = { status: "not-found", fuzzy: false };
    else if (loc.lines && found_lines.length) {
      const [a, b] = loc.lines;
      r = found_lines.some(l => l >= a - 6 && l <= b + 6)
        ? { status: "found-on-cited", fuzzy: false, found: found_lines.slice(0, 5) }
        : { status: "found-on-other", fuzzy: false, found: found_lines.slice(0, 5) };
    } else r = { status: "found-on-cited", fuzzy, why: "section/whole-file match" };
    if (RANK[r.status] > RANK[worst.status]) worst = r;
  }
  return worst;
}

const blob_cache = new Map<string, { sq: string; text: string } | null>();
async function label_in_source(local: string, label: string): Promise<boolean | null> {
  let b = blob_cache.get(local);
  if (b === undefined) {
    let t: string | null = null;
    if (extname(local).toLowerCase() === ".pdf") { const p = await pdf_pages(local, "layout"); t = p ? p.join("\n") : null; }
    else { const l = text_lines(local); t = l ? l.join("\n") : null; }
    b = t ? { sq: squash(t), text: t } : null;
    blob_cache.set(local, b);
  }
  if (!b) return null;
  const q = squash(label);
  if (q.length < 2) return null;
  if (b.sq.includes(q)) return true;
  return fuzzy_hit(tokens(label), b.text);
}
function label_candidates(action: string): string[] {
  const quoted = [...action.matchAll(/'([^']{2,})'|"([^"]{2,})"|‘([^’]{2,})’|“([^”]{2,})”/g)].map(m => m[1] ?? m[2] ?? m[3] ?? m[4]);
  return quoted.length ? quoted : [action];
}

// ---------- main ----------
type Mismatch = { id: string; node: string; kind: "screen" | "transition"; locator: string; status: string; fuzzy: boolean; found?: string; quote_prefix: string };
const ids = readdirSync(join(ROOT, "data")).filter(f => f.endsWith(".json") && f !== "index.json").map(f => f.slice(0, -5)).sort();
const per_id: any[] = [];
const skipped: { id: string; reason: string }[] = [];
const IMG = [".png", ".jpg", ".jpeg", ".mp4", ".gif", ".webp", ".svg"];

for (const id of ids) {
  let d: any;
  try { d = JSON.parse(readFileSync(join(ROOT, "data", id + ".json"), "utf8")); }
  catch (e) { skipped.push({ id, reason: "unparsable/mid-change: " + (e as Error).message }); continue; }
  const srcs = new Map<string, any>((d.sources ?? []).map((s: any) => [s.id, s]));
  let inv: any[] = [];
  try { inv = JSON.parse(readFileSync(join(ROOT, "fragments/inventory", id + ".json"), "utf8")); } catch {}
  const inv_by_local = new Map<string, any>(inv.map(r => [r.local, r]));
  const source_issues: string[] = [];
  for (const [sid, s] of srcs) {
    const local = s.local ? join(ROOT, s.local) : null;
    if (!local || !existsSync(local) || !statSync(local).isFile()) { source_issues.push(`${sid}: ${s.local ? "local file missing " + s.local : "link-only (no local file)"}`); continue; }
    const rec = inv_by_local.get(s.local);
    if (!rec) source_issues.push(`${sid}: no inventory record for ${s.local}`);
    else if (rec.sha256 !== sha256_of(local)) source_issues.push(`${sid}: sha256 mismatch inventory vs file (${s.local})`);
    for (const x of s.extra_local ?? []) {
      const p = join(ROOT, x);
      if (!existsSync(p)) source_issues.push(`${sid}: extra_local missing ${x}`);
      else { const r2 = inv_by_local.get(x); if (!r2) source_issues.push(`${sid}: no inventory record for ${x}`); else if (r2.sha256 !== sha256_of(p)) source_issues.push(`${sid}: sha256 mismatch ${x}`); }
    }
  }
  const all_ev: { node: any; kind: "screen" | "transition"; ev: Ev }[] = [];
  for (const sc of d.screens ?? []) for (const ev of sc.evidence ?? []) all_ev.push({ node: sc, kind: "screen", ev });
  for (const tr of d.transitions ?? []) for (const ev of tr.evidence ?? []) all_ev.push({ node: tr, kind: "transition", ev });
  // printed->PDF offsets learned from locators carrying both numbers
  const offsets_by_src = new Map<string, number[]>();
  for (const { ev } of all_ev) {
    if (!ev.source || !ev.locator) continue;
    const m = ev.locator.match(/pdf\s*p\.?\s*(\d+)[^()]*?[(=/]\s*(?:printed|manual)\s*(?:p\.?\s*)?(\d+)/i);
    const m2 = ev.locator.match(/printed\s*(?:p\.?\s*)?(\d+)\s*\(\s*pdf\s*p\.?\s*(\d+)/i);
    const pair = m ? [+m[1], +m[2]] : m2 ? [+m2[2], +m2[1]] : null;
    if (pair) { const arr = offsets_by_src.get(ev.source) ?? []; if (!arr.includes(pair[0] - pair[1])) arr.push(pair[0] - pair[1]); offsets_by_src.set(ev.source, arr); }
  }
  const counts: Record<string, number> = { entries: 0, with_quote: 0, "found-on-cited": 0, "found-on-other": 0, "not-found": 0, unverifiable: 0, fuzzy: 0, no_quote: 0 };
  const mismatches: Mismatch[] = [];
  const unverifiable_notes: string[] = [];
  for (const { node, kind, ev } of all_ev) {
    counts.entries++;
    if (!ev.quote || !ev.quote.trim()) { counts.no_quote++; continue; }
    counts.with_quote++;
    const s = srcs.get(ev.source ?? "");
    const local = s?.local ? join(ROOT, s.local) : null;
    let r: Res;
    if (!s) r = { status: "not-found", fuzzy: false, why: "evidence cites unknown source id " + ev.source };
    else if (!local || !existsSync(local)) r = { status: "unverifiable", fuzzy: false, why: "no local source file" };
    else {
      const off = [...new Set([0, ...(offsets_by_src.get(ev.source!) ?? [])])];
      try { r = await check_quote(local, ev.quote, ev.locator ?? "", off); }
      catch (e) { r = { status: "unverifiable", fuzzy: false, why: "error: " + (e as Error).message }; }
    }
    counts[r.status]++;
    if (r.fuzzy) counts.fuzzy++;
    if (r.status === "found-on-other" || r.status === "not-found")
      mismatches.push({ id, node: node.id, kind, locator: ev.locator ?? "", status: r.status, fuzzy: r.fuzzy, found: r.found?.join(",") ?? r.why, quote_prefix: ev.quote.slice(0, 70) });
    else if (r.status === "unverifiable" && unverifiable_notes.length < 5) unverifiable_notes.push(`${node.id}: ${r.why}`);
  }
  const label_flags: any[] = [];
  for (const tr of d.transitions ?? []) {
    if (!tr.action || !String(tr.action).trim()) { label_flags.push({ transition: tr.id, issue: "empty action label" }); continue; }
    const locals = [...new Set((tr.evidence ?? []).map((e: Ev) => srcs.get(e.source ?? "")?.local).filter(Boolean))] as string[];
    const cands = label_candidates(String(tr.action));
    let any_checked = false, ok = false;
    for (const l of locals) {
      const p = join(ROOT, l);
      if (!existsSync(p) || IMG.includes(extname(p).toLowerCase())) continue;
      for (const c of cands) { const r = await label_in_source(p, c); if (r !== null) any_checked = true; if (r) ok = true; }
      if (ok) break;
    }
    if (any_checked && !ok) label_flags.push({ transition: tr.id, issue: "action label not found in cited source text", action: String(tr.action).slice(0, 70) });
  }
  const mism = mismatches.length;
  per_id.push({ id, screens: d.screens?.length ?? 0, transitions: d.transitions?.length ?? 0, counts, mismatches: mism,
    mismatch_rate: counts.with_quote ? +(mism / counts.with_quote).toFixed(3) : 0,
    label_flags: label_flags.length, source_issues, label_flag_list: label_flags, mismatch_list: mismatches, unverifiable_notes });
  console.error(`${id}: quotes=${counts.with_quote} mismatch=${mism} labels=${label_flags.length} srcIssues=${source_issues.length}`);
}

const sum = (f: (x: any) => number) => per_id.reduce((a, x) => a + f(x), 0);
const summary = {
  generated: new Date().toISOString().replace("T", " ").slice(0, 19),
  ids_audited: per_id.length, ids_skipped: skipped,
  evidence_entries: sum(x => x.counts.entries), with_quote: sum(x => x.counts.with_quote), no_quote: sum(x => x.counts.no_quote),
  found_on_cited: sum(x => x.counts["found-on-cited"]), found_on_other_page: sum(x => x.counts["found-on-other"]),
  not_found: sum(x => x.counts["not-found"]), unverifiable: sum(x => x.counts.unverifiable), fuzzy_matches: sum(x => x.counts.fuzzy),
  mismatches: sum(x => x.mismatches), label_flags: sum(x => x.label_flags), source_issues: sum(x => x.source_issues.length),
};
writeFileSync(join(ROOT, "verification/quote-audit.json"), JSON.stringify({ summary, per_id }, null, 1));
const sorted = [...per_id].sort((a, b) => b.mismatches - a.mismatches || b.mismatch_rate - a.mismatch_rate);
let md = `# Quote audit\n\nGenerated ${summary.generated} by tools/audit-quotes.ts. Detail: quote-audit.json.\n\n`;
md += `Corpus: ${summary.ids_audited} ids, ${summary.with_quote} quoted evidence entries (${summary.no_quote} without quote). ` +
  `Found on cited page/line/section: ${summary.found_on_cited}; found on other page: ${summary.found_on_other_page}; not found: ${summary.not_found}; unverifiable: ${summary.unverifiable}; ` +
  `fuzzy matches (token overlap >= 0.85, included in the found counts): ${summary.fuzzy_matches}. Action-label flags: ${summary.label_flags}. Source/sha issues: ${summary.source_issues}.\n\n`;
if (skipped.length) md += `Skipped (mid-change): ${skipped.map(s => s.id).join(", ")}\n\n`;
md += `| id | quotes | cited | other page | not found | unverif. | fuzzy | mismatch rate | label flags | source issues |\n|---|---|---|---|---|---|---|---|---|---|\n`;
for (const x of sorted) md += `| ${x.id} | ${x.counts.with_quote} | ${x.counts["found-on-cited"]} | ${x.counts["found-on-other"]} | ${x.counts["not-found"]} | ${x.counts.unverifiable} | ${x.counts.fuzzy} | ${(x.mismatch_rate * 100).toFixed(0)}% | ${x.label_flags} | ${x.source_issues.length} |\n`;
writeFileSync(join(ROOT, "verification/quote-audit.md"), md);
console.log(JSON.stringify(summary));
console.log(per_id.filter(x => x.counts.with_quote >= 5).sort((a, b) => b.mismatch_rate - a.mismatch_rate).slice(0, 8).map(x => `${x.id} ${(x.mismatch_rate * 100).toFixed(0)}% (${x.mismatches}/${x.counts.with_quote})`).join("\n"));
