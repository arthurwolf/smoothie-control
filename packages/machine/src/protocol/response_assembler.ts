import type { JsonValue, MachineJobListing, Result, ScError } from '@smoothie-control/contracts';
import { machine_error } from '../diagnostics';
import { listing_result, parse_job_entry, type JobEntry } from '../jobs';
export interface ReplyProgress { readonly terminal:boolean;readonly acknowledged:boolean;readonly result?:Result<JsonValue> }
/** A matcher belongs to exactly one submitted command, never to the incoming transport key alone. */
export class ResponseAssembler {
  private bytes = 0;
  private config_lines: string[] = [];
  private listing = false;
  private listing_ended = false;
  private entries: JobEntry[] = [];
  private listing_complete = true;
  private selected = false;
  private observed = false;
  private error: ScError | undefined;
  constructor(readonly kind: string, private readonly max_bytes = 65536, private readonly max_entries = 256) {}
  /** Copy retained state for transactional dispatch. */
  copy(): ResponseAssembler { const next = new ResponseAssembler(this.kind,this.max_bytes,this.max_entries); next.bytes = this.bytes; next.config_lines = [...this.config_lines]; next.listing = this.listing; next.listing_ended = this.listing_ended; next.entries = [...this.entries]; next.listing_complete = this.listing_complete; next.selected = this.selected; next.observed = this.observed; next.error = this.error; return next; }
  /** Expose parsed entries only after the owning job_list response succeeded. */
  export_listing(): MachineJobListing { return {entries:this.entries.map(entry=>({...entry})),complete:this.listing_complete && this.listing_ended}; }
  /** Consume one bounded line; errors wait for ok unless ownership requires session retirement. */
  accept(line: string, generation: 'v1'|'v2', observation: boolean): ReplyProgress {
    this.bytes += new TextEncoder().encode(line).length + 1;
    if (this.bytes > this.max_bytes) return {terminal:true,acknowledged:false,result:{ok:false,error:machine_error('receive_overflow','Response exceeds configured bound')}};
    if (this.kind === 'machine_config') {
      if (line.startsWith('File not found: /sd/config')) return {terminal:true,acknowledged:false,result:{ok:false,error:machine_error('config_not_found','Machine SD configuration file not found')}};
      if (line === '\x1a') return {terminal:true,acknowledged:false,result:{ok:true,value:{config_text:this.config_lines.join('\n')}}};
      this.config_lines.push(line); return {terminal:false,acknowledged:false};
    }
    this.observed ||= observation;
    if (this.kind === 'halt_v2') return line === 'ALARM: Abort during cycle' ? {terminal:true,acknowledged:true,result:{ok:true,value:{halt_reported:true,physical_stop_verified:false}}} : {terminal:false,acknowledged:false};
    if (this.kind === 'job_list') {
      if (line === 'Begin file list') { if (this.listing || this.listing_ended) this.listing_complete = false; this.listing = true; return {terminal:false,acknowledged:false}; }
      if (line === 'End file list') { if (!this.listing || this.listing_ended) this.listing_complete = false; this.listing_ended = this.listing; this.listing = false; return {terminal:false,acknowledged:false}; }
      if (this.listing) {
        if (this.entries.length >= this.max_entries) this.listing_complete = false;
        else { const entry = parse_job_entry(line,generation); if (entry.ok) this.entries.push(entry.value); else this.listing_complete = false; }
        return {terminal:false,acknowledged:false};
      }
      if (this.listing_ended && line && !/^ok(?:[ \t]|$)/.test(line)) this.listing_complete = false;
    }
    if (this.kind === 'stop' && generation === 'v1') return line === 'ok Emergency Stop Requested - reset or M999 required to exit HALT state' ? {terminal:true,acknowledged:true,result:{ok:true,value:{halt_reported:true,physical_stop_verified:false}}} : {terminal:false,acknowledged:false};
    if ((line === '!!' || line === 'error:Alarm lock') && !(generation === 'v2' && this.kind === 'jog')) return {terminal:true,acknowledged:false,result:{ok:false,error:machine_error('command_rejected','Controller alarm lock rejected command')}};
    if (generation === 'v2' && (line === 'error:Invalid statement' || line.startsWith('error:Unsupported command - ') || line === 'Entering Alarm/Halt state')) return {terminal:true,acknowledged:false,result:{ok:false,error:machine_error('command_rejected','Controller rejected command without trailing acknowledgment')}};
    const lower = line.toLowerCase();
    if (lower.startsWith('error:') || lower.startsWith('error ') || line === '!!' || lower.startsWith('file.open failed') || lower.startsWith('no file loaded') || lower.startsWith('currently printing') || /^(?:warning: )?.* command .*ignored/.test(lower)) this.error = machine_error('command_rejected','Firmware rejected operation; raw text withheld');
    if (line === 'File selected') this.selected = true;
    const ack = /^ok(?:[ \t]|$)/.test(line);
    let terminal = ack;
    if (this.kind === 'status' && generation === 'v1' && line.startsWith('<') && line.endsWith('>')) terminal = true; // shell has no universal trailing ok
    if (this.kind === 'abort') terminal = generation === 'v1'
      ? line.startsWith('Aborted playing or paused file.') || line === 'Not currently playing'
      : ack; // V2 command dispatcher emits ok after handler, not after physical abort
    if (!terminal) return {terminal:false,acknowledged:false};
    if (this.error) return {terminal:true,acknowledged:ack,result:{ok:false,error:this.error}};
    if (this.kind === 'job_list') return {terminal:true,acknowledged:ack,result:{ok:true,value:listing_result(this.entries,this.listing_complete && this.listing_ended)}};
    if (this.kind === 'job_select' && !this.selected) return {terminal:true,acknowledged:ack,result:{ok:false,error:machine_error('malformed_response','Selection acknowledgment lacks File selected evidence')}};
    if (['modal_state','status','position','temperature','endstops','homing','job_progress','job_time'].includes(this.kind) && !this.observed) return {terminal:true,acknowledged:ack,result:{ok:false,error:machine_error('malformed_response','Query acknowledged without a supported observation')}};
    return {terminal:true,acknowledged:ack,result:{ok:true,value:{operation:this.kind,observed:this.observed}}};
  }
}
