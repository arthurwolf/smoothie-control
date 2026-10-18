import {DEFAULT_LIMITS,success,type Result,type RuntimeConfig,type RenderFrame} from '@smoothie-control/contracts';
import {decode_screen,decode_theme} from '@smoothie-control/core';
import {BindingCache,build_scene} from '../../../packages/core/src/render/scene_builder';
import {SceneRenderer} from '../../../packages/browser-platform/src/render/scene_renderer';
import {AssetCache} from '../../../packages/browser-platform/src/render/asset_cache';
import {BrowserDatabase} from '../../../packages/browser-platform/src/storage/browser_database';
import {PackageRepository} from '../../../packages/browser-platform/src/content/package_repository';
import {DEFAULT_PACKAGE_LIMITS} from '../../../packages/browser-platform/src/content/source';
import toolbar from '../../../examples/flex-wrap/toolbar.yaml?raw';
import grid from '../../../examples/flex-wrap/macro-grid.yaml?raw';
import light from '../../../themes/light.yaml?raw';
function required<T>(result:Result<T>):T{if(!result.ok)throw new Error(`${result.error.code}: ${result.error.message}`);return result.value;}
const encode=(value:string)=>new TextEncoder().encode(value);
const theme=required(decode_theme(encode(light),DEFAULT_LIMITS));
const params=new URLSearchParams(location.search),example=params.get('example')??'toolbar';
const definition=required(decode_screen(encode(example==='macro-grid'?grid:toolbar),DEFAULT_LIMITS));
const surface=document.querySelector<HTMLElement>('#surface')!;
// Real renderer/cache, never opened or populated: these examples contain no assets or persistence.
const database=new BrowserDatabase('isolated-flex-wrap-qualification',()=>undefined);
const assets=new AssetCache(new PackageRepository(database,DEFAULT_PACKAGE_LIMITS,crypto),blob=>createImageBitmap(blob),URL,1024*1024,()=>undefined);
const renderer=new SceneRenderer(surface,assets,theme,error=>{throw new Error(error.message);});
const scroll=new Map<string,{x:number;y:number}>();let show_extra=true,revision=0;
let width=Number(params.get('width')??480),height=Number(params.get('height')??240),shape: 'rect'|'round'=params.get('shape')==='round'?'round':'rect';
function render():RenderFrame{
 const config:RuntimeConfig={limits:DEFAULT_LIMITS,theme,viewport:{width,height,shape,scale:1,density:1,orientation:width>=height?'landscape':'portrait',safe_insets:{top:0,right:0,bottom:0,left:0}},capabilities:{},measurement_port:{measure_text:request=>success({width:request.text.length*8,height:16,baseline:12}),measure_asset:()=>success({width:32,height:32})}};
 const result=required(build_scene({definition,config,snapshot:{screen:{show_extra},session:{},machine:null,capabilities:{}},cache:new BindingCache(),revision:++revision,instance_id:1,package_revision:'wrap-browser-fixture',generation:0,busy_ids:new Set(),scroll,drafts:new Map()}));
 if(result.diagnostics.length)throw new Error(JSON.stringify(result.diagnostics));required(renderer.render(result.frame));return result.frame;
}
let current=render();
document.querySelector('#toggle')!.addEventListener('click',()=>{show_extra=!show_extra;current=render();});
document.querySelector('#scroll')!.addEventListener('click',()=>{scroll.set('root',{x:0,y:10000});current=render();});
document.querySelector('#reset-scroll')!.addEventListener('click',()=>{scroll.clear();current=render();});
declare global{interface Window{wrap_test:{frame:()=>RenderFrame;resize:(w:number,h:number,s?:'rect'|'round')=>void;offset:()=>{x:number;y:number}|undefined}}}
window.wrap_test={frame:()=>current,resize:(w,h,s=shape)=>{width=w;height=h;shape=s;current=render();},offset:()=>scroll.get('root')};
window.addEventListener('pagehide',()=>{renderer.dispose();assets.dispose();database.close();},{once:true});
