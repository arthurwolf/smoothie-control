// External
import { expect, it } from 'bun:test';

// Ours
import type { ProbeRecord } from '@smoothie-control/contracts';
import { ProbeArchive } from '../composition/probe_archive';

/** Storage without a machine port. */
function fixture() {
    const data=new Map<string,string>();
    const storage={
        getItem:(key:string):string|null=>data.get(key)??null,
        setItem:(key:string,value:string):void=>{data.set(key,value);},
        removeItem:(key:string):void=>{data.delete(key);}
    };
    return {storage,data};
}

/** Measured and point-only rows share the native contract. */
function point(run:number):ProbeRecord {
    return {machine:'mill',routine:'hole_centre',tool:4,session:1,configuration:2,calibration:3,
        epoch:1,system:1,run,timestamp:run*100,x:run,y:0,report:'Awaiting review'};
}
const connected={session_id:1,capabilities:{}};

it('should retain only the last outcome when the panel reopens and isolate another machine',()=>{
    const {storage,data}=fixture();
    const history=new ProbeArchive(storage);
    const run={...connected,probe_history:[point(1)]};
    history.observe('mill', {...run,capabilities:{probe_stop:true}});
    expect(data.size).toBe(0);
    history.observe('mill',run);
    const result={...point(1),report:'Offsets verified · Target G55'};
    history.observe('mill',{...connected,probe_history:[result]});
    expect(history.view()).toMatchObject({rows:[]});
    const reopened=new ProbeArchive(storage);
    reopened.observe('mill',connected);
    expect(reopened.view()).toMatchObject({rows:[result],warning:''});
    reopened.observe('router',connected);
    expect(reopened.view()).toMatchObject({rows:[]});
    reopened.observe('mill',connected);
    expect(reopened.view()).toMatchObject({rows:[result]});
});

it('should keep forty independent positions when non-position measurements replace all reports',()=>{
    const {storage}=fixture();
    const points=Array.from({length:40},(_,i)=>point(i+1));
    new ProbeArchive(storage).observe('mill',{...connected,probe_history:points});
    const reports=points.map(({x,y,...rest})=>({...rest,routine:'z_plate',report:'Z -3 mm'}));
    new ProbeArchive(storage).observe('mill',{...connected,probe_history:reports});
    const history=new ProbeArchive(storage);
    history.observe('mill',connected);
    expect(history.view()).toEqual({generation:1,warning:'',rows:[...reports,...points.map(r=>({...r,report:''}))]});
});

it('should refuse torn, oversized or unexpected content and never overwrite it',()=>{
    for(const text of ['{','a'.repeat(131073),JSON.stringify({version:2,rows:[]}),
        JSON.stringify({version:1,rows:[],start:true}),
        JSON.stringify({version:1,rows:[{...point(1),start:true}]}),
        JSON.stringify({version:1,rows:[{...point(1),y:null}]})]){
        const {storage,data}=fixture();
        const key='smoothie-control.probe-history.v1.mill';
        data.set(key,text);
        const history=new ProbeArchive(storage);
        history.observe('mill',{...connected,probe_history:[point(1)]});
        expect(history.view()).toMatchObject({rows:[],warning:expect.any(String)});
        expect(data.get(key)).toBe(text);
    }
});

it('should preserve the last readable archive when incoming records exceed restart limits',()=>{
    const reports=Array.from({length:41},(_,i)=>point(i+1));
    for(const rows of [reports,reports.map(row=>({...row,report:''})),
        reports.slice(1).map(row=>({...row,report:'\u0001'.repeat(1024)}))]){
        const {storage,data}=fixture();
        new ProbeArchive(storage).observe('mill',{...connected,probe_history:[point(99)]});
        const saved=[...data.values()];
        const history=new ProbeArchive(storage);
        history.observe('mill',{...connected,probe_history:rows});
        expect(history.view()).toMatchObject({rows:[point(99)],warning:expect.stringMatching(/unavailable|too large/)});
        expect([...data.values()]).toEqual(saved);
    }
});

it('should preserve a concurrent update and report storage refusal',()=>{
    const {storage,data}=fixture();
    const history=new ProbeArchive(storage);
    history.observe('mill',connected);
    const run={...connected,probe_history:[point(1)]};
    new ProbeArchive(storage).observe('mill',run);
    const saved=[...data.values()];
    history.observe('mill',{...connected,probe_history:[point(2)]});
    expect(history.view()).toMatchObject({warning:'Archive changed elsewhere'});
    expect([...data.values()]).toEqual(saved);
    const refused=new ProbeArchive({...storage,setItem(){throw Error('quota');}});
    refused.observe('mill',run);
    expect(refused.view()).toMatchObject({warning:'History not saved'});
    expect([...data.values()]).toEqual(saved);
});

it('should keep live results out of earlier history across a configuration reload',()=>{
    const {storage,data}=fixture();
    const history=new ProbeArchive(storage);
    const run={...connected,probe_history:[point(1)]};
    history.observe('mill',run);
    expect(history.observe('',{...connected,connection_state:'connected'})).toBe(false);
    history.observe('mill',run);
    expect(history.view()).toMatchObject({rows:[]});
    expect(JSON.parse(data.get('smoothie-control.probe-history.v1.mill')!).rows).toEqual([point(1)]);
    history.observe('',{...connected,connection_state:'disconnected'});
    history.observe('mill',connected);
    expect(history.view()).toMatchObject({rows:[point(1)]});
});
