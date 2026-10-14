import type { Result } from '@smoothie-control/contracts';
import { failure } from './diagnostics';
export interface BoardPath { readonly relative: string; readonly absolute: string }
/** M23 concatenates /sd/ with its argument. No escaping/quoting is invented. */
export function board_path(path: string, max_bytes = 120, generation: 'v1'|'v2'|'unknown' = 'unknown'): Result<BoardPath> {
  const relative = path.startsWith('/sd/') ? path.slice(4) : path;
  if (!relative || relative.length > max_bytes || !/^[A-Za-z0-9_. \-/]+$/.test(relative) || relative.startsWith(' ') || relative.endsWith(' ') || relative.includes(' -') || generation === 'v1' && /[GM]/.test(relative)) return failure('unrepresentable_path', 'Board path requires lossless ASCII path without command delimiters, ambiguous option text or V1 G/M splitting');
  const segments = relative.split('/');
  if (segments.length > 16 || segments.some(part => !part || part === '.' || part === '..')) return failure('unrepresentable_path', 'Invalid board path segment or depth');
  return { ok: true, value: { relative, absolute: `/sd/${relative}` } };
}
