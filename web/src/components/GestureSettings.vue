<template>
 <section class="tool-panel gesture-settings" data-panel-keyboard="local" aria-labelledby="gesture-settings-title">
  <h2 id="gesture-settings-title"><IconHandClick :size="20" aria-hidden="true"/>Special presses</h2>
  <p>Configure each control scheme independently. Single presses wait for the multi-click window; long presses fire once.</p>
  <button type="button" :disabled="!shell.snapshot?.runtime.screen_path" @click="open_help">Open special-press help</button>
  <label class="field">Control scheme<select aria-label="Control scheme" :value="scheme" :disabled="saving || loading" @change="change_scheme"><option value="two_button">Two buttons</option><option value="encoder">Encoder with Back</option><option value="cross">Arrow keys with Back</option></select></label>
  <p v-if="error" role="alert">{{ error }}</p>
  <fieldset v-if="configuration" :disabled="loading || saving">
   <legend>Recognition timing</legend>
   <label class="field">Long press (ms)<input v-model.number="long_ms" type="number" min="350" max="3000" step="50" @input="schedule_save"></label>
   <label class="field">Between clicks (ms)<input v-model.number="gap_ms" type="number" min="150" max="1000" step="25" @input="schedule_save"></label>
   <details v-for="button in buttons" :key="button.role">
    <summary>{{ button.label }}</summary>
    <div v-for="gesture in gestures" :key="gesture" class="gesture-binding">
     <label class="field">{{ gesture }} press<select :aria-label="`${button.label} ${gesture} press`" :value="binding(button.role,gesture).kind" @change="change_action(button.role,gesture,$event)"><option v-for="action in GESTURE_ACTION_CATALOGUE" :key="action.id" :value="action.id">{{ action.label }}</option></select></label>
     <label v-if="binding(button.role,gesture).kind==='open_screen' && screens.length" class="field">Screen destination<select :aria-label="`${button.label} ${gesture} press screen destination`" :value="parameter(binding(button.role,gesture))" @change="change_parameter(button.role,gesture,$event)"><option v-if="!screens.some(screen=>screen.path===parameter(binding(button.role,gesture)))" :value="parameter(binding(button.role,gesture))">{{ parameter(binding(button.role,gesture)) }} — saved destination</option><option v-for="screen in screens" :key="screen.path" :value="screen.path">{{ screen.title || screen.path }} — {{ screen.path }}</option></select></label>
     <label v-else-if="has_parameter(binding(button.role,gesture))" class="field">{{ parameter_label(binding(button.role,gesture)) }}<input :aria-label="binding(button.role,gesture).kind==='open_screen' ? `${button.label} ${gesture} press screen destination` : undefined" :value="parameter(binding(button.role,gesture))" @input="change_parameter(button.role,gesture,$event)"></label>
    </div>
   </details>
   <button type="button" @click="restore_defaults">Restore scheme defaults</button>
  </fieldset>
  <p role="status">{{ loading ? 'Loading button preferences…' : saving ? 'Saving button preferences…' : pending ? 'Unsaved timing or parameters' : 'Button preferences save automatically' }}</p>
  <details v-if="configuration"><summary>Test special presses safely</summary>
   <p>This tester describes a recognized action. It never navigates, runs a macro or controls a machine.</p>
   <div class="gesture-test-buttons"><button v-for="button in buttons" :key="button.role" type="button" @pointerdown="test_down(button.role,$event)" @pointerup="test_up(button.role)" @pointercancel="cancel_test" @lostpointercapture="test_lost(button.role)" @keydown="test_key(button.role,true,$event)" @keyup="test_key(button.role,false,$event)" @blur="cancel_test" @contextmenu.prevent>{{ button.label }}</button></div>
   <p aria-live="polite">{{ preview }}</p><button type="button" @click="clear_test">Clear tester</button>
  </details>
 </section>
