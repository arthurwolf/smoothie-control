# Shared evidence schema (all workers MUST follow)

Ownership: each worker writes ONLY files whose names start with its own interface ids. Never edit another worker's files, `index.html`, viewer code, or merged files (`inventory.json`, `coverage.json`, `data/index.json`, `data/bundle.js`; the lead merges them).

Interface id: `<family>-<vendor>-<model-or-controller>-<fw>` lowercase kebab (e.g. `fdm-prusa-mk3s-lcd-fw3.x`).

## Files per interface `<id>`
- `data/<id>.json` graph (below)
- `sources/<id>/...` downloaded primary docs (PDF/HTML saved; never execute anything)
- `assets/<id>/...` screenshots, stills, thumbnail (`thumb.*`), reconstructions (`recon-<screen>.svg`)
- `fragments/inventory/<id>.json`: array of source records
- `fragments/coverage/<id>.json`: one coverage record

## data/<id>.json
```
{ "id", "title", "machine_type": "fdm|resin|laser|mill|router|lathe|pnp|plasma|other-cnc",
  "form": "physical|desktop",
  "identity": {"machine","controller","software_firmware","version","year_basis","year","era":"pre2000|2000-2010|post2010|unknown"},
  "sources": [{"id":"S1","title","url","local":"sources/<id>/file.pdf","version","printed_page_offset_note"}],
  "thumb": "assets/<id>/thumb.png",
  "initial_screen": "<screen id>",
  "screens": [{
    "id", "title", "depth": int, "kind": "home|menu|status|dialog|settings|wizard|keyboard|other",
    "labels": ["exact visible text"], "features": ["..."], "conditions": "state/option/auth or ''",
    "image": {"src":"assets/<id>/x.png","type":"screenshot|photo|still|reconstruction|missing","alt","source":"S1","locator":"p.12 fig.3","note":"for reconstruction: what is evidenced vs unknown"},
    "evidence": [{"source":"S1","locator":"PDF p.14 / printed p.12 / §3.2 / t=01:23","quote":"short exact text if any"}] }],
  "transitions": [{ "id","from","to","action":"exact label or gesture (e.g. 'Click knob on Settings')","input":"touch|encoder|button|joystick|unspecified",
    "type":"deeper|return|lateral|modal","conditions":"", "evidence":[...] }],
  "unknowns": ["documented-but-unmapped or undocumented areas"],
  "interpretation": "researcher notes, kept apart from facts" }
```
Rules: every screen and transition has >=1 evidence entry with exact locator. Never invent Back/hidden menus or screen text. If no honest image: `type:"missing"` (interface then cannot be complete). Reconstructions must be SVG drawn only from evidenced text/geometry and carry a visible "RECONSTRUCTION" banner inside the SVG.

## fragments/inventory/<id>.json: array of
`{"interface","url","local" (or null),"retrieved":"YYYY-MM-DD","media_type","bytes","sha256","version","status":"downloaded|link-only|failed|blocked","rights_access_note"}` (compute bytes/sha256 with sha256sum/stat on the real file).

## fragments/coverage/<id>.json
`{"id","dedup_key","machine_type","form","era","year","status":"discovered|partial|blocked|complete","depth_status","visual_status":"all-nodes|some-missing|none","screens":n,"transitions":n,"blockers":[],"next_steps":[]}`
`complete` only when full documented depth, labels, text/graphics, every node visual, and exact version provenance are all established. Be conservative; partial is honest.

## Conduct
Respect robots.txt and rate limits (>=2 s between requests to one host, no crawling/spidering, direct URLs of docs only). Keep our IP clean. Download only what rights permit; record rights notes. Never run downloaded code. Use `curl -sSL --max-time 120 -A "Mozilla/5.0 (research; contact wolf.arthur@gmail.com)"`. Use `pdftotext -layout`, `pdftoppm -r 110 -png -f N -l N` to read/crop pages for screenshots (files you create under your own asset dir). Final report to lead: short JSON-ish list of ids with status, counts, blockers (no dumps).

## Clarifications (from pilot)
- Use EXACTLY the interface id given in your assignment (dots become dashes: `fw3-x`).
- A source entry may add `"extra_local": ["sources/<id>/other.png"]` for additional files; every downloaded file still needs an inventory record.
- `year_basis` must cite a source in the corpus (S#+locator) or say "not established" with year `null`; do not use "general knowledge".
- To record "item exists in text but no layout shown", list it in the parent screen's `labels`/`features` and in `unknowns`; create a child screen with `image.type:"missing"` only if the source names that screen as a distinct screen.
- robots.txt: fetch and obey it per host. If a doc URL is disallowed, record inventory status `blocked`, do not fetch, look for an allowed official copy (e.g. GitHub repo docs, archive of the vendor's own PDF host) instead.
- Do not leave scratch in the project; scratch under /media/arthur/tmp/<task>/ with a .scratch-reaper file.
