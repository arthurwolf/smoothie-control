// Quote audit: checks evidence quotes, transition action labels and source hashes. Read-only on corpus.
// Run: bun tools/audit-quotes.ts   (from panel-research/)
import { readdirSync, readFileSync, existsSync, mkdirSync, writeFileSync, statSync } from "node:fs";
import { createHash } from "node:crypto";
import { join, extname, resolve } from "node:path";

const ROOT = resolve(import.meta.dir, "..");
// Options: --ids a,b  limits the audit; --out DIR writes quote-audit.{json,md} there instead of verification/.
const arg = (n: string) => { const i = process.argv.indexOf("--" + n); return i >= 0 ? process.argv[i + 1] : null; };
const ID_FILTER = arg("ids")?.split(",").filter(Boolean) ?? null;
const OUT_DIR = arg("out") ? resolve(arg("out")!) : join(ROOT, "verification");
mkdirSync(OUT_DIR, { recursive: true });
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
    res = ([".htm", ".html", ".xml"].includes(extname(path).toLowerCase()) ? strip_html(raw) : raw).split("\n");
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

// OCR sidecars: text/xml files that sit next to a PDF (listed in extra_local, or *_djvu.* / *.txt in the same folder).
// Quotes found only there are reported as "found-in-ocr" (never as "found-on-cited"); a page mismatch stays found-on-other.
function ocr_units(local: string, extra: string[]): string[][] {
  const dirp = local.slice(0, local.lastIndexOf("/"));
  const cands = new Set<string>(extra.map(x => join(ROOT, x)));
  for (const f of readdirSync(dirp)) if (/\.(txt|xml)$/i.test(f) && join(dirp, f) !== local) cands.add(join(dirp, f));
  const out: string[][] = [];
  for (const c of cands) {
    if (!existsSync(c) || c === local || ![".txt", ".xml"].includes(extname(c).toLowerCase())) continue;
    let raw = ""; try { raw = readFileSync(c, "utf8"); } catch { continue; }
    let units: string[];
    if (extname(c).toLowerCase() === ".xml") units = raw.split(/<OBJECT\b/i).slice(1).map(strip_html);
    else units = raw.split("\f");
    if (units.length < 2) units = [extname(c).toLowerCase() === ".xml" ? strip_html(raw) : raw];
    out.push(units);
  }
  return out;
}
type Status = "found-on-cited" | "found-on-other" | "not-found" | "unverifiable" | "found-in-ocr";
type Res = { status: Status; fuzzy: boolean; found?: number[]; why?: string };
const RANK = { "found-on-cited": 0, "found-in-ocr": 0.5, unverifiable: 1, "found-on-other": 2, "not-found": 3 } as const;

