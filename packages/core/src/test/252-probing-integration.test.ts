// External
import {expect, it} from 'bun:test';
// Ours
import {COMPONENT_REGISTRY, type CoreEffect, type MachineSnapshot, type RenderFrame} from '@smoothie-control/contracts';
import {compile_screen_edit_preview,render_screen_edit_preview} from "../index";
import {config, deliver_authored, Driver, frame, screen, supported_size} from './runtime_helpers';

const families = ['cnc','laser','lathe','plotter','printer','marlin','prusa','smoothie-glcd','universal','universal-small','universal-large'];
const displays = [[240,240],[360,360],[640,172],[172,640],[256,144],[320,240],[480,320],[600,450],[800,480],[480,800],[1024,600],[1280,720]] as const;
const folder = 'shared/machine-v1/probing/';
const catalogue = await Bun.file(new URL('../../../../contracts/native/include/smoothie_control/probe_catalog.inc',import.meta.url)).text();
const entries = [...catalogue.matchAll(/^SC_PROBE\((\w+), (\w+), .*?, (true|false)\)$/gm)];
const axis_search={probe_search:true,'probe_search.X':true,'probe_search.Y':true,'probe_search.Z':true,'probe_sample.Z':true};
const qualified={...axis_search,probe_cycle:true,probe_qualified_only:true};
const snapshot:MachineSnapshot = {
    session_id:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,axes:{},outputs:{},temperatures:{},job:{state:'idle'},alarms:[],
    capabilities:{...qualified,...Object.fromEntries(entries.map(([,key])=>['probe_supported.'+key,true]))},
    interface_profile:{status:'ready',source:'fixture',printer:false,cnc:true,laser:false,plotter:false,lathe:false,extruder:false,
        heated_bed:false,spindle:false,probe:true,fan:false,hotend_output:'',bed_output:'',fan_output:'',spindle_output:'',
        hotend_unit:'',bed_unit:'',fan_unit:'',spindle_unit:'',tool_count:0,unmapped_count:0},
};

/** Use the public WebAssembly runtime with the panel geometry in the plan. */
function panel(width:number,height:number):Driver {
    return new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,
        shape:width===height?'round':'rect',orientation:width<height?'portrait':'landscape'}});
}

/** Follow actual aliases and reject a motion side effect anywhere during setup. */
async function open_page(driver:Driver,effects:readonly CoreEffect[]):Promise<RenderFrame> {
    expect(effects.some(e=>e.kind==='machine_request')).toBe(false);
    const read=effects.find(e=>e.kind==='read_content');
    if(!read)throw Error('Missing probe navigation');
    const page=await deliver_authored(driver,read);
    expect(page.filter(e=>e.kind==='diagnostic'||e.kind==='machine_request')).toEqual([]);
    return frame(page);
}

/** Send a complete touch through hit testing. */
function tap(driver:Driver,view:RenderFrame,id:string):readonly CoreEffect[] {
    const box=view.nodes.find(n=>n.id===id)?.clip;
    if(!box||box.width<=0||box.height<=0)throw Error('Unreachable control '+id);
    const pointer={timestamp:driver.now+1,source:'pointer' as const,repeat:false,id:1,x:box.x+box.width/2,y:box.y+box.height/2};
    driver.send({kind:'input',event:{...pointer,kind:'pointer_down'}});
    return driver.send({kind:'input',event:{...pointer,kind:'pointer_up',timestamp:driver.now+1}});
}

it('should gate catalogue links in all applicable family layouts',async()=>{
    for(const family of families)for(const [width,height] of displays){
        if(!supported_size(family,width,height))continue;
        const driver=panel(width,height);
        const start=driver.send({kind:'start',interface_id:family,entry_screen:'probe.yaml'});
        driver.send({kind:'machine_snapshot',snapshot});
        const page=await open_page(driver,start);
        expect(page.nodes.some(n=>n.id==='probe_catalogue'),family+' '+width+'x'+height).toBe(true);
        for(const capabilities of [axis_search,qualified,{...snapshot.capabilities,probe_cycle:false}]){
            const limited=frame(driver.send({kind:'machine_snapshot',snapshot:{...snapshot,capabilities}}));
            expect(limited.nodes.some(n=>n.id==='probe_catalogue')).toBe(false);
        }
        const hidden=frame(driver.send({kind:'machine_snapshot',snapshot:{...snapshot,capabilities:{}}}));
        expect(hidden.nodes.some(n=>n.id==='probe_catalogue')).toBe(false);
        driver.runtime.dispose();
    }
},60000);

it('should use the same named tolerance and unit in Extra settings and Review for every routine',async()=>{
    for(const [,key] of entries){
        if(!key)throw Error('Missing probe identifier');
        const driver=panel(800,480);
        driver.load(screen('entry',[],{session_defaults:{probe_routine:key,['p_'+key+'_check']:true}}));
        driver.send({kind:'machine_snapshot',snapshot});
        const navigate=(file:string):Promise<RenderFrame>=>open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+file+'.yaml'}));
        const extra=await navigate(key+'_extra');
        const target=extra.nodes.find(n=>n.id==='root_1_11')?.text;
        const unit=extra.nodes.find(n=>n.id==='root_1_13')?.text;
        const match=/^(.+) target \((mm|°)\)$/.exec(target??'');
        if(!match)throw Error(key+' has no named tolerance target');
        expect(unit).toBe('Tolerance ± ('+match[2]+')');
        const review=await navigate('review');
        expect(review.nodes.find(n=>n.id==='review_summary')?.text).toContain(
            match[1]+' target 0 ±0.05'+(match[2]==='mm'?' mm':'°'));
        driver.runtime.dispose();
    }
},60000);

