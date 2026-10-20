<template>
 <section class="interface-picker" aria-label="Panel interface">
  <div class="interface-choice">
   <IconLayoutDashboard :size="19" aria-hidden="true"/>
   <label for="interface-family">Interface</label>
   <select id="interface-family" :value="selected_id" :disabled="is_busy" @change="select_interface">
    <option value="" disabled>Default / imported package</option>
    <option v-for="family in INTERFACE_SETS" :key="family.id" :value="family.id">{{ family.label }}</option>
   </select>
   <button :disabled="is_busy" @click="load_default">Default demo</button>
   <button :disabled="is_busy" @click="open_sd">Open SD interfaces</button>
  </div>
  <p v-if="selected_family" class="interface-description">{{ selected_family.detail }}</p>
  <div class="interface-detection" role="status">
   <span>{{ detection_status }}</span>
   <button :disabled="!is_connected || is_refreshing || shell.snapshot?.machine?.interface_profile?.status==='loading'" @click="refresh_configuration">{{ is_refreshing ? 'Reading configuration…' : 'Refresh machine configuration' }}</button>
  </div>
 </section>
</template>
<script setup lang="ts">
import { computed, ref } from 'vue';
import { IconLayoutDashboard } from '@tabler/icons-vue';
import { INTERFACE_SETS, interface_set_source } from '../interface_sets';
import { choose_sd_interface_catalogue } from '../application';
import { printer_demo_source } from '../demo_package';
import { use_shell } from '../stores/shell';

const shell=use_shell();
const selected_id=computed(()=>INTERFACE_SETS.find(family=>shell.snapshot?.selected_package_id===`smoothie-control.interface.${family.id}`)?.id??'');
const is_selecting=ref(false);
const is_refreshing=ref(false);
const is_busy=computed(()=>is_selecting.value||shell.snapshot?.phase==='importing');
const selected_family=computed(()=>INTERFACE_SETS.find(family=>family.id===selected_id.value));
const is_connected=computed(()=>shell.snapshot?.machine?.connection_state==='connected');
const detection_status=computed(()=>{
 if(!is_connected.value)return 'Connect a machine to discover its configuration.';
 const profile=shell.snapshot?.machine?.interface_profile;
 if(!profile||profile.status==='unknown')return 'Machine type unknown. Universal tools appear after configuration discovery.';
 if(profile.status==='loading')return 'Reading the connected machine configuration…';
 if(profile.status==='error')return 'Configuration unavailable. Refresh to retry; machine-specific tools remain hidden.';
 const types=(['printer','cnc','laser','plotter','lathe'] as const).filter(type=>profile[type]);
 const peripherals=(['extruder','heated_bed','spindle','probe','fan'] as const).filter(kind=>profile[kind]).map(kind=>kind.replaceAll('_',' '));
 return `Detected: ${types.join(' + ')||'unclassified machine'}${peripherals.length?' · '+peripherals.join(', '):''}`;
});

/** Use the same transactional package activation as directory imports. */
async function select_interface(event:Event):Promise<void>{
 const application=shell.application;
 const family=INTERFACE_SETS.find(item=>item.id===(event.target as HTMLSelectElement).value)?.id;
 if(!application||!family||is_selecting.value)return;
 is_selecting.value=true;
 try{
  const source=await interface_set_source(family);
  if(!source.ok){shell.error=source.error.message;return;}
  await shell.perform(()=>application.select_package({kind:'source',source:source.value}),`${INTERFACE_SETS.find(item=>item.id===family)!.label} interface selected.`);
 }finally{is_selecting.value=false;}
}
/** Install one explicitly granted catalogue into the shared Settings selector. */
async function open_sd():Promise<void>{
 const application=shell.application;if(!application||is_selecting.value)return;
 is_selecting.value=true;
 try{
  const result=await choose_sd_interface_catalogue();if(!result.ok){shell.error=result.error.message;return;}
  const catalogue=result.value;
  const installed=application.set_interface_catalogue(catalogue.interfaces.map(item=>item.metadata),async id=>{const item=catalogue.interfaces.find(entry=>entry.metadata.id===id);return item?{ok:true,value:item.source()}:{ok:false,error:{code:'unknown_interface',message:'Interface is not installed on the selected SD card.',retryable:false}};});
  if(!installed.ok){shell.error=installed.error.message;return;}
  shell.message=`${catalogue.interfaces.length} SD interfaces available in Settings. ${catalogue.rejected.length} invalid installations omitted.`;
 }finally{is_selecting.value=false;}
}
/** Preserve the original illustrative package as an explicit choice. */
async function load_default():Promise<void>{
 const application=shell.application;if(!application)return;
 const source=printer_demo_source();if(!source.ok){shell.error=source.error.message;return;}
 is_selecting.value=true;
 try{await shell.perform(()=>application.select_package({kind:'source',source:source.value}),'Default printer demo selected.');}
 finally{is_selecting.value=false;}
}
/** Read-only discovery never grants motion or output permissions. */
async function refresh_configuration():Promise<void>{
 const application=shell.application;if(!application||is_refreshing.value)return;
 is_refreshing.value=true;
 try{await shell.perform(()=>application.refresh_machine_configuration(),'Machine configuration refreshed.');}
 finally{is_refreshing.value=false;}
}
</script>
