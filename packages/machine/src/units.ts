import type { Result } from '@smoothie-control/contracts';
import { failure } from './diagnostics';
/** Explicit dimension-aware conversion, with no controller modal changes. */
export function convert_unit(value: number, from: string, to: string): Result<number> {
  if (!Number.isFinite(value)) return failure('out_of_range', 'Nonfinite physical value');
  if (from === to) return { ok: true, value };
  const length: Readonly<Record<string, number>> = { mm: 1, cm: 10, m: 1000, in: 25.4 };
  const rate: Readonly<Record<string, number>> = { 'mm/min': 1, 'mm/s': 60, 'in/min': 25.4 };
  const table = from in length && to in length ? length : from in rate && to in rate ? rate : undefined;
  const a = table?.[from]; const b = table?.[to];
  if (a === undefined || b === undefined) return failure('invalid_unit', 'Units have incompatible or unsupported dimensions');
  const converted = value * a / b;
  return Number.isFinite(converted) ? { ok: true, value: converted } : failure('out_of_range', 'Converted value overflow');
}