it('should separate required Z contact from a permitted no-contact search',async()=>{
    const driver=panel(320,240);
    const start=driver.send({kind:'start',interface_id:'cnc',entry_screen:folder+'inspection.yaml'});
    const capabilities={...qualified,'probe_search.X':false,'probe_search.Y':false,
        'probe_sample.Z':false,'probe_supported.surface_map':true,
        'probe_supported.part_presence':true,'probe_supported.stock_envelope':true};
    driver.send({kind:'machine_snapshot',snapshot:{...snapshot,capabilities}});
    const map=await open_page(driver,start);
    expect(map.nodes.some(n=>n.id==='picture_surface_map')).toBe(true);
    expect(map.nodes.some(n=>n.id==='picture_part_presence'||n.id==='picture_stock_envelope')).toBe(false);
    const both=frame(driver.send({kind:'machine_snapshot',snapshot:{...snapshot,
        capabilities:{...capabilities,'probe_sample.Z':true}}}));
    expect(both.nodes.some(n=>n.id==='picture_part_presence')).toBe(true);
    expect(both.nodes.some(n=>n.id==='picture_stock_envelope')).toBe(false);
    driver.runtime.dispose();
});

for(const routine of ['z_plate','fit_probe'])it('should keep recovery controls after losing permission for '+routine,async()=>{
    const driver=panel(800,480);
    driver.load(screen('entry',[],{session_defaults:{probe_routine:routine}}));
    const capabilities={...qualified,'probe_supported.x_edge':true};
    driver.send({kind:'machine_snapshot',snapshot:{...snapshot,capabilities}});
    const hidden=await open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+(routine==='fit_probe'?'fit_probe.yaml':'review.yaml')}));
    expect(hidden.nodes.some(n=>n.id==='probe_review'||n.id==='probe_preview')).toBe(false);
    const probing={run:7,session:1,routine,stage:'Search',review:'Z',verified:false,
        position:[],scan_samples:[],leg_start:[0,0,10],destination:[0,0,0],contacts:[]};
    const active=frame(driver.send({kind:'machine_snapshot',snapshot:{...snapshot,probing,
        capabilities:{probe_stop:true,stop:true}}}));
    expect(active.nodes.some(n=>n.id==='probe_stop'&&n.interaction.enabled)).toBe(true);
    const activated=tap(driver,active,'probe_stop');
    const requests=activated.filter(effect=>effect.kind==='machine_request');
    expect(requests.map(request=>request.intent)).toEqual([{kind:'stop'}]);
    expect(frame(activated).nodes.find(node=>node.id==='probe_stop_result')?.text).toBe('Sending Stop…');
    const result=frame(driver.send({kind:'machine_completed',key:requests[0]!.key,
        delivery_state:routine==='fit_probe'?'not_sent':'sent_unacknowledged',
        result:{ok:false,error:{code:'fixture',message:'Simulated refusal',retryable:false}}}));
    const feedback=routine==='fit_probe'?'probe_stop_result':'probe_stop_uncertain.message';
    expect(result.nodes.find(node=>node.id===feedback)?.text).toBe(
        routine==='fit_probe'?'Stop not sent':'Stop unconfirmed · check motion');
    expect(result.nodes.some(node=>node.id==='probe_stop'&&node.interaction.enabled)).toBe(true);
    const owner=driver.runtime.get_snapshot().screen_instance_id;
    const back=driver.send({kind:'input',event:{kind:'back',source:'button',repeat:false,timestamp:driver.now+1}});
    expect(back.some(e=>e.kind==='machine_request'||e.kind==='read_content')).toBe(false);
    expect(driver.runtime.get_snapshot().screen_instance_id).toBe(owner);
    const jump=driver.runtime.dispatch({kind:'navigate',mode:'replace',target:'other.yaml',now_ms:++driver.now});
    expect(jump.ok).toBe(false);
    expect(driver.runtime.get_snapshot().screen_instance_id).toBe(owner);
    const ended=frame(driver.send({kind:'machine_snapshot',snapshot:{...snapshot,
        probing:{...probing,stage:'Stopped'},capabilities:{probe_discard:true}}}));
    expect(ended.nodes.some(n=>n.id==='probe_start'||n.id==='probe_apply')).toBe(false);
    const dismissal=tap(driver,ended,'probe_discard').find(e=>e.kind==='machine_request');
    expect(dismissal?.intent).toMatchObject({kind:'probe_cycle',target:'discard',selection:{routine,run:7}});
    driver.runtime.dispose();
});

/** Resolve the authored navigation button once, independent of captions or layout. */
async function navigation_id(page:string,target:string):Promise<string>{
    const yaml=await Bun.file(new URL('../../../../examples/shared-screens/machine-v1/probing/'+page+'.yaml',import.meta.url)).text();
    const parts=yaml.split('target: "'+folder+target+'.yaml"');
    const id=parts.length===2&&parts[1]?.match(/^\s*mode: "push"\s+id: "([^"]+)"/)?.[1];
    if(!id)throw Error('Missing button for '+page+' -> '+target);
    return id;
}

