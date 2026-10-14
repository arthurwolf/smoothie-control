import type { Result } from '@smoothie-control/contracts';
import { failure } from '../diagnostics';
/** Accept only finite bounded decimal protocol values, never Infinity/hex/coercion. */
export function parse_decimal(text: string): Result<number> {
  if (text.length > 32 || !/^[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d{1,2})?$/.test(text)) return failure('malformed_response', 'Invalid decimal field');
  const value = Number(text);
  return Number.isFinite(value) && Math.abs(value) <= 1e12
    ? { ok: true, value } : failure('out_of_range', 'Decimal field exceeds numeric range');
}
/** Exact decimal serialization with a bounded precision and no exponent grammar. */
export function format_decimal(value: number): Result<string> {
  if (!Number.isFinite(value) || Math.abs(value) > 1e9) return failure('out_of_range', 'Command value exceeds numeric range');
  // Identical portable rule: quantize magnitude to micro-units, half away from zero.
  const scaled = Math.floor(Math.abs(value)*1000000+0.5);
  const whole = Math.floor(scaled/1000000);
  const fraction = (scaled%1000000).toString().padStart(6,'0').replace(/0+$/,'');
  return {ok:true,value:`${value < 0 && scaled !== 0 ? '-' : ''}${whole}${fraction ? `.${fraction}` : ''}`};
}
/** Match explicitly named numeric fields; duplicates are rejected, not overwritten. */
export function numeric_fields(line: string): Result<ReadonlyMap<string,number>> {
  const values = new Map<string,number>(); let index = 0;
  while (index < line.length) {
    if (index > 0 && line[index-1] !== ' ' && line[index-1] !== '\t') { index++; continue; }
    const start = index;
    if (!/[A-Za-z]/.test(line[index] ?? '')) { index++; continue; }
    while (/[A-Za-z0-9_]/.test(line[index] ?? '')) index++;
    if (line[index] !== ':') { index = start+1; continue; }
    const name = line.slice(start,index++); while (line[index] === ' ' || line[index] === '\t') index++;
    const value_start = index; while (/[0-9+\-.eE]/.test(line[index] ?? '')) index++;
    if (index === value_start) continue;
    if (index < line.length && !/[ \t/]/.test(line[index] ?? '')) return failure('malformed_response','Invalid numeric delimiter');
    const parsed = parse_decimal(line.slice(value_start,index)); if (!parsed.ok) return parsed;
    if (values.has(name)) return failure('malformed_response','Duplicate numeric field');
    if (values.size >= 128) return failure('receive_overflow','Too many numeric fields');
    values.set(name,parsed.value);
  }
  return {ok:true,value:values};
}
