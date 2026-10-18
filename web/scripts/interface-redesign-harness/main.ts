import '../../src/main';
import { SceneRenderer } from '../../../packages/browser-platform/src/render/scene_renderer';
import { read_theme } from '../../src/application';
import type { RenderFrame } from '@smoothie-control/contracts';
let rendered_frame:RenderFrame|undefined;
const original_render=SceneRenderer.prototype.render;
SceneRenderer.prototype.render=function(frame:RenderFrame){const result=original_render.call(this,frame);if(result.ok)rendered_frame=frame;return result;};
import { use_shell } from '../../src/stores/shell';
import { interface_set_source, type InterfaceSetId } from '../../src/interface_sets';
import { file_list_source, DEFAULT_PACKAGE_LIMITS } from '@smoothie-control/browser-platform';
import type { MachineProfile } from '@smoothie-control/contracts';
import type { MachinePreviewFlags } from '@smoothie-control/browser-platform';
const shell=use_shell();
/** Isolated qualification-only bridge. This module is never a production entry point. */
const bridge={
 frame_theme:()=>rendered_frame?.theme_tokens,
 frame:()=>rendered_frame,
 expected_theme:(name:Parameters<typeof read_theme>[0])=>read_theme(name),
 focus:(node_id:string)=>shell.application?.dispatch_input({kind:'focus',node_id,source:'keyboard',timestamp:Math.max(0,Math.floor(performance.now())),repeat:false}),
 snapshot:()=>shell.application?.get_host_snapshot(),
 connect:(profile:MachineProfile)=>shell.application?.request_connection({profile,allowed_intents:['home']}),
 disconnect:()=>shell.application?.disconnect(),
 async denial_fixture(){
  const screen='schema_version: "0.1"\nid: synthetic-preview-denial\nroot:\n  id: root\n  kind: container\n  layout: {direction: column, width: {percent: 100}, height: {percent: 100}}\n  children:\n    - id: synthetic-home\n      kind: button\n      text: Synthetic home request\n      layout: {height: 60}\n      events:\n        activate:\n          - kind: machine_request\n            intent: {kind: home, axes: [x]}\n';
  const bytes=new TextEncoder().encode(screen);const sha=[...new Uint8Array(await crypto.subtle.digest('SHA-256',bytes))].map(value=>value.toString(16).padStart(2,'0')).join('');
  const manifest=`schema_version: "0.1"\npackage_id: synthetic-preview-denial\npackage_version: "1.0.0"\nentry_screen: home.yaml\nfiles:\n  - path: home.yaml\n    byte_length: ${bytes.length}\n    sha256: "${sha}"\n    media_type: application/yaml\n`;
  const source=file_list_source([new File([manifest],'package.yaml'),new File([screen],'home.yaml')],DEFAULT_PACKAGE_LIMITS);return source.ok?shell.application?.select_package({kind:'source',source:source.value}):source;
 },
 preview:(flags:MachinePreviewFlags|undefined)=>shell.application?.set_machine_preview(flags),
 async family(id:InterfaceSetId){const source=await interface_set_source(id);return source.ok?shell.application?.select_package({kind:'source',source:source.value}):source;},
 graph:()=>shell.application?.get_interface_graph(),
 navigate:(path:string,revision:string)=>shell.application?.navigate_interface_screen(path,revision),
};
Object.assign(window,{interface_qualification:bridge});