/** Reveal a scrolled control using panel focus, then activate through pointer hit testing. */
function reach(driver:Driver,page:RenderFrame,id:string):readonly CoreEffect[]{
    const effects=driver.send({kind:'input',event:{kind:'focus',node_id:id,source:'button',repeat:false,timestamp:driver.now+1}});
    const view=effects.find(e=>e.kind==='render')?.frame??page;
    return tap(driver,view,id);
}

for(const family of families)it('should reach each qualified probe review through '+family,async()=>{
    const groups=['surfaces','corners','centres','alignment','inspection','calibration','setter'];
    for(const [,key,group,geometry] of entries){
        if(!key||!group)throw Error('Invalid catalogue entry');
        const next=geometry==='true'?await navigation_id(key+'_geometry',key):undefined;
        const extra=await navigation_id(key,key+'_extra');
        const review=await navigation_id(key,'review');
        for(const [width,height] of displays){
            if(!supported_size(family,width,height))continue;
            const driver=panel(width,height);
            try{
                const start=driver.send({kind:'start',interface_id:family,entry_screen:'probe.yaml'});
                const capabilities={...qualified,stop:true,['probe_supported.'+key]:true};
                driver.send({kind:'machine_snapshot',snapshot:{...snapshot,capabilities}});
                const root=await open_page(driver,start);
                const menu=await open_page(driver,reach(driver,root,'probe_catalogue'));
                const list=await open_page(driver,reach(driver,menu,'root_1_'+groups.indexOf(group)));
                const actions=list.nodes.filter(n=>n.kind==='button'&&/^root_1_\d+_0$/.test(n.id));
                expect(actions).toHaveLength(1);
                let setup=await open_page(driver,reach(driver,list,actions[0]!.id));
                if(next)setup=await open_page(driver,reach(driver,setup,next));
                const options=await open_page(driver,reach(driver,setup,extra));
                const edited=reach(driver,options,'double');
                expect(edited.some(e=>e.kind==='machine_request')).toBe(false);
                const back=reach(driver,frame(edited),'root_2');
                expect(back.some(e=>e.kind==='machine_request')).toBe(false);
                const page=await open_page(driver,reach(driver,frame(back),review));
                expect(page.nodes.some(n=>n.id==='probe_start')).toBe(false);
                const requests=reach(driver,page,'probe_review').filter(e=>e.kind==='machine_request');
                expect(requests).toHaveLength(1);
                const check=requests[0]!;
                expect(check.intent).toMatchObject({kind:'probe_cycle',target:'review',selection:{routine:key,run:0,options:{double:true}}});
                driver.send({kind:'machine_completed',key:check.key,result:{ok:true,value:{run:7}},delivery_state:'acknowledged'});
                const probing={run:7,session:1,routine:key,stage:'Review',review:key,position:[0,0,10],scan_samples:[],leg_start:[],
                    destination:[],contacts:[],verified:false};
                const ready=frame(driver.send({kind:'machine_snapshot',snapshot:{...snapshot,probing,
                    capabilities:{...capabilities,probe_start:true,probe_discard:true}}}));
                const begin=reach(driver,ready,'probe_start').find(e=>e.kind==='machine_request')!;
                expect(begin.intent).toMatchObject({kind:'probe_cycle',target:'start',selection:{routine:key,run:7,options:{double:true}}});
                const active=frame(driver.send({kind:'machine_snapshot',snapshot:{...snapshot,
                    probing:{...probing,stage:'Search'},capabilities:{...capabilities,probe_stop:true}}}));
                expect(active.nodes.some(n=>n.id==='probe_apply'||n.id==='probe_start')).toBe(false);
                const stop=reach(driver,active,'probe_stop').find(e=>e.kind==='machine_request')!;
                expect(stop.intent.kind).toBe('stop');
                for(const request of [stop,begin])driver.send({kind:'machine_completed',key:request.key,
                    result:{ok:true,value:null},delivery_state:'acknowledged'});
                const failed=frame(driver.send({kind:'machine_snapshot',snapshot:{...snapshot,
                    probing:{...probing,stage:'Failed'},capabilities:{...capabilities,probe_discard:true}}}));
                expect(failed.nodes.some(n=>n.id==='probe_apply'||n.id==='probe_start')).toBe(false);
                const discard=reach(driver,failed,'probe_discard').find(e=>e.kind==='machine_request')!;
                expect(discard.intent).toMatchObject({kind:'probe_cycle',target:'discard',selection:{routine:key,run:7}});
            }catch(error){
                throw Error([family,key,width,height,String(error)].join(' '),{cause:error});
            }finally{driver.runtime.dispose();}
        }
    }
},300000);

