// External
import {expect, it} from 'bun:test';
// Ours
import {COMPONENT_REGISTRY, type MachineConfig, type MachineEffect, type MachineEvent,
    type MachineIntent,type MachineSnapshot,type RenderFrame} from '@smoothie-control/contracts';
import {compile_screen_edit_preview,create_probing_machine,render_screen_edit_preview,type ProbeQualification} from '../index';
import {config,deliver_authored,Driver,frame,screen} from './runtime_helpers';

const catalogue=await Bun.file(new URL('../../../../contracts/native/include/smoothie_control/probe_catalog.inc',import.meta.url)).text();
const entries=[...catalogue.matchAll(/^SC_PROBE\((\w+), (\w+), .*?, (\w+), \w+, \d+, "/gm)];
/** Compile the same authored Review page once for all read-only snapshots. */
async function editor_pack():Promise<Uint8Array>{
    const path='shared/machine-v1/probing/review.yaml';
    const original=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/machine-v1/probing/review.yaml',import.meta.url)).arrayBuffer());
    const runtime=config();
    const pack=compile_screen_edit_preview({path,original,candidate:original,viewport:runtime.viewport,limits:runtime.limits,
        registry:COMPONENT_REGISTRY,registry_sha256:new Uint8Array(32),dependencies:{}});
    if(!pack.ok)throw Error(pack.error.message);
    return pack.value;
}
const review_pack=await editor_pack();

/** No controls may issue actions in the editor, including after a fault. */
function check_editor(machine:MachineSnapshot):void{
    const preview=render_screen_edit_preview({pack:review_pack,config:config(),machine});
    if(!preview.ok)throw Error(preview.error.message);
    const nodes=preview.value.nodes;
    expect(nodes.every(node=>!node.interaction.enabled)).toBe(true);
    expect(nodes.find(n=>n.id==='review_status')?.text).toBe(machine.probing?.review);
    expect(nodes.find(n=>n.id==='probe_preview')?.draw?.length).toBeGreaterThan(0);
}

const limits={min:-150,max:150,max_feed_rate:180};
const capabilities=Object.fromEntries(['query.modal_state','query.job_progress','query.status','query.endstops','query.homing',
    'query.machine_config','query.firmware_identity','query.work_systems','probe_search','probe_search.Z',
    'probe_search.X','probe_search.Y','probe_sample.X','probe_sample.Y','probe_sample.Z','probe_cycle','stop'].map(key=>[key,true]));
const profile:MachineConfig['profile']={
    id:'test-rig',family:'smoothieware',firmware_generation:'v2',firmware_version:'test-v2',
    transport:{kind:'serial',baud_rate:115200},capabilities,
    axis_map:{x:'X',y:'Y',z:'Z'},units:{x:'mm',y:'mm',z:'mm'},axis_limits:{x:limits,y:limits,z:limits}
};

// Independent dimensions of the nominal fixture in machine millimetres.
// A 1 mm ball touches a 20 mm bore at radius 9. The 30 mm square
// clears at the second 10 mm scan and the setter plane is at Z -42.
const expected_metrics:Readonly<Record<string,Readonly<Record<string,number>>>>={
    x_edge:{'Origin X':4},
    y_edge:{'Origin Y':4},
    z_surface:{'Origin Z':0},
    z_plate:{'Origin Z':-3},
    step_height:{Step:3,'First Z':0,'Second Z':3},
    outside_corner:{'Origin X':4,'Origin Y':4},
    inside_corner:{'Origin X':14,'Origin Y':10},
    angled_corner:{'Included angle':75,'Centre X':0,'Centre Y':0},
    hole_centre:{Diameter:20,'Centre X':0,'Centre Y':0},
    round_boss:{Diameter:22,'Centre X':0,'Centre Y':0},
    box_centre:{Width:30,Depth:30,'Origin X':0,'Origin Y':0},
    pocket_centre:{Width:28,Depth:20,'Origin X':0,'Origin Y':0},
    slot_centre:{Width:16,'Origin X':0},
    outside_width:{Width:30,'Origin X':0},
    edge_angle:{Rotation:0,Rise:0},
    rotated_rectangle:{Rotation:0,Across:20,Along:28,'Centre X':0,'Centre Y':0},
    two_hole_alignment:{Spacing:24,Rotation:8,'Centre X':0,'Centre Y':0},
    surface_inclination:{Tilt:0,'X slope':0,'Y slope':0},
    angled_slot:{Rotation:0,Across:12,'Centre X':0,'Centre Y':0},
    feature_distance:{Spacing:24,'Delta X':24*Math.cos(8*Math.PI/180),'Delta Y':24*Math.sin(8*Math.PI/180)},
    three_point_circle:{Radius:11,'Centre X':0,'Centre Y':0},
    partial_arc:{Radius:11,'Centre X':0,'Centre Y':0},
    bolt_circle:{'Pitch diameter':24,'First hole':8,'Centre X':0,'Centre Y':0,'H1 diameter':9,'H6 diameter':9},
    circularity:{'Radial range':0,'Mean diameter':22},
    taper:{'Included taper':0,'Upper diameter':22,'Lower diameter':22},
    surface_map:{Range:0,'Min Z':0,'Max Z':0},
    stock_envelope:{Width:30,Depth:30,'Min X':-15,'Max Y':15,'Origin Z':0},
    part_presence:{'Top Z':0},
    displacement:{'Delta X':-14,'Delta Y':-10,Displacement:Math.hypot(14,10)},
    probe_length:{'Probe length':1},
    effective_radius:{'Effective radius':1},
    eccentricity:{'Offset X':0,'Offset Y':0},
    directional_calibration:Object.fromEntries(Array.from({length:8},(_,i)=>['Radius '+i*45,1])),
    repeatability:{Range:0,'Mean Z':0,'Sample deviation':0},
    reference_sphere:{'Sphere tip radius':1,'Sphere X':0,'Sphere Y':0,'Sphere Z':-9},
    tool_length:{'T1 length':42},
    tool_diameter:{'Tool diameter':6},
    length_compensation:{'T1 length':42,'Stored length':42,Change:0},
    breakage_check:{Loss:0,'Reference length':42},
    tool_wear:{Loss:0,'Reference length':42},
    measure_tool_rack:Object.fromEntries(Array.from({length:6},(_,i)=>['T'+(i+1)+' length',42]))
};

/** Read the persisted report independently of the live summary formatter. */
function verify_fixture(routine:string,report:string):void{
    const metrics=expected_metrics[routine];
    if(!metrics)throw Error('Missing fixture for '+routine);
    const degrees=['Included angle','Rotation','First hole','Tilt','X slope','Y slope','Included taper'];
    const lines=report.split('\n');
    for(const [name,value] of Object.entries(metrics)){
        const line=lines.find(text=>text.startsWith(name+' '));
        const unit=degrees.includes(name)?'°':' mm';
        if(!line?.endsWith(unit))throw Error('Missing '+name+' in '+report);
        const actual=Number(line.slice(name.length+1,-unit.length));
        // Controller contacts carry three decimal places. Angles derive
        // from two rounded endpoints, including a 10 mm corner baseline.
        expect(Math.abs(actual-value),routine+' '+line).toBeLessThan(degrees.includes(name) ? .01 : .005);
    }
}

const variations={
    hole_centre:'Centre shifted +1 X, −1 Y',
    outside_corner:'Second face missing',
    part_presence:'Stock absent',
    z_surface:'Input stuck on withdrawal',
    tool_wear:'Wear 0.1 mm',
    breakage_check:'Length loss 1.5 mm'
};
/** Simulated controller for testing the command channel. Never attached to a transport. */
class Rig {
    variation=false;
    position:[number,number,number]=[0,0,10];
    closed=false;
    hits=0;
    /** Return complete controller messages including stale PRB data in offset queries. */
    reply(command:string,routine:string,shape:string,stage?:string):string {
        const xyz=(precision=4)=>this.position.map(n=>n.toFixed(precision)).join(',');
        if(command==='$G')return '[GC:G1 G54 G17 G21 G90 G94 M0 M5 M9 T0 F60.0000 S0.0000]';
        if(command==='$# V')return ['[current WCS: G54]',...['G54','G55','G56','G57','G58','G59','G59.1','G59.2','G59.3','G28','G30','G92','Tool Offset']
            .map(name=>'['+name+':0,0,0]'),'[PRB:8,8,8:1]'].join('\n');
        if(command==='G28.6')return 'X:1 Y:1 Z:1';
        if(command==='M27')return 'Not currently playing';
        if(command==='M119')return '(Probe)PB10:'+(this.closed?1:0);
        if(command==='get status')return '<Idle|MPos:'+xyz()+'|WPos:'+xyz()+'>';
        if(command==='M400')return '';
        if(!/^(G53 G1|G38\.[23]) (?:[XYZ]-?[\d.]+ )+F[\d.]+$/.test(command))throw Error('Unexpected motion '+command);
        const delta=[0,0,0];
        for(const [,axis,value] of command.matchAll(/([XYZ])(-?[\d.]+)/g)){
            const i='XYZ'.indexOf(axis!);
            if(command.startsWith('G53'))this.position[i]=Number(value);
            else delta[i]=Number(value);
        }
        if(command.startsWith('G53')){
            if(command.includes('Z')&&/[XY]/.test(command))throw Error('Mixed transfer and descent');
            this.closed=this.variation&&routine==='z_surface'&&this.hits>0;return '';
        }
        if(stage==='Descend'||stage==='Transfer'){
            if(!command.startsWith('G38.3'))throw Error('Unguarded approach');
            for(const i of [0,1,2] as const)this.position[i]+=delta[i]!;
            return '[PRB:'+xyz(3)+':0]';
        }
        let gap=2.7;
        if(routine==='hole_centre')gap=9;
        if(this.variation){
            if(routine==='hole_centre'){
                const [x,y]=this.position;
                gap=delta[0]?Math.sqrt(81-(y+1)**2)+Math.sign(delta[0])*(1-x):
                    Math.sqrt(81-(x-1)**2)+Math.sign(delta[1]!)*(-1-y);
            }
            if(routine==='part_presence'||(routine==='outside_corner'&&this.hits===1))gap=Infinity;
            if(routine==='tool_wear')gap+=.1;
            if(routine==='breakage_check')gap+=1.5;
        }
        if(shape==='pattern')gap=3.5;
        if(['outside_width','box_centre','stock_envelope'].includes(routine)){
            const [x,y,z]=this.position;
            const edge=Math.max(Math.abs(x),Math.abs(y));
            gap=delta[2]?(edge>15?100:z-1):edge-16;
        }
        const travel=Math.hypot(...delta);
        this.closed=gap<=travel+.001;
        const missed=!this.closed&&!command.startsWith('G38.3');
        if(missed&&!(this.variation&&routine==='outside_corner'))throw Error('Required hit out of reach '+command);
        if(this.closed)this.hits++;
        const fraction=Math.min(1,gap/travel);
        for(const i of [0,1,2] as const)this.position[i]+=fraction*delta[i]!;
        return '[PRB:'+xyz(3)+':'+(this.closed?1:0)+']'+(missed?'\nALARM: Probe fail':'');
    }
}

/** Deliver a pointer activation through the shared engine. */
function press(driver:Driver,view:RenderFrame,id:string){
    const box=view.nodes.find(node=>node.id===id)?.clip;
    if(!box||!box.width||!box.height)throw Error('Missing button '+id);
    const pointer={source:'pointer' as const,id:1,repeat:false,x:box.x+box.width/2,y:box.y+box.height/2};
    driver.send({kind:'input',event:{...pointer,kind:'pointer_down',timestamp:driver.now+1}});
    const effect=driver.send({kind:'input',event:{...pointer,kind:'pointer_up',timestamp:driver.now+1}}).find(e=>e.kind==='machine_request');
    if(!effect)throw Error('No command from '+id);
    return effect;
}

const scenarios={
    nominal:'should run the actual Review screen against a simulated controller for ',
    invalid:'should refuse zero feed before motion for ',
    interrupted:'should inhibit Apply after a first search alarm for ',
    alternate:'should exercise an independent fixture for '
};
for(const [,routine,group,shape] of entries)
for(const scenario of ['nominal','invalid','interrupted','alternate'] as const){
if(scenario==='alternate'&&!Object.hasOwn(variations,routine!))continue;
it(scenarios[scenario]+routine,async()=>{
    if(!routine||!shape)throw Error('Invalid catalogue');
    const alternate=scenario==='alternate';
    const invalid=scenario==='invalid';
    const interrupted=scenario==='interrupted';
    const setter=group==='setter';
    const rig=new Rig();
    rig.variation=alternate;
    const fault=alternate&&['outside_corner','z_surface'].includes(routine);
    const absent=alternate&&routine==='part_presence';
    let tool=1,index_degrees:0|180=0;
    let pauses=0;
    const host:ProbeQualification={
        supports:(_,name)=>name===routine,
        approves:leg=>leg.feed>0&&leg.feed<=180&&leg.target.every(n=>Math.abs(n)<=150),
        observe:({now_ms})=>({
            machine:profile.id,session:1,configuration:1,epoch:1,tool,index_degrees,calibration:1,
            observed_at:now_ms,deadline:50000,minimum:[-150,-150,-150],maximum:[150,150,150],
            reference:[0,0,setter?-42:0],feed_limit:180,margin:.2,shaft_radius:.4,ball:1,
            vertical_correction:0,surface_z:0,scan_extent:50,floor_z:-30,runout:0,bore_tolerance:0,
            pitch_error:0,angle_error:0,pad_diameter:8,tool_reference:42,
            homed:true,interlocked:true,spindle_off:true,laser_off:true,selected_input:true,tool_seated:true,
            qualified_clear:true,solid_stock:true,swept_clear:true,entry_verified:true,setter,
            lateral:true,indexable:true,exchange:true
        })
    };
    const created=create_probing_machine({profile:{...profile,capabilities:{...capabilities,
        probe_index_feedback:true,probe_exchange_feedback:true,probe_write:interrupted}},
        limits:{max_receive_bytes:4096,max_write_bytes:128,max_queue_depth:4,max_receive_work_per_turn:4096,
            connect_timeout_ms:100,read_timeout_ms:100,write_timeout_ms:50},
        telemetry_policy:{stale_after_ms:100,poll_interval_ms:0},
        authorization_port:{authorize:()=>({ok:true,value:{allowed:true}})}
    },host);
    if(!created.ok)throw Error(created.error.message);
    const service=created.value;
    const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:800,height:480}});
    let now=1,snapshot:MachineSnapshot|undefined;
    const output=process.env.NI_BUILD_REMOTE_JOB&&process.env.SC_PROBE_TRACES;
    const traces=new Map<string,MachineSnapshot>();
    const timeline:MachineSnapshot[]=[];
    let last_step='';
    /** Feed native service events without a simulator shortcut in the coordinator. */
    function send(event:MachineEvent):readonly MachineEffect[]{
        const turn=service.dispatch(event);
        if(!turn.ok)throw Error(turn.error.message);
        for(const effect of turn.value)if(effect.kind==='snapshot_changed'){
            snapshot=effect.snapshot;
            const state=snapshot.probing;
            if(state){
                const phase=state.verified?'result':state.stage==='Search'?'search':'';
                if(phase)traces.set(phase+'-'+state.contacts.length,snapshot);
                if(!output)continue;
                // Preserve intermediate travel and operator checkpoints separately
                // from the fixed visual comparison set. Never invent positions.
                if(snapshot.capabilities.probe_stop||state.verified||['Part absent','Stopped','Fault'].includes(state.stage)){
                    const step=JSON.stringify([state.stage,state.position,state.leg_start,state.destination,state.contacts.length,state.scan_samples]);
                    if(step!==last_step)timeline.push(snapshot);
                    last_step=step;
                }
            }
        }
        return turn.value;
    }
    /** The panel controls the intent while the host supplies the grant. */
    function issue(intent:MachineIntent,node_id:string):readonly MachineEffect[]{
        return send({kind:'request',now_ms:now++,request:{key:{session_id:1,request_id:100+now},intent,
            grant_ref:{session_id:1,token:'fixture'},origin:{service:'core',session_id:1,screen_instance_id:1,node_id}}});
    }
    try{
        const open=issue({kind:'connect'},'connect').find(e=>e.kind==='open_transport');
        if(!open)throw Error('No channel');
        const data=(text:string)=>send({kind:'transport_data',key:open.key,now_ms:now++,bytes:new TextEncoder().encode(text)});
        send({kind:'transport_opened',key:open.key,now_ms:now++});
        data('[zprobe]\nenable=true\nprobe_pin=PB10\n\x1a');
        data('FIRMWARE_NAME:Smoothieware2, FIRMWARE_VERSION:test-v2, PROTOCOL_VERSION:1.0\nok\n');
        if(!snapshot)throw Error('No snapshot');
        const prefix='p_'+routine+'_';
        const defaults={probe_routine:routine,[prefix+'safe_z']:10,
            [prefix+'error']:2.3,[prefix+'measure']:!interrupted,[prefix+'progressive']:false,
            ...(setter?{[prefix+'tool_length']:42}:{})};
        driver.load(screen('entry',[],{session_defaults:defaults}));
        driver.send({kind:'machine_snapshot',snapshot});
        const read=driver.send({kind:'navigate',mode:'push',target:'shared/machine-v1/probing/review.yaml'}).find(e=>e.kind==='read_content');
        if(!read)throw Error('Missing screen');
        let page=frame(await deliver_authored(driver,read));
        const actions=['probe_review','probe_start'];
        for(const id of actions){
            const effect=press(driver,page,id);
            let intent=effect.intent;
            if(invalid){
                // Exercise service validation even if a normal editor would
                // clamp this value. Never fabricate a motion request.
                if(intent.kind!=='probe_cycle'||!intent.selection||id!=='probe_review')throw Error('Expected Review');
                intent={...intent,selection:{...intent.selection,values:{...intent.selection.values,feed:0}}};
            }
            let effects=issue(intent,id);
            let alarm=false;
            for(let step=0;step<5000&&!effects.some(e=>e.kind==='request_completed');step++){
                const lines=effects.flatMap(e=>e.kind==='write_bytes'?[e.bytes]:[]);
                if(lines.length!==1)throw Error('Expected single leg');
                const command=new TextDecoder().decode(lines[0]!).trim();
                if(invalid||alarm)expect(command).not.toMatch(/^(G38|G53|G10|M6 |G43)/);
                if(interrupted&&!alarm&&command.startsWith('G38.')&&snapshot.probing?.stage==='Search'){
                    alarm=true;
                    effects=data('ALARM: Probe fail\nok\n');
                    continue;
                }
                const reply=rig.reply(command,routine,shape,snapshot.probing?.stage);
                effects=data((reply?reply+'\n':'')+'ok\n');
            }
            const result=effects.find(e=>e.kind==='request_completed');
            if(invalid||(interrupted&&id==='probe_start')){
                expect(alarm).toBe(interrupted);
                expect(result?.result.ok).toBe(false);
                expect(rig.hits).toBe(0);
                expect(snapshot.probing?.verified).not.toBe(true);
                expect(snapshot.capabilities.probe_apply).not.toBe(true);
                expect(snapshot.probe_history?.length??0).toBe(0);
                if(interrupted)expect(['Stopped','Fault']).toContain(snapshot.probing?.stage ?? '');
                return;
            }
            if(fault&&id==='probe_start'){
                expect(result?.result.ok).toBe(false);
                expect(rig.hits).toBe(1);
                expect(['Stopped','Fault']).toContain(snapshot.probing?.stage ?? '');
                break;
            }
            if(!result?.result.ok)throw Error(id+' at '+rig.position+' after '+rig.hits+' hits '+JSON.stringify(result));
            driver.send({kind:'machine_completed',key:effect.key,result:result.result,delivery_state:'acknowledged'});
            page=frame(driver.send({kind:'machine_snapshot',snapshot}));
            const progress=snapshot.probing;
            if(progress?.stage==='Index'||progress?.stage==='Change tool'){
                expect(snapshot.capabilities.probe_stop).toBe(true);
                expect(snapshot.probe_history?.length??0).toBe(0);
                if(++pauses>6)throw Error('Repeated pause');
                if(progress.stage==='Index'){
                    expect(rig.hits).toBe(4);
                    expect(progress.review).toContain('180 degrees');
                    index_degrees=180;
                }else{
                    expect(rig.hits).toBe(tool);
                    expect(progress.review).toContain('Fit T'+(tool+1));
                    expect(progress.review).toContain('T'+tool+' length 42 mm');
                    tool++;
                }
                actions.push('probe_start');
            }
        }
        expect(traces.size).toBeGreaterThan(0);
        for(const observation of traces.values())check_editor(observation);
        if(fault||absent)check_editor(snapshot);
        if(output)await Bun.write(output+'/'+routine+(alternate?'.variant':'')+'.json',JSON.stringify({
            defaults,frames:[...traces.values()],timeline,shape,group,
            variation:alternate?variations[routine as keyof typeof variations]:undefined}));
        if(fault||absent){
            if(absent)expect(snapshot.probing?.stage).toBe('Part absent');
            expect(snapshot.probing?.verified).toBe(false);
            expect(snapshot.capabilities.probe_apply).toBeFalsy();
            expect(snapshot.probe_history?.length??0).toBe(0);
            return;
        }
        if(alternate){
            const report=snapshot.probing?.review;
            if(routine==='hole_centre'){
                expect(report).toContain('Centre X 1 mm');
                expect(report).toContain('Centre Y -1 mm');
            }else expect(report).toContain(routine==='tool_wear'?'Wear limit exceeded':'Breakage limit exceeded');
        }
        expect(pauses).toBe(routine==='eccentricity'?1:routine==='measure_tool_rack'?5:0);
        expect(rig.hits).toBeGreaterThan(0);
        expect(snapshot.probing?.verified).toBe(true);
        const scan=snapshot.probing?.scan_samples??[];
        const sides=routine==='outside_width'?2:['stock_envelope','box_centre'].includes(routine)?4:0;
        // The simulated square has a 15 mm half-width. A 10 mm interval
        // must find its top, then clear the edge at 20 mm on every side.
        expect(scan.length).toBe(sides*8);
        for(let i=0;i<scan.length;i+=8){
            expect(Math.hypot(scan[i]!,scan[i+1]!)).toBeCloseTo(10,3);
            expect(scan[i+2]).toBe(1);
            expect(scan[i+3]).toBe(1);
            expect(Math.hypot(scan[i+4]!,scan[i+5]!)).toBeCloseTo(20,3);
            expect(scan[i+6]).toBeLessThan(0);
            expect(scan[i+7]).toBe(0);
        }
        if(sides)expect(snapshot.probing?.contacts.length).toBe((sides+1)*6);
        expect(snapshot.probe_history?.[0]?.routine).toBe(routine);
        if(!alternate)verify_fixture(routine!,snapshot.probe_history![0]!.report);
        if(routine==='length_compensation'||routine==='measure_tool_rack'){
            expect(snapshot.probing?.review).toContain('Tool table unchanged');
        }
        if(routine==='length_compensation'){
            expect(snapshot.probing?.review).toContain('Stored length 42 mm');
            expect(snapshot.probing?.review).toContain('Change ');
        }
        expect(page.nodes.some(n=>n.id==='probe_apply')).toBe(false);
        expect(page.nodes.find(n=>n.id==='probe_preview')?.draw?.length).toBeGreaterThan(0);
        if(setter){
            const drawing=page.nodes.find(n=>n.id==="probe_preview")?.draw??[];
            expect(drawing.filter(mark=>mark.kind==="triangle").length).toBeGreaterThanOrEqual(4);
            expect(page.nodes.find(n=>n.id==="review_summary")?.text??"").not.toContain("Ball radius");
        }
        expect(snapshot.capabilities.probe_tool_hold).toBe(Boolean(alternate&&routine==='breakage_check'));
        if(alternate&&routine==='breakage_check'){
            expect(snapshot.probing?.review).toContain('Tool hold');
            const discard=press(driver,page,'probe_discard');
            const dismissed=issue(discard.intent,'probe_discard').find(e=>e.kind==='request_completed');
            expect(dismissed?.result.ok).toBe(true);
            expect(snapshot.probing).toBeUndefined();
            expect(snapshot.capabilities.probe_tool_hold).toBe(true);
            const blocked:MachineIntent[]=[{kind:'job_start'},{kind:'job_resume'},{kind:'console_command',text:'M24'}];
            for(const intent of blocked){
                const effects=issue(intent,intent.kind);
                expect(effects.some(e=>e.kind==='write_bytes')).toBe(false);
                expect(effects.find(e=>e.kind==='request_completed')).toMatchObject({
                    delivery_state:'not_sent',result:{ok:false,error:{code:'invalid_state',message:'Tool breakage hold. Recheck the affected slot.'}}
                });
            }
        }
    }finally{driver.runtime.dispose();service.dispose();}
},30000);
}
