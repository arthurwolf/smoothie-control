// Ours
import type { JsonValue, MachineSnapshot, ProbeRecord } from '@smoothie-control/contracts';
import type { HostPreviewPorts } from './host_preview';

const prefix = 'smoothie-control.probe-history.v1.';
const archive_limit = 128 * 1024;
const encoder = new TextEncoder();
const fields = new Set(['routine','machine','session','run','epoch','configuration','tool','calibration',
    'system','timestamp','report','x','y']);

/** Only the display projection may cross a restart. No settings, grants or active commands. */
function record(value:unknown):value is ProbeRecord {
    if (!value || typeof value !== 'object' || Array.isArray(value) ||
        Object.keys(value).some(key=>!fields.has(key))) return false;
    const r=value as Partial<ProbeRecord>;
    const id=(n:unknown):n is number=>typeof n==='number' && Number.isSafeInteger(n) && n>0 && n<=4294967295;
    const mm=(n:unknown):n is number=>typeof n==='number' && Number.isFinite(n) && Math.abs(n)<=1e8;
    return typeof r.routine==='string' && /^[a-z_]{1,48}$/.test(r.routine) &&
        typeof r.machine==='string' && r.machine.length>0 && r.machine.length<=128 &&
        id(r.session) && id(r.run) && id(r.epoch) && id(r.configuration) && id(r.tool) && id(r.calibration) &&
        id(r.system) && r.system<=6 && typeof r.timestamp==='number' && Number.isSafeInteger(r.timestamp) &&
        r.timestamp>0 && typeof r.report==='string' && encoder.encode(r.report).length<=1024 &&
        ((r.x===undefined && r.y===undefined && r.report.length>0) || (mm(r.x) && mm(r.y)));
}

/** Use the same independent bounds on both sides of a restart. */
function valid_rows(rows:unknown):rows is readonly ProbeRecord[] {
    return Array.isArray(rows) && rows.length<=80 && rows.every(record) &&
        rows.filter(row=>row.report).length<=40 && rows.filter(row=>row.x!==undefined).length<=40;
}

/** A run may outlive its report as an XY point or outlive its point as a report. */
function retain(rows:readonly ProbeRecord[],current:readonly ProbeRecord[]):ProbeRecord[] {
    let reports=current.filter(r=>r.report).length;
    let points=current.filter(r=>r.x!==undefined).length;
    const kept:ProbeRecord[]=[];
    for (const {x,y,report,...identity} of rows) {
        const keep_text=report!=='' && reports++<40;
        const keep_point=x!==undefined && y!==undefined && points++<40;
        if (keep_text || keep_point) kept.push({...identity,report:keep_text?report:'',
            ...(keep_point?{x,y}:{})});
    }
    return kept;
}

/** One atomic record per controller endpoint. The active service owns all live comparisons. */
export class ProbeArchive {
    private key='';
    private session=0;
    private generation=0;
    private previous:readonly ProbeRecord[]=[];
    private visible:readonly ProbeRecord[]=[];
    private raw:string|null=null;
    private last='';
    private warning='';
    constructor(private readonly storage:HostPreviewPorts['storage']) {}

    /** Discard in-memory rows when the session changes, even when no storage is available. */
    private open(key:string,session:number):void {
        this.key=key;
        this.session=session;
        this.generation++;
        this.last='';
        this.raw=null;
        this.previous=[];
        this.visible=[];
        this.warning='';
        if (!key) return;
        if (!this.storage) {this.warning='Session only';return;}
        try {
            this.raw=this.storage.getItem(key);
            if (this.raw===null) return;
            if (this.raw.length>archive_limit) {this.warning='Archive too large';return;}
            const saved:unknown=JSON.parse(this.raw);
            if (!saved || typeof saved!=='object' || !('version' in saved) || saved.version!==1 ||
                Object.keys(saved).length!==2 || !('rows' in saved) || !valid_rows(saved.rows)) {
                this.warning='Invalid archive';
                return;
            }
            this.previous=saved.rows;
            this.visible=this.previous;
        } catch {this.warning='Archive unreadable';}
    }

    /** Return true only when the read-only settings projection needs publishing. */
    observe(owner:string,snapshot:Pick<MachineSnapshot,'session_id'|'probe_history'|'capabilities'> &
        Partial<Pick<MachineSnapshot,'connection_state'>>):boolean {
        // Config reload temporarily hides the input on the same connection.
        // Reopening storage here would import this session's own reports.
        if (!owner && snapshot.connection_state==='connected' && snapshot.session_id===this.session) return false;
        const key=owner?prefix+encodeURIComponent(owner):'';
        const changed=key!==this.key || (key!=='' && snapshot.session_id!==this.session);
        if (changed) this.open(key,snapshot.session_id);
        const rows=snapshot.probe_history;
        if (!key || !rows?.length || snapshot.capabilities.probe_stop || this.warning || !this.storage) return changed;
        // The service only revises the newest run's outcome. It publishes
        // no history while a leg is active, including operator checkpoints.
        const first=rows[0]!;
        const stamp=JSON.stringify([first.run,first.timestamp,first.report,rows.length]);
        if (stamp===this.last) return changed;
        if (!valid_rows(rows) || !rows.every(r=>r.session===this.session)) {
            this.warning='History unavailable';
            return true;
        }
        this.last=stamp;
        const visible=retain(this.previous,rows);
        const text=JSON.stringify({version:1,rows:[...rows,...visible]});
        if (text.length>archive_limit) {this.warning='Archive too large';return true;}
        const shrank=JSON.stringify(this.visible)!==JSON.stringify(visible);
        this.visible=visible;
        if (shrank) this.generation++;
        try {
            if (this.storage.getItem(key)!==this.raw) {this.warning='Archive changed elsewhere';return true;}
            this.storage.setItem(key,text);
            if (this.storage.getItem(key)!==text) {this.warning='Save unverified';return true;}
            this.raw=text;
        } catch {this.warning='History not saved';return true;}
        return changed || shrank;
    }

    /** These rows never enter a MachineSnapshot, including on reconnect. */
    view():JsonValue {
        return {generation:this.generation,warning:this.warning,rows:this.visible.map(r=>({...r}))};
    }
}
