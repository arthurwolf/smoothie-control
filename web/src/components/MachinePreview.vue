<template>
 <section class="machine-preview" aria-label="Adaptive interface configuration">
  <button class="machine-preview-toggle" :aria-expanded="is_open" @click="is_open=!is_open"><IconAdjustments :size="18"/>Machine & peripherals<span>{{ is_simulated ? preview_label : 'Automatic detection' }}</span><IconChevronDown :size="16"/></button>
  <div v-if="is_open" class="machine-preview-body">
   <div class="machine-preview-heading"><div><h2>Adaptive interface</h2><p>{{ detected_status }}</p></div><button :disabled="!is_simulated" @click="reset">Use detected configuration</button></div>
   <p class="machine-preview-explanation">Preview how screens change for different machines. Simulated flags affect appearance only; panel machine commands are disabled while simulation is active.</p>
   <div class="machine-preview-presets" role="group" aria-label="Machine preview presets"><button v-for="preset in presets" :key="preset.id" @click="apply_preset(preset.flags)">{{ preset.label }}</button></div>
   <p v-if="fixed_demo && is_simulated">The printer demo has fixed screens. Choose an adaptive interface in the Interface menu to see these settings.</p>
   <div class="machine-preview-flags">
    <label v-for="flag in MACHINE_PREVIEW_FLAGS" :key="flag">
     <input type="checkbox" :checked="effective_flags[flag]" @change="change_flag(flag,$event)"/>
     <span>{{ labels[flag] }}</span>
     <small v-if="is_simulated">Preview {{ effective_flags[flag] ? 'on' : 'off' }}</small>
     <small v-if="has_detection">Controller · {{ detected_flags[flag] ? 'Detected' : 'Not detected' }}</small>
    </label>
   </div>
   <p class="machine-preview-provenance" role="status">{{ is_simulated ? 'SIMULATED · Temporary browser preview. Live controller observations and permissions are unchanged.' : 'AUTOMATIC · Configuration is read in the background when a controller connects.' }}</p>
  </div>
 </section>
</template>
<script setup lang="ts">
import { computed, ref } from 'vue';
import { IconAdjustments, IconChevronDown } from '@tabler/icons-vue';
import { MACHINE_PREVIEW_FLAGS, EMPTY_PREVIEW_FLAGS, type MachinePreviewFlag, type MachinePreviewFlags } from '@smoothie-control/browser-platform';
import { use_shell } from '../stores/shell';
const shell=use_shell();const is_open=ref(false);
const labels:Record<MachinePreviewFlag,string>={printer:'3D printer',cnc:'Mill / router',laser:'Laser',plotter:'Plotter',lathe:'Lathe',extruder:'Extruder',heated_bed:'Heated bed',spindle:'Spindle',probe:'Probe',fan:'Part cooling fan'};
const presets=[{id:'printer',label:'3D printer',flags:{printer:true,extruder:true,heated_bed:true,fan:true}},{id:'cnc',label:'Mill / router',flags:{cnc:true,spindle:true,probe:true}},{id:'laser',label:'Laser',flags:{laser:true}},{id:'plotter',label:'Plotter',flags:{plotter:true}},{id:'lathe',label:'Lathe',flags:{lathe:true,spindle:true}},{id:'hybrid',label:'Hybrid',flags:{printer:true,cnc:true,laser:true,extruder:true,heated_bed:true,spindle:true,probe:true,fan:true}}] as const;
const is_simulated=computed(()=>shell.snapshot?.machine_preview?.enabled??false);
const detected_flags=computed(()=>shell.snapshot?.machine?.interface_profile??EMPTY_PREVIEW_FLAGS);
const effective_flags=computed(()=>shell.snapshot?.machine_preview?.flags??detected_flags.value);
const fixed_demo=computed(()=>shell.snapshot?.selected_package_id==='smoothie-control.demo.fdm');
const is_connected=computed(()=>shell.snapshot?.machine?.connection_state==='connected');
const has_detection=computed(()=>is_connected.value && shell.snapshot?.machine?.interface_profile?.status==='ready');
const preview_label=computed(()=>{
 const machines=presets.filter(item=>item.id!=='hybrid' && effective_flags.value[item.id]).map(item=>item.label);
 return 'Simulated preview · '+(machines.join(' + ')||'Custom')+(fixed_demo.value?' · Fixed printer demo':'');
});
const detected_status=computed(()=>{if(!is_connected.value)return 'No controller connected. Choose a preview preset to explore an adaptive interface.';const profile=shell.snapshot?.machine?.interface_profile;if(!profile||profile.status==='unknown')return 'No detected configuration yet. Connect a controller or choose a preview preset.';if(profile.status==='loading')return 'Reading controller configuration in the background…';if(profile.status==='error')return 'Controller configuration could not be read; preview presets remain available.';return `Detected configuration · ${profile.source}`;});
/** Apply a complete, temporary profile through the host presentation boundary. */
function apply_preset(flags:Partial<MachinePreviewFlags>):void {apply({...EMPTY_PREVIEW_FLAGS,...flags});}
function apply(flags:MachinePreviewFlags|undefined):void {const result=shell.application?.set_machine_preview(flags);if(result&&!result.ok)shell.error=result.error.message;}
function reset():void {apply(undefined);}
function change_flag(flag:MachinePreviewFlag,event:Event):void {apply({...effective_flags.value,[flag]:(event.target as HTMLInputElement).checked});}
</script>
<style scoped>
.machine-preview{margin:0 0 12px;border:1px solid var(--border);border-radius:12px;background:var(--surface);color:inherit}.machine-preview-toggle{display:flex;align-items:center;gap:9px;width:100%;padding:12px 16px;background:transparent;border:0;color:inherit;text-align:left}.machine-preview-toggle span{margin-left:auto;font-size:12px;opacity:.75}.machine-preview-body{padding:4px 16px 16px}.machine-preview-heading{display:flex;align-items:center;justify-content:space-between;gap:12px}.machine-preview h2{font-size:16px;margin:5px 0}.machine-preview p{font-size:13px;line-height:1.5;opacity:.8}.machine-preview button{cursor:pointer}.machine-preview button:disabled{cursor:default;opacity:.5}.machine-preview-presets{display:flex;flex-wrap:wrap;gap:8px;margin:14px 0}.machine-preview-presets button,.machine-preview-heading button{border:1px solid var(--border);border-radius:7px;background:transparent;color:inherit;padding:8px 12px}.machine-preview-flags{display:grid;grid-template-columns:repeat(auto-fit,minmax(180px,1fr));gap:8px}.machine-preview-flags label{display:grid;grid-template-columns:20px 1fr;gap:4px 8px;padding:9px;border:1px solid var(--border);border-radius:7px}.machine-preview-flags small{grid-column:2;font-size:12px;opacity:.85}.machine-preview-provenance{margin-bottom:0}@media(max-width:600px){.machine-preview{margin:0 0 10px}.machine-preview-heading{align-items:flex-start;flex-direction:column}.machine-preview-toggle span{font-size:10px}.machine-preview-flags{grid-template-columns:1fr 1fr}}
</style>
