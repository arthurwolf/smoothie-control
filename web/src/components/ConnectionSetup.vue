<template>
 <section class="tool-panel" data-connection-setup><h2 v-if="!recovery"><IconPlugConnected :size="20" aria-hidden="true"/>Connection</h2>
  <label class="field">Saved profile<select data-field="saved_profile" v-model="selected_profile" :disabled="connecting || !profiles.length" @change="select_profile"><option value="">{{ profile_prompt }}</option><option v-for="profile in profiles" :key="profile.id" :value="profile.id">{{ profile.id }}</option></select></label>
  <label class="field">Transport<select data-field="transport" v-model="transport_kind" :disabled="connecting" @change="change_target"><option value="serial" :disabled="!shell.snapshot?.capabilities.serial">Web Serial</option><option value="http">HTTP</option><option value="websocket">WebSocket</option></select></label>
  <p v-if="serial_unavailable">Web Serial is unavailable here. Choose a network connection or use a browser with serial support.</p>
  <p v-else-if="transport_kind==='websocket'">Use the controller’s ws:// or wss:// address ending in /command.</p>
  <p v-else-if="transport_kind==='http'">Enter the HTTP or HTTPS root address.{{ generation==='v2' ? ' V2 sends commands over WebSocket.' : '' }}</p>
  <label v-if="transport_kind === 'serial'" class="field">Profile baud rate<input v-model.number="baud_rate" data-field="baud_rate" @input="change_target" :disabled="connecting" type="number" min="1" max="4000000" placeholder="For example 115200"></label>
  <label v-else class="field">Controller address<input v-model="endpoint" data-field="endpoint" @input="change_target" :disabled="connecting" type="url" autocomplete="off" :placeholder="transport_kind === 'http' ? 'http://controller/' : 'ws://controller/command'"></label>
   <label class="field">Firmware generation<select v-model="generation" data-field="generation" @change="change_target" :disabled="connecting"><option value="unknown">Unknown</option><option value="v1">Smoothieware V1</option><option value="v2">Smoothieware V2</option></select></label>
  <p v-if="attempt_feedback" role="status">{{ attempt_feedback }}</p>
  <label class="check-field"><input v-model="allow_control" data-field="allow_control" @change="allow_files = false" :disabled="connecting" type="checkbox">Allow machine control</label>
  <label class="check-field"><input v-model="allow_files" data-field="allow_files" :disabled="connecting || !allow_control || generation !== 'v2'" type="checkbox">Allow moving and deleting SD programs (non-GRBL V2)</label>
  <label class="check-field"><input v-model="allow_console" data-field="allow_console" :disabled="connecting" type="checkbox">Allow console commands</label>
  <div class="actions connection-actions"><Button data-action="connect" :disabled="connecting || connected || serial_unavailable" @click="connect">{{ connecting ? (choosing_serial_port ? 'Choose a serial device…' : 'Connecting…') : transport_kind === 'serial' ? 'Choose port and connect' : 'Connect' }}</Button><Button v-if="!recovery || connected" :disabled="!connected" @click="disconnect">Disconnect</Button></div>
  <details><summary>Documented machine profile</summary>
   <label class="field">Profile JSON<textarea v-model="profile_text" data-field="profile_text" @input="change_target" :disabled="connecting" rows="8" spellcheck="false" autocomplete="off"></textarea></label><Button :disabled="connecting" @click="save_profile">Save named profile</Button></details>
 </section>
