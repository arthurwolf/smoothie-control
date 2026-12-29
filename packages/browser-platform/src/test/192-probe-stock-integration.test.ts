// External
import {expect,it} from 'bun:test';
// Ours
import {COMPONENT_REGISTRY,type MachineEffect,type MachineEvent,type MachineIntent,type MachineSnapshot} from '@smoothie-control/contracts';
import {create_probing_machine} from '@smoothie-control/core';
import {config,deliver_authored,Driver,frame,screen} from '../../../core/src/test/runtime_helpers';
import {bench_connection} from '../../../../web/src/bench_probe';

type Point=[number,number,number];
/** Synthetic cuboid, isolated from the workshop, controller and host motion interface. */
class Stock {
    position:Point;
    offset:Point=[7,8,9];
    active=false;
    clamped=true;
    selected=false;
    fitted=false;
    sequence:string[]=[];
    writes:string[]=[];
    constructor(readonly x:number,readonly y:number,miss:boolean){
        this.position=miss?[156,96,0]:[x-4,y-4,0];
    }
    /** Compute ball contact from an independent cuboid, never the requested destination. */
    reply(command:string):string{
        const p=this.position;
        const x=this.x,y=this.y;
        if(command==='$G')return '[GC:G1 G54 G17 G21 G90 G94 M0 M5 M9 T0 F60 S0]';
        if(command==='$# V')return ['[current WCS: G54]','[G54:'+this.offset+']',...['G55','G56','G57','G58','G59','G59.1','G59.2','G59.3','G28','G30','G92','Tool Offset']
            .map(name=>'['+name+':0,0,0]'),'[PRB:0,0,0:0]'].join('\n');
        if(command==='G28.6')return 'X:1 Y:1 Z:1';
        if(command==='M27')return 'Not currently playing';
        if(command==='M119')return '(Probe)PB10:'+(this.active?1:0);
        if(command==='get status')return '<Idle|MPos:'+p+'|WPos:'+p.map((v,i)=>v-this.offset[i]!) +'>';
        if(command==='M400'||command==='G4 P100')return '';
        if(/^(G53 G0 |M64$|M65$|M6 T1$)/.test(command))this.sequence.push(command);
        if(command==='M64'){this.clamped=false;return '';}
        if(command==='M6 T1'){this.selected=true;return '';}
        if(command==='M65'){this.clamped=true;this.fitted=true;return '';}
        const write=command.startsWith('G10 L2 P1 ');
        const move=/^G53 G[01] /.test(command);
        if(!write&&!move&&!/^G38\.[23] /.test(command))throw Error(command);
        const destination:Point=[...p];
        for(const [,letter,value] of command.matchAll(/([XYZ])(-?[\d.]+)/g)){
            const i='XYZ'.indexOf(letter!);
            if(write)this.offset[i]=Number(value);
            else destination[i]=Number(value)+(move?0:p[i]!);
        }
        if(write){this.writes.push(command);return '';}
        this.active=false;
        if(!move){
            const insideX=p[0]>=x&&p[0]<=x+40, insideY=p[1]>=y&&p[1]<=y+40;
            if(p[0]===40&&p[1]===50&&p[2]>-30.1&&destination[2]<=-30.1){
                // Pad at -40, reference at -70, actual projection 39.9 mm.
                destination[2]=-30.1;this.active=true;
            }else if(insideX&&insideY&&p[2]>-39&&destination[2]<=-39){
                destination[2]=-39;this.active=true;
            }else if(p[2]<=-40&&insideY&&p[0]<x-1&&destination[0]>=x-1){
                destination[0]=x-1;this.active=true;
            }else if(p[2]<=-40&&insideX&&p[1]<y-1&&destination[1]>=y-1){
                destination[1]=y-1;this.active=true;
            }else if(p[2]<=-40&&insideY&&p[0]>x+41&&destination[0]<=x+41){
                destination[0]=x+41;this.active=true;
            }else if(p[2]<=-40&&insideX&&p[1]>y+41&&destination[1]<=y+41){
                destination[1]=y+41;this.active=true;
            }
        }
        this.position=destination;
        return move?'':'[PRB:'+destination+':'+(this.active?1:0)+']';
    }
}
interface BlockCase {
    routine:string;
    start:Point;
    setting?:Record<string,number>;
    offset?:Point;
    metric:string;
}
const block_cases:BlockCase[]=[
    {routine:'x_edge',start:[156,120,0],offset:[160,8,9],metric:'Origin X 160 mm'},
    {routine:'x_edge',start:[204,120,0],setting:{side:1},offset:[200,8,9],metric:'Origin X 200 mm'},
    {routine:'y_edge',start:[180,96,0],offset:[7,100,9],metric:'Origin Y 100 mm'},
    {routine:'y_edge',start:[180,144,0],setting:{side:1},offset:[7,140,9],metric:'Origin Y 140 mm'},
    {routine:'rotated_rectangle',start:[181,119,0],setting:{width:40,height:40,angle:0},offset:[180,120,9],metric:'Across 40 mm'},
    {routine:'edge_angle',start:[180,100,0],setting:{angle:0},metric:'Rotation 0°'},
    {routine:'part_presence',start:[180,120,0],setting:{x_spot:180,y_spot:120,datum:-40},metric:'Top Z -40 mm'},
    {routine:'repeatability',start:[180,120,0],setting:{x_spot:180,y_spot:120},metric:'Mean Z -40 mm'},
    {routine:'surface_inclination',start:[180,120,0],metric:'Tilt 0°'},
    {routine:'surface_map',start:[180,120,0],setting:{grid:3},metric:'Min Z -40 mm'},
    {routine:'box_centre',start:[183,117,-34],offset:[180,120,9],metric:'Depth 40 mm'},
    {routine:'stock_envelope',start:[183,117,-34],offset:[180,120,-40],metric:'Origin Z -40 mm'},
    {routine:'outside_width',start:[183,117,-34],setting:{across:0},offset:[180,8,9],metric:'Width 40 mm'},
    {routine:'outside_width',start:[183,117,-34],setting:{across:1},offset:[7,120,9],metric:'Width 40 mm'},
];
interface Scenario {x:number;y:number;miss?:boolean;setter?:boolean;pickup?:boolean;block?:BlockCase}
const scenarios:Scenario[]=[
    {x:160,y:100,setter:true,pickup:true},{x:160,y:100,pickup:true},{x:160,y:100,miss:true,pickup:true},
    {x:160,y:100},{x:205.2,y:61.6,miss:true},{x:205.2,y:61.6},{x:160,y:100,setter:true},
    ...block_cases.map(block=>({x:160,y:100,block})),
];
for(const {x,y,miss=false,setter=false,pickup=false,block} of scenarios)
it(block?'should verify '+block.routine+' from '+block.start+' against a 40 mm block':pickup?'should '+(miss?'stop at a failed clamp':'verify all seven pickup steps')+(setter?' for a cutter':' for a probe')+' on the panel':setter?'should measure cutter length and wear without writing offsets':'should check G54 from the Review page with a synthetic block at '+x+','+y+(miss?' and the old start':''),async()=>{
    const stock=new Stock(x,y,miss);
    if(pickup)stock.position=[0,0,0];
    if(block)stock.position=[...block.start];
    const measure_only=setter||pickup||(block&&!block.offset);
    const endpoint='ws://fixture.invalid/command';
    const selection=bench_connection({allowed_intents:['jog','stop','query','set_work_offset','set_tool'],
        profile:{id:'fixture',family:'smoothieware',firmware_generation:'v2',transport:{kind:'websocket',url:endpoint},
            axis_map:{x:'X',y:'Y',z:'Z'},units:{x:'mm',y:'mm',z:'mm'},
            capabilities:{'query.status':true,'query.job_progress':true,'query.homing':true,'query.endstops':true,'query.modal_state':true,
                'query.firmware_identity':true,stop:true}}},{isConnected:true,smoothie_bench_probe:{
        stock_probe:!setter,setter,endpoint,session:'fixture',board:'mill',pin:'PB10',inverted:false,refresh:async()=>{},
        axes:['x','y','z'].map(id=>({id,min:id==='z'?-100:0,max:id==='z'?0:300,max_feed_rate:180})),
        ...(pickup?{cutter_pickup:setter,rack:()=>({age:0,position:stock.position,identity:'fixed fork fixture',
            occupied:stock.fitted&&!miss,clamped:stock.clamped,selected:stock.selected})}:{}),
        observation:()=>({age:0,position:stock.position,probe_active:stock.active,tool:1,assembly:'probe',generation:1,
            ...(setter?{cutter:{length:40,radius:3},pad:{x:40,y:50,top:-40,radius:8}}:{}),
            configuration:1,epoch:1,stock:'blank',version:1,top:-40,floor:-60,bounds:[x,x+40,y,y+40],rack_limit:250})}});
    const created=create_probing_machine({profile:selection.profile,
        limits:{max_receive_bytes:4096,max_write_bytes:128,max_queue_depth:16,max_receive_work_per_turn:4096,
            connect_timeout_ms:100,read_timeout_ms:100,write_timeout_ms:50},
        telemetry_policy:{stale_after_ms:100,poll_interval_ms:0},
        authorization_port:{authorize:()=>({ok:true,value:{allowed:true}})}},selection.probe_qualification!);
    if(!created.ok)throw Error(created.error.message);
    const service=created.value;
    let now=1,snapshot:MachineSnapshot|undefined;
    /** Capture snapshots even when the next command is submitted on the same turn. */
    function send(event:MachineEvent):readonly MachineEffect[]{
        const turn=service.dispatch(event);
        if(!turn.ok)throw Error(turn.error.message);
        for(const e of turn.value)if(e.kind==='snapshot_changed')snapshot=e.snapshot;
        return turn.value;
    }
    /** No transport is installed. Exercise the production WebSocket encoder and reply parser. */
    function issue(intent:MachineIntent,node_id:string){
        return send({kind:'request',now_ms:now++,request:{key:{session_id:1,request_id:100+now},intent,
            grant_ref:{session_id:1,token:'fixture'},origin:{service:'core',session_id:1,screen_instance_id:1,node_id}}});
    }
    try{
        const open=issue({kind:'connect'},'connect').find(e=>e.kind==='open_transport');
        if(!open)throw Error('Missing open');
        const key=open.key;
        const data=(text:string)=>send({kind:'transport_data',key,now_ms:now++,bytes:new TextEncoder().encode(text)});
        send({kind:'transport_opened',key,now_ms:now++});
        data('[zprobe]\nenable=true\nprobe_pin=PB10\n\x1a');
        data('FIRMWARE_NAME:Smoothieware2, FIRMWARE_VERSION:native-experimental, PROTOCOL_VERSION:1.0\nok\n');
        if(!snapshot)throw Error('Missing status');
        for(const routine of block?[block.routine]:pickup?['fit_probe']:setter?['tool_length','tool_wear','breakage_check']:['outside_corner','z_surface']){
            const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:800,height:480}});
            try{
                driver.load(screen('entry',[],{session_defaults:{probe_routine:routine,
                    ['p_'+routine+'_safe_z']:stock.position[2],
                    ...Object.fromEntries(Object.entries(block?.setting??{}).map(([field,value])=>['p_'+routine+'_'+field,value])),
                    ['p_'+routine+'_travel']:setter?3:15,['p_'+routine+'_error']:setter?1:3,
                    p_tool_length_tool_length:40,p_z_surface_x_spot:x+8,p_z_surface_y_spot:y+8}}));
                driver.send({kind:'machine_snapshot',snapshot});
                const read=driver.send({kind:'navigate',mode:'push',target:pickup?'shared/machine-v1/probing/fit_probe.yaml':'shared/machine-v1/probing/review.yaml'}).find(e=>e.kind==='read_content');
                if(!read)throw Error('Missing Review');
                let page=frame(await deliver_authored(driver,read));
                for(const id of measure_only?['probe_review','probe_start','probe_discard']:['probe_review','probe_start','probe_apply','probe_discard']){
                    const box=page.nodes.find(n=>n.id===id)?.clip;
                    if(!box?.width||!box.height)throw Error(id+' missing '+JSON.stringify(snapshot.probing));
                    const pointer={source:'pointer' as const,id:1,repeat:false,x:box.x+box.width/2,y:box.y+box.height/2};
                    driver.send({kind:'input',event:{...pointer,kind:'pointer_down',timestamp:driver.now+1}});
                    const effect=driver.send({kind:'input',event:{...pointer,kind:'pointer_up',timestamp:driver.now+1}}).find(e=>e.kind==='machine_request');
                    if(!effect)throw Error('No request '+id);
                    let effects=issue(effect.intent,id);
                    for(let step=0;step<4000&&!effects.some(e=>e.kind==='request_completed');step++){
                        const commands=effects.flatMap(e=>e.kind==='websocket_send'?[new TextDecoder().decode(e.bytes).trim()]:[]);
                        expect(commands).toHaveLength(1);
                        const reply=stock.reply(commands[0]!);
                        effects=data((reply?reply+'\n':'')+'ok\n');
                    }
                    const result=effects.find(e=>e.kind==='request_completed');
                    if(!result)throw Error('No completion');
                    if(pickup&&id==='probe_review')expect(stock.sequence).toEqual([]);
                    if(pickup&&id==='probe_start'){
                        expect(stock.sequence).toEqual(['G53 G0 X40 Y285','M64','M6 T1','G53 G0 Z-52','M65',
                            ...(miss?[]:['G53 G0 Y240','G53 G0 Z0'])]);
                        expect(snapshot.probing?.verified).toBe(!miss);
                        if(!miss)expect(snapshot.probing?.stage).toBe(setter?'Cutter fitted':'Probe fitted');
                        expect(stock.position).toEqual(miss?[40,285,-52]:[40,240,0]);
                    }
                    if(miss&&id==='probe_start'){
                        expect(result.result.ok).toBe(false);
                        expect(stock.position).not.toEqual([156,96,0]);
                        expect(stock.writes).toEqual([]);
                        expect(stock.offset).toEqual([7,8,9]);
                        expect(snapshot.capabilities.probe_apply).not.toBe(true);
                        return;
                    }
                    if(!result.result.ok)throw Error(id+' '+stock.position+' '+result.result.error.message);
                    driver.send({kind:'machine_completed',key:effect.key,result:result.result,delivery_state:'acknowledged'});
                    page=frame(driver.send({kind:'machine_snapshot',snapshot}));
                    if(setter&&!pickup&&id==='probe_start'){
                        expect(snapshot.probing?.review).toContain(routine==='tool_length'?'T1 length 39.9 mm':'Loss 0.1 mm');
                        if(routine!=='tool_length'){
                            expect(snapshot.probing?.review).toContain('Reference length 40 mm');
                            expect(snapshot.probing?.review).toContain('T1 length 39.9 mm');
                        }
                        if(routine==='tool_wear')expect(snapshot.probing?.review).toContain('Wear limit exceeded');
                        if(routine==='breakage_check')expect(snapshot.probing?.review).not.toContain('Breakage limit exceeded');
                        expect(snapshot.capabilities.probe_apply).not.toBe(true);
                    }
                    if(block&&id==='probe_start'){
                        expect(snapshot.probing?.verified).toBe(true);
                        expect(snapshot.probe_history?.[0]?.routine).toBe(routine);
                        expect(snapshot.probe_history?.[0]?.report.split('\n')).toContain(block.metric);
                        expect(stock.writes).toEqual([]);
                        if(measure_only)expect(snapshot.capabilities.probe_apply).not.toBe(true);
                    }
                    if(id==='probe_apply')expect(snapshot.probing?.review).toContain('Offsets verified');
                }
            }finally{driver.runtime.dispose();}
        }
        if(measure_only||block){
            expect(stock.writes).toHaveLength(block?.offset?1:0);
            expect(stock.offset).toEqual(block?.offset??[7,8,9]);
            if(block?.offset){
                const axes=['X','Y','Z'].flatMap((axis,i)=>block.offset![i]===[7,8,9][i]?[]:[axis+block.offset![i]]);
                expect(stock.writes).toEqual(['G10 L2 P1 '+axes.join(' ')]);
            }
            return;
        }
        expect(stock.offset).toEqual([x,y,-40]);
        expect(stock.writes).toEqual(['G10 L2 P1 X'+x+' Y'+y,'G10 L2 P1 Z-40']);
    }finally{service.dispose();}
},30000);