it('should draw nominal geometry with a visible input and exit on all display sizes',async()=>{
    expect(entries).toHaveLength(41);
    for(const [width,height] of displays)for(const [,key,,geometry] of entries){
        if(!key)throw Error('Missing catalogue key');
        const capabilities={...qualified,['probe_supported.'+key]:true};
        for(const name of geometry==='true'?[key,key+'_geometry']:[key]){
            const driver=panel(width,height);
            driver.load(screen('entry',[],{session_defaults:{probe_routine:key}}));
            driver.send({kind:'machine_snapshot',snapshot:{...snapshot,capabilities}});
            const page=await open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+name+'.yaml'}));
            const visible=page.nodes.filter(n=>n.clip.height>15&&n.clip.width>30);
            const picture=visible.find(n=>n.id==='probe_preview');
            expect(picture?.draw?.length,name+' '+width+'x'+height).toBeGreaterThan(0);
            if(key==='bolt_circle'&&picture){
                const labels=picture.draw?.flatMap(p=>p.kind==='text'?[p.text]:[]);
                const room=picture.bounds.width>=156&&picture.bounds.height>=130;
                expect(labels,name+' '+width+'x'+height).toEqual(room?['1','2','3','4','5','6']:[]);
            }
            expect(visible.some(n=>n.id==='root_2')).toBe(true);
            expect(visible.some(n=>n.kind==='number_input'||n.kind==='button'&&n.id!=='root_2')).toBe(true);
            driver.runtime.dispose();
        }
    }
},60000);

it('should expose only the qualified routine and withdraw it on config loss',async()=>{
    for(const [,key,group,geometry] of entries){
        const driver=panel(800,480);
        const capabilities={...qualified,['probe_supported.'+key]:true};
        const start=driver.send({kind:'start',interface_id:'cnc',entry_screen:folder+group+'.yaml'});
        driver.send({kind:'machine_snapshot',snapshot:{...snapshot,capabilities}});
        const group_view=await open_page(driver,start);
        const pictures=group_view.nodes.filter(n=>n.id.startsWith('picture_'));
        expect(pictures.map(n=>n.id),String(key)).toEqual(['picture_'+key]);
        const actions=group_view.nodes.filter(n=>n.kind==='button'&&/^root_1_\d+_0$/.test(n.id));
        expect(actions,String(key)).toHaveLength(1);
        const navigation=tap(driver,group_view,actions[0]!.id);
        const expected=folder+key+(geometry==='true'?'_geometry':'')+'.yaml';
        expect(JSON.stringify(navigation)).toContain(expected);
        const setup=await open_page(driver,navigation);
        expect(setup.nodes.some(n=>n.kind==='number_input'),expected).toBe(true);
        const withdrawn=frame(driver.send({kind:'machine_snapshot',snapshot:{...snapshot,capabilities,
            interface_profile:{...snapshot.interface_profile!,probe:false}}}));
        expect(withdrawn.nodes.some(n=>n.kind==='number_input'),expected).toBe(false);
        driver.runtime.dispose();
    }
},60000);

it('should redraw the bolt pattern when the operator confirms a new hole count',async()=>{
    const driver=panel(800,480);
    const start=driver.send({kind:'start',interface_id:'cnc',entry_screen:folder+'inspection.yaml'});
    driver.send({kind:'machine_snapshot',snapshot});
    const group=await open_page(driver,start);
    const setup=await open_page(driver,tap(driver,group,'root_1_3_0'));
    const count=(view:RenderFrame):number=>view.nodes.find(n=>n.id==='probe_preview')?.draw?.filter(d=>d.kind==='ellipse').length??0;
    const labels=(view:RenderFrame):string[]=>view.nodes.find(n=>n.id==='probe_preview')?.draw?.flatMap(p=>p.kind==='text'?[p.text]:[])??[];
    expect(count(setup)).toBe(6);
    expect(labels(setup)).toEqual(['1','2','3','4','5','6']);
    tap(driver,setup,'p_bolt_circle_bolts');
    driver.send({kind:'input',event:{kind:'text',source:'keyboard',timestamp:driver.now+1,repeat:false,text:'5',edit_mode:'replace'}});
    const edited=frame(driver.send({kind:'input',event:{kind:'activate',source:'keyboard',timestamp:driver.now+1,repeat:false}}));
    expect(count(edited)).toBe(5);
    expect(labels(edited)).toEqual(['1','2','3','4','5']);
    const resize=(width:number,height:number):RenderFrame=>frame(driver.send({
        kind:'viewport_changed',viewport:{...config().viewport,width,height}
    }));
    const compact=resize(256,144);
    expect(count(compact)).toBe(5);
    expect(labels(compact)).toEqual([]);
    const wide=resize(800,480);
    expect(count(wide)).toBe(5);
    expect(labels(wide)).toEqual(['1','2','3','4','5']);
    driver.runtime.dispose();
});

