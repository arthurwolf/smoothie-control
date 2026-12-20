<template>
 <section class="tool-panel favorite-settings" data-panel-keyboard="local" aria-labelledby="favorites-settings-title">
  <h2 id="favorites-settings-title"><IconStar :size="20" aria-hidden="true"/>Favorites</h2>
  <p>Screen shortcuts and named macros, in the order shown by your editable Favorites screen.</p>
  <p v-if="!shell.snapshot?.runtime.screen_path">Load a panel to choose screens and open Favorites. Manually entered destinations are unverified.</p>
  <p v-if="error" role="alert">{{ error }}</p>
  <fieldset :disabled="loading || saving || !configuration">
   <legend class="sr-only">Favorite entries</legend>
   <p v-if="configuration?.entries.length===0">No favorites yet. Add a screen shortcut or a macro.</p>
   <article v-for="(entry,index) in configuration?.entries" :key="entry.id" class="favorite-entry">
    <label class="field">Favorite label<input :aria-label="`Favorite ${index+1} label`" :value="entry.label" @input="edit_label(entry,$event)"></label>
    <ScreenDestination v-if="entry.action.kind==='open_screen'" manual
     :screens="screens" :path="entry.action.path" :label="`Favorite ${index+1} screen`"
     @change="edit_target(entry,$event,true)" @input="edit_target(entry,$event,false)"/>
    <label v-else class="field">Configured macro identifier<input :aria-label="`Favorite ${index+1} macro`" :value="entry.action.macro_id" @input="edit_target(entry,$event,false)"></label>
    <p v-if="entry.action.kind==='run_macro'" class="hint">The originating screen must define this macro. Opening Favorites never runs it.</p>
    <div class="favorite-actions"><button type="button" :disabled="index===0" :aria-label="`Move favorite ${index+1} up`" @click="move(index,-1)">Move up</button><button type="button" :disabled="index===(configuration?.entries.length??0)-1" :aria-label="`Move favorite ${index+1} down`" @click="move(index,1)">Move down</button><button type="button" :aria-label="`Remove favorite ${index+1}`" @click="remove(entry.id)">Remove</button></div>
   </article>
   <button v-if="removed" type="button" @click="undo_remove">Undo removal · {{ removed.entry.label }}</button>
   <div class="favorite-actions"><button type="button" :disabled="(configuration?.entries.length??32)>=32" @click="add(false)">Add screen favorite</button><button type="button" :disabled="(configuration?.entries.length??32)>=32" @click="add(true)">Add macro favorite</button></div>
  </fieldset>
  <p role="status">{{ loading?'Loading favorites…':saving?'Saving favorites…':incomplete?'Not saved · name and destination needed':pending?'Unsaved favorites':'Favorites save automatically' }}</p>
  <button type="button" :disabled="!shell.snapshot?.runtime.screen_path || pending || saving" @click="open_favorites">Open Favorites</button>
 </section>
</template>
<script setup lang="ts">
import {computed,onBeforeUnmount,ref,shallowRef,watch} from 'vue';
import {IconStar} from '@tabler/icons-vue';
import type {FavoriteConfiguration,FavoriteEntry} from '@smoothie-control/contracts';
import {validate_favorite_configuration} from '@smoothie-control/core';
import {use_shell} from '../stores/shell';
import ScreenDestination from './ScreenDestination.vue';
import {use_screen_destinations} from '../composables/use_screen_destinations';
const emit=defineEmits<{opened:[]}>(),shell=use_shell();
const configuration=shallowRef<FavoriteConfiguration>(),loading=ref(false),saving=ref(false),pending=ref(false),error=ref<string>();
const {screens}=use_screen_destinations();
function target_of({action}:FavoriteEntry):string{return (action.kind==='open_screen'?action.path:action.macro_id).trim();}
/** An entry still being filled in is neither saved nor reported as a mistake. */
const incomplete=computed(()=>configuration.value?.entries.some(entry=>!entry.label.trim()||!target_of(entry))??false);
let timer:ReturnType<typeof setTimeout>|undefined,disposed=false,load_generation=0;
async function load():Promise<void>{const application=shell.application,generation=++load_generation;if(!application)return;if(timer!==undefined)clearTimeout(timer);timer=undefined;saving.value=false;pending.value=false;loading.value=true;configuration.value=undefined;error.value=undefined;try{const result=await application.read_favorites();if(disposed||generation!==load_generation||application!==shell.application)return;if(result.ok){configuration.value=result.value;pending.value=false;}else error.value=result.error.message;}catch{if(generation===load_generation)error.value='Unable to read favorites.';}finally{if(generation===load_generation)loading.value=false;}}
async function save():Promise<void>{if(timer!==undefined)clearTimeout(timer);timer=undefined;const application=shell.application,value=configuration.value,generation=load_generation;if(!application||!value)return;if(incomplete.value){error.value=undefined;return;}const targets=value.entries.map(({action})=>action.kind==='open_screen'?'screen:'+action.path:'macro:'+action.macro_id);
 if(new Set(targets).size!==targets.length){error.value='This destination is already in Favorites. Choose a different one or remove the duplicate.';return;}
 if(!validate_favorite_configuration(value)){error.value='Use unique favorites, nonempty labels (up to 128 UTF-8 bytes), and valid package paths or macro identifiers.';return;}saving.value=true;error.value=undefined;try{const result=await application.save_favorites(value);if(disposed||application!==shell.application||generation!==load_generation)return;if(!result.ok){error.value=result.error.message;return;}const restored=await application.read_favorites();if(disposed||application!==shell.application||generation!==load_generation)return;if(restored.ok){configuration.value=restored.value;pending.value=false;}else error.value=restored.error.message;}catch{if(generation===load_generation)error.value='Unable to save favorites. Retry explicitly.';}finally{if(generation===load_generation)saving.value=false;}}
