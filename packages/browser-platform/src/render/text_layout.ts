/**
 * One text-breaking algorithm for the browser host (components-v0.1 sections 10.2 and 10.13). The measurement port asks it
 * for line counts and the scene renderer asks it for the lines to paint, so layout and paint can never disagree. It is
 * pure: the host supplies `measure_width`, which makes it testable without a canvas.
 */
export type TextWrapMode = 'none' | 'word' | 'char';
/** `legacy` is the pre-Wave-6 behavior of a node without a `wrap` field; it keeps older screens byte-identical. */
export type TextBreakMode = TextWrapMode | 'legacy';
export type TextOverflow = 'clip' | 'ellipsis';
export type WidthMeasure = (text: string) => number;

export interface TextLayoutOptions {
 readonly wrap?: TextWrapMode;
 readonly max_width: number;
 readonly max_lines?: number;
 readonly overflow?: TextOverflow;
}
export interface LaidOutText {
 /** Lines to paint, after `max_lines` and the ellipsis. */
 readonly lines: readonly string[];
 /** Lines the text needs at this width before `max_lines` (reported to the core as `TextMetrics.lines`). */
 readonly total_lines: number;
 /** Width of the widest painted line. */
 readonly widest: number;
}

export const ELLIPSIS = '...';
const HARD_BREAK = /\r\n|\r|\n/u;

/** Break one paragraph (no line feeds) at the requested width. Every returned line is non-wrapping text. */
function break_paragraph(paragraph: string, mode: TextBreakMode, max_width: number, measure: WidthMeasure): string[] {
 if (mode === 'none') return [paragraph];
 const lines: string[] = [];
 let line = '';
 if (mode === 'char') {
  for (const scalar of paragraph) {
   if (line && measure(line + scalar) > max_width) { lines.push(line); line = ''; }
   line += scalar;
  }
  lines.push(line);
  return lines;
 }
 if (mode === 'legacy') {
  // The original algorithm: whitespace tokens stay attached to the line they end, an over-long token splits by scalar.
  for (const token of paragraph.split(/(\s+)/u)) {
   if (line && measure(line + token) > max_width) { lines.push(line); line = ''; }
   if (measure(token) > max_width && max_width > 0) {
    for (const scalar of token) {
     if (line && measure(line + scalar) > max_width) { lines.push(line); line = ''; }
     line += scalar;
    }
   } else line += token;
  }
  lines.push(line);
  return lines;
 }
 // word: greedy; the whitespace run at a break is consumed, a word wider than the width breaks by scalar.
 let pending_space = '';
 const place = (word: string): void => {
  if (measure(word) <= max_width) { line = word; return; }
  for (const scalar of word) {
   if (line && measure(line + scalar) > max_width) { lines.push(line); line = ''; }
   line += scalar;
  }
 };
 for (const token of paragraph.split(/(\s+)/u)) {
  if (token === '') continue;
  if (/^\s+$/u.test(token)) { pending_space = token; continue; }
  if (line === '') {
   // Start of a paragraph keeps its indent when it fits; after a break `pending_space` is already empty.
   place(pending_space && measure(pending_space + token) <= max_width ? pending_space + token : token);
   pending_space = '';
   continue;
  }
  const candidate = line + pending_space + token;
  pending_space = '';
  if (measure(candidate) <= max_width) { line = candidate; continue; }
  lines.push(line); line = '';
  place(token);
 }
 lines.push(line);
 return lines;
}

/** Trim `line` from the end until `line...` fits, always returning a line that ends in the ellipsis. */
export function ellipsize(line: string, max_width: number, measure: WidthMeasure): string {
 // Font shaping can make adjacent prefixes non-monotonic. Keep exact reverse
 // search, but slice at scalar boundaries instead of rebuilding each prefix.
 let prefix = line.trimEnd();
 while (prefix.length) {
  const candidate = prefix + ELLIPSIS;
  if (measure(candidate) <= max_width) return candidate;
  const pair = (prefix.codePointAt(prefix.length - 2) ?? 0) > 0xffff;
  prefix = prefix.slice(0, pair ? -2 : -1).trimEnd();
 }
 return ELLIPSIS;
}

/** Break, clamp and (optionally) ellipsize. `none` renders one line: line feeds do not break it (section 10.2). */
export function lay_out_text(text: string, options: TextLayoutOptions, measure: WidthMeasure): LaidOutText {
 const mode: TextBreakMode = options.wrap ?? 'legacy';
 const max_width = Math.max(0, options.max_width);
 if (mode === 'none') {
  const line = HARD_BREAK.test(text) ? text.replace(/\r\n|\r|\n/gu, ' ') : text;
  const width = measure(line);
  if (options.overflow === 'ellipsis' && width > max_width) {
   const shortened = ellipsize(line, max_width, measure);
   return { lines: [shortened], total_lines: 1, widest: measure(shortened) };
  }
  return { lines: [line], total_lines: 1, widest: width };
 }

 const limit = options.max_lines === undefined ? Infinity : Math.max(1, Math.floor(options.max_lines));
 const lines: string[] = [];
 let total_lines = 0;
 for (const paragraph of text.split(HARD_BREAK)) {
  const broken = break_paragraph(paragraph, mode, max_width, measure);
  total_lines += broken.length;
  for (let i = 0; i < broken.length && lines.length < limit; ++i) lines.push(broken[i]!);
 }
 let widest = 0;
 for (let index = 0; index < lines.length; ++index) {
  const line = lines[index]!;
  let width = measure(line);
  const truncated = total_lines > lines.length && index === lines.length - 1;
  if (options.overflow === 'ellipsis' && (truncated || width > max_width)) {
   const shortened = ellipsize(line, max_width, measure);
   lines[index] = shortened;
   width = measure(shortened);
  }
  widest = Math.max(widest, width);
 }
 return { lines, total_lines, widest };
}

/** What the scene renderer needs from the measurement port; undefined means "no canvas, use CSS wrapping". */
export interface TextLayoutPort {
 readonly layout_generation?: number;
 layout(text: string, font: { readonly size: number; readonly weight: number }, options: TextLayoutOptions): LaidOutText | undefined;
}
