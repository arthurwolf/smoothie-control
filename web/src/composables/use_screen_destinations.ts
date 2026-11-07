import {computed,onBeforeUnmount,shallowRef,watch} from 'vue';
import type {ComputedRef} from 'vue';
import {use_shell} from '../stores/shell';

/** Resolves selectable authored screens for settings without exposing utility overlays. */
export function use_screen_destinations():{screens:ComputedRef<readonly {path:string;title:string}[]>}{
 const shell=use_shell();
 const available_screens=shallowRef<readonly {path:string;title:string}[]>([]);
 let generation=0,disposed=false;

 async function load():Promise<void>{
  const application=shell.application,revision=shell.snapshot?.selected_revision,runtime_revision=shell.snapshot?.runtime.package_revision,phase=shell.snapshot?.phase,request=++generation;
  available_screens.value=[];
  if(!application||!revision||phase!=='ready'||runtime_revision!==revision)return;
  try{
   const result=await application.get_interface_graph();
   if(disposed||request!==generation||application!==shell.application||revision!==shell.snapshot?.selected_revision||!result.ok||result.value.revision!==revision)return;
   const destinations=new Map<string,{path:string;title:string}>();
   for(const screen of result.value.nodes){
    if(!screen.path.startsWith('shared/gestures-v1/')&&!destinations.has(screen.path))destinations.set(screen.path,screen);
   }
   available_screens.value=Array.from(destinations.values());
  }catch{/* Existing saved destinations remain editable if graph loading is unavailable. */}
 }

 // Selection metadata is committed before the core snapshot can expose the new
 // package revision. Wait for both views of activation, including reselects where
 // the selected revision itself does not change.
 const stop=watch([()=>shell.application,()=>shell.snapshot?.selected_revision,()=>shell.snapshot?.runtime.package_revision,()=>shell.snapshot?.phase],()=>{void load();},{immediate:true});
 onBeforeUnmount(()=>{disposed=true;generation++;stop();});
 return {screens:computed(()=>available_screens.value)};
}
