// Documentation screenshots: authored shot files (docs/ui-manual/shots/<kind>.yaml) and the gallery section the
// manual page of each library kind shows. A shot is only shown when its rendered PNG exists, so the manual never
// links an image that was not produced by the remote renderer (docs/ui-manual/tools/shots).
import { existsSync, readFileSync } from "node:fs";
import { emit_yaml, parse_yaml } from "./yaml_io.ts";
import type { JsonValue } from "./types.ts";

const MANUAL = new URL("../../../docs/ui-manual/", import.meta.url).pathname;
export const SHOT_DIR = `${MANUAL}shots/`;
export const SHOT_IMAGE_DIR = `${MANUAL}assets/component-shots/`;

export const SHOT_THEMES = ["light", "cyberpunk-dark", "blueprint-dark", "material-dark", "retro", "roobot", "roobot-dark", "botify", "verre", "vector-defense"] as const;

/** One interaction applied after the screen loaded and before the picture is taken. */
export type ShotStep =
  | { readonly tap: string }
  | { readonly focus: string }
  | { readonly adjust: number }
  | { readonly wait_ms: number };

export interface Shot {
  readonly id: string;
  readonly title: string;
  readonly caption: string;
  readonly theme: (typeof SHOT_THEMES)[number];
  readonly viewport: { readonly width: number; readonly height: number; readonly shape: "rect" | "round" };
  readonly state_defaults?: Record<string, JsonValue>;
  /** Layout of the screen's root column; defaults to padding 12 and gap 10. */
  readonly container?: Record<string, JsonValue>;
  readonly content: readonly Record<string, JsonValue>[];
  readonly after: readonly ShotStep[];
}

export interface ShotFile { readonly kind: string; readonly shots: readonly Shot[]; readonly issues: readonly string[] }

const is_object = (value: unknown): value is Record<string, JsonValue> => typeof value === "object" && value !== null && !Array.isArray(value);

/** Parses and shape-checks one shot file; problems are returned, never thrown, so one bad file cannot hide the others. */
export function parse_shot_file(kind: string, text: string): ShotFile {
  const issues: string[] = [];
  let raw: JsonValue;
  try { raw = parse_yaml(text); } catch (error) { return { kind, shots: [], issues: [`yaml: ${(error as Error).message}`] }; }
  if (!is_object(raw) || !Array.isArray(raw.shots)) return { kind, shots: [], issues: ["top level must be a map with a `shots` list"] };
  if (raw.kind !== kind) issues.push(`kind must be ${kind}`);
  const shots: Shot[] = [];
  const seen = new Set<string>();
  raw.shots.forEach((item, index) => {
    const where = `shots[${index}]`;
    if (!is_object(item)) { issues.push(`${where}: must be a map`); return; }
    const id = item.id;
    if (typeof id !== "string" || !/^[a-z][a-z0-9_]{1,40}$/.test(id)) { issues.push(`${where}: id must be snake_case`); return; }
    if (seen.has(id)) issues.push(`${where}: duplicate id ${id}`);
    seen.add(id);
    if (typeof item.title !== "string" || item.title.length < 3) issues.push(`${id}: title is required`);
    if (typeof item.caption !== "string" || item.caption.length < 10) issues.push(`${id}: caption is required (one or two sentences)`);
    const theme = item.theme ?? "light";
    if (!SHOT_THEMES.includes(theme as never)) issues.push(`${id}: theme must be one of ${SHOT_THEMES.join(", ")}`);
    const viewport = is_object(item.viewport) ? item.viewport : {};
    const width = Number(viewport.width ?? 420), height = Number(viewport.height ?? 260);
    const shape = viewport.shape === "round" ? "round" : "rect";
    if (!(width >= 120 && width <= 900 && height >= 80 && height <= 700)) issues.push(`${id}: viewport must be 120..900 x 80..700`);
    if (!Array.isArray(item.content) || item.content.length === 0 || !item.content.every(is_object)) { issues.push(`${id}: content must be a non-empty list of nodes`); return; }
    const after = Array.isArray(item.after) ? item.after : [];
    if (!after.every(step => is_object(step) && ["tap", "focus", "adjust", "wait_ms"].some(key => key in step))) issues.push(`${id}: after steps must be tap, focus, adjust or wait_ms`);
    shots.push({
      id, title: String(item.title ?? ""), caption: String(item.caption ?? ""), theme: theme as Shot["theme"],
      viewport: { width, height, shape },
      ...(is_object(item.state_defaults) ? { state_defaults: item.state_defaults } : {}),
      ...(is_object(item.container) ? { container: item.container } : {}),
      content: item.content as Record<string, JsonValue>[], after: after as ShotStep[],
    });
  });
  if (shots.length === 0 && issues.length === 0) issues.push("no shots");
  return { kind, shots, issues };
}

