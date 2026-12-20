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
 const scalars = [...line];
 while (scalars.length > 0 && measure(scalars.join('').trimEnd() + ELLIPSIS) > max_width) scalars.pop();
 return scalars.join('').trimEnd() + ELLIPSIS;
}

/** Break, clamp and (optionally) ellipsize. `none` renders one line: line feeds do not break it (section 10.2). */
export function lay_out_text(text: string, options: TextLayoutOptions, measure: WidthMeasure): LaidOutText {
 const mode: TextBreakMode = options.wrap ?? 'legacy';
 const max_width = Math.max(0, options.max_width);
 const paragraphs = mode === 'none' ? [text.replace(/\r\n|\r|\n/gu, ' ')] : text.split(HARD_BREAK);
 const all = paragraphs.flatMap(paragraph => break_paragraph(paragraph, mode, max_width, measure));
 const limit = options.max_lines === undefined ? all.length : Math.max(1, Math.floor(options.max_lines));
 const visible = all.slice(0, limit);
 const truncated = visible.length < all.length;
 let lines = visible;
 if (options.overflow === 'ellipsis') {
  lines = visible.map((line, index) => {
   const is_last = index === visible.length - 1;
   if (truncated && is_last) return ellipsize(line, max_width, measure);
   // Width overflow of an unwrapped line (`none`, legacy, or a single scalar wider than the box).
   return measure(line) > max_width ? ellipsize(line, max_width, measure) : line;
  });
 }
 let widest = 0;
 for (const line of lines) widest = Math.max(widest, measure(line));
 return { lines, total_lines: all.length, widest };
}

/** What the scene renderer needs from the measurement port; undefined means "no canvas, use CSS wrapping". */
export interface TextLayoutPort {
 readonly layout_generation?: number;
 layout(text: string, font: { readonly size: number; readonly weight: number }, options: TextLayoutOptions): LaidOutText | undefined;
}