it('should coalesce observed travel but immediately paint a contact or loss of position',async()=>{
    const driver=panel(800,480);
    driver.load(screen('entry',[],{session_defaults:{probe_routine:'z_plate'}}));
    driver.send({kind:'machine_snapshot',snapshot});
    await open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+'review.yaml'}));
    const update=(z:number|undefined,contacts:number[]=[]):readonly CoreEffect[]=>driver.send({
        kind:'machine_snapshot',snapshot:{...snapshot,machine_state:'Run',timestamp:1000+driver.now,
            capabilities:{...snapshot.capabilities,probe_stop:true,stop:true},
            probing:{run:7,session:1,routine:'z_plate',stage:'Search',review:'Z '+z,verified:false,
                position:z===undefined?[]:[0,0,z],scan_samples:[],leg_start:[0,0,10],destination:[0,0,0],contacts}}
    });
    const text=(effects:readonly CoreEffect[]):string|undefined=>frame(effects).nodes.find(n=>n.id==='review_status')?.text;
    expect(text(update(10))).toBe('Z 10');
    const due=driver.now+250;
    for(const z of [9,8,7]){
        expect(update(z).some(e=>e.kind==='render')).toBe(false);
        expect(driver.runtime.get_snapshot().next_deadline_ms).toBe(due);
    }
    expect(text(driver.send({kind:'tick'},due-driver.now))).toBe('Z 7');
    expect(update(6).some(e=>e.kind==='render')).toBe(false);
    expect(text(update(undefined))).toBe('Z undefined');
    expect(text(update(5))).toBe('Z 5');
    expect(update(4).some(e=>e.kind==='render')).toBe(false);
    expect(text(update(3,[0,0,3,0,0,-1]))).toBe('Z 3');
    expect(driver.send({kind:'tick'},300).some(e=>e.kind==='render')).toBe(false);
    driver.runtime.dispose();
});

it('should retain uncertain material through all bore contacts and hide a stale probe',async()=>{
    for(const [width,height] of displays){
        const driver=panel(width,height);
        driver.load(screen('entry',[],{session_defaults:{probe_routine:'hole_centre'}}));
        driver.send({kind:'machine_snapshot',snapshot});
        await open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+'review.yaml'}));
        const hits=[[9,0,-4,1,0,0],[-9,0,-4,-1,0,0],[0,9,-4,0,1,0],[0,-9,-4,0,-1,0]];
        const readings=[...hits,...hits.slice(0,2)];
        const update=(count:number,position:number[],review='Hole centre'):RenderFrame=>{
            const effects=driver.send({kind:'machine_snapshot',snapshot:{...snapshot,timestamp:1000+driver.now,
                probing:{run:1,session:1,routine:'hole_centre',stage:count===6?'result':'search',
                    review,verified:count===6,position,scan_samples:[],leg_start:[],destination:[],contacts:readings.slice(0,count).flat()}}});
            expect(effects.filter(e=>e.kind==='diagnostic'||e.kind==='machine_request')).toEqual([]);
            return frame(effects);
        };
        for(const count of [0,1,2,3,4,5,6]){
            const picture=update(count,[0,0,-4]).nodes.find(n=>n.id==='probe_preview')?.draw??[];
            expect(picture.filter(d=>d.kind==='line').length).toBeGreaterThanOrEqual(30);
            const rim=picture.filter(d=>d.kind==='ellipse');
            expect(rim).toHaveLength(count>=4?2:0);
            if(count>=4){
                expect(rim[0]!.color).not.toEqual(rim[1]!.color);
                expect(rim[0]!.rx).toBeGreaterThan(rim[1]!.rx);
            }
            const text_only=update(count,[0,0,-4],'Reading '+count);
            expect(text_only.nodes.find(n=>n.id==='review_status')?.text).toBe('Reading '+count);
            expect(text_only.nodes.find(n=>n.id==='probe_preview')?.draw).toEqual(picture);
            const stale=update(count,[]).nodes.find(n=>n.id==='probe_preview')?.draw??[];
            expect(stale.length).toBeLessThan(picture.length);
            expect(stale.filter(d=>d.kind==='line').length).toBeGreaterThanOrEqual(30);
        }
        driver.runtime.dispose();
    }
},60000);

it('should review the calibrated vertical correction separately from plate thickness',async()=>{
    const driver=panel(800,480);
    driver.load(screen('entry',[],{session_defaults:{probe_routine:'z_plate',p_z_plate_tip_correction:1.5}}));
    driver.send({kind:'machine_snapshot',snapshot});
    const setup=await open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+'z_plate.yaml'}));
    expect(setup.nodes.some(n=>n.id==='p_z_plate_tip_correction')).toBe(true);
    expect(setup.nodes.some(n=>n.id==='p_z_plate_ball'||n.id==='p_z_plate_depth')).toBe(false);
    const review=await open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+'review.yaml'}));
    const text=review.nodes.find(n=>n.id==='review_summary')?.text;
    expect(text).toContain('Tip correction 1.5 mm');
    expect(text).toContain('Plate 3 mm');
    expect(text).not.toContain('Depth');
    expect(text).not.toContain('Ball radius');
    driver.runtime.dispose();
});

