// External
import {expect, it} from 'bun:test';
// Ours
import type {MachineConfig, MachineEffect, MachineEvent, MachineIntent, MachineSnapshot} from '@smoothie-control/contracts';
import {create_probing_machine, type ProbeQualification} from '../index';

const capabilities=Object.fromEntries(['query.modal_state','query.job_progress','query.status','query.endstops','query.homing',
    'query.machine_config','query.firmware_identity','query.work_systems','probe_search','probe_search.Z','probe_sample.Z',
    'probe_write','probe_cycle','stop','console'].map(key=>[key,true]));
const bounds={min:-30,max:30,max_feed_rate:180};

/** Run the native service inside the browser engine. No physical transport is installed. */
function transcript(mode:'success'|'miss'|'denied'|'stale'|'conflict'|'interrupted'|'transfer_hit'|'late_hit'|'wrong_pin'|'inverted'|'duplicate_pin'|'paused_file'|'missing_playback'|'competing_file'):void {
    let now=1, authorized=true;
    const profile:MachineConfig['profile']={
        id:'fixture',family:'smoothieware',firmware_generation:'v2',firmware_version:'test-v2',
        transport:{kind:'serial',baud_rate:115200},capabilities,
        axis_map:{x:'X',y:'Y',z:'Z'},units:{x:'mm',y:'mm',z:'mm'},axis_limits:{x:bounds,y:bounds,z:bounds}
    };
    const host:ProbeQualification={
        supports:(_,routine)=>routine==='z_plate',
        approves:leg=>leg.from[0]===0&&leg.from[1]===0&&leg.target[0]===0&&leg.target[1]===0,
        observe:({now_ms})=>({
            machine:'fixture',session:1,configuration:1,epoch:1,tool:4,calibration:1,
            observed_at:mode==='stale'?now_ms-2000:now_ms,deadline:3000,
            minimum:[-30,-30,-30],maximum:[30,30,30],reference:[0,0,0],
            feed_limit:180,margin:.5,shaft_radius:0,ball:0,vertical_correction:0,
            surface_z:0,scan_extent:0,floor_z:0,runout:0,bore_tolerance:0,pitch_error:0,angle_error:0,pad_diameter:0,
            homed:true,interlocked:true,spindle_off:true,laser_off:true,selected_input:true,tool_seated:true,
            qualified_clear:true,solid_stock:false,swept_clear:false,entry_verified:false,
            setter:false,lateral:false,indexable:false,exchange:false
        })
    };
    const created=create_probing_machine({profile,
        limits:{max_receive_bytes:4096,max_write_bytes:128,max_queue_depth:4,max_receive_work_per_turn:4096,
            connect_timeout_ms:100,read_timeout_ms:100,write_timeout_ms:50},
        telemetry_policy:{stale_after_ms:100,poll_interval_ms:0},
        authorization_port:{authorize:()=>({ok:true,value:{allowed:authorized}})}
    },host);
    if(!created.ok)throw Error(created.error.message);
    const service=created.value;
    let snapshot:MachineSnapshot|undefined;
    /** Capture snapshots even when the same turn also submits the next wire command. */
    function send(event:MachineEvent):readonly MachineEffect[]{
        const turn=service.dispatch(event);
        if(!turn.ok)throw Error(turn.error.message);
        for(const e of turn.value)if(e.kind==='snapshot_changed')snapshot=e.snapshot;
        return turn.value;
    }
    /** Each request carries its own host grant and panel origin. */
    function request(intent:MachineIntent):readonly MachineEffect[]{
        return send({kind:'request',now_ms:now++,request:{
            key:{session_id:1,request_id:100+now},intent,grant_ref:{session_id:1,token:'fixture'},
            origin:{service:'core',session_id:1,screen_instance_id:1,node_id:intent.kind==='probe_cycle'?'probe_'+intent.target:
                intent.kind==='unlock'?'~alarm.unlock':'connect'}
        }});
    }
    try{
        const open=request({kind:'connect'}).find(e=>e.kind==='open_transport');
        if(!open)throw Error('Missing open transport');
        const key=open.key;
        const data=(text:string):readonly MachineEffect[]=>send({kind:'transport_data',key,now_ms:now++,bytes:new TextEncoder().encode(text)});
        const lines=(effects:readonly MachineEffect[]):string[]=>effects.flatMap(e=>e.kind==='write_bytes'?[new TextDecoder().decode(e.bytes)]:[]);
        expect(lines(send({kind:'transport_opened',key,now_ms:now++}))).toEqual(['cat /sd/config.ini -d\n']);
        expect(lines(data('[zprobe]\nenable=true\nprobe_pin=PB10\n\x1a'))).toEqual(['M115\n']);
        expect(snapshot?.capabilities.probe_cycle).toBe(false);
        data('FIRMWARE_NAME:Smoothieware2, FIRMWARE_VERSION:test-v2, PROTOCOL_VERSION:1.0\nok\n');
        expect(snapshot?.capabilities.probe_cycle).toBe(true);
        expect(snapshot?.capabilities['probe_supported.z_plate']).toBe(true);
        expect(snapshot?.capabilities['probe_supported.z_surface']).toBeUndefined();
        expect(snapshot?.capabilities['probe_supported.tool_length']).toBeUndefined();
        let z=10,offset=0,hits=0,writes=0,closed=false;
        for(const target of ['review','start','apply','reconcile'] as const){
            if(target==='reconcile'&&mode!=='interrupted')break;
            let effects=request({kind:'probe_cycle',target,selection:{
                routine:'z_plate',session:1,run:target==='review'?0:1,values:{},options:{progressive:false}
            }});
            for(let step=0;step<80&&!effects.some(e=>e.kind==='request_completed');step++){
                const commands=lines(effects);
                expect(commands).toHaveLength(1);
                const command=commands[0]!.trim();
                let reply='';
                if(command==='$G'&&mode==='interrupted'&&writes&&target==='apply')reply='';
                else if(command==='$G')reply='[GC:G0 G54 G17 G21 G90 G94 M0 M5 M9 T0 F60 S0]\n';
                else if(command==='$# V'){
                    reply='[current WCS: G54]\n[G54:0,0,'+offset+']\n';
                    for(const id of ['G55','G56','G57','G58','G59','G59.1','G59.2','G59.3','G28','G30','G92','Tool Offset'])
                        reply+='['+id+':0,0,0]\n';
                    reply+='[PRB:1,2,3:1]\n';
                }else if(command==='G28.6')reply='X:1 Y:1 Z:1\n';
                else if(command==='M27'){
                    if(mode==='missing_playback')reply='';
                    else if(mode==='paused_file')reply='SD printing byte 10/100\n';
                    else if(mode==='competing_file'&&target==='apply')reply='SD printing byte 1/100\nNot currently playing\n';
                    else reply='Not currently playing\n';
                }
                else if(command==='M119'){
                    const pin=mode==='wrong_pin'?'PB11':mode==='inverted'?'PB10!':'PB10^';
                    reply='(Probe)'+pin+':'+(closed?1:0)+'\n';
                    if(mode==='duplicate_pin')reply+=reply;
                }
                else if(command==='get status'){
                    if(mode==='denied'&&target==='start')authorized=false;
                    reply='<Idle|MPos:0,0,'+z+'|WPos:0,0,'+(z-offset)+'>\n';
                }else if(command==='G38.3 Z-6 F60'){
                    expect(target).toBe('start');expect(z).toBe(10);
                    z=mode==='transfer_hit'?8:4;
                    reply='[PRB:0,0,'+z+':'+(mode==='transfer_hit'?1:0)+']\n';
                }else if(command==='G38.2 Z-15 F60'){
                    expect(target).toBe('start');expect(z).toBe(4);
                    expect(snapshot?.probing?.position).toEqual([]);
                    hits++;
                    if(mode==='miss')reply='[PRB:0,0,-11:0]\nALARM: Probe fail\n';
                    else{reply='[PRB:0,0,0:1]\n';closed=true;z=0;}
                }else if(/^G53 G1 Z(4|2|10) F60$/.test(command)){
                    expect(target).toBe('start');z=Number(command.split('Z')[1]!.split(' ')[0]);closed=false;
                }else if(command==='G10 L2 P1 Z-3'){
                    expect(target).toBe('apply');expect(z).toBe(10);expect(closed).toBe(false);
                    writes++;offset=mode==='conflict'?-4:-3;
                }else expect(command).toBe('M400');
                effects=data(reply+'ok\n'+(mode==='late_hit'&&command.startsWith('G38.2')?'[PRB:0,0,0:1]\n':''));
            }
            const done=effects.find(e=>e.kind==='request_completed');
            if(!done)throw Error('No completion for '+target);
            if(mode==='interrupted'&&target==='apply'){
                expect(done.result.ok).toBe(false);
                expect(snapshot?.capabilities.probe_reconcile).toBe(true);
                continue;
            }
            if((['paused_file','missing_playback','stale','wrong_pin','inverted','duplicate_pin'].includes(mode)&&target==='review')||(['miss','denied','transfer_hit','late_hit'].includes(mode)&&target==='start')||
                ((mode==='conflict'||mode==='competing_file')&&target==='apply')){
                expect(done.result.ok).toBe(false);break;
            }
            if(!done.result.ok)throw Error(target+' '+done.result.error.message);
        }
        expect(hits).toBe(['paused_file','missing_playback','stale','denied','transfer_hit','wrong_pin','inverted','duplicate_pin'].includes(mode)?0:1);
        expect(writes).toBe(['success','conflict','interrupted'].includes(mode)?1:0);
        expect(snapshot?.probing?.verified??false).toBe(mode==='success');
        if(!writes)expect(offset).toBe(0);
        if(mode==='miss'){
            data('Alarm|MPos:0,0,-11|WPos:0,0,-11\n');
            expect(lines(request({kind:'unlock'}))).toEqual(['M999\n']);
            expect(lines(data('ok\n'))).toEqual([]);
            expect(snapshot?.capabilities.probe_apply).toBe(false);
            expect(snapshot?.capabilities.probe_start).toBe(false);
        }
        if(mode==='success'||mode==='interrupted'){
            expect(snapshot?.probing?.review).toContain('Offsets verified\nRecheck after reset');
            expect(snapshot?.probing?.review).toContain('G54 readback (mm)\nX 0 unchanged\nY 0 unchanged\nZ -3\nActive G54');
            expect(snapshot?.probe_history?.[0]?.report).toContain('Offsets verified');
            expect(snapshot?.capabilities.probe_apply).toBe(false);
        }
        if(mode==='conflict')expect(snapshot?.probing?.review).toContain('Z -4 (requested -3)');
    }finally{service.dispose();}
}
for(const mode of ['success','miss','denied','stale','conflict','interrupted','transfer_hit','late_hit','wrong_pin','inverted','duplicate_pin','paused_file','missing_playback','competing_file'] as const)
    it('should enforce probe ownership and readback in WebAssembly when the controller fixture reports '+mode,()=>transcript(mode));
