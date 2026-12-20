import type { JsonValue, Result } from '@smoothie-control/contracts';
import { board_path } from './board_paths';
import { failure } from './diagnostics';
export interface JobEntry { readonly path:string;readonly bytes?:string;readonly kind:'directory'|'unknown';readonly selectable:boolean }
/** Selected M20 dialects print a bare name, not a name/size pair. Spaces and UTF-8 remain exact identity. */
export function parse_job_entry(line: string, generation: 'v1'|'v2'): Result<JobEntry> {
  if (!line || line.length > 120 || new TextEncoder().encode(line).length > 120 || /[\x00-\x1f\x7f\\]/.test(line) || line === '.' || line === '..' || line.startsWith('Could not open directory ') || line === 'aborted') return failure('malformed_response','Invalid board listing entry');
  const directory = line.endsWith('/'); const name = directory ? line.slice(0,-1) : line;
  if (!name || name.includes('/')) return failure('malformed_response','Root listing entry is not a single filename');
  const selectable = !directory && board_path(name,120,generation).ok;
  return {ok:true,value:{path:`/sd/${name}`,kind:directory?'directory':'unknown',selectable}};
}
export function listing_result(entries: readonly JobEntry[], complete: boolean): JsonValue {
  return {entries:entries.map(entry=>({...entry})),complete,size_available:entries.some(entry=>entry.bytes !== undefined)};
}