it('should identify the controller stage and distinguish a missing review from a different probe routine',async()=>{
    const driver=panel(320,240);
    try{
        driver.load(screen('entry',[],{session_defaults:{probe_routine:'z_plate'}}));
        driver.send({kind:'machine_snapshot',snapshot});
        const page=await open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+'review.yaml'}));
        expect(page.nodes.find(n=>n.id==='root_0.text')?.text).toBe('Probe review');
        const check=tap(driver,page,'probe_review').find(e=>e.kind==='machine_request');
        if(!check)throw Error('Missing check request');
        const failed=frame(driver.send({kind:'machine_completed',key:check.key,delivery_state:'not_sent',
            result:{ok:false,error:{code:'fixture',message:'Simulated refusal',retryable:false}}}));
        expect(failed.nodes.find(n=>n.id==='probe_request_failed.message')?.text).toBe('Request not sent');
        expect(failed.nodes.some(n=>n.id==='probe_request_result')).toBe(false);
        const probing={run:7,session:1,routine:'z_plate',stage:'Review',review:'',verified:false,
            position:[],scan_samples:[],leg_start:[],destination:[],contacts:[]};
        const missing=frame(driver.send({kind:'machine_snapshot',snapshot:{...snapshot,probing}}));
        expect(missing.nodes.find(n=>n.id==='review_status')?.text).toBe('No review reported');
        const mismatch=frame(driver.send({kind:'machine_snapshot',snapshot:{...snapshot,
            probing:{...probing,routine:'x_edge',stage:'Search',review:'Other operation'}}}));
        expect(mismatch.nodes.find(n=>n.id==='review_conflict')?.a11y?.role).toBe('alert');
        expect(mismatch.nodes.find(n=>n.id==='review_stage')?.text).toContain('Search');
        expect(mismatch.nodes.find(n=>n.id==='review_selected_routine')?.text).toContain('z_plate');
        expect(mismatch.nodes.find(n=>n.id==='review_reported_routine')?.text).toContain('x_edge');
        expect(mismatch.nodes.some(n=>n.text==='Other operation'||n.id==='root_2'||n.id==='probe_start')).toBe(false);
    }finally{driver.runtime.dispose();}
});

it('should separate checking the plate setup from activating its reviewed run',async()=>{
    for(const [width,height] of displays){
        const driver=panel(width,height);
        driver.load(screen('entry',[],{session_defaults:{probe_routine:'z_plate',p_z_plate_plate:2.5,
            p_z_plate_double:true,p_x_edge_gap:9}}));
        const capabilities={...snapshot.capabilities,probe_cycle:true};
        driver.send({kind:'machine_snapshot',snapshot:{...snapshot,capabilities}});
        const page=await open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+'review.yaml'}));
        expect(page.nodes.some(n=>n.id==='probe_start')).toBe(false);
        const activation=tap(driver,page,'probe_review');
        const check=activation.find(e=>e.kind==='machine_request');
        expect(frame(activation).nodes.find(n=>n.id==='probe_request_result')?.text).toBe('Sending request…');
        const selection={session:1,routine:'z_plate',run:0,values:{plate:2.5},options:{double:true}};
        expect(check?.intent).toEqual({kind:'probe_cycle',target:'review',selection});
        if(!check)throw Error('Missing direct check request');
        expect(check.direct_activation).toBe(true);
        expect(check.origin.node_id).toBe('probe_review');
        const accepted=frame(driver.send({kind:'machine_completed',key:check.key,result:{ok:true,value:{run:7}},delivery_state:'acknowledged'}));
        expect(accepted.nodes.find(n=>n.id==='probe_request_result')?.text).toBe('Request accepted');
        expect(accepted.nodes.some(n=>n.id==='probe_start')).toBe(false);
        const ready=frame(driver.send({kind:'machine_snapshot',snapshot:{...snapshot,
            capabilities:{...capabilities,probe_discard:true,probe_start:true},
            probing:{run:7,session:1,routine:'z_plate',stage:'Review',review:'Z plate',position:[0,0,10],scan_samples:[],leg_start:[],
                destination:[],contacts:[],verified:false}}}));
        const start=tap(driver,ready,'probe_start').find(e=>e.kind==='machine_request');
        expect(start?.intent).toEqual({kind:'probe_cycle',target:'start',selection:{...selection,run:7}});
        if(!start)throw Error('Missing start request');
        const lost=frame(driver.send({kind:'machine_completed',key:start.key,delivery_state:'sent_unacknowledged',
            result:{ok:false,error:{code:'timeout',message:'Simulated lost reply',retryable:false}}}));
        expect(lost.nodes.find(n=>n.id==='probe_request_uncertain.message')?.text).toBe('Unconfirmed · check probe');
        expect(lost.nodes.some(n=>n.id==='probe_request_result')).toBe(false);
        driver.runtime.dispose();
    }
});

it('should keep archived positions read-only even when session and run numbers repeat',async()=>{
    const driver=panel(320,240);
    const start=driver.send({kind:'start',interface_id:'cnc',entry_screen:folder+'history.yaml'});
    const row={routine:'hole_centre',machine:'fixture',session:1,run:1,epoch:1,configuration:1,tool:4,
        calibration:1,system:1,timestamp:100,report:'Measured',x:3,y:4};
    driver.send({kind:'machine_snapshot',snapshot:{...snapshot,probe_history:[row]}});
    await open_page(driver,start);
    driver.send({kind:'host_root_changed',root:'settings',value:{probe_archive:{
        generation:7,warning:'',rows:[{...row,x:30,report:'Offsets verified · Target G55'}]
    }}});
    const effects=driver.send({kind:'input',event:{kind:'select_item',node_id:'reports',item_key:'old.7.0',
        source:'touch',timestamp:driver.now+1,repeat:false}});
    const page=frame(effects);
    const detail=page.nodes.find(n=>n.id==='detail')?.text;
    expect(detail).toContain('Earlier session');
    expect(detail).toContain('Machine XY  30, 4 mm');
    expect(detail).toContain('Target G55');
    expect(page.nodes.some(n=>n.id==='compare')).toBe(false);
    expect(effects.some(e=>e.kind==='machine_request')).toBe(false);
    driver.runtime.dispose();
});

