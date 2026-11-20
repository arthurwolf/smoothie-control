import {DEFAULT_LIMITS,success,type CoreEffect,type CoreEvent,type Result,type Runtime,type RuntimeConfig,type RenderFrame} from '@smoothie-control/contracts';
import {create_runtime,decode_theme} from '@smoothie-control/core';
import {SceneRenderer} from '../../../packages/browser-platform/src/render/scene_renderer';
import {AssetCache} from '../../../packages/browser-platform/src/render/asset_cache';
import {BrowserDatabase} from '../../../packages/browser-platform/src/storage/browser_database';
import {ContentFiles} from '../../../packages/browser-platform/src/content/content_files';
import {DEFAULT_PACKAGE_LIMITS} from '../../../packages/browser-platform/src/content/source';
import toolbar from '../../../examples/flex-wrap/toolbar.yaml?raw';
import grid from '../../../examples/flex-wrap/macro-grid.yaml?raw';
import light from '../../../themes/light.yaml?raw';
function required<T>(result:Result<T>):T{if(!result.ok)throw new Error(`${result.error.code}: ${result.error.message}`);return result.value;}
const encode=(value:string)=>new TextEncoder().encode(value);
const theme=required(decode_theme(encode(light),DEFAULT_LIMITS));
const params=new URLSearchParams(location.search),example=params.get('example')??'toolbar';
const source=example==='macro-grid'?grid:toolbar;
const surface=document.querySelector<HTMLElement>('#surface')!;
// Real renderer/cache, never opened or populated: these examples contain no assets or persistence.
const database=new BrowserDatabase('isolated-flex-wrap-qualification',()=>undefined);
const assets=new AssetCache(new ContentFiles(database,DEFAULT_PACKAGE_LIMITS),blob=>createImageBitmap(blob),URL,1024*1024,()=>undefined);
const renderer=new SceneRenderer(surface,assets,theme,error=>{throw new Error(error.message);});
// Every frame comes from an engine runtime: `show_extra` is the screen's state default, scrolling goes through input events.
let show_extra=true,scroll_offset:{x:number;y:number}|undefined,runtime:Runtime|undefined,now=0;
let width=Number(params.get('width')??480),height=Number(params.get('height')??240),shape: 'rect'|'round'=params.get('shape')==='round'?'round':'rect';
const frame_of=(effects:readonly CoreEffect[]):RenderFrame|undefined=>{const render=[...effects].reverse().find(effect=>effect.kind==='render');return render?.kind==='render'?render.frame:undefined;};
type EventWithoutTime=CoreEvent extends infer E?E extends CoreEvent?Omit<E,'now_ms'>:never:never;
const send=(event:EventWithoutTime):readonly CoreEffect[]=>required(runtime!.dispatch({...event,now_ms:++now} as CoreEvent));
/** Top of the first flowed child, used to read how far the root scrolled. */
const content_top=(frame:RenderFrame):number=>frame.nodes.find(node=>node.id!=='root')?.bounds.y??0;
function render():RenderFrame{
 runtime?.dispose();
 const config:RuntimeConfig={limits:DEFAULT_LIMITS,theme,viewport:{width,height,shape,scale:1,density:1,orientation:width>=height?'landscape':'portrait',safe_insets:{top:0,right:0,bottom:0,left:0}},capabilities:{},measurement_port:{measure_text:request=>success({width:request.text.length*8,height:16,baseline:12}),measure_asset:()=>success({width:32,height:32})}};
 runtime=required(create_runtime(config));
 const read=send({kind:'start',interface_id:'wrap-browser-fixture',entry_screen:'screen.yaml'}).find(effect=>effect.kind==='read_content');
 if(read?.kind!=='read_content')throw new Error('Expected a content read');
 const bytes=encode(source.replace(/show_extra: true\s*$/m,`show_extra: ${show_extra}`));
 const effects=send({kind:'content_loaded',key:read.key,path:read.path,bytes});
 const diagnostics=effects.filter(effect=>effect.kind==='diagnostic');if(diagnostics.length)throw new Error(JSON.stringify(diagnostics));
 let frame=frame_of(effects);if(!frame)throw new Error('Expected a rendered frame');
 if(scroll_offset){const top=content_top(frame);frame=frame_of(send({kind:'input',event:{kind:'scroll',node_id:'root',dx:0,dy:10000,source:'pointer',timestamp:now+1,repeat:false}}))??frame;scroll_offset={x:0,y:top-content_top(frame)};}
 required(renderer.render(frame));return frame;
}
let current=render();
document.querySelector('#toggle')!.addEventListener('click',()=>{show_extra=!show_extra;current=render();});
document.querySelector('#scroll')!.addEventListener('click',()=>{scroll_offset={x:0,y:0};current=render();});
document.querySelector('#reset-scroll')!.addEventListener('click',()=>{scroll_offset=undefined;current=render();});
declare global{interface Window{wrap_test:{frame:()=>RenderFrame;resize:(w:number,h:number,s?:'rect'|'round')=>void;offset:()=>{x:number;y:number}|undefined}}}
window.wrap_test={frame:()=>current,resize:(w,h,s=shape)=>{width=w;height=h;shape=s;current=render();},offset:()=>scroll_offset??{x:0,y:0}};
window.addEventListener('pagehide',()=>{runtime?.dispose();renderer.dispose();assets.dispose();database.close();},{once:true});
