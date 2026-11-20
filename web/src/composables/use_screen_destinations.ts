import {computed,onBeforeUnmount,shallowRef,watch} from 'vue';
import type {ComputedRef} from 'vue';
import {use_shell} from '../stores/shell';

/** Resolves selectable authored screens for settings without exposing utility overlays. */
export function use_screen_destinations():{screens:ComputedRef<readonly {path:string;title:string}[]>}{
 const shell=use_shell();
 const available_screens=shallowRef<readonly {path:string;title:string}[]>([]);
 let generation=0,disposed=false;

 async function load():Promise<void>{
  const application=shell.application,selected=shell.snapshot?.selected_interface_id,runtime_interface=shell.snapshot?.runtime.interface_id,phase=shell.snapshot?.phase,request=++generation;
  available_screens.value=[];
  if(!application||!selected||phase!=='ready'||runtime_interface!==selected)return;
  try{
   const result=await application.get_interface_graph();
   if(disposed||request!==generation||application!==shell.application||selected!==shell.snapshot?.selected_interface_id||!result.ok||result.value.interface_id!==selected)return;
   const destinations=new Map<string,{path:string;title:string}>();
   for(const screen of result.value.nodes){
    if(!screen.path.startsWith('shared/gestures-v1/')&&!destinations.has(screen.path))destinations.set(screen.path,screen);
   }
   available_screens.value=Array.from(destinations.values());
  }catch{/* Existing saved destinations remain editable if graph loading is unavailable. */}
 }

 // Selection is committed before the core snapshot can expose the new interface. Wait for both views of
 // activation, and reload when the stored files change (a re-import or screen edit keeps the same id).
 const stop=watch([()=>shell.application,()=>shell.snapshot?.selected_interface_id,()=>shell.snapshot?.runtime.interface_id,()=>shell.snapshot?.phase,()=>shell.snapshot?.content_generation],()=>{void load();},{immediate:true});
 onBeforeUnmount(()=>{disposed=true;generation++;stop();});
 return {screens:computed(()=>available_screens.value)};
}
