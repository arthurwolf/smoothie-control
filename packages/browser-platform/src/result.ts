import type { Result, ScError } from '@smoothie-control/contracts';
/** Translate adapter failures without leaking arbitrary exception payloads. */
export function failure(code: string, message: string, retryable = true): Result<never> { return { ok: false, error: { code, message, retryable } }; }
/** Construct successful portable results. */
export function success<T>(value: T): Result<T> { return { ok: true, value }; }
/** Bound diagnostic exceptions to a safe human-readable classification. */
export function boundary_error(error: unknown, operation: string): ScError {
 const name = error instanceof Error ? error.name : 'UnknownError';
 const code = name === 'QuotaExceededError' ? 'storage_quota' : name === 'AbortError' ? 'cancelled' : name === 'NotAllowedError' ? 'permission_denied' : 'adapter_failure';
 return { code, message: `${operation}: ${name}. Retry explicitly after checking permission, storage or connection settings.`, retryable: true };
}
