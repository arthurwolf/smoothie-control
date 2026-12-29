import { normalize_content_path } from '@smoothie-control/core';
import type { Result } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import { bounded_stream, type PackageSource } from './source';
/** URL construction encodes each literal path segment; percent sequences are not decoded. */
export function package_url(base: URL, path: string): Result<URL> {
 const normalized = normalize_content_path(path); if (!normalized.ok) return normalized;
 const url = new URL(normalized.value.split('/').map(encodeURIComponent).join('/'), base);
 if (url.origin !== base.origin || !url.pathname.startsWith(base.pathname)) return failure('package_root', 'Package URL escaped its root.', false);
 return success(url);
}
/** No directory listing over HTTP: only package.yaml is listed; the content store reads other files on demand. */
export function http_package_source(input: { base: URL; fetch: typeof fetch; origin: string; max_ms: number }): Result<PackageSource> {
 if (!['http:', 'https:'].includes(input.base.protocol) || input.base.username || input.base.password || input.base.search || input.base.hash) return failure('invalid_url', 'Choose an HTTP(S) package directory without credentials or query.', false);
 if (!input.base.pathname.endsWith('/')) return failure('package_root', 'Package directory URL must end with a slash.', false);
 if (input.origin.startsWith('https:') && input.base.protocol !== 'https:') return failure('mixed_content', 'An HTTPS page cannot fetch this HTTP package.', false);
 const active = new Set<AbortController>(); let disposed = false;
 return success({ label: input.base.origin, inventory:'partial', independent_reads:true, async paths() { return success(['package.yaml']); }, async read(path, max_bytes, signal) {
  if (disposed || signal.aborted) return failure('cancelled', 'HTTP package source closed.');
  if (!Number.isSafeInteger(max_bytes) || max_bytes < 0) return failure('invalid_limit', 'Invalid byte limit.', false);
  const url = package_url(input.base, path); if (!url.ok) return url;
  const controller = new AbortController(); active.add(controller); const abort = (): void => controller.abort(); signal.addEventListener('abort', abort, { once: true });
  const timer = setTimeout(abort, input.max_ms);
  try {
   const response = await input.fetch(url.value, { signal: controller.signal, credentials: 'omit', mode: 'cors', redirect: 'error', cache: 'no-store' });
   const length = Number(response.headers.get('content-length'));
   const invalid = !response.ok || response.type === 'opaque';
   if (controller.signal.aborted || invalid || (Number.isFinite(length) && length > max_bytes)) {
    // Drop a rejected payload before it can consume the rest of the transfer.
    void response.body?.cancel().catch(() => undefined);
    if (controller.signal.aborted) return failure('cancelled', 'HTTP package request retired.');
    if (invalid) return failure('package_http', `Package server returned HTTP ${response.status}.`);
    return failure('byte_limit', 'HTTP package file exceeds the requested limit.', false);
   }
   return await bounded_stream(response.body, max_bytes, controller.signal);
  } catch (error) { return { ok: false, error: boundary_error(error, 'Fetch package; check server origin policy') }; }
  finally { clearTimeout(timer); signal.removeEventListener('abort', abort); active.delete(controller); }
 }, dispose() { disposed = true; for (const controller of active) controller.abort(); active.clear(); } });
}