</template>
<script setup lang="ts">
import { ref, computed, onMounted } from 'vue';
import Button from 'primevue/button';
import { IconPlugConnected } from '@tabler/icons-vue';
import { parse_connection_profile, validate_transport } from '@smoothie-control/browser-platform';
import type { MachineIntent, MachineProfile, TransportConfig } from '@smoothie-control/contracts';
import { use_shell } from '../stores/shell';
/** In recovery the dialog already carries the title and the only useful action is to connect. */
const emit=defineEmits<{connected:[]}>();
const {recovery=false}=defineProps<{recovery?:boolean}>();
const shell=use_shell();const profiles=ref<readonly MachineProfile[]>([]);const selected_profile=ref('');const profile_text=ref('');
const profile_state=ref<'loading'|'ready'|'failed'>('loading');
const profile_prompt=computed(()=>{
 if(profile_state.value==='loading')return 'Reading saved profiles…';
 if(profile_state.value==='failed')return 'Saved profiles unavailable';
 return profiles.value.length?'New controller':'No saved profiles';
});
onMounted(()=>{void load_profiles();});
/** Keep an empty profile list distinct from a failed storage read. */
async function load_profiles():Promise<void>{
 profile_state.value='loading';
 try{
  const result=await shell.application?.list_connection_profiles();
  if(result?.ok){
   profiles.value=result.value;
   profile_state.value='ready';
   return;
  }
  profile_state.value='failed';
  if(result)shell.error=result.error.message;
 }catch{
  profile_state.value='failed';
  shell.error='Saved profiles could not be read.';
 }
}
interface ProfileDraft {
 text:string;
 generation:MachineProfile['firmware_generation'];
 transport:TransportConfig['kind'];
 baud:number|undefined;
 addresses:Record<NetworkKind,string>;
}
const drafts=new Map<string,ProfileDraft>();
let previous_profile='';
/** Switching controllers preserves local edits without carrying permissions across. */
function select_profile():void{
 drafts.set(previous_profile,{
  text:profile_text.value,generation:generation.value,transport:transport_kind.value,
  baud:baud_rate.value,addresses:{...addresses.value},
 });
 previous_profile=selected_profile.value;
 change_target();
 const draft=drafts.get(previous_profile);
 if(draft){
  profile_text.value=draft.text;
  generation.value=draft.generation;
  transport_kind.value=draft.transport;
  baud_rate.value=draft.baud;
  addresses.value={...draft.addresses};
  return;
 }
 const profile=profiles.value.find(value=>value.id===previous_profile);
 if(!profile)return;
 profile_text.value=JSON.stringify(profile,null,2);
 generation.value=profile.firmware_generation;
 const transport=profile.transport;
 transport_kind.value=transport.kind;
 baud_rate.value=transport.kind==='serial'?transport.baud_rate:undefined;
 addresses.value={
  http:transport.kind==='http'?transport.base_url:'',
  websocket:transport.kind==='websocket'?transport.url:'',
 };
}
async function save_profile():Promise<void>{const profile=parse_connection_profile(profile_text.value);if(!profile.ok){shell.error=profile.error.message;return;}if(!shell.application)return;await shell.perform(()=>shell.application!.save_connection_profile(profile.value),'Profile saved; it remains disconnected.');await load_profiles();}
/** The form opens on the transport that was tried last, so its state and its fields describe one attempt. */
const transport_kind=ref<'serial'|'http'|'websocket'>(shell.snapshot?.connection_transport??'serial');const generation=ref<'v1'|'v2'|'unknown'>('unknown');const baud_rate=ref<number>();const allow_control=ref(false);const allow_console=ref(false);const allow_files=ref(false);const connecting=ref(false);const connected=computed(()=>['connected','connecting','closing'].includes(shell.snapshot?.machine?.connection_state??''));
type NetworkKind=Exclude<TransportConfig['kind'],'serial'>;
const addresses=ref<Record<NetworkKind,string>>({http:'',websocket:''});
const endpoint=computed({
 get:()=>transport_kind.value==='serial'?'':addresses.value[transport_kind.value],
 set:(value:string)=>{if(transport_kind.value!=='serial')addresses.value[transport_kind.value]=value;},
});
const choosing_serial_port=ref(false);
const attempt_feedback=ref('');
let submitted_error:{message:string}|undefined;
const serial_unavailable=computed(()=>transport_kind.value==='serial'&&!shell.snapshot?.capabilities.serial);

