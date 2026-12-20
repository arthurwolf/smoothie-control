import type { JsonValue, MachineJobListing, Result, ScError } from '@smoothie-control/contracts';
import { machine_error } from '../diagnostics';
import { board_path } from '../board_paths';
import { listing_result, parse_job_entry, type JobEntry } from '../jobs';
export interface ReplyProgress { readonly terminal:boolean;readonly acknowledged:boolean;readonly result?:Result<JsonValue> }
/** A matcher belongs to exactly one submitted command, never to the incoming transport key alone. */
export class ResponseAssembler {
  private bytes = 0;
  private config_lines: string[] = [];
  private firmware_version: string | undefined;
  private listing = false;
  private listing_ended = false;
  private entries: JobEntry[] = [];
  private listing_complete = true;
  private selected = false;
  private opened_file: {path:string;bytes:number} | undefined;
  private observed = false;
  private error: ScError | undefined;
  constructor(readonly kind: string, private readonly max_bytes = 65536, private readonly max_entries = 256, private readonly wire = '') {
    if (kind === 'job_list' && wire.startsWith('ls /sd/')) {
      this.entries.push({path:wire.slice(3,wire.lastIndexOf('/')+1),kind:'directory',selectable:false});
    }
  }
  /** Copy retained state for transactional dispatch. */
  copy(): ResponseAssembler { const next = new ResponseAssembler(this.kind,this.max_bytes,this.max_entries,this.wire); next.bytes = this.bytes; next.config_lines = [...this.config_lines]; next.firmware_version = this.firmware_version; next.listing = this.listing; next.listing_ended = this.listing_ended; next.entries = [...this.entries]; next.listing_complete = this.listing_complete; next.selected = this.selected; next.opened_file = this.opened_file; next.observed = this.observed; next.error = this.error; return next; }
  /** Expose parsed entries only after the owning job_list response succeeded. */
  export_listing(): MachineJobListing { return {entries:this.entries.map(entry=>({...entry})),complete:this.listing_complete && this.listing_ended}; }
  /** Consume one bounded line; errors wait for ok unless ownership requires session retirement. */
  accept(line: string, generation: 'v1'|'v2', observation: boolean): ReplyProgress {
    this.bytes += new TextEncoder().encode(line).length + 1;
    if (this.bytes > this.max_bytes) return {terminal:true,acknowledged:false,result:{ok:false,error:machine_error('receive_overflow','Response exceeds configured bound')}};
    if (this.kind === 'installation_identity') {
      const match = /^sc-installation-v1:([0-9a-f]{32})$/.exec(line);
      if (generation === 'v2' && match && match[0] === line)
        return {terminal:true,acknowledged:true,result:{ok:true,value:{installation_id:match[1]!}}};
      if (line === 'File not found: /sd/www/sc-installation-id.txt')
        return {terminal:true,acknowledged:false,result:{ok:false,error:machine_error('installation_identity_missing','Controller has no installation marker')}};
      return {terminal:true,acknowledged:false,result:{ok:false,error:machine_error('malformed_response','Invalid installation marker response')}};
    }
    if (this.kind === 'machine_config') {
      if (line.startsWith('File not found: /sd/config')) return {terminal:true,acknowledged:false,result:{ok:false,error:machine_error('config_not_found','Machine SD configuration file not found')}};
      if (line === '\x1a') return {terminal:true,acknowledged:false,result:{ok:true,value:{config_text:this.config_lines.join('\n')}}};
      this.config_lines.push(line); return {terminal:false,acknowledged:false};
    }
    // Unsolicited job events update telemetry but do not answer a status query.
    const job_event = ['File selected','Suspended','Done printing file','Done printing file.'].includes(line);
    this.observed ||= observation && (this.kind !== 'status' || !job_event);
    if (this.kind === 'firmware_identity' && line.startsWith('FIRMWARE_NAME:')) {
      const name = generation === 'v1' ? 'Smoothieware' : 'Smoothieware2';
      const marker = ', FIRMWARE_VERSION:';
      const start = line.indexOf(marker);
      if (!line.startsWith(`FIRMWARE_NAME:${name},`)) {
        this.error = machine_error('firmware_identity_mismatch', 'Reported firmware does not match the configured Smoothieware generation');
      } else if (start < 0 || this.firmware_version !== undefined) {
        this.error = machine_error('malformed_response', 'Firmware identity is missing a version or was reported twice');
      } else {
        const version = line.slice(start + marker.length).split(',', 1)[0] ?? '';
        if (/^[ -~]{1,128}$/.test(version) && !version.includes('\n')) this.firmware_version = version;
        else this.error = machine_error('malformed_response', 'Firmware reported an invalid version');
      }
      return {terminal:false,acknowledged:false};
    }
    if (this.kind === 'halt_v2') return line === 'ALARM: Abort during cycle' ? {terminal:true,acknowledged:true,result:{ok:true,value:{halt_reported:true,physical_stop_verified:false}}} : {terminal:false,acknowledged:false};
    if (this.kind === 'job_list') {
      if (this.wire.startsWith('ls /sd')) {
        const match = /^([D-])[R-][H-][S-][A-] \d+\/\d\d\/\d\d \d\d:\d\d +(\d+)  (.+)$/.exec(line);
        if (match) {
          const name = match[3]!;
          const path = this.wire.slice(3) + '/' + name;
          const directory = match[1] === 'D';
          if (this.entries.length >= this.max_entries || name.includes('/') || !board_path(path,120,generation).ok) this.listing_complete = false;
          else this.entries.push({path,kind:directory?'directory':'unknown',selectable:!directory,...(directory?{}:{bytes:match[2]!})});
        } else if (/^ *\d+ Dir\(s\)(, +\d+ bytes free)?$/.test(line)) {
          this.listing_ended = true;
          return {terminal:true,acknowledged:true,result:{ok:true,value:listing_result(this.entries,this.listing_complete)}};
        } else if (line.startsWith('Could not open directory') || line === 'aborted') {
          this.listing_complete = false;
        } else if (/^ok\b/.test(line)) {
          return {terminal:true,acknowledged:true,result:{ok:false,error:machine_error('command_rejected','Could not read directory')}};
        } else if (line && !/^ *\d+ File\(s\), +\d+ bytes total$/.test(line)) this.listing_complete = false;
        return {terminal:false,acknowledged:false};
      }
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
    if (lower.startsWith('error:') || lower.startsWith('error ') || line === '!!' || lower.startsWith('file.open failed') || lower.startsWith('no file loaded') || lower.startsWith('currently printing') || /^(?:warning: )?.* command .*ignored/.test(lower)) this.error = machine_error('command_rejected','Controller rejected the request');
    if (this.kind === 'job_select' && line.startsWith('File opened:')) {
      // V1 reports the absolute SD path. V2 reports the relative path.
      const prefix = generation === 'v1' ? 'File opened:/sd/' : 'File opened:';
      const separator = ' Size:';
      const at = line.lastIndexOf(separator);
      const path = line.slice(prefix.length, at);
      const size = line.slice(at + separator.length);
      const bytes = Number(size);
      if (this.opened_file || this.selected || !line.startsWith(prefix) || at <= prefix.length ||
          new TextEncoder().encode(path).length > 120)
        this.error = machine_error('malformed_response','Invalid or repeated file-open report');
      else if (!size || /[^0-9]/.test(size) || !Number.isSafeInteger(bytes))
        this.error = machine_error('malformed_response','Invalid size in file-open report');
      else this.opened_file = {path,bytes};
    }
    if (line === 'File selected') this.selected = true;
    const ack = /^ok(?:[ \t]|$)/.test(line);
    let terminal = ack;
    if (this.kind === 'status' && generation === 'v1' && line.startsWith('<') && line.endsWith('>')) terminal = true; // shell has no universal trailing ok
    if (this.kind === 'abort') terminal = generation === 'v1'
      ? line.startsWith('Aborted playing or paused file.') || line === 'Not currently playing'
      : ack; // V2 command dispatcher emits ok after handler, not after physical abort
    if (!terminal) return {terminal:false,acknowledged:false};
    if (this.error) return {terminal:true,acknowledged:ack,result:{ok:false,error:this.error}};
    if (this.kind === 'firmware_identity') {
      const result: Result<JsonValue> = this.firmware_version === undefined
        ? {ok:false,error:machine_error('malformed_response', 'Firmware identity was not reported')}
        : {ok:true,value:{generation,firmware_version:this.firmware_version}};
      return {terminal:true,acknowledged:ack,result};
    }
    if (this.kind === 'job_list') return {terminal:true,acknowledged:ack,result:{ok:true,value:listing_result(this.entries,this.listing_complete && this.listing_ended)}};
    if (this.kind === 'job_select' && !this.selected) return {terminal:true,acknowledged:ack,result:{ok:false,error:machine_error('malformed_response','The controller did not confirm file selection. Check the selected file before starting.')}};
    if (this.kind === 'job_select' && this.opened_file)
      return {terminal:true,acknowledged:ack,result:{ok:true,value:{operation:this.kind,observed:this.observed,
        opened_path:this.opened_file.path,opened_bytes:this.opened_file.bytes}}};
    if (['modal_state','status','position','temperature','endstops','homing','job_progress','job_time'].includes(this.kind) && !this.observed) return {terminal:true,acknowledged:ack,result:{ok:false,error:machine_error('malformed_response','Query acknowledged without a supported observation')}};
    return {terminal:true,acknowledged:ack,result:{ok:true,value:{operation:this.kind,observed:this.observed}}};
  }
}
