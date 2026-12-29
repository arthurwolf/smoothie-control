// Ours
import {DEFAULT_LIMITS,COMPONENT_REGISTRY,type CoreEvent,type MachineSnapshot,type JsonValue,type Result} from '@smoothie-control/contracts';
import {create_runtime,decode_theme} from '@smoothie-control/core';
import {TextMeasurement} from '../../packages/browser-platform/src/render/text_measurement';
import {SceneRenderer} from '../../packages/browser-platform/src/render/scene_renderer';
import {AssetCache} from '../../packages/browser-platform/src/render/asset_cache';

interface Case {
    width:number; height:number;
    defaults:Record<string,JsonValue>;
    snapshot:MachineSnapshot;
    theme:string; review:string; verify_controls?:boolean;
}
/** Surface errors in the browser test instead of silently recording a blank view. */
function checked<T>(result:Result<T>):T{
    if(!result.ok)throw Error(result.error.message);
    return result.value;
}
const encode=(value:string):Uint8Array=>new TextEncoder().encode(value);
const reject=(error:{message:string}):never=>{throw Error(error.message);};
const assets=new AssetCache({generation:()=>0,read:async()=>{throw Error('Unexpected image');}},
    blob=>createImageBitmap(blob),URL,1024,()=>{});
let previous:SceneRenderer|undefined;
/** Recreate a Review screen from captured controller observations with real browser text metrics. */
function paint({width,height,defaults,snapshot,theme,review,verify_controls}:Case){
    const tokens=checked(decode_theme(encode(theme),DEFAULT_LIMITS));
    const metrics=new TextMeasurement(document,tokens,()=>undefined,()=>{},1024,reject);
    const runtime=checked(create_runtime({limits:DEFAULT_LIMITS,registry:COMPONENT_REGISTRY,theme:tokens,
        measurement_port:metrics,capabilities:{motion:true},viewport:{width,height,scale:1,density:1,
            orientation:width>=height?'landscape':'portrait',shape:width===height?'round':'rect',
            safe_insets:{top:0,bottom:0,left:0,right:0}}}));
    let now=0;
    const send=(event:CoreEvent extends infer E?E extends CoreEvent?Omit<E,'now_ms'>:never:never)=>
        checked(runtime.dispatch({...event,now_ms:++now} as CoreEvent));
    try{
        const entry=send({kind:'start',entry_screen:'entry.yaml',interface_id:'fixture'}).find(e=>e.kind==='read_content');
        if(!entry)throw Error('Entry failed');
        send({kind:'content_loaded',key:entry.key,path:entry.path,bytes:encode(JSON.stringify({
            schema_version:'0.1',id:'entry',root:{kind:'container',id:'root',children:[]},session_defaults:defaults}))});
        send({kind:'machine_snapshot',snapshot});
        const read=send({kind:'navigate',mode:'push',target:'shared/machine-v1/probing/review.yaml'}).find(e=>e.kind==='read_content');
        if(!read)throw Error('Review navigation failed');
        const result=send({kind:'content_loaded',key:read.key,path:read.path,bytes:encode(review)});
        const scene=result.find(e=>e.kind==='render')?.frame;
        if(!scene)throw Error('Review failed '+JSON.stringify(result).slice(0,250));
        const surface=document.getElementById('surface')!;
        previous?.dispose();
        surface.replaceChildren();
        const renderer=new SceneRenderer(surface,assets,tokens,reject,1024,4096,16*1024*1024,metrics);
        previous=renderer;
        checked(renderer.render(scene));
        // A controller alarm replaces the entire scene, including the cycle controls.
        const alarm=scene.nodes.find(n=>n.id==='~alarm.reason');
        if(alarm){
            const unlock=scene.nodes.find(n=>n.id==='~alarm.unlock');
            if(snapshot.probing?.stage!=='Stopped'||!alarm.text||!alarm.clip.width||!alarm.clip.height||
                !unlock?.clip.width||!unlock.clip.height||scene.nodes.some(n=>n.id==='probe_apply')||
                snapshot.capabilities.probe_apply)throw Error('Unsafe alarm scene');
            return {width,height,alarm:alarm.text,action:unlock.bounds};
        }
        const preview=scene.nodes.find(n=>n.id==='probe_preview');
        const status=scene.nodes.find(n=>n.id==='review_status');
        if(!status?.text||!status.clip.width||!status.clip.height)
            throw Error('Missing probe readings '+JSON.stringify([defaults.probe_routine,width,height,snapshot.probing?.stage]));
        const ended=snapshot.probing?.verified||['Part absent','Fault','Stopped'].includes(snapshot.probing?.stage??'');
        const action=scene.nodes.find(n=>n.id===(ended?'probe_discard':'probe_stop'));
        if(!preview?.draw?.length||!preview.clip.width||!preview.clip.height||!action?.clip.width||!action.clip.height)
            throw Error('Missing preview or action '+JSON.stringify([defaults.probe_routine,width,height,snapshot.probing?.stage,preview?.bounds,action?.bounds]));
        const canvas=surface.querySelector('canvas');
        if(!canvas||!canvas.width||!canvas.height)throw Error('Missing canvas');
        let routed:string|undefined;
        if(verify_controls){
            // The test runtime has no transport. Only inspect the emitted
            // request. Leave the displayed framebuffer and replay inert.
            const box=action.clip;
            const pointer={source:'touch' as const,id:1,repeat:false,x:box.x+box.width/2,y:box.y+box.height/2};
            const down=send({kind:'input',event:{...pointer,kind:'pointer_down',timestamp:now+1}});
            const up=send({kind:'input',event:{...pointer,kind:'pointer_up',timestamp:now+1}});
            const requests=[...down,...up].filter(effect=>effect.kind==='machine_request');
            const intent=requests[0]?.intent;
            routed=intent?.kind==='probe_cycle'?intent.target:intent?.kind;
            if(requests.length!==1||routed!==(ended?'discard':'stop')||
                (intent?.kind==='probe_cycle'&&(intent.selection?.run!==snapshot.probing?.run||
                intent.selection?.routine!==snapshot.probing?.routine))){
                throw Error('Wrong probe control '+JSON.stringify([defaults.probe_routine,width,height,action.id,routed]));
            }
        }
        return {width,height,preview:preview.bounds,primitives:preview.draw.length,action:action.bounds,routed};
    }finally{runtime.dispose();metrics.dispose();}
}
declare global {
    interface Window { paint:typeof paint }
}
window.paint=paint;