function changed(entries:readonly FavoriteEntry[],immediate=false):void{configuration.value={version:1,entries};pending.value=true;if(timer!==undefined)clearTimeout(timer);timer=undefined;if(immediate)void save();else timer=setTimeout(()=>{timer=undefined;void save();},600);}
function replace(entry:FavoriteEntry):void{changed(configuration.value?.entries.map(current=>current.id===entry.id?entry:current)??[]);}
function edit_label(entry:FavoriteEntry,event:Event):void{replace({...entry,label:(event.target as HTMLInputElement).value});}
function screen_path(entry:FavoriteEntry):string{return entry.action.kind==='open_screen'?entry.action.path:'';}
function edit_target(entry:FavoriteEntry,event:Event,immediate:boolean):void{const value=(event.target as HTMLInputElement|HTMLSelectElement).value,action=entry.action.kind==='open_screen'?{kind:'open_screen' as const,path:value}:{kind:'run_macro' as const,macro_id:value};changed(configuration.value?.entries.map(current=>current.id===entry.id?{...entry,action}:current)??[],immediate);}
/** New entries stay local until the user supplies a name and destination. */
function add(macro:boolean):void{
 const entries=configuration.value?.entries;
 if(!entries||entries.length>=32)return;
 const path=shell.snapshot?.runtime.screen_path;
 const available=path&&!entries.some(entry=>screen_path(entry)===path);
 changed([...entries,{id:crypto.randomUUID(),label:'',action:macro?{kind:'run_macro',macro_id:''}:{kind:'open_screen',path:available?path:''}}]);
}
const removed=shallowRef<{index:number;entry:FavoriteEntry}>();
/** Retain one removal for immediate recovery. */
function remove(id:string):void{
 const entries=configuration.value?.entries??[];
 const index=entries.findIndex(entry=>entry.id===id);
 const entry=entries[index];
 if(!entry)return;
 removed.value={index,entry};
 changed(entries.filter(item=>item.id!==id),true);
}
/** Restore the original position without duplicating an existing entry. */
function undo_remove():void{
 const entries=[...(configuration.value?.entries??[])];
 if(!removed.value||entries.length>=32)return;
 const {index,entry}=removed.value;
 if(!entries.some(item=>item.id===entry.id))entries.splice(index,0,entry);
 removed.value=undefined;
 changed(entries,true);
}
function move(index:number,delta:number):void{const entries=[...(configuration.value?.entries??[])],other=index+delta;if(other<0||other>=entries.length)return;[entries[index],entries[other]]=[entries[other]!,entries[index]!];changed(entries,true);}
function open_favorites():void{const result=shell.application?.dispatch_gesture({kind:'favorites'});if(result?.ok)emit('opened');else error.value=result?.error.message??'Load an interface first.';}
const stop=watch(()=>shell.application,()=>{void load();},{immediate:true});
const unregister=shell.register_flush(async()=>{if(pending.value)await save();});
onBeforeUnmount(()=>{disposed=true;stop();unregister();if(timer!==undefined)clearTimeout(timer);if(pending.value)void save();});
</script>
<style scoped>
.favorite-settings fieldset{border:0;padding:0;min-width:0}.favorite-entry{padding:.5rem 0;border-bottom:1px solid var(--border-color,#555)}.favorite-actions{display:flex;flex-wrap:wrap;gap:.4rem;margin:.5rem 0}.favorite-settings input,.favorite-settings select{max-width:100%;min-width:0}.hint{font-size:.85rem}
</style>