it('should compare compatible XY results and refuse mixed calibrations',async()=>{
    for(const [width,height] of [[256,144],[360,360],[800,480]] as const){
        const driver=panel(width,height);
        const start=driver.send({kind:'start',interface_id:'cnc',entry_screen:folder+'history.yaml'});
        const records=[1,2,3,4,5].map(run=>({routine:'hole_centre',machine:'fixture',session:1,run,epoch:1,
            configuration:1,tool:4,calibration:run>3?0:run===3?2:1,system:1,timestamp:run*100,
            report:run===1?'Offsets verified · Target G55':'Measured',x:3*run,y:4*run}));
        driver.send({kind:'machine_snapshot',snapshot:{...snapshot,probe_history:records}});
        const page=await open_page(driver,start);
        expect(page.nodes.some(n=>n.id==='reports')).toBe(true);
        const select=(index:number):RenderFrame=>frame(driver.send({kind:'input',event:{kind:'select_item',
            node_id:'reports',item_key:'1.1.'+index+'.'+(index*100),source:'touch',timestamp:driver.now+1,repeat:false}}));
        let current=select(1);
        const first=current.nodes.find(n=>n.id==='detail')?.text;
        expect(first).toContain('Active G54');
        expect(first).toContain('Target G55');
        for(const [index,expected] of [[2,'XY distance 5 mm'],[3,'Incompatible points'],
            [4,'Incompatible points'],[5,'Incompatible points']] as const){
            tap(driver,current,'compare');
            current=select(index);
            expect(current.nodes.find(n=>n.id==='detail')?.text).toContain(expected);
        }
        driver.runtime.dispose();
    }
});

it('should retain saved sampling when editing a scrolled tolerance on every guarded probe options page',async()=>{
    expect(entries).toHaveLength(41);
    for(const [,key] of entries){
        if(!key)throw Error('Missing probe identifier');
        const driver=panel(320,240);
        const routine='p_'+key;
        const field=routine+'_tolerance';
        const saved={double:true,reads:3,check:true,tolerance:0.25};
        try{
            driver.load(screen('entry',[],{session_defaults:{probe_routine:key}}));
            driver.send({kind:'machine_snapshot',snapshot});
            driver.send({kind:'host_root_changed',root:'settings',value:{probe:{
                owner:'1',status:'Saved',values:{[routine]:saved}
            }}});
            const page=await open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+key+'_extra.yaml'}));
            for(const id of ['sampling_settings','tolerance_settings']){
                expect(page.nodes.find(n=>n.id===id)?.a11y?.role,key+' '+id).toBe('group');
            }
            expect(page.nodes.find(n=>n.id===field)?.clip.height,key).toBe(0);
            const focus=frame(driver.send({kind:'input',event:{kind:'focus',node_id:field,
                source:'button',repeat:false,timestamp:driver.now+1}}));
            expect(focus.nodes.find(n=>n.id==='root_2')?.bounds).toEqual(page.nodes.find(n=>n.id==='root_2')?.bounds);
            const edit=tap(driver,focus,field);
            const draft=driver.send({kind:'input',event:{kind:'text',source:'keyboard',
                timestamp:driver.now+1,repeat:false,text:'0.37',edit_mode:'replace'}});
            expect([...edit,...draft].filter(e=>e.kind==='setting_write'||e.kind==='machine_request')).toEqual([]);
            const commit=driver.send({kind:'input',event:{kind:'activate',source:'keyboard',timestamp:driver.now+1,repeat:false}});
            expect(commit.filter(e=>e.kind==='setting_write'||e.kind==='machine_request'),key).toEqual([
                {kind:'setting_write',key:'probe.save',value:{owner:'1',routine,values:{...saved,tolerance:0.37},numeric:true}}
            ]);
            const capabilities={...snapshot.capabilities,['probe_supported.'+key]:false};
            const denied=frame(driver.send({kind:'machine_snapshot',snapshot:{...snapshot,capabilities}}));
            expect(denied.nodes.some(n=>n.id===field||n.id==='double'||n.id==='restore_defaults'),key).toBe(false);
            const restored=frame(driver.send({kind:'machine_snapshot',snapshot}));
            const back=reach(driver,restored,'root_2');
            expect(back.filter(e=>e.kind==='setting_write'||e.kind==='machine_request')).toEqual([]);
            const review=await open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+'review.yaml'}));
            const summary=review.nodes.find(n=>n.id==='review_summary')?.text;
            expect(summary,key).toContain('3 retained at 30 mm/min');
            expect(summary,key).toContain('±0.37');
        }finally{driver.runtime.dispose();}
    }
},60000);

