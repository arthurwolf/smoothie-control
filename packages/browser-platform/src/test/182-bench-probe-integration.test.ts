// External
import {expect, it} from 'bun:test';
// Ours
import {bench_connection} from '../../../../web/src/bench_probe';
import type {ConnectionSelection} from '../composition/types';

const endpoint='ws://bench.invalid/command';
const base:ConnectionSelection={
    allowed_intents:['jog','stop','set_work_offset'],
    profile:{id:'test',family:'smoothieware',firmware_generation:'v2',transport:{kind:'websocket',url:endpoint},
        axis_map:{x:'X',y:'Y',z:'Z'},units:{x:'mm',y:'mm',z:'mm'},capabilities:{}}
};
/** Synthetic dock with a replaceable owner and stock placement. */
function fixture(){
    const sample={age:5,tool:4,position:[0,0,0] as const,assembly:'probe',generation:1,configuration:1,
        epoch:2,stock:'stock',version:1,top:-10,floor:-25,bounds:[-8,8,-8,8] as const,rack_limit:25,probe_active:false};
    const dock={stock_probe:true,setter:false,endpoint,session:'test',board:'mill',pin:'PB10',inverted:false,observation:()=>sample,refresh:async()=>{},
        axes:['x','y','z'].map(id=>({id,min:-30,max:30,max_feed_rate:500}))};
    return {sample,dock,frame:{isConnected:true,smoothie_bench_probe:dock}};
}
it('should require a controlling dock on the selected endpoint',()=>{
    const {frame,dock}=fixture();
    expect(bench_connection(base,null)).toBe(base);
    expect(bench_connection({...base,allowed_intents:['query']},frame).probe_qualification).toBeUndefined();
    for(const patch of [{endpoint:'ws://other.invalid'},{inverted:true},{pin:''},{axes:[]}]){
        expect(bench_connection(base,{...frame,smoothie_bench_probe:{...dock,...patch}})).toBe(base);
    }
    const selected=bench_connection(base,frame);
    expect(selected.profile.capabilities['jog.machine_limits']).toBe(true);
    expect(selected.allowed_intents).toContain('probe_cycle');
    expect(selected.allowed_intents).not.toContain('probe_search');
    expect(selected.profile.capabilities.probe_write).toBe(true);
    const limited=bench_connection({...base,allowed_intents:['jog','stop']},frame);
    expect(limited.profile.capabilities.probe_write).toBe(false);
    expect(limited.probe_qualification?.supports(1,'z_surface')).toBe(true);
    expect(selected.probe_qualification?.supports(1,'z_surface')).toBe(true);
    expect(selected.probe_qualification?.supports(1,'tool_length')).toBe(false);
    frame.isConnected=false;
    expect(selected.probe_qualification?.supports(1,'z_surface')).toBe(false);
});
it('should reject incomplete rack sensors and non-metric pickup positions',()=>{
    const {dock,frame,sample}=fixture();
    const rack={identity:'fork',occupied:false,selected:false,clamped:true,position:sample.position,age:1};
    Object.assign(dock,{rack:()=>rack});
    const port=bench_connection({...base,allowed_intents:['jog','stop','set_tool']},frame).probe_qualification!;
    const axis={value:0,unit:'mm',validity:'known',observed_at:20} as const;
    const snapshot={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:20,
        capabilities:{}, axes:{}, outputs:{}, temperatures:{}, job:{state:'idle'}, alarms:[],
        probe:'open',status_machine_axes:{x:axis,y:axis,z:axis}} as const;
    const request={kind:'rack',now_ms:30,snapshot} as Parameters<NonNullable<typeof port.rack>>[0];
    expect(port.rack!(request)?.identity).toBe('fork');
    for(const invalid of [{identity:' '},{occupied:0},{selected:null},{clamped:undefined},{position:['0',0,0]}]){
        const valid={...rack};
        Object.assign(rack,invalid);
        expect(port.rack!(request)).toBeUndefined();
        Object.assign(rack,valid);
    }
    Object.assign(axis,{unit:'inch'});
    expect(port.rack!(request)).toBeUndefined();
});
it('should separate settings for replacement assemblies in one slot without retaining motion evidence',async()=>{
    const {frame,sample}=fixture();
    const selected=bench_connection(base,frame);
    const owner=selected.probe_preference_tool!;
    const refresh=selected.refresh_probe_observation!;
    expect(owner()).toBeUndefined();
    await refresh();
    const first=owner();
    expect(first).toBeDefined();
    sample.stock='different stock';
    await refresh();
    expect(owner()).toBe(first);
    sample.assembly='second probe';
    await refresh();
    expect(owner()).toBeDefined();
    expect(owner()).not.toBe(first);
    sample.age=751;
    await refresh();
    expect(owner()).toBeUndefined();
    sample.age=1;
    sample.assembly='probe';
    await refresh();
    expect(owner()).toBe(first);
    frame.isConnected=false;
    expect(owner()).toBeUndefined();
});
it('should expire controller and independent evidence together at 750 ms',async()=>{
    const {frame,sample}=fixture();
    const selected=bench_connection(base,frame);
    const refresh=selected.refresh_probe_observation!;
    const owner=selected.probe_preference_tool!;
    sample.age=540;
    await refresh(209);
    expect(owner()).toBeDefined();
    for(const delay of [210,750,Infinity,NaN,-1]){
        await refresh(delay);
        expect(owner()).toBeUndefined();
    }
    await refresh(0);
    expect(owner()).toBeDefined();
});
it('should reject stale evidence, disagreement, unsafe legs and changed stock',async()=>{
    const {frame,sample}=fixture();
    const selected=bench_connection(base,frame);
    const port=selected.probe_qualification!;
    const axis={value:0,unit:'mm',validity:'known',observed_at:20} as const;
    const snapshot={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:20,
        capabilities:{}, axes:{}, outputs:{}, temperatures:{}, job:{state:'idle'}, alarms:[],
        probe:'open',status_machine_axes:{x:axis,y:axis,z:axis}} as const;
    const request={kind:'observe',routine:'z_surface',now_ms:1000,snapshot} as Parameters<typeof port.observe>[0];
    const facts=port.observe(request)!;
    expect(facts.tool).toBe(4);
    const leg={...facts,kind:'clearance',run:1,from:[0,0,0],target:[0,0,-13],requested_tool:0,
        index_degrees:0,stage:'search',sample:false,feed:90} as const;
    expect(port.approves(leg)).toBe(true);
    for (const invalid of [{generation:NaN},{configuration:null},{configuration:undefined},
        {epoch:-1},{version:1.5},{stock:' '},{assembly:' '},{bounds:null},{position:undefined}]) {
        const valid={...sample};
        Object.assign(sample,invalid);
        expect(port.observe(request)).toBeUndefined();
        expect(port.approves(leg)).toBe(false);
        Object.assign(sample,valid);
    }
    expect(port.approves(leg)).toBe(true);
    sample.age=540;
    await selected.refresh_probe_observation!(209);
    expect(port.observe(request)?.observed_at).toBe(251);
    expect(port.approves(leg)).toBe(true);
    const pending=selected.refresh_probe_observation!(210);
    expect(port.approves(leg)).toBe(false);
    await pending;
    expect(port.observe(request)).toBeUndefined();
    expect(port.approves(leg)).toBe(false);
    sample.age=5;
    await selected.refresh_probe_observation!(0);
    expect(port.approves(leg)).toBe(true);
    expect(port.approves({...leg,stage:'transfer'})).toBe(false);
    expect(port.approves({...leg,target:[0,0,-25]})).toBe(false);
    expect(port.approves({...leg,target:[0,26,0]})).toBe(false);
    const across={...leg,stage:'return_anchor',from:[-15,0,-12],target:[15,0,-12]} as const;
    expect(port.approves(across)).toBe(false);
    expect(port.approves({...across,target:[-15,12,-12]})).toBe(true);
    expect(port.approves({...across,stage:'lift',target:[0,0,0]})).toBe(false);
    expect(port.approves({...across,stage:'search',target:[-7,0,-12]})).toBe(true);
    const wall={...leg,stage:'withdraw',from:[-9,0,-12]} as const;
    expect(port.approves({...wall,target:[-11,0,-12]})).toBe(true);
    expect(port.approves({...wall,target:[11,0,-12]})).toBe(false);
    expect(port.approves({...wall,target:[-9,12,-12]})).toBe(false);
    expect(port.approves({...wall,from:[0,0,-9],target:[0,0,-7]})).toBe(true);
    expect(port.approves({...wall,from:[0,0,-9],target:[12,0,-12]})).toBe(false);
    Object.assign(sample,{pad:{x:0,y:0,top:-4,radius:8}});
    const near_pad=port.observe(request)!;
    const crossing={...leg,...near_pad,stage:'transfer',from:[-15,0,-6],target:[15,0,-6]} as const;
    expect(port.approves(crossing)).toBe(false);
    expect(port.approves({...crossing,from:[-15,0,0],target:[15,0,0]})).toBe(true);
    expect(port.approves({...leg,...near_pad})).toBe(false);
    Reflect.deleteProperty(sample,'pad');
    sample.age=751;
    expect(port.observe(request)).toBeUndefined();
    sample.age=5;
    sample.probe_active=true;
    expect(port.observe(request)).toBeUndefined();
    sample.probe_active=false;
    sample.version++;
    expect(port.approves(leg)).toBe(false);
    expect(port.observe(request)?.configuration).not.toBe(facts.configuration);
    expect(port.approves(leg)).toBe(false);
});
it('should separate a fixed setter from stock contacts on a shared input',()=>{
    const {dock,frame,sample}=fixture();
    dock.stock_probe=false;
    dock.setter=true;
    const port=bench_connection(base,frame).probe_qualification!;
    expect(port.supports(1,'tool_length')).toBe(true);
    expect(port.supports(1,'tool_diameter')).toBe(false);
    expect(port.supports(1,'z_surface')).toBe(false);
    const axis={value:0,unit:'mm',validity:'known',observed_at:20} as const;
    const snapshot={session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:20,
        capabilities:{}, axes:{}, outputs:{}, temperatures:{}, job:{state:'idle'}, alarms:[],
        probe:'open',status_machine_axes:{x:axis,y:axis,z:axis}} as const;
    const request={kind:'observe',routine:'tool_length',now_ms:1000,snapshot} as Parameters<typeof port.observe>[0];
    const pad={x:20,y:0,top:-22,radius:8};
    Object.assign(sample,{pad});
    expect(port.observe(request)).toBeUndefined();
    Object.assign(sample,{cutter:{length:40,radius:3}});
    expect(port.observe({...request,routine:'z_surface'})).toBeUndefined();
    const facts=port.observe(request)!;
    expect(facts.reference).toEqual([20,0,-52]);
    expect(facts.tool_reference).toBe(40);
    expect(facts.setter).toBe(true);
    const leg={...facts,kind:'clearance',run:1,from:[20,0,-10],target:[20,0,-13],requested_tool:4,
        index_degrees:0,stage:'search',sample:false,feed:60} as const;
    expect(port.approves(leg)).toBe(true);
    expect(port.approves({...leg,requested_tool:3})).toBe(false);
    expect(port.approves({...leg,target:[20,0,-14]})).toBe(false);
    expect(port.approves({...leg,target:[19,0,-13]})).toBe(false);
    expect(port.approves({...leg,from:[19,0,-10],target:[19,0,-13]})).toBe(false);
    expect(port.approves({...leg,stage:'withdraw',from:[20,0,-12],target:[20,0,-10]})).toBe(true);
    pad.x=12;
    expect(port.approves(leg)).toBe(false);
    expect(port.observe(request)).toBeUndefined();
});

it('should retire the selected dock when its machine or limits change in place',()=>{
    for (const change of [{session:'other'},{board:'replacement'},{endpoint:'ws://other.invalid'},
        {pin:'PB11'},{inverted:true},{setter:true},{axes:null}]) {
        const {frame,dock}=fixture();
        const port=bench_connection(base,frame).probe_qualification!;
        const original={...dock};
        Object.assign(dock,change);
        expect(port.supports(1,'z_surface')).toBe(false);
        Object.assign(dock,original);
        expect(port.supports(1,'z_surface')).toBe(false);
        expect(bench_connection(base,frame).probe_qualification?.supports(1,'z_surface')).toBe(true);
    }
    const {frame,dock}=fixture();
    const port=bench_connection(base,frame).probe_qualification!;
    dock.axes[0]!.max=10;
    expect(port.supports(1,'z_surface')).toBe(false);
});
