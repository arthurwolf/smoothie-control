import type { Result, ScError } from '@smoothie-control/contracts';
/** Errors never retain controller text, console commands, URLs or host grants. */
export function failure<T>(code: string, message: string, retryable = false): Result<T> {
  return { ok: false, error: { code, message, retryable } };
}
/** Bounded stable diagnostic without raw source data. */
export function machine_error(code: string, message: string): ScError {
  return { code, message: message.slice(0, 240), retryable: false };
}
/** Freeze a new ownership tree; do not freeze caller-owned objects. */
export function immutable<T>(value: T): T {
  if (value !== null && typeof value === 'object') {
    for (const child of Object.values(value)) immutable(child);
    Object.freeze(value);
  }
  return value;
}
