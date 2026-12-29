/**
 * Snapshot mode (`?embed=1&snapshot=1`): the host keeps this page in a hidden frame and shows what it draws on the touch screen
 * of a machine's 3D panel. When the page changed (never more than twice a second) it is copied into an SVG `foreignObject`
 * together with the page's style rules, which the browser rasterises, and posted to the parent window as `control.frame`.
 * The host can pause the pictures with `control.snapshot` messages (`{ type: 'control.snapshot', active: false }`).
 *
 * Cost matters because this page shares its thread with the host's 3D scene: nothing is captured while nothing changed,
 * the style rules are read once and reused, and a picture is a single serialisation without per-element style lookups.
 */
const MIN_INTERVAL_MS = 500;
const OUT_WIDTH = 640;
/** The style rules are read again after this many pictures, in case the page added some. */
const REFRESH_RULES_EVERY = 40;

let rules_cache = '';
let rules_sheet_count = -1;
let rules_age = 0;

/** All style rules of the page as one string; sheets the browser does not let the page read are skipped. */
function page_rules(): string {
 if (rules_age < REFRESH_RULES_EVERY && rules_sheet_count === document.styleSheets.length && rules_cache !== '') { rules_age += 1; return rules_cache; }
 let text = '';
 for (const sheet of document.styleSheets) {
  try {
   for (const rule of sheet.cssRules) text += `${rule.cssText}\n`;
  } catch {
   // A cross-origin sheet cannot be read.
  }
 }
 rules_cache = text;
 rules_sheet_count = document.styleSheets.length;
 rules_age = 0;
 return text;
}

/** The page as a bitmap, `OUT_WIDTH` pixels wide, or null when the browser cannot draw it. */
let last_bytes = 0;
async function capture(): Promise<ImageBitmap | null> {
 const width = window.innerWidth;
 const height = window.innerHeight;
 if (width < 8 || height < 8) return null;
 const copy = document.documentElement.cloneNode(true) as HTMLElement;
 for (const node of copy.querySelectorAll('script,link,style,canvas')) node.remove();
 const head = copy.querySelector('head');
 const style = document.createElement('style');
 style.textContent = page_rules();
 if (head) head.replaceChildren(style); else copy.prepend(style);
 const xml = new XMLSerializer().serializeToString(copy);
 last_bytes = xml.length;
 const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="${width}" height="${height}"><foreignObject width="100%" height="100%">${xml}</foreignObject></svg>`;
 const image = new Image();
 image.src = `data:image/svg+xml;charset=utf-8,${encodeURIComponent(svg)}`;
 await image.decode();
 const canvas = document.createElement('canvas');
 canvas.width = OUT_WIDTH;
 canvas.height = Math.round((OUT_WIDTH * height) / width);
 canvas.getContext('2d')?.drawImage(image, 0, 0, canvas.width, canvas.height);
 return createImageBitmap(canvas);
}

/** Starts posting pictures to the host page: one capture at a time, only after a change, at most twice a second. */
export function start_snapshots(): () => void {
 if (window.parent === window) return () => undefined;
 let timer: number | undefined;
 let stopped = false;
 let is_busy = false;
 let is_dirty = true;
 let is_active = true;
 let last_at = 0;
 const debug = window as unknown as { __snapshot?: { ticks: number; sent: number; skipped: number; error: string; last_ms: number; total_ms: number; last_bytes: number } };
 debug.__snapshot ??= { ticks: 0, sent: 0, skipped: 0, error: '', last_ms: 0, total_ms: 0, last_bytes: 0 };
 /** Coalesce changes while a frame is pending or being encoded. */
 function schedule(): void {
  if (stopped || !is_active || is_busy || !is_dirty || timer !== undefined) return;
  const delay = Math.max(0, Math.ceil(last_at + MIN_INTERVAL_MS - performance.now()));
  timer = window.setTimeout(() => { timer = undefined; void tick(); }, delay);
 }
 const observer = new MutationObserver(() => { is_dirty = true; schedule(); });
 const on_message = (event: MessageEvent): void => {
  if (event.source !== window.parent) return;
  const data = event.data as { type?: unknown; active?: unknown } | null;
  if (data?.type !== 'control.snapshot') return;
  is_active = data.active !== false;
  if (is_active) {
   is_dirty = true;
   schedule();
  } else {
   window.clearTimeout(timer);
   timer = undefined;
  }
 };
 const tick = async (): Promise<void> => {
  const now = performance.now();
  if (stopped || !is_active || !is_dirty) return;
  if (now - last_at < MIN_INTERVAL_MS) { debug.__snapshot!.skipped += 1; schedule(); return; }
  is_busy = true;
  is_dirty = false;
  last_at = now;
  debug.__snapshot!.ticks += 1;
  try {
   const began = performance.now();
   const bitmap = await capture();
   if (stopped || !is_active) { bitmap?.close(); return; }
   debug.__snapshot!.last_ms = Math.round(performance.now() - began);
   debug.__snapshot!.total_ms += debug.__snapshot!.last_ms;
   debug.__snapshot!.last_bytes = last_bytes;
   if (bitmap !== null) { window.parent.postMessage({ type: 'control.frame', bitmap, width: bitmap.width, height: bitmap.height }, window.location.origin, [bitmap]); debug.__snapshot!.sent += 1; }
  } catch (error) {
   debug.__snapshot!.error = String(error);
   // A picture the browser cannot draw is skipped; the next change tries again.
  } finally {
   is_busy = false;
   schedule();
  }
 };
 observer.observe(document.documentElement, { subtree: true, childList: true, attributes: true, characterData: true });
 window.addEventListener('message', on_message);
 schedule();
 return () => {
  stopped = true;
  window.clearTimeout(timer);
  observer.disconnect();
  window.removeEventListener('message', on_message);
 };
}