it('should restore only per-tool techniques and save only edited preferences',async()=>{
    const driver=panel(800,480);
    driver.load(screen('entry',[],{session_defaults:{probe_routine:'z_plate'}}));
    driver.send({kind:'machine_snapshot',snapshot});
    driver.send({kind:'host_root_changed',root:'settings',value:{probe:{owner:'1',status:'Saved',values:{
        p_z_plate:{double:true,reads:3},p_x_edge:{double:false}
    }}}});
    const page=await open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+'z_plate_extra.yaml'}));
    const effects=tap(driver,page,'double');
    expect(effects.find(e=>e.kind==='setting_write')).toEqual({kind:'setting_write',key:'probe.save',value:{
        owner:'1',routine:'p_z_plate',values:{double:false,reads:3},numeric:false
    }});
    expect(effects.some(e=>e.kind==='machine_request')).toBe(false);
    driver.runtime.dispose();
});

it('should paint nominal bolt geometry and observed bore contacts in the read-only editor',async()=>{
    const runtime=config();
    const source=async(file:string):Promise<Uint8Array>=>new Uint8Array(await Bun.file(
        new URL('../../../../examples/shared-screens/machine-v1/probing/'+file,import.meta.url)).arrayBuffer());
    const machine:MachineSnapshot={...snapshot,probing:{run:7,session:1,routine:'hole_centre',stage:'Search',
        review:'Last X 0 Y 0',verified:false,position:[],scan_samples:[],leg_start:[0,0,-1],destination:[-10,0,-1],contacts:[9,0,-1,1,0,0]}};
    for(const file of ['bolt_circle_geometry.yaml','review.yaml']){
        const original=await source(file);
        const pack=compile_screen_edit_preview({path:folder+file,original,candidate:original,
            viewport:runtime.viewport,limits:runtime.limits,registry:COMPONENT_REGISTRY,registry_sha256:new Uint8Array(32),
            dependencies:{[folder+'bolt_circle.yaml']:await source('bolt_circle.yaml')}});
        if(!pack.ok)throw Error(pack.error.message);
        const rendered=render_screen_edit_preview({pack:pack.value,config:runtime,machine});
        if(!rendered.ok)throw Error(rendered.error.message);
        const view=rendered.value;
        expect(view.nodes.every(node=>!node.interaction.enabled)).toBe(true);
        const draw=view.nodes.find(node=>node.id==='probe_preview')?.draw??[];
        if(file==='review.yaml'){
            expect(draw.filter(d=>d.kind==='line').length).toBeGreaterThan(30);
            expect(view.nodes.find(n=>n.id==='review_status')?.text).toBe(machine.probing?.review);
        }else expect(draw.filter(d=>d.kind==='ellipse')).toHaveLength(6);
    }
});

it('should carry whole millimetres from tool length setup to the reviewed search',async()=>{
    const driver=panel(1280,720);
    const capabilities={...qualified,'probe_supported.tool_length':true,probe_cycle:true};
    const start=driver.send({kind:'start',interface_id:'cnc',entry_screen:folder+'setter.yaml'});
    driver.send({kind:'machine_snapshot',snapshot:{...snapshot,capabilities}});
    const group=await open_page(driver,start);
    const setup=await open_page(driver,tap(driver,group,'root_1_0_0'));
    tap(driver,setup,'p_tool_length_travel');
    driver.send({kind:'input',event:{kind:'text',source:'keyboard',timestamp:driver.now+1,repeat:false,text:'3',edit_mode:'replace'}});
    driver.send({kind:'input',event:{kind:'activate',source:'keyboard',timestamp:driver.now+1,repeat:false}});
    const review=await open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+'review.yaml'}));
    expect(review.nodes.find(n=>n.id==='review_summary')?.text).toContain('Search 3 mm');
    driver.runtime.dispose();
});

it('should draw all measured neighbours and scale surface heights independently of retraction',async()=>{
    for(const n of [3,5,7]){
        const driver=panel(320,240);
        driver.load(screen('entry',[],{session_defaults:{probe_routine:'surface_map',p_surface_map_grid:n}}));
        driver.send({kind:'machine_snapshot',snapshot});
        await open_page(driver,driver.send({kind:'navigate',mode:'push',target:folder+'review.yaml'}));
        const contacts=Array.from({length:n*n},(_,i)=>{
            const row=Math.floor(i/n);
            const col=row%2?n-1-i%n:i%n;
            return [col*5,row*5,col/10,0,0,-1];
        });
        for(const flat of [false,true]){
            const effects=driver.send({kind:'machine_snapshot',snapshot:{...snapshot,timestamp:1000+driver.now,
                probing:{run:1,session:1,routine:'surface_map',stage:'Result',review:'Map',verified:true,
                    position:[],scan_samples:[],leg_start:[],destination:[],contacts:contacts.map(a=>flat?[a[0]!,a[1]!,0,0,0,-1]:a).flat()}}});
            expect(effects.filter(e=>e.kind==='diagnostic')).toEqual([]);
            const draw=frame(effects).nodes.find(v=>v.id==='probe_preview')?.draw??[];
            expect(draw.filter(d=>d.kind==='line')).toHaveLength(2*n*(n-1));
            const dots=draw.flatMap(d=>d.kind==='circle'?[d]:[]);
            expect(dots).toHaveLength(n*n);
            expect(new Set(dots.map(d=>d.color)).size).toBe(flat?1:3);
            expect(dots[n]!.color).toEqual(dots[n-1]!.color);
            if(!flat)expect(dots[0]!.radius).toBeLessThan(dots[n-1]!.radius);
        }
        driver.runtime.dispose();
    }
});