/** Preserve the draft, never the grants or validation feedback for a different target. */
function change_target():void{
 allow_control.value=false;
 allow_console.value=false;
 allow_files.value=false;
 clear_attempt();
}
/** Dismiss only an error returned by this form, preserving unrelated diagnostics. */
function clear_attempt():void{
 attempt_feedback.value='';
 if(!submitted_error)return;
 if(shell.snapshot?.error===submitted_error)shell.ignored_error=submitted_error;
 if(shell.error===submitted_error.message)shell.error=undefined;
 submitted_error=undefined;
}
/** Publish the operator's submitted choices after the port picker resolves. */
async function connect():Promise<void>{
 const application=shell.application;
 if(!application||connecting.value||connected.value||serial_unavailable.value)return;
 clear_attempt();
 connecting.value=true;
 try{
  const parsed=profile_text.value.trim()?parse_connection_profile(profile_text.value):undefined;
  if(parsed&&!parsed.ok){attempt_feedback.value=parsed.error.message;return;}
  const kind=transport_kind.value;
  const firmware_generation=generation.value;
  const allowed_intents:MachineIntent['kind'][]=['refresh_status','query','job_list'];
  if(allow_control.value)allowed_intents.push('home','jog','set_output','job_select','job_start','job_pause','job_resume','job_cancel','stop','set_override','set_babystep','set_z_offset','set_tool','set_work_offset');
  if(allow_console.value)allowed_intents.push('console_command','unlock');
  let transport:TransportConfig;
  if(kind==='serial'){
   const baud=baud_rate.value;
   if(!baud||!Number.isSafeInteger(baud)||baud<1||baud>4000000){attempt_feedback.value='Enter the baud rate documented for your board profile.';return;}
   // Start the permission request in the click handler before yielding.
   choosing_serial_port.value=true;
   const picked=await application.pick_serial_port();
   choosing_serial_port.value=false;
   if(!picked.ok){
    switch(picked.error.code){
     case 'cancelled':
      attempt_feedback.value='No serial device selected. Choose a port again when ready.';
      break;
     case 'permission_denied':
      attempt_feedback.value='Serial access was blocked. Check permission for this app or site, then choose a port again.';
      break;
     case 'serial_unavailable':
      attempt_feedback.value='Serial access is unavailable here. Use the desktop app or a supported browser in a secure context.';
      break;
     default:
      attempt_feedback.value=picked.error.message;
    }
    return;
   }
   transport={kind:'serial',port_id:picked.value,baud_rate:baud};
  }else{
   const url=endpoint.value;
   transport=kind==='http'?{kind:'http',base_url:url}:{kind:'websocket',url};
  }
  const checked=validate_transport(transport);
  if(!checked.ok){attempt_feedback.value=checked.error.message;return;}
  const profile:MachineProfile=parsed?.ok?{...parsed.value,firmware_generation,transport}:{id:'host-selected',family:'smoothieware',firmware_generation,transport,capabilities:{},axis_map:{},units:{}};
  const edit_files=allow_files.value&&allow_control.value&&firmware_generation==='v2'&&profile.capabilities['protocol.grbl_mode']===false&&profile.capabilities['job.list']===true;
  if(edit_files)allowed_intents.push('job_move','job_delete');
  const capabilities={...profile.capabilities,'job.move':edit_files,'job.delete':edit_files};
  const result=await shell.perform(()=>application.request_connection({profile:{...profile,capabilities},allowed_intents}));
  if(result && !result.ok)submitted_error=result.error;
  if(result?.ok && application===shell.application && shell.snapshot?.machine?.connection_state==='connected'){
   change_target();
   emit('connected');
  }
 }catch{attempt_feedback.value='Connection setup failed. Verify the explicit profile and browser permission.';}
 finally{choosing_serial_port.value=false;connecting.value=false;}
}
function disconnect():void{if(shell.application)void shell.perform(()=>shell.application!.disconnect()).catch(()=>undefined);}
</script>
