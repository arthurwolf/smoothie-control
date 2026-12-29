// Ours
import type {JsonValue} from '@smoothie-control/contracts';
import type {HostPreviewPorts} from './host_preview';

type Values = Record<string,boolean|number>;
type Store = Record<string,Values>;
interface PendingPreferences {
    values:Store;
    saved:string|null;
    unverified:string|null;
    status:string;
}
type Ports = Pick<HostPreviewPorts,'storage'|'set_timeout'|'clear_timeout'>;
const switches = new Set(['double','progressive','protected','measure','check','history','uncertainty']);
const ranges:Record<string,readonly [number,number,number]> = {
    slow:[5,100,5],reads:[1,5,1],spread:[0,1,.01],target:[-9999,9999,.01],tolerance:[0,999,.01]
};

/** Reject a whole malformed routine. Never restore commands, geometry, offsets or grants. */
function preferences(value:unknown):value is Values {
    if(!value||typeof value!=='object'||Array.isArray(value))return false;
    for(const [name,v] of Object.entries(value)){
        if(switches.has(name)){if(typeof v!=='boolean')return false;continue;}
        const range=Object.hasOwn(ranges,name)?ranges[name]:undefined;
        if(!range||typeof v!=='number'||!Number.isFinite(v)||v<range[0]||v>range[1]||
            Math.abs(v/range[2]-Math.round(v/range[2]))>1e-7)return false;
    }
    return true;
}

/** One atomic Web Storage record per controller endpoint, firmware identity and tool. */
export class ProbePreferences {
    private readonly unsaved=new Map<string,PendingPreferences>();
    private key='';
    private owner='';
    private generation=0;
    private values:Store={};
    private saved:string|null=null;
    private unverified:string|null=null;
    private pending=false;
    private timer:unknown;
    private status='Session only';
    private writable=false;
    constructor(private readonly ports:Ports,private readonly publish:()=>void){}

    /** Keep the connection identifier out of the screen state. */
    private storage_key():string { return 'smoothie-control.probe.v1.'+encodeURIComponent(this.key); }
    /** Expose only the active controller's session and its storage status to bindings. */
    view():JsonValue {
        return {owner:this.owner,status:this.status,values:this.values,retry:this.pending&&this.timer===undefined};
    }
    /** Flush a pending numeric edit before replacing the owner. Never copy edits to the next tool. */
    select(owner:string):void {
        if(this.key===owner)return;
        this.flush();
        if(this.pending){
            this.unsaved.set(this.key,{
                values:this.values,saved:this.saved,unverified:this.unverified,status:this.status
            });
        }
        this.unverified=null;
        this.key=owner;
        this.owner=owner?String(++this.generation):'';this.values={};this.pending=false;this.saved=null;this.writable=false;
        this.status='Session only';
        if(!owner||!this.ports.storage)return;
        const draft=this.unsaved.get(owner);
        if(draft){
            this.unsaved.delete(owner);
            this.values=draft.values;
            this.saved=draft.saved;
            this.unverified=draft.unverified;
            this.status=draft.status;
            this.pending=true;
            this.writable=true;
            return;
        }
        try{
            this.saved=this.ports.storage.getItem(this.storage_key());
            if(this.saved!==null){
                const record:unknown=this.saved.length<=32768?JSON.parse(this.saved):null;
                if(!record||typeof record!=='object'||!('version' in record)||record.version!==1||
                    !('values' in record)||!record.values||typeof record.values!=='object'||Array.isArray(record.values)||
                    Object.keys(record.values).length>41){this.status='Invalid stored settings';return;}
                const loaded:Store={};
                for(const [key,value] of Object.entries(record.values)){
                    if(!/^p_[a-z_]{1,48}$/.test(key)||!preferences(value)){this.status='Invalid stored settings';return;}
                    loaded[key]=value;
                }
                this.values=loaded;
            }
            this.writable=true;
            this.status=this.saved===null?'Defaults':'Saved';
        }catch{this.status='Cannot load settings';}
    }
    /** Numeric edits share a debounce timer. A switch or reset commits all pending edits immediately. */
    write(value:JsonValue):boolean {
        if(!value||typeof value!=='object'||Array.isArray(value)||!('owner' in value)||value.owner!==this.owner||
            !('routine' in value)||typeof value.routine!=='string'||!/^p_[a-z_]{1,48}$/.test(value.routine)||
            !('values' in value)||!preferences(value.values))return false;
        const next={...this.values,[value.routine]:{...value.values}};
        if(Object.keys(next).length>41)return false;
        // Bound retained device records even when every save fails. Never evict
        // an earlier unsaved tool to make room for a different one.
        if(this.unsaved.size>=40){
            this.status='Too many unsaved tools';
            return false;
        }
        this.values=next;
        if(!this.writable)return true;
        this.pending=true;
        this.ports.clear_timeout(this.timer);
        if('numeric' in value&&value.numeric===true){
            this.status='Saving…';
            this.timer=this.ports.set_timeout(()=>{this.flush();this.publish();},600);
        }else this.flush();
        return true;
    }
    /** Compare before replacing and verify the stored string. Preserve unreadable or concurrently changed data. */
    flush():void {
        this.ports.clear_timeout(this.timer);this.timer=undefined;
        const storage=this.ports.storage;
        if(!this.pending||!this.writable||!storage)return;
        try{
            const key=this.storage_key();
            const current=storage.getItem(key);
            // A successful write can be followed by a failed verification read.
            // Adopt only the exact attempted bytes, never another panel's changes.
            if(this.unverified!==null&&current===this.unverified)this.saved=current;
            if(current!==this.saved){this.status='Settings changed elsewhere';return;}
            this.unverified=null;
            const text=JSON.stringify({version:1,values:this.values});
            if(current!==text){
                storage.setItem(key,text);
                this.unverified=text;
                this.status='Save unverified';
                if(storage.getItem(key)!==text)return;
            }
            this.pending=false;this.saved=text;this.status='Saved';
            this.unverified=null;
        }catch{this.status=this.unverified===null?'Save failed':'Save unverified';}
    }
}
