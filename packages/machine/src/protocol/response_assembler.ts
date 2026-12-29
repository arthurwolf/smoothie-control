import type { JsonValue, MachineJobListing, Result, ScError } from '@smoothie-control/contracts';
import { parse_decimal } from './numeric_fields';
import { machine_error } from '../diagnostics';
import { board_path } from '../board_paths';
import { listing_result, parse_job_entry, type JobEntry } from '../jobs';
export interface ReplyProgress { readonly terminal:boolean;readonly acknowledged:boolean;readonly result?:Result<JsonValue> }
/** A matcher belongs to exactly one submitted command, never to the incoming transport key alone. */
export class ResponseAssembler {
  private readonly probe_fields: Record<string,number[]> = {};
  private bytes = 0;
  private config_lines: string[] = [];
  private firmware_version: string | undefined;
  private listing = false;
  private listing_ended = false;
  private entries: JobEntry[] = [];
  private listing_complete = true;
  private listing_totals = {files:0, directories:0, bytes:0, summary_seen:false};
  private selected = false;
  private opened_file: {path:string;bytes:number} | undefined;
  private observed = false;
  private console_reply = '';
  private error: ScError | undefined;
  constructor(readonly kind: string, private readonly max_bytes = 65536, private readonly max_entries = 256, private readonly wire = '', private readonly prefix = '') {
    if (kind === 'job_list' && wire.startsWith('ls /sd/')) {
      this.entries.push({path:wire.slice(3,wire.lastIndexOf('/')+1),kind:'directory',selectable:false});
    }
  }
  /** Filter validated names before charging the bounded result window. */
  private retain(entry: JobEntry): void {
    if (!entry.path.slice(entry.path.lastIndexOf('/') + 1).startsWith(this.prefix)) return;
    // With one slot, Find shows the first match. Refresh restores the parent row.
    if (this.max_entries === 1 && this.prefix && this.entries[0]?.kind === 'directory' && this.entries[0].path.endsWith('/')) this.entries.pop();
    if (this.entries.length >= this.max_entries) this.listing_complete = false;
    else this.entries.push(entry);
  }
  /** Copy retained state for transactional dispatch. */
  copy(): ResponseAssembler { const next = new ResponseAssembler(this.kind,this.max_bytes,this.max_entries,this.wire,this.prefix); next.bytes = this.bytes; next.console_reply = this.console_reply; next.config_lines = [...this.config_lines]; next.firmware_version = this.firmware_version; next.listing = this.listing; next.listing_ended = this.listing_ended; next.entries = [...this.entries]; next.listing_complete = this.listing_complete; next.listing_totals = {...this.listing_totals}; next.selected = this.selected; next.opened_file = this.opened_file; next.observed = this.observed; next.error = this.error; return next; }
  /** Expose parsed entries only after the owning job_list response succeeded. */
  export_listing(): MachineJobListing { return {entries:this.entries.map(entry=>({...entry})),complete:this.listing_complete && this.listing_ended,...(this.prefix ? {prefix:this.prefix} : {})}; }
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
      if (line === 'cat aborted') return {terminal:true,acknowledged:false,result:{ok:false,error:machine_error('config_aborted','Controller config transfer was aborted')}};
      if (line === 'you have 5 seconds to initiate the upload command on the host...') return {terminal:false,acknowledged:false};
      if (line.startsWith('File not found: /sd/config')) return {terminal:true,acknowledged:false,result:{ok:false,error:machine_error('config_not_found','Machine SD configuration file not found')}};
      if (line === '\x1a') return {terminal:true,acknowledged:false,result:{ok:true,value:{config_text:this.config_lines.join('\n')}}};
      this.config_lines.push(line); return {terminal:false,acknowledged:false};
    }
    // Unsolicited job events update telemetry without satisfying the outstanding read.
    const job_event = ['File selected','Suspended','Done printing file','Done printing file.'].includes(line);
    if (this.kind === 'console_command' && !job_event) {
      const text = this.console_reply ? this.console_reply + '\n' + line : line;
      const bytes = new TextEncoder().encode(text);
      let start = bytes.length - 764;
      while (start > 0 && (bytes[start]! & 0xc0) === 0x80) start++;
      this.console_reply = bytes.length <= 768 ? text : '...\n' + new TextDecoder('utf-8', {ignoreBOM:true}).decode(bytes.subarray(start));
    }
    if (this.kind === 'modal_state') {
      if (line.startsWith('[GC:')) {
        if (this.observed || !observation) this.error = machine_error('malformed_response','Invalid or repeated modal report');
        this.observed = true;
      }
    } else if (this.kind === 'homing' && !job_event && line && line !== 'ok') {
      if (this.observed || !observation) this.error = machine_error('malformed_response','Invalid or repeated homing report');
      this.observed = observation;
    } else this.observed ||= observation && !job_event;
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
        const totals=this.listing_totals;
        const end=/^ *(\d+) Dir\(s\)(?:, *(\d+) bytes free)?$/.exec(line);
        if(end && Number(end[1])<=0xffffffff && Number(end[2]??0)<=0xffffffff){
          if(!totals.summary_seen || Number(end[1])!==totals.directories)this.listing_complete=false;
          this.listing_ended=true;
          return {terminal:true,acknowledged:true,result:{ok:true,value:listing_result(this.entries,this.listing_complete)}};
        }
        if(totals.summary_seen)this.listing_complete=false;
        const summary=/^ *(\d+) File\(s\), *(\d+) bytes total$/.exec(line);
        const match=/^([D-])[R-][H-][S-][A-] \d{4}\/\d\d\/\d\d \d\d:\d\d +(\d+)  (.+)$/.exec(line);
        if(summary){
          totals.summary_seen=true;
          if(Number(summary[1])!==totals.files || Number(summary[2])!==totals.bytes)this.listing_complete=false;
        }else if(match){
          const name=match[3]!, path=this.wire.slice(3)+'/'+name;
          const directory=match[1]==='D', bytes=Number(match[2]);
          if(bytes>0xffffffff || name.includes('/') || !board_path(path,120,generation).ok)this.listing_complete=false;
          else{
            // CommandShell adds all sizes in a DWORD before applying any host-side filter.
            if(directory)totals.directories++;
            else{totals.files++;totals.bytes=(totals.bytes+bytes)>>>0;}
            this.retain({path,kind:directory?'directory':'unknown',selectable:!directory,...(directory?{}:{bytes:String(bytes)})});
          }
        }else if(/^ok\b/.test(line)){
          return {terminal:true,acknowledged:true,result:{ok:false,error:machine_error('command_rejected','Could not read directory')}};
        }else this.listing_complete=false;
        return {terminal:false,acknowledged:false};
      }
      if (line === 'Begin file list') { if (this.listing || this.listing_ended) this.listing_complete = false; this.listing = true; return {terminal:false,acknowledged:false}; }
      if (line === 'End file list') { if (!this.listing || this.listing_ended) this.listing_complete = false; this.listing_ended = this.listing; this.listing = false; return {terminal:false,acknowledged:false}; }
      if (this.listing) {
        const entry = parse_job_entry(line,generation);
        if (entry.ok) this.retain(entry.value);
        else this.listing_complete = false;
        return {terminal:false,acknowledged:false};
      }
      if (this.listing_ended && line && !/^ok(?:[ \t]|$)/.test(line)) this.listing_complete = false;
    }
    if (this.kind === 'stop' && generation === 'v1') return line === 'ok Emergency Stop Requested - reset or M999 required to exit HALT state' ? {terminal:true,acknowledged:true,result:{ok:true,value:{halt_reported:true,physical_stop_verified:false}}} : {terminal:false,acknowledged:false};
    if ((line === '!!' || line === 'error:Alarm lock') && !(generation === 'v2' && this.kind === 'jog')) return {terminal:true,acknowledged:false,result:{ok:false,error:machine_error('command_rejected','Controller alarm lock rejected command')}};
    if (generation === 'v2' && (line === 'error:Invalid statement' || line.startsWith('error:Unsupported command - ') || line === 'Entering Alarm/Halt state')) return {terminal:true,acknowledged:false,result:{ok:false,error:machine_error('command_rejected','Controller rejected command without trailing acknowledgment')}};
    // A coordinate dump also contains the previous contact. Only a search owns a new hit.
    const searching = this.kind === 'probe_search' || this.kind === 'probe_sample';
    if ((searching || this.kind === 'work_systems') && line.startsWith('ALARM:')) this.error = machine_error('probe_alarm','Controller reported a probe alarm');
    const search = searching && line.startsWith('[PRB:');
    const offset = this.kind === 'work_systems' && /^\[G5[4-9]:/.test(line);
    if (search || offset) {
      const clear = this.kind === 'probe_sample' && line.endsWith(':0]');
      const key = clear ? 'clear' : search ? 'contact' : line.slice(1,4);
      const suffix = clear ? ':0]' : search ? ':1]' : ']';
      const fields = line.slice(5,-suffix.length).split(',').map(parse_decimal);
      if (!line.endsWith(suffix) || fields.length !== 3 || fields.some(field => !field.ok) || this.probe_fields[key] || (search && Object.keys(this.probe_fields).length)) {
        this.error = machine_error(search ? 'probe_contact_missing' : 'malformed_response','Invalid or repeated probing reply');
      } else this.probe_fields[key] = fields.flatMap(field => field.ok ? [field.value] : []);
    }
    if (this.kind === 'job_delete') {
      if (!this.error && this.wire.startsWith('rm "') && line === 'deleted ' + this.wire.trimEnd().slice(4,-1))
        return {terminal:true,acknowledged:true,result:{ok:true,value:{}}};
      if (/^(Could not delete |deleted |ok)/.test(line)) return {terminal:true,acknowledged:false,result:{ok:false,error:machine_error('command_rejected','Deletion not confirmed')}};
    }
    if (this.kind === 'job_move' && (line.startsWith('Could not rename ') || line === 'from and to files required'))
      this.error = machine_error('command_rejected','Move rejected');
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
    if (searching || this.kind === 'work_systems') {
      const count = searching ? 1 : 6;
      const result: Result<JsonValue> = Object.keys(this.probe_fields).length === count
        ? {ok:true,value:this.probe_fields}
        : {ok:false,error:machine_error('malformed_response','Incomplete probing reply')};
      return {terminal:true,acknowledged:ack,result};
    }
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
    if (this.kind === 'console_command') return {terminal:true,acknowledged:ack,
      result:{ok:true,value:{operation:this.kind,observed:this.observed,console_reply:this.console_reply}}};
    return {terminal:true,acknowledged:ack,result:{ok:true,value:{operation:this.kind,observed:this.observed}}};
  }
}