async function check_quote(local: string, quote: string, locator: string, offsets: number[], extra: string[] = []): Promise<Res> {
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
      let pages = hit.exact.length ? hit.exact : hit.fuzzy;
      const fuzzy = !hit.exact.length && !!hit.fuzzy.length;
      let r: Res;
      let via_ocr = false, ocr_paged = false;
      if (!pages.length) {
        const sidecars = ocr_units(local, extra).sort((x, y) => y.length - x.length); // paged sidecars first
        for (const units of sidecars) {
          const h3 = find_in_units(fr, units);
          const p3 = h3.exact.length ? h3.exact : h3.fuzzy;
          if (p3.length) { pages = p3; via_ocr = true; ocr_paged = units.length > 1; break; }
        }
      }
      if (!pages.length) r = { status: "not-found", fuzzy: false };
      else if (via_ocr) {
        // sidecar page numbers can differ from the PDF; a hit anywhere is "found-in-ocr", reported with its OCR page(s)
        // When the sidecar is paged, the hit must also fall on a cited page (+-1 for cover/plate pages); otherwise it is a locator error.
        const cited = loc.pdf.concat(loc.printed.flatMap(p => offsets.map(o => p + o)));
        const near = pages.some(p => cited.some(c => Math.abs(c - p) <= 1));
        r = { status: ocr_paged && cited.length && !near ? "found-on-other" : "found-in-ocr", fuzzy: false, found: pages.slice(0, 5), why: ocr_paged ? "OCR sidecar page(s) " + pages.slice(0, 5).join(",") : "OCR sidecar is not paged; page not verified" };
      } else {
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
  // multi-file HTML sources: the locator names the page file (e.g. "menu/referenc_menu_001.htm"); search that file
  let target = local;
  const fm = locator.match(/([\w./-]+\.html?)\b/i);
  if (fm && ext.startsWith(".htm")) {
    const dirp = local.slice(0, local.lastIndexOf("/"));
    for (const c of [join(dirp, fm[1]), join(dirp, fm[1].split("/").pop()!), join(dirp, "menu", fm[1].split("/").pop()!)]) if (existsSync(c)) { target = c; break; }
  }
  const lines = text_lines(target);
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


// ---------- label audit (reason classes) ----------
// Source text per file as page units: PDF layout pages, sibling OCR sidecars (paged or not), plain text/html as one unit.
const unit_cache = new Map<string, { pages: string[]; sidecars: string[][] } | null>();
async function label_units(local: string, extra: string[]) {
  const key = local;
  if (unit_cache.has(key)) return unit_cache.get(key)!;
  let res: { pages: string[]; sidecars: string[][] } | null = null;
  const ext = extname(local).toLowerCase();
  try {
    if (ext === ".pdf") { const p = await pdf_pages(local, "layout"); const raw = await pdf_pages(local, "raw"); res = { pages: p ?? [], sidecars: [...(raw ? [raw] : []), ...ocr_units(local, extra)] }; }
    else if (IMG.includes(ext)) res = { pages: [], sidecars: [] };
    else { const l = text_lines(local); res = l ? { pages: [l.join("\n")], sidecars: [] } : null; }
  } catch { res = null; }
  unit_cache.set(key, res);
  return res;
}
const KEYWORDS = /\b(soft ?keys?|keys?|buttons?|icons?|tabs?|softkey|pushbutton|touch|tap|press|pressing|select|choose|click)\b/gi;
function label_variants(action: string): string[] {
  const out = new Set<string>();
  const add = (x: string) => { const t = x.trim(); if (squash(t).length >= 2) out.add(t); };
  for (const c of label_candidates(action)) {
    add(c);
    for (const pm of c.matchAll(/\(([^)]{2,30})\)/g)) add(pm[1]);
    const no_paren = c.replace(/\([^)]*\)/g, " ");
    add(no_paren);
    add(no_paren.replace(KEYWORDS, " "));
    for (const part of no_paren.split(/\s*(?:\/|,|;|\bor\b| \+ | -> |->|→|=)\s*/i)) { add(part); add(part.replace(KEYWORDS, " ")); }
    if (no_paren.includes(">")) { const leaf = no_paren.split(">").pop()!; add(leaf); }
    const lead = no_paren.match(/^\s*(?:press|tap|touch|select|choose|click|push)\s+(?:the\s+)?(.+?)(?:\s+(?:key|button|icon|softkey|tab))?\s*$/i);
    if (lead) add(lead[1]);
    const m = no_paren.match(/^\s*([A-Za-z][A-Za-z0-9 ]{1,25}?)\s*(?:key|button|icon|softkey|soft key|tab)\s*$/i);
    if (m) add(m[1]);
  }
  return [...out];
}
function is_code_constant(a: string): boolean { return /[A-Za-z]+_[A-Za-z0-9_]+|\b[a-z]+\.[a-z]+|^\s*[A-Z][A-Z0-9_]{3,}\s*$|[\[\]{}=]|\bG\d+\b|\bM\d{2,3}\b|\$\w+/.test(a); }
function is_description(a: string): boolean {
  const w = a.trim().split(/\s+/);
  return /^\(|\b(completes?|completion|failure|loss|pressed again|finishes|starts|becomes|pauses|ends|automatic|no [a-z]+ base|insert|accept)\b/i.test(a) || /^(automatic|auto\b|after|on |when|if |hold|wait|power|upon|completion|timeout|times? out|finished|done|swipe|long[- ]press|press|tap|touch|select|choose|use|rotate|turn|scroll|navigate|open|close|go |return|back to|then)/i.test(a.trim()) || w.length >= 5;
}
function is_abbreviation(a: string, texts: string): boolean {
  const toks = tokens(a).filter(t => t.length >= 2);
  if (!toks.length) return false;
  // every label token is a short token or an initialism / prefix of a longer source word
  const words = new Set(tokens(texts).filter(t => t.length >= 4));
  const ws = [...words];
  const short = toks.every(t => t.length <= 5 && (/\d/.test(t) || ws.some(w => w.startsWith(t.slice(0, Math.min(t.length, 4))) && t.length >= 3) ));
  return short;
}
async function classify_label(action: string, tr: any, d: any, srcs: Map<string, any>): Promise<{ reason: string; detail?: string; where?: string }> {
  const variants = label_variants(action);
  const cited_ids = new Set<string>((tr.evidence ?? []).map((e: Ev) => e.source).filter(Boolean) as string[]);
  const find_in = async (sid: string, ev_loc?: string): Promise<string | null> => {
    const s = srcs.get(sid); if (!s?.local) return null;
    const local = join(ROOT, s.local);
    if (!existsSync(local) || !statSync(local).isFile()) return null;
    const u = await label_units(local, s.extra_local ?? []);
    if (!u) return null;
    const texts = [...u.pages, ...u.sidecars.flat()];
    // multi-file HTML sources: also search the page files named by this transition's locators (and the menu/ sibling)
    if (extname(local).toLowerCase().startsWith(".htm")) {
      const dirp = local.slice(0, local.lastIndexOf("/"));
      for (const e of (tr.evidence ?? []) as Ev[]) {
        if (e.source !== sid) continue;
        const fm = (e.locator ?? "").match(/([\w./-]+\.html?)\b/i); if (!fm) continue;
        for (const c of [join(dirp, fm[1]), join(dirp, fm[1].split("/").pop()!), join(dirp, "menu", fm[1].split("/").pop()!)]) if (existsSync(c)) { const l = text_lines(c); if (l) texts.push(l.join("\n")); break; }
      }
    }
    // a locator-cited page and its neighbours are searched first (any hit anywhere in the same source also counts)
    for (const v of variants) {
      const q = squash(v); if (q.length < 2) continue;
      const hit = texts.some(t => squash(t).includes(q));
      if (hit) return "source " + sid;
      const tk = tokens(v);
      if (tk.length >= 3 && texts.some(t => fuzzy_hit(tk, t))) return "source " + sid + " (fuzzy)";
    }
    return null;
  };
  for (const sid of cited_ids) { const w = await find_in(sid); if (w) return { reason: "ok", where: w }; }
  // other sources of the same interface (cited elsewhere in the graph)
  for (const sid of srcs.keys()) { if (cited_ids.has(sid)) continue; const w = await find_in(sid); if (w) return { reason: "found-in-uncited-source", detail: w, where: w }; }
  // classify the miss
  let has_text = false, has_image = false, texts_all = "";
  for (const sid of cited_ids) {
    const s = srcs.get(sid); if (!s?.local) continue;
    const local = join(ROOT, s.local); if (!existsSync(local)) continue;
    const ext = extname(local).toLowerCase();
    if ([...IMG, ".gif"].includes(ext)) { has_image = true; continue; }
    const u = await label_units(local, s.extra_local ?? []);
    const t = u ? [...u.pages, ...u.sidecars.flat()].join("\n") : "";
    if (t.length > 2000) { has_text = true; texts_all += t.slice(0, 400000); } else has_image = true;
  }
  const only_images = !has_text;
  const has_fig_note = /fig(ure)?|screenshot|image|picture|shown|display/i.test((tr.note ?? "") + " " + (tr.conditions ?? "") + " " + (tr.evidence ?? []).map((e: Ev) => e.locator ?? "").join(" "));
  // explicit audit verdict recorded in the transition note as "[label-audit:CLASS]" (set only after checking the source)
  const tagged = String(tr.note ?? "").match(/\[label-audit:(description-not-label|label-in-figure-only|code-constant|abbreviation)\]/);
  if (tagged) return { reason: tagged[1], detail: "classified by note tag" };
  if (/read from the figure|from the figure|read from the screenshot/i.test(String(tr.conditions ?? "") + " " + String(tr.note ?? ""))) return { reason: "label-in-figure-only", detail: "transition states the label was read from a figure" };
  if (is_code_constant(action)) return { reason: "code-constant" };
  if (is_description(action) && !/^[A-Z0-9 ]{2,14}$/.test(action.trim())) return { reason: "description-not-label" };
  if (only_images || has_fig_note && !has_text) return { reason: "label-in-figure-only", detail: only_images ? "cited sources are images/video or text-poor PDFs" : "locator refers to a figure" };
  if (is_abbreviation(action, texts_all)) return { reason: "abbreviation" };
  if (has_fig_note) return { reason: "label-in-figure-only", detail: "cited page is a figure; label not in extractable text" };
  return { reason: "genuinely-absent" };
}

// ---------- main ----------
type Mismatch = { id: string; node: string; kind: "screen" | "transition"; locator: string; status: string; fuzzy: boolean; found?: string; quote_prefix: string };
const ids = readdirSync(join(ROOT, "data")).filter(f => f.endsWith(".json") && f !== "index.json").map(f => f.slice(0, -5)).filter(i => !ID_FILTER || ID_FILTER.includes(i)).sort();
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
  const counts: Record<string, number> = { entries: 0, with_quote: 0, "found-in-ocr": 0, "found-on-cited": 0, "found-on-other": 0, "not-found": 0, unverifiable: 0, fuzzy: 0, no_quote: 0 };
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
      try { r = await check_quote(local, ev.quote, ev.locator ?? "", off, s.extra_local ?? []); }
      catch (e) { r = { status: "unverifiable", fuzzy: false, why: "error: " + (e as Error).message }; }
    }
    counts[r.status]++;
    if (r.fuzzy) counts.fuzzy++;
    if (r.status === "found-on-other" || r.status === "not-found")
      mismatches.push({ id, node: node.id, kind, locator: ev.locator ?? "", status: r.status, fuzzy: r.fuzzy, found: r.found?.join(",") ?? r.why, quote_prefix: ev.quote.slice(0, 70) });
    else if (r.status === "unverifiable" && unverifiable_notes.length < 5) unverifiable_notes.push(`${node.id}: ${r.why}`);
  }
  const label_flags: any[] = [];
  const label_ok: any[] = [];
  for (const tr of d.transitions ?? []) {
    if (!tr.action || !String(tr.action).trim()) { label_flags.push({ transition: tr.id, issue: "empty action label", reason: "genuinely-absent" }); continue; }
    const r = await classify_label(String(tr.action), tr, d, srcs);
    if (r.reason === "ok") { if (r.where) label_ok.push({ transition: tr.id, where: r.where }); continue; }
    label_flags.push({ transition: tr.id, issue: "action label not found in cited source text", action: String(tr.action).slice(0, 90), reason: r.reason, detail: r.detail });
  }
  const mism = mismatches.length;
  per_id.push({ id, screens: d.screens?.length ?? 0, transitions: d.transitions?.length ?? 0, counts, mismatches: mism,
    mismatch_rate: counts.with_quote ? +(mism / counts.with_quote).toFixed(3) : 0,
    label_flags: label_flags.length, label_reasons: label_flags.reduce((m: any, f: any) => (m[f.reason] = (m[f.reason] ?? 0) + 1, m), {}), label_resolved_extra: label_ok.length, source_issues, label_flag_list: label_flags, mismatch_list: mismatches, unverifiable_notes });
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
if (arg("labels") !== null || process.argv.includes("--labels")) {
  const reasons: Record<string, number> = {};
  for (const x of per_id) for (const f of x.label_flag_list) reasons[f.reason] = (reasons[f.reason] ?? 0) + 1;
  writeFileSync(join(OUT_DIR, "label-audit.json"), JSON.stringify({ generated: summary.generated, ids: per_id.map(x => x.id), total_flags: summary.label_flags, reasons, per_id: per_id.map(x => ({ id: x.id, transitions: x.transitions, label_flags: x.label_flags, reasons: x.label_reasons, flags: x.label_flag_list })) }, null, 1));
  console.log(JSON.stringify({ total_flags: summary.label_flags, reasons }));
  process.exit(0);
}
writeFileSync(join(OUT_DIR, "quote-audit.json"), JSON.stringify({ summary, per_id }, null, 1));
const sorted = [...per_id].sort((a, b) => b.mismatches - a.mismatches || b.mismatch_rate - a.mismatch_rate);
let md = `# Quote audit\n\nGenerated ${summary.generated} by tools/audit-quotes.ts. Detail: quote-audit.json.\n\n`;
md += `Corpus: ${summary.ids_audited} ids, ${summary.with_quote} quoted evidence entries (${summary.no_quote} without quote). ` +
  `Found on cited page/line/section: ${summary.found_on_cited}; found only in OCR sidecar text: ${sum(x => x.counts["found-in-ocr"])}; found on other page: ${summary.found_on_other_page}; not found: ${summary.not_found}; unverifiable: ${summary.unverifiable}; ` +
  `fuzzy matches (token overlap >= 0.85, included in the found counts): ${summary.fuzzy_matches}. Action-label flags: ${summary.label_flags}. Source/sha issues: ${summary.source_issues}.\n\n`;
if (skipped.length) md += `Skipped (mid-change): ${skipped.map(s => s.id).join(", ")}\n\n`;
md += `| id | quotes | cited | in OCR | other page | not found | unverif. | fuzzy | mismatch rate | label flags | source issues |\n|---|---|---|---|---|---|---|---|---|---|---|\n`;
for (const x of sorted) md += `| ${x.id} | ${x.counts.with_quote} | ${x.counts["found-on-cited"]} | ${x.counts["found-in-ocr"]} | ${x.counts["found-on-other"]} | ${x.counts["not-found"]} | ${x.counts.unverifiable} | ${x.counts.fuzzy} | ${(x.mismatch_rate * 100).toFixed(0)}% | ${x.label_flags} | ${x.source_issues.length} |\n`;
writeFileSync(join(OUT_DIR, "quote-audit.md"), md);
console.log(JSON.stringify(summary));
console.log(per_id.filter(x => x.counts.with_quote >= 5).sort((a, b) => b.mismatch_rate - a.mismatch_rate).slice(0, 8).map(x => `${x.id} ${(x.mismatch_rate * 100).toFixed(0)}% (${x.mismatches}/${x.counts.with_quote})`).join("\n"));