</template>
<script setup lang="ts">
import {computed,onBeforeUnmount,ref,shallowRef,watch} from 'vue';
import {IconHandClick} from '@tabler/icons-vue';
import type {ControlScheme,GestureAction,GestureConfiguration,PressButton} from '@smoothie-control/contracts';
import {default_gesture_bindings,effective_gesture_bindings,GESTURE_ACTION_CATALOGUE,GestureTester,validate_gesture_configuration} from '@smoothie-control/core';
import {use_shell} from '../stores/shell';
import {use_screen_destinations} from '../composables/use_screen_destinations';
const emit=defineEmits<{opened:[]}>();
const shell=use_shell();
function open_help():void{const result=shell.application?.dispatch_gesture({kind:'gesture_help'});if(result?.ok)emit('opened');else error.value=result?.error.message??'Load an interface first.';}
const scheme=ref<ControlScheme>('two_button'),configuration=shallowRef<GestureConfiguration>();
const {screens}=use_screen_destinations();
const long_ms=ref(650),gap_ms=ref(300),loading=ref(false),saving=ref(false),pending=ref(false),error=ref<string>(),preview=ref('Press a test button.');
const gestures=['long','double','triple'] as const;
type ExtraPress=typeof gestures[number];
const buttons=computed<readonly {role:PressButton;label:string}[]>(()=>scheme.value==='two_button'?[{role:'enter',label:'Click / Enter'},{role:'next',label:'Next'}]:[{role:'enter',label:'Click / Select'},{role:'back',label:'Back'},...(scheme.value==='cross'?(['up','down','left','right'] as const).map(role=>({role,label:role[0]!.toUpperCase()+role.slice(1)})):[])]);
const held_test_buttons=new Set<PressButton>();
let save_timer:ReturnType<typeof setTimeout>|undefined,test_timer:ReturnType<typeof setTimeout>|undefined,tester:GestureTester|undefined,disposed=false,load_generation=0;
/** Scheme changes and teardown discard every incomplete diagnostic sequence. */
function cancel_test():void{held_test_buttons.clear();tester?.cancel();if(test_timer!==undefined)clearTimeout(test_timer);test_timer=undefined;}
function reset_test():void{cancel_test();tester=configuration.value?new GestureTester(configuration.value,scheme.value!=='two_button'):undefined;preview.value='Press a test button.';}
/** Read only through the preference service; corrupt/future records remain intact. */
async function load():Promise<void>{const application=shell.application,requested_scheme=scheme.value,generation=++load_generation;if(!application)return;loading.value=true;saving.value=false;error.value=undefined;try{const result=await application.read_gesture_settings(requested_scheme);if(disposed||generation!==load_generation||application!==shell.application)return;if(!result.ok){configuration.value=undefined;error.value=result.error.message;return;}configuration.value=result.value;long_ms.value=result.value.long_ms;gap_ms.value=result.value.gap_ms;pending.value=false;reset_test();}catch{if(generation===load_generation)error.value='Unable to read button preferences.';}finally{if(generation===load_generation)loading.value=false;}}
/** A saved status follows authoritative service readback, not an optimistic UI update. */
async function save():Promise<void>{if(save_timer!==undefined)clearTimeout(save_timer);save_timer=undefined;const application=shell.application,current=configuration.value,requested_scheme=scheme.value,generation=load_generation;if(!application||!current)return;const value={...current,long_ms:long_ms.value,gap_ms:gap_ms.value};if(!validate_gesture_configuration(value)){error.value='Use long timing 350–3000 ms, click gap 150–1000 ms and valid action parameters.';return;}saving.value=true;error.value=undefined;try{const result=await application.save_gesture_settings(requested_scheme,value);if(disposed||generation!==load_generation||application!==shell.application)return;if(!result.ok){error.value=result.error.message;return;}const readback=await application.read_gesture_settings(requested_scheme);if(disposed||generation!==load_generation||application!==shell.application)return;if(!readback.ok){error.value=readback.error.message;return;}configuration.value=readback.value;pending.value=false;reset_test();}catch{if(generation===load_generation)error.value='Unable to save button preferences. Retry explicitly.';}finally{if(generation===load_generation)saving.value=false;}}
function schedule_save():void{pending.value=true;cancel_test();if(save_timer!==undefined)clearTimeout(save_timer);save_timer=setTimeout(()=>{save_timer=undefined;void save();},600);}
async function change_scheme(event:Event):Promise<void>{
 const select=event.target as HTMLSelectElement;
 const requested=select.value as ControlScheme;
 if(pending.value){
  await save();
  if(pending.value){select.value=scheme.value;return;}
 }
 scheme.value=requested;
 await load();
}
function binding(button:PressButton,gesture:ExtraPress):GestureAction{return configuration.value?effective_gesture_bindings(configuration.value,scheme.value!=='two_button')[button]?.[gesture]??{kind:'none'}:{kind:'none'};}
function set_binding(button:PressButton,gesture:ExtraPress,action:GestureAction):void{if(!configuration.value)return;configuration.value={...configuration.value,bindings:{...configuration.value.bindings,[button]:{...configuration.value.bindings[button],[gesture]:action}}};pending.value=true;cancel_test();}
function initial_action(kind:GestureAction['kind']):GestureAction{switch(kind){case 'parent':return {kind,levels:1};case 'open_screen':{const current=shell.snapshot?.runtime.screen_path;const current_is_authored=Boolean(current&&!current.startsWith('shared/gestures-v1/'));const selected=screens.value.find(screen=>screen.path===current)??screens.value[0];return {kind,path:selected?.path??(current_is_authored?current:'home.yaml')};}case 'run_macro':return {kind,macro_id:'macro'};case 'increment':return {kind,value:1};case 'reorder':return {kind,operation:'open'};case 'brightness_presets':return {kind,values:[25,50,75,100]};default:return {kind};}}
async function change_action(button:PressButton,gesture:ExtraPress,event:Event):Promise<void>{set_binding(button,gesture,initial_action((event.target as HTMLSelectElement).value as GestureAction['kind']));await save();}
function has_parameter(action:GestureAction):boolean{return ['parent','open_screen','run_macro','increment','brightness_presets'].includes(action.kind);}
function parameter_label(action:GestureAction):string{return action.kind==='parent'?'Levels towards root':action.kind==='open_screen'?'Package screen path':action.kind==='run_macro'?'Configured macro identifier':action.kind==='increment'?'Positive increment':'Brightness percentages, comma separated';}
function parameter(action:GestureAction):string|number{switch(action.kind){case 'parent':return action.levels;case 'open_screen':return action.path;case 'run_macro':return action.macro_id;case 'increment':return action.value;case 'brightness_presets':return action.values.join(', ');default:return '';}}
function change_parameter(button:PressButton,gesture:ExtraPress,event:Event):void{const action=binding(button,gesture),value=(event.target as HTMLInputElement|HTMLSelectElement).value;switch(action.kind){case 'parent':set_binding(button,gesture,{...action,levels:Number(value)});break;case 'open_screen':set_binding(button,gesture,{...action,path:value});break;case 'run_macro':set_binding(button,gesture,{...action,macro_id:value});break;case 'increment':set_binding(button,gesture,{...action,value:Number(value)});break;case 'brightness_presets':set_binding(button,gesture,{...action,values:value.split(',').map(item=>Number(item.trim()))});break;}schedule_save();}
async function restore_defaults():Promise<void>{configuration.value={version:1,long_ms:650,gap_ms:300,bindings:default_gesture_bindings(scheme.value!=='two_button')};long_ms.value=650;gap_ms.value=300;pending.value=true;await save();}
function now():number{return Math.floor(performance.now());}
function update_preview():void{const result=tester?.snapshot().at(-1);if(result)preview.value=`${result.button} ${result.gesture}: ${result.action_label}`;if(test_timer!==undefined)clearTimeout(test_timer);const deadline=tester?.deadline();test_timer=deadline===undefined?undefined:setTimeout(()=>{test_timer=undefined;tester?.tick(now());update_preview();},Math.max(0,deadline-now()));}
function test_feed(button:PressButton,pressed:boolean):void{if(pressed)held_test_buttons.add(button);else held_test_buttons.delete(button);if(pending.value){preview.value='Save valid preferences before testing.';return;}tester?.feed({button,pressed,timestamp:now()});update_preview();}
function test_down(button:PressButton,event:PointerEvent):void{event.preventDefault();(event.currentTarget as HTMLElement).setPointerCapture(event.pointerId);test_feed(button,true);}
function test_up(button:PressButton):void{test_feed(button,false);}
function test_lost(button:PressButton):void{if(held_test_buttons.has(button))cancel_test();}
function test_key(button:PressButton,pressed:boolean,event:KeyboardEvent):void{if(!['Enter',' '].includes(event.key))return;event.preventDefault();if(!event.repeat)test_feed(button,pressed);}
function clear_test():void{cancel_test();tester?.clear();preview.value='Press a test button.';}
const stop=watch(()=>shell.application,()=>{if(save_timer!==undefined)clearTimeout(save_timer);save_timer=undefined;pending.value=false;configuration.value=undefined;cancel_test();void load();},{immediate:true});
const unregister=shell.register_flush(async()=>{if(pending.value)await save();});
onBeforeUnmount(()=>{disposed=true;stop();unregister();cancel_test();if(save_timer!==undefined)clearTimeout(save_timer);if(pending.value)void save();});
</script>
<style scoped>
.gesture-settings fieldset{border:0;padding:0;min-width:0}.gesture-settings details{margin:.65rem 0}.gesture-binding{padding:.4rem .15rem}.gesture-test-buttons{display:flex;flex-wrap:wrap;gap:.4rem}.gesture-settings input,.gesture-settings select{max-width:100%;min-width:0}
</style>
