<template>
 <section class="tool-panel"><h2><IconFolder :size="20" aria-hidden="true"/>Package setup</h2>
  <p>Package files stay in this browser. Nothing connects to a machine on import.</p>
  <Button :disabled="is_busy" @click="pick_demo">Load 3D printer demo</Button>
  <p>The demo uses illustrative values and sends no machine commands.</p>
  <Button v-if="shell.snapshot?.capabilities.directory_picker" :disabled="is_busy" @click="pick_directory">Choose directory</Button>
  <p>Include the package’s <code>shared/</code> folder if it uses shared screens.</p>
  <label class="field">Package folder<input type="file" multiple webkitdirectory :disabled="is_busy" @change="pick_files"></label>
  <label class="field">Individual package files<input type="file" multiple :disabled="is_busy" @change="pick_files"></label>
  <details><summary>Load from a permitted web origin</summary><label class="field">Package directory URL<input v-model="package_url" type="url" placeholder="https://host/path/" autocomplete="off" :disabled="is_busy"></label><Button :disabled="is_busy" @click="pick_url">Import URL</Button><p>Server origin policy must allow readable responses. File URLs cannot fetch sibling files.</p></details>
  <Button v-if="shell.snapshot?.stored_interface_id" :disabled="is_busy" @click="select_stored">Select stored interface</Button>
  <p role="status">{{ package_status }}</p>
  <Button v-if="shell.snapshot?.phase === 'failed' && !shell.snapshot?.selected_interface_id" @click="temporary_storage">Use bounded temporary storage</Button>
  <Button :disabled="is_busy" @click="retry_storage">Retry storage</Button>
 </section>
</template>
<script setup lang="ts">
import { ref, computed } from 'vue';
import Button from 'primevue/button';
import { IconFolder } from '@tabler/icons-vue';
import { file_list_source, http_package_source, DEFAULT_PACKAGE_LIMITS } from '@smoothie-control/browser-platform';
import { choose_directory_source } from '../application';
import { use_shell } from '../stores/shell';
import { printer_demo_source } from '../demo_package';
const shell=use_shell();const package_url=ref('');const is_importing=computed(()=>shell.snapshot?.phase==='importing');
const choosing_directory=ref(false);
const is_busy=computed(()=>is_importing.value||choosing_directory.value);
const package_status=computed(()=>{
 if(is_importing.value)return 'Validating package…';
 if(choosing_directory.value)return 'Choose a package directory to continue.';
 return shell.snapshot?.storage_mode==='ephemeral'?'Temporary storage — not saved':'Browser storage';
});
async function pick_demo():Promise<void>{if(!shell.application)return;const source=printer_demo_source();if(!source.ok){shell.error=source.error.message;return;}await shell.perform(()=>shell.application!.select_package({kind:'source',source:source.value}),'Printer demo selected.');}
async function pick_directory():Promise<void>{
 const application=shell.application;
 if(!application||is_busy.value)return;
 choosing_directory.value=true;
 try{
  const source=await choose_directory_source();
  if(!source.ok){shell.error=source.error.message;return;}
  await shell.perform(()=>application.select_package({kind:'source',source:source.value}),'Package selected.');
 }finally{choosing_directory.value=false;}
}
function pick_files(event:Event):void{const input=event.target as HTMLInputElement;const files=Array.from(input.files??[]);input.value='';if(!files.length||!shell.application)return;const relative=files[0]?.webkitRelativePath??'';const prefix=relative.includes('/')?relative.slice(0,relative.indexOf('/')+1):'';const source=file_list_source(files,DEFAULT_PACKAGE_LIMITS,prefix);if(!source.ok){shell.error=source.error.message;return;}void shell.perform(()=>shell.application!.select_package({kind:'source',source:source.value}),'Package selected.').catch(()=>undefined);}
function pick_url():void{if(!shell.application)return;try{const source=http_package_source({base:new URL(package_url.value),fetch:window.fetch.bind(window),origin:window.location.origin,max_ms:15000});if(!source.ok){shell.error=source.error.message;return;}void shell.perform(()=>shell.application!.select_package({kind:'source',source:source.value}),'Package selected.').catch(()=>undefined);}catch{shell.error='Enter an HTTP(S) directory URL ending in a slash.';}}
function select_stored():void{const interface_id=shell.snapshot?.stored_interface_id;if(interface_id&&shell.application)void shell.perform(()=>shell.application!.select_package({kind:'stored',interface_id}),'Stored interface selected.').catch(()=>undefined);}
function temporary_storage():void{const result=shell.application?.use_ephemeral_storage();if(result&&!result.ok)shell.error=result.error.message;}
function retry_storage():void{void shell.recover_storage();}
</script>
