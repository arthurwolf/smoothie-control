"use strict";
// Panel research explorer. Data comes from data/bundle.js (window.PANEL_DATA) so it works from file://.
const DATA = window.PANEL_DATA || { index: [], graphs: [], counts: {} };
const $ = (id) => document.getElementById(id);
const CARD_W = 220, CARD_H = 172;

const state = { graph: null, pos: {}, tx: 0, ty: 0, scale: 1, sel: null };

function esc(s) { return String(s ?? "").replace(/[&<>"]/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c])); }

// ---------- machine list ----------
function render_counts() {
  const c = DATA.counts || {};
  $("counts").textContent = `${c.interfaces || 0} interfaces: ${c.complete || 0} complete, ${c.partial || 0} partial, ${c.blocked || 0} blocked, ${c.discovered || 0} discovered`;
}
function render_list() {
  const q = $("filter").value.trim().toLowerCase();
  const ul = $("machines");
  ul.innerHTML = "";
  for (const m of DATA.index) {
    if (q && !(`${m.title} ${m.machine_type} ${m.era} ${m.form}`).toLowerCase().includes(q)) continue;
    const li = document.createElement("li");
    li.dataset.id = m.id;
    if (state.graph && state.graph.id === m.id) li.className = "sel";
    const thumb = m.thumb ? `<img src="${esc(m.thumb)}" alt="${esc(m.title)} panel" loading="lazy">` : `<div class="noimg">no image</div>`;
    li.innerHTML = `${thumb}<div><div class="mt">${esc(m.title)}</div><div class="ms"><span class="badge st-${esc(m.status)}">${esc(m.status)}</span>${esc(m.machine_type)} · ${esc(m.form)} · ${esc(m.era)}</div></div>`;
    li.addEventListener("click", () => { select_machine(m.id); $("app").classList.remove("list-open"); });
    ul.appendChild(li);
  }
}

// ---------- layout: radial rings by BFS depth from the initial screen ----------
function layout(g) {
  const adj = {};
  for (const s of g.screens) adj[s.id] = [];
  for (const t of g.transitions) { adj[t.from]?.push(t.to); adj[t.to]?.push(t.from); }
  const level = { [g.initial_screen]: 0 };
  const queue = [g.initial_screen];
  while (queue.length) {
    const cur = queue.shift();
    for (const n of adj[cur] || []) if (!(n in level)) { level[n] = level[cur] + 1; queue.push(n); }
  }
  let max_level = Math.max(0, ...Object.values(level));
  for (const s of g.screens) if (!(s.id in level)) level[s.id] = ++max_level; // unreachable screens go to an outer ring
  const rings = {};
  for (const s of g.screens) (rings[level[s.id]] ||= []).push(s.id);
  const pos = {};
  let prev_r = 0;
  for (const [lv, ids] of Object.entries(rings)) {
    const k = Number(lv);
    if (k === 0) { pos[ids[0]] = { x: 0, y: 0 }; continue; }
    const min_r = (ids.length * (CARD_W + 80)) / (2 * Math.PI);
    const r = Math.max(prev_r + 330, min_r);
    prev_r = r;
    ids.forEach((id, i) => {
      const a = -Math.PI / 2 + (2 * Math.PI * i) / ids.length + (k % 2 ? 0 : Math.PI / ids.length);
      pos[id] = { x: Math.cos(a) * r, y: Math.sin(a) * r };
    });
  }
  return pos;
}

// ---------- graph rendering ----------
function image_html(s) {
  const im = s.image || { type: "missing" };
  if (im.type === "missing" || !im.src) return `<div class="miss">No image — missing visual (not fabricated)</div>`;
  const tag = im.type === "reconstruction" ? `<span class="tag">RECONSTRUCTION</span>` : "";
  return `${tag}<img src="${esc(im.src)}" alt="${esc(im.alt || s.title)}" loading="lazy">`;
}
function clip_to_rect(c, toward, hw, hh) {
  const dx = toward.x - c.x, dy = toward.y - c.y;
  if (!dx && !dy) return c;
  const k = Math.min(dx ? hw / Math.abs(dx) : Infinity, dy ? hh / Math.abs(dy) : Infinity);
  return { x: c.x + dx * k, y: c.y + dy * k };
}
function short_label(a) { a = String(a || "?"); return a.length > 9 ? a.slice(0, 8) + "…" : a; }

function select_machine(id) {
  const g = DATA.graphs.find((x) => x.id === id);
  if (!g) return;
  state.graph = g;
  state.sel = null;
  state.pos = layout(g);
  $("machine-title").textContent = g.title;
  render_list();
  const half_w = CARD_W / 2, half_h = CARD_H / 2;
  const nodes = $("nodes");
  nodes.innerHTML = "";
  for (const s of g.screens) {
    const p = state.pos[s.id];
    const d = document.createElement("div");
    d.className = "card" + (s.id === g.initial_screen ? " home" : "");
    d.dataset.id = s.id;
    d.style.left = p.x - half_w + "px";
    d.style.top = p.y - half_h + "px";
    d.innerHTML = `<div class="ct" title="${esc(s.title)}">${esc(s.title)}</div><div class="im">${image_html(s)}</div><div class="cm">${esc(s.kind)} · depth ${esc(s.depth)}</div>`;
    d.addEventListener("click", (e) => { if (e.target.tagName === "IMG" && d.classList.contains("sel")) open_image(s.image, s.title); select(`s:${s.id}`); });
    nodes.appendChild(d);
  }
  // edges
  const svg = $("edges");
  const NS = "http://www.w3.org/2000/svg";
  svg.innerHTML = `<defs><marker id="ah" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="8" markerHeight="8" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 z" fill="#4fb3ff"/></marker><marker id="ahr" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="8" markerHeight="8" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 z" fill="#f0a04b"/></marker></defs>`;
  const pair_count = {};
  g.transitions.forEach((t) => { const k = [t.from, t.to].sort().join("|"); pair_count[k] = (pair_count[k] || 0) + 1; });
  const pair_seen = {};
  for (const t of g.transitions) {
    const a = state.pos[t.from], b = state.pos[t.to];
    if (!a || !b) continue;
    const key = [t.from, t.to].sort().join("|");
    const n = pair_count[key], i = (pair_seen[key] = (pair_seen[key] || 0) + 1) - 1;
    const sign = t.from < t.to ? 1 : -1;
    const off = t.from === t.to ? 0 : (n > 1 ? (i - (n - 1) / 2) * 60 * sign : 0);
    const mx = (a.x + b.x) / 2, my = (a.y + b.y) / 2;
    const len = Math.hypot(b.x - a.x, b.y - a.y) || 1;
    const cx = mx + (-(b.y - a.y) / len) * off, cy = my + ((b.x - a.x) / len) * off;
    let p0 = clip_to_rect(a, { x: cx, y: cy }, half_w, half_h), p1 = clip_to_rect(b, { x: cx, y: cy }, half_w + 4, half_h + 4);
    let path;
    if (t.from === t.to) {
      path = `M${a.x + half_w},${a.y - 20} c 70,-50 70,50 0,40`; p1 = { x: a.x + half_w, y: a.y + 20 };
    } else path = `M${p0.x},${p0.y} Q${cx},${cy} ${p1.x},${p1.y}`;
    const ret = t.type === "return";
    const el = document.createElementNS(NS, "path");
    el.setAttribute("d", path);
    el.setAttribute("class", "edge-path" + (ret ? " ret" : t.type === "lateral" ? " lat" : ""));
    el.setAttribute("marker-end", ret ? "url(#ahr)" : "url(#ah)");
    svg.appendChild(el);
    const bx = 0.25 * p0.x + 0.5 * cx + 0.25 * p1.x, by = 0.25 * p0.y + 0.5 * cy + 0.25 * p1.y;
    const gr = document.createElementNS(NS, "g");
    gr.setAttribute("class", "act" + (ret ? " ret" : ""));
    gr.dataset.id = t.id;
    gr.setAttribute("transform", `translate(${t.from === t.to ? a.x + half_w + 60 : bx},${t.from === t.to ? a.y : by})`);
    gr.innerHTML = `<title>${esc(t.action)}</title><circle r="21"></circle><text>${esc(short_label(t.action))}</text>`;
    gr.addEventListener("click", (e) => { e.stopPropagation(); select(`t:${t.id}`); });
    svg.appendChild(gr);
  }
  svg.setAttribute("width", 1); svg.setAttribute("height", 1);
  show_details(null);
  fit();
}

// ---------- details ----------
function src_links(g, ev) {
  return (ev || []).map((e) => {
    const s = (g.sources || []).find((x) => x.id === e.source) || {};
    const local = s.local ? `<a href="${esc(s.local)}" target="_blank" rel="noopener">local copy</a>` : "no local copy";
    const web = s.url ? ` · <a href="${esc(s.url)}" target="_blank" rel="noopener">original URL</a>` : "";
    return `<li><strong>${esc(e.source)}</strong> ${esc(s.title || "")} ${esc(s.version ? "(" + s.version + ")" : "")} — <em>${esc(e.locator)}</em>${e.quote ? ` — “${esc(e.quote)}”` : ""} · ${local}${web}</li>`;
  }).join("") || "<li class='muted'>no evidence recorded</li>";
}
function list_html(arr) { return arr && arr.length ? `<ul>${arr.map((x) => `<li>${esc(x)}</li>`).join("")}</ul>` : `<span class="muted">none recorded</span>`; }

function select(key) {
  state.sel = key;
  document.querySelectorAll(".card.sel,.act.sel").forEach((n) => n.classList.remove("sel"));
  const [kind, id] = key.split(/:(.*)/s);
  if (kind === "s") document.querySelector(`.card[data-id="${CSS.escape(id)}"]`)?.classList.add("sel");
  else document.querySelector(`.act[data-id="${CSS.escape(id)}"]`)?.classList.add("sel");
  show_details(key);
}
function show_details(key) {
  const g = state.graph, box = $("details");
  if (!g) return;
  if (!key) {
    const idn = g.identity || {};
    box.innerHTML = `<h2>${esc(g.title)}</h2><div class="muted">Machine: ${esc(idn.machine)} · Controller: ${esc(idn.controller)} · Software: ${esc(idn.software_firmware)} · Version: ${esc(idn.version)} · Year: ${esc(idn.year)} (${esc(idn.year_basis)})</div><h3>Open questions</h3>${list_html(g.unknowns)}<h3>Researcher interpretation (not source fact)</h3><p>${esc(g.interpretation || "")}</p>`;
    return;
  }
  const [kind, id] = key.split(/:(.*)/s);
  if (kind === "s") {
    const s = g.screens.find((x) => x.id === id);
    const im = s.image || {};
    const img = im.src && im.type !== "missing" ? `<img class="thumbimg" src="${esc(im.src)}" alt="${esc(im.alt || s.title)}" data-full="1"> <span class="muted">${esc(im.type)}${im.note ? " — " + esc(im.note) : ""}</span>` : `<span class="muted">Missing visual</span>`;
    const outgoing = g.transitions.filter((t) => t.from === id).map((t) => `${t.action} → ${(g.screens.find((x) => x.id === t.to) || {}).title} (${t.type})`);
    box.innerHTML = `<h2>${esc(s.title)}</h2><div class="muted">${esc(s.kind)} · depth ${esc(s.depth)} ${s.conditions ? "· conditions: " + esc(s.conditions) : ""}</div><div>${img}</div><h3>Visible labels</h3>${list_html(s.labels)}<h3>Features</h3>${list_html(s.features)}<h3>Actions leaving this screen</h3>${list_html(outgoing)}<h3>Evidence</h3><ul>${src_links(g, s.evidence)}</ul>`;
    box.querySelector("img[data-full]")?.addEventListener("click", () => open_image(im, s.title));
  } else {
    const t = g.transitions.find((x) => x.id === id);
    const nm = (i) => (g.screens.find((x) => x.id === i) || {}).title;
    box.innerHTML = `<h2>Action: ${esc(t.action)}</h2><div class="muted">${esc(nm(t.from))} → ${esc(nm(t.to))} · ${esc(t.type)} · input: ${esc(t.input)} ${t.conditions ? "· conditions: " + esc(t.conditions) : ""}</div><h3>Evidence</h3><ul>${src_links(g, t.evidence)}</ul>`;
  }
}

// ---------- image dialog ----------
function open_image(im, title) {
  if (!im || !im.src) return;
  $("dialog-img").src = im.src;
  $("dialog-img").alt = im.alt || title;
  $("dialog-cap").textContent = `${title} — ${im.type}${im.locator ? " — " + im.locator : ""}${im.note ? " — " + im.note : ""}`;
  $("image-dialog").showModal();
}
$("dialog-img").addEventListener("click", () => $("image-dialog").close());
$("image-dialog").addEventListener("click", (e) => { if (e.target === $("image-dialog")) $("image-dialog").close(); });

// ---------- pan / zoom ----------
function apply() { $("world").style.transform = `translate(${state.tx}px,${state.ty}px) scale(${state.scale})`; }
function fit() {
  const g = state.graph, vp = $("viewport");
  if (!g) return;
  let minx = Infinity, miny = Infinity, maxx = -Infinity, maxy = -Infinity;
  for (const id in state.pos) { const p = state.pos[id]; minx = Math.min(minx, p.x - CARD_W / 2 - 40); maxx = Math.max(maxx, p.x + CARD_W / 2 + 40); miny = Math.min(miny, p.y - CARD_H / 2 - 40); maxy = Math.max(maxy, p.y + CARD_H / 2 + 40); }
  const w = maxx - minx, h = maxy - miny;
  state.scale = Math.min(vp.clientWidth / w, vp.clientHeight / h, 1.2);
  state.tx = vp.clientWidth / 2 - ((minx + maxx) / 2) * state.scale;
  state.ty = vp.clientHeight / 2 - ((miny + maxy) / 2) * state.scale;
  apply();
}
function zoom_at(cx, cy, factor) {
  const ns = Math.min(4, Math.max(0.05, state.scale * factor));
  const k = ns / state.scale;
  state.tx = cx - (cx - state.tx) * k; state.ty = cy - (cy - state.ty) * k; state.scale = ns; apply();
}
const vp = $("viewport");
vp.addEventListener("wheel", (e) => { e.preventDefault(); const r = vp.getBoundingClientRect(); zoom_at(e.clientX - r.left, e.clientY - r.top, e.deltaY < 0 ? 1.12 : 1 / 1.12); }, { passive: false });
const pointers = new Map();
let pinch_d = 0, moved = 0;
vp.addEventListener("pointerdown", (e) => { pointers.set(e.pointerId, { x: e.clientX, y: e.clientY }); moved = 0; vp.classList.add("drag"); if (pointers.size === 2) { const [a, b] = [...pointers.values()]; pinch_d = Math.hypot(a.x - b.x, a.y - b.y); } });
vp.addEventListener("pointermove", (e) => {
  const p = pointers.get(e.pointerId); if (!p) return;
  if (pointers.size === 1) { state.tx += e.clientX - p.x; state.ty += e.clientY - p.y; moved += Math.abs(e.clientX - p.x) + Math.abs(e.clientY - p.y); p.x = e.clientX; p.y = e.clientY; apply(); }
  else if (pointers.size === 2) {
    p.x = e.clientX; p.y = e.clientY;
    const [a, b] = [...pointers.values()]; const d = Math.hypot(a.x - b.x, a.y - b.y);
    const r = vp.getBoundingClientRect();
    if (pinch_d) zoom_at((a.x + b.x) / 2 - r.left, (a.y + b.y) / 2 - r.top, d / pinch_d);
    pinch_d = d;
  }
});
const end = (e) => { pointers.delete(e.pointerId); if (!pointers.size) vp.classList.remove("drag"); pinch_d = 0; };
vp.addEventListener("pointerup", end); vp.addEventListener("pointercancel", end);
vp.addEventListener("keydown", (e) => {
  const step = 60;
  if (e.key === "+" || e.key === "=") zoom_at(vp.clientWidth / 2, vp.clientHeight / 2, 1.2);
  else if (e.key === "-") zoom_at(vp.clientWidth / 2, vp.clientHeight / 2, 1 / 1.2);
  else if (e.key === "0") fit();
  else if (e.key === "ArrowLeft") { state.tx += step; apply(); } else if (e.key === "ArrowRight") { state.tx -= step; apply(); }
  else if (e.key === "ArrowUp") { state.ty += step; apply(); } else if (e.key === "ArrowDown") { state.ty -= step; apply(); }
});
$("zoom-in").onclick = () => zoom_at(vp.clientWidth / 2, vp.clientHeight / 2, 1.25);
$("zoom-out").onclick = () => zoom_at(vp.clientWidth / 2, vp.clientHeight / 2, 0.8);
$("fit").onclick = fit;
$("reset").onclick = () => { state.scale = 1; const p = state.pos[state.graph?.initial_screen] || { x: 0, y: 0 }; state.tx = vp.clientWidth / 2 - p.x; state.ty = vp.clientHeight / 2 - p.y; apply(); };
$("toggle-list").onclick = () => $("app").classList.toggle("list-open");
$("filter").addEventListener("input", render_list);
window.addEventListener("resize", () => { if (state.graph) fit(); });

render_counts();
render_list();
if (DATA.index.length) select_machine(new URLSearchParams(location.search).get("id") || DATA.index[0].id);