export function load_shot_file(kind: string): ShotFile | undefined {
  const path = `${SHOT_DIR}${kind}.yaml`;
  return existsSync(path) ? parse_shot_file(kind, readFileSync(path, "utf8")) : undefined;
}

/** The complete screen a shot is rendered from (also what the validator decodes). */
export function shot_screen(shot: Shot): JsonValue {
  return {
    schema_version: "0.1",
    id: `shot_${shot.id}`,
    ...(shot.state_defaults ? { state_defaults: shot.state_defaults } : {}),
    root: { id: "root", kind: "container", layout: { direction: "column", padding: 12, gap: 10, ...(shot.container ?? {}) }, children: shot.content as unknown as JsonValue },
  } as JsonValue;
}

/** The source the manual prints beside the picture: exactly what the author wrote, nothing generated. */
export function shot_source(shot: Shot): string {
  const body: Record<string, JsonValue> = {};
  if (shot.state_defaults) body.state_defaults = shot.state_defaults;
  if (shot.container) body.container = shot.container;
  body.content = shot.content as unknown as JsonValue;
  if (shot.after.length > 0) body.after = shot.after as unknown as JsonValue;
  return emit_yaml(body as JsonValue).trimEnd();
}

const escape_html = (text: string) => text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");

export const shot_image_path = (kind: string, id: string) => `${SHOT_IMAGE_DIR}${kind}/${id}.png`;

/** Markdown/HTML lines of the "Screenshots" section, or an empty list when no shot has a rendered picture yet. */
export function gallery_lines(kind: string): string[] {
  const file = load_shot_file(kind);
  if (!file) return [];
  const shown = file.shots.filter(shot => existsSync(shot_image_path(kind, shot.id)));
  if (shown.length === 0) return [];
  const out: string[] = ["## Screenshots", "", `${shown.length} pictures of the real web renderer, each with the YAML it was made from. They show the ${"`" + kind + "`"} component with different settings, themes, panel shapes and neighbours.`, ""];
  out.push("{% endraw %}", '<div class="shot-list">');
  for (const shot of shown) {
    const src = `{{ '/assets/component-shots/${kind}/${shot.id}.png' | relative_url }}`;
    out.push(
      `<section class="shot" id="shot-${shot.id}">`,
      `<figure class="shot-image"><img src="${src}" alt="${escape_html(shot.title)}: ${escape_html(shot.caption)}" loading="lazy" width="${shot.viewport.width + 88}" height="${shot.viewport.height + 88}"><figcaption>${escape_html(shot.theme)} theme, ${shot.viewport.width} x ${shot.viewport.height}${shot.viewport.shape === "round" ? " round panel" : " panel"}</figcaption></figure>`,
      `<div class="shot-code"><h3>${escape_html(shot.title)}</h3><p>${escape_html(shot.caption)}</p><pre><code class="language-yaml">${escape_html(shot_source(shot))}</code></pre></div>`,
      "</section>",
    );
  }
  out.push("</div>", "{% raw %}", "");
  return out;
}
