<template>
 <section class="tool-panel"><h2><IconPlugConnected :size="20" aria-hidden="true"/>Connection</h2>
  <label class="field">Saved profile<select v-model="selected_profile" @change="select_profile"><option value="">Choose explicitly</option><option v-for="profile in profiles" :key="profile.id" :value="profile.id">{{ profile.id }}</option></select></label>
  <details><summary>Documented machine profile</summary><p>Paste a profile supplied for your controller. Capabilities, axis mappings and units come from that profile; the host does not guess them. Saved profiles never retain a device handle or permission.</p><label class="field">Profile JSON<textarea v-model="profile_text" rows="8" spellcheck="false" autocomplete="off"></textarea></label><Button :disabled="connecting" @click="save_profile">Save named profile</Button></details>
  <label class="field">Transport<select v-model="transport_kind"><option value="serial">Web Serial</option><option value="http">HTTP</option><option value="websocket">WebSocket</option></select></label>
  <p v-if="transport_kind === 'serial' && !shell.snapshot?.capabilities.serial">Web Serial is unavailable. Use a supported browser in a secure context.</p>
  <label class="field">Firmware generation<select v-model="generation"><option value="unknown">Unknown — unsupported operations stay unavailable</option><option value="v1">Smoothieware V1</option><option value="v2">Smoothieware V2</option></select></label>
  <label v-if="transport_kind === 'serial'" class="field">Profile baud rate<input v-model.number="baud_rate" type="number" min="1" max="4000000" placeholder="Required by your board profile"></label>
  <label v-else class="field">Documented controller URL<input v-model="endpoint" type="url" autocomplete="off" :placeholder="transport_kind === 'http' ? 'http://controller/' : 'Documented ws:// or wss:// endpoint'"></label>
  <label class="check-field"><input v-model="allow_control" type="checkbox">Allow selected content to request machine changes for this connection</label>
  <label class="check-field"><input v-model="allow_console" type="checkbox">Allow manually entered console commands for this connection</label>
  <p>Requests still pass through machine policy. No saved connection is opened automatically. Without a documented capability profile, unsupported operations stay unavailable.</p>
  <div class="actions"><Button :disabled="connecting || connected" @click="connect">{{ connecting ? 'Connecting…' : transport_kind === 'serial' ? 'Choose port and connect' : 'Connect' }}</Button><Button :disabled="!connected" @click="disconnect">Disconnect</Button></div>
  <p>HTTP requires server CORS and browser local-network permission. WebSocket requires the controller to accept this page’s Origin. Unsupported endpoints remain unavailable.</p>
 </section>
</template>
<script setup lang="ts">
import { ref, computed, onMounted } from 'vue';
import Button from 'primevue/button';
import { IconPlugConnected } from '@tabler/icons-vue';
import { parse_connection_profile } from '@smoothie-control/browser-platform';
import type { MachineIntent, MachineProfile, TransportConfig } from '@smoothie-control/contracts';
import { use_shell } from '../stores/shell';
const shell=use_shell();const profiles=ref<readonly MachineProfile[]>([]);const selected_profile=ref('');const profile_text=ref('');
onMounted(()=>{void load_profiles().catch(()=>{shell.error='Saved profiles could not be read.';});});
async function load_profiles():Promise<void>{const result=await shell.application?.list_connection_profiles();if(result?.ok)profiles.value=result.value;else if(result)shell.error=result.error.message;}
function select_profile():void{const profile=profiles.value.find(value=>value.id===selected_profile.value);if(!profile)return;profile_text.value=JSON.stringify(profile,null,2);generation.value=profile.firmware_generation;transport_kind.value=profile.transport.kind;if(profile.transport.kind==='serial')baud_rate.value=profile.transport.baud_rate;else endpoint.value=profile.transport.kind==='http'?profile.transport.base_url:profile.transport.url;}
async function save_profile():Promise<void>{const profile=parse_connection_profile(profile_text.value);if(!profile.ok){shell.error=profile.error.message;return;}if(!shell.application)return;await shell.perform(()=>shell.application!.save_connection_profile(profile.value),'Profile saved; it remains disconnected.');await load_profiles();}
const transport_kind=ref<'serial'|'http'|'websocket'>('serial');const generation=ref<'v1'|'v2'|'unknown'>('unknown');const baud_rate=ref<number>();const endpoint=ref('');const allow_control=ref(false);const allow_console=ref(false);const connecting=ref(false);const connected=computed(()=>['connected','connecting','closing'].includes(shell.snapshot?.machine?.connection_state??''));
async function connect():Promise<void>{if(!shell.application||connecting.value)return;connecting.value=true;try{
 const parsed=profile_text.value.trim()?parse_connection_profile(profile_text.value):undefined;if(parsed&&!parsed.ok){shell.error=parsed.error.message;return;}
 let transport:TransportConfig;
 if(transport_kind.value==='serial'){
  if(!Number.isSafeInteger(baud_rate.value)||!baud_rate.value||baud_rate.value<1){shell.error='Enter the baud rate documented for your board profile.';return;}
  // Permission request starts in this click handler, before any await elsewhere.
  const picked=await shell.application.pick_serial_port();if(!picked.ok){shell.error=picked.error.message;return;}transport={kind:'serial',port_id:picked.value,baud_rate:baud_rate.value};
 }else transport=transport_kind.value==='http'?{kind:'http',base_url:endpoint.value}:{kind:'websocket',url:endpoint.value};
 const profile:MachineProfile=parsed?.ok?{...parsed.value,firmware_generation:generation.value,transport}:{id:'host-selected',family:'smoothieware',firmware_generation:generation.value,transport,capabilities:{},axis_map:{},units:{}};
 const allowed_intents:MachineIntent['kind'][]=['refresh_status','query','job_list'];if(allow_control.value)allowed_intents.push('home','jog','set_output','job_select','job_start','job_pause','job_resume','job_cancel','stop','set_override','set_babystep','set_z_offset','set_tool','set_work_offset');if(allow_console.value)allowed_intents.push('console_command');
 await shell.perform(()=>shell.application!.request_connection({profile,allowed_intents}));
 }catch{shell.error='Connection setup failed. Verify the explicit profile and browser permission.';}finally{connecting.value=false;}}
function disconnect():void{if(shell.application)void shell.perform(()=>shell.application!.disconnect()).catch(()=>undefined);}
</script>
